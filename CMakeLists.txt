cmake_minimum_required(VERSION 3.10)
project(BlockchainLSD)

set(CMAKE_CXX_STANDART 17)
set(CMAKE_CXX_STANDART_REQUIRED True)

find_package(OpenSSL REQUIRED)
find_package(Threads REQUIRED)

include_directories(include)
include_directories(${OPENSSL_INCLUDE_DIR})

add_executable(blockchain_node
    src/main.cpp
    src/Block.cpp
    src/Blockchain.cpp
    src/Miner.cpp
    src/Node.cpp
)

target_link_libraries(blockchain_node
    OpenSSL::SSL
    OpenSSL::Crypto
    Threads::Threads
)