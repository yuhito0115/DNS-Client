#include "dns_client.h"
#include <arpa/inet.h> // htons
#include <cstring>

// ホスト名をラベル形式に変換 ("www.example.com" → 3www7example3com0)
static void encodeHostname(const std::string& hostname, std::vector<uint8_t>& buffer) {
    size_t start = 0, end;
    while ((end = hostname.find('.', start)) != std::string::npos) {
        uint8_t len = end - start;
        buffer.push_back(len);
        buffer.insert(buffer.end(), hostname.begin() + start, hostname.begin() + end);
        start = end + 1;
    }
    // 最後のラベル
    uint8_t len = hostname.size() - start;
    buffer.push_back(len);
    buffer.insert(buffer.end(), hostname.begin() + start, hostname.end());
    buffer.push_back(0); // 終端
}

std::vector<uint8_t> buildDnsQuery(const std::string& hostname) {
    std::vector<uint8_t> buffer;

    DnsHeader header{};
    header.id = htons(0x1234);      // 適当なID
    header.flags = htons(0x0100);   // 標準クエリ (RD=1)
    header.qdCount = htons(1);      // 質問は1つ
    header.anCount = 0;
    header.nsCount = 0;
    header.arCount = 0;

    // ヘッダを書き込み
    buffer.insert(buffer.end(), reinterpret_cast<uint8_t*>(&header),
                  reinterpret_cast<uint8_t*>(&header) + sizeof(DnsHeader));

    // QNAME
    encodeHostname(hostname, buffer);

    // QTYPE (Aレコード=1)
    uint16_t qtype = htons(1);
    buffer.insert(buffer.end(), reinterpret_cast<uint8_t*>(&qtype),
                  reinterpret_cast<uint8_t*>(&qtype) + sizeof(qtype));

    // QCLASS (IN=1)
    uint16_t qclass = htons(1);
    buffer.insert(buffer.end(), reinterpret_cast<uint8_t*>(&qclass),
                  reinterpret_cast<uint8_t*>(&qclass) + sizeof(qclass));

    return buffer;
}
