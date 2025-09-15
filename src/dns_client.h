#pragma once
#include <cstdint>
#include <vector>
#include <string>

struct DnsHeader {
    uint16_t id;
    uint16_t flags;
    uint16_t qdCount;
    uint16_t anCount;
    uint16_t nsCount;
    uint16_t arCount;
};

// DNSクエリを組み立てる関数
std::vector<uint8_t> buildDnsQuery(const std::string& hostname);
