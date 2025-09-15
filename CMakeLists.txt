cmake_minimum_required(VERSION 3.15)
project(dns_client LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(dns_client
    src/main.cpp
    src/dns_client.cpp
)
