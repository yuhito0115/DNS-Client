# DNS クライアント実装メモ

## DNSパケット構造 (RFC1035)

### ヘッダ (12バイト固定)

+--+--+--+--+--+--+--+--+--+--+--+--+
| ID (16) |
+--+--+--+--+--+--+--+--+--+--+--+--+
|QR| Opcode (4) |AA|TC|RD|RA| Z |RCODE|
+--+--+--+--+--+--+--+--+--+--+--+--+
| QDCOUNT (16) |
| ANCOUNT (16) |
| NSCOUNT (16) |
| ARCOUNT (16) |
+--+--+--+--+--+--+--+--+--+--+--+--+

- **ID**: クエリと応答を照合するための16bit
- **QR**: 0=クエリ, 1=応答
- **Opcode**: 0=標準クエリ, 1=逆引きなど
- **AA**: Authoritative Answer
- **TC**: Truncated (UDPで切れた場合)
- **RD**: Recursion Desired (クライアントが再帰を希望)
- **RA**: Recursion Available (サーバが再帰を提供)
- **Z**: 予約 (0)
- **RCODE**: 応答コード (0=NOERROR, 3=NXDOMAIN など)
- **QDCOUNT**: Question数
- **ANCOUNT**: Answer数
- **NSCOUNT**: Authority数
- **ARCOUNT**: Additional数

ビットマスク例:

```cpp
const uint16_t DNS_FLAG_QR    = 0x8000;
const uint16_t DNS_FLAG_TC    = 0x0200;
const uint16_t DNS_FLAG_RD    = 0x0100;
const uint16_t DNS_FLAG_RA    = 0x0080;
const uint16_t DNS_FLAG_RCODE = 0x000F;
```
Question セクション
QNAME: ラベル形式 (3www7example3com0)
QTYPE: 例 A=1, AAAA=28, MX=15, CNAME=5
QCLASS: 通常 IN=1
Resource Record (RR)
NAME (labels or pointer)
TYPE (2)
CLASS (2)
TTL (4)
RDLENGTH (2)
RDATA (RDLENGTH bytes)
A: IPv4 (4バイト)
AAAA: IPv6 (16バイト)
CNAME/NS/MX: ドメイン名（圧縮あり）
名前圧縮 (Pointer)
先頭2ビットが 11 (0xC0) → 残り14ビットがオフセット
例: 0xC0 0x0C → メッセージ先頭から 12 バイト目を参照
実装のポイント
エンディアン
送信時: htons() / htonl()
受信時: ntohs() / ntohl()
安全なバイナリ処理
memcpy() で整数を読み込む（アラインメント問題回避）
pos + size <= buffer.size() を必ず確認
圧縮ポインタは無限ループ防止のチェック必須
C++ ヘルパー関数例
// dns_utils.hpp
inline uint16_t read_u16(const std::vector<uint8_t>& msg, size_t& pos) {
    if (pos + 2 > msg.size()) throw std::out_of_range("read_u16 oob");
    uint16_t v;
    std::memcpy(&v, &msg[pos], 2);
    pos += 2;
    return ntohs(v);
}

inline std::string decodeName(const std::vector<uint8_t>& msg, size_t& offset) {
    size_t pos = offset;
    bool jumped = false;
    size_t jumpPos = 0;
    std::string name;

    while (true) {
        if (pos >= msg.size()) throw std::out_of_range("decodeName oob");
        uint8_t len = msg[pos];

        if ((len & 0xC0) == 0xC0) {
            uint16_t pointer = ((msg[pos] & 0x3F) << 8) | msg[pos+1];
            if (!jumped) jumpPos = pos + 2;
            pos = pointer;
            jumped = true;
            continue;
        }

        if (len == 0) { pos++; break; }

        pos++;
        if (pos + len > msg.size()) throw std::out_of_range("label oob");
        if (!name.empty()) name.push_back('.');
        name.append(reinterpret_cast<const char*>(&msg[pos]), len);
        pos += len;
    }

    offset = jumped ? jumpPos : pos;
    return name;
}
受信処理フロー
ヘッダを読む（ID, flags, QDCOUNT, ANCOUNT）
Questionをスキップ（QNAME, QTYPE, QCLASS）
Answerを ANCOUNT 回パース
TCフラグ を確認 → TCP再取得の必要性を判断
RCODE を確認 → エラー判定（NXDOMAINなど）
デバッグのコツ
dig +short @8.8.8.8 example.com と比較
Wireshark で送信パケットを確認
圧縮ポインタを含む応答（CNAME/NS/MX）で decodeName をテスト
TC ビットが立つときは TCP にフォールバック
実例 (Query パケット)
12 34 01 00 00 01 00 00 00 00 00 00
03 77 77 77 07 65 78 61 6d 70 6c 65
03 63 6f 6d 00 00 01 00 01
ID = 0x1234
Flags = 0x0100 (RD=1, 再帰要求)
QDCOUNT = 1
QNAME = www.example.com
QTYPE = 1 (A)
QCLASS = 1 (IN)

---

このREADMEは **DNSクライアント実装のリファレンス** として利用できます。  
設計・実装・デバッグの手順をまとめてあるので、ソースコードと一緒に管理してください。  
