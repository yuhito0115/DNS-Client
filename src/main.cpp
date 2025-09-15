#include "dns_client.h"
#include <iostream>
#include <iomanip>

int main() {
    auto query = buildDnsQuery("www.example.com");

    std::cout << "DNS Query packet (" << query.size() << " bytes):" << std::endl;
    for (size_t i = 0; i < query.size(); i++) {
        std::cout << std::hex << std::setw(2) << std::setfill('0')
                  << (int)query[i] << " ";
        if ((i + 1) % 16 == 0) std::cout << std::endl;
    }
    std::cout << std::dec << std::endl;
    return 0;
}
