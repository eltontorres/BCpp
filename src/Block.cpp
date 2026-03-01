#include "../include/Block.hpp"
#include <sstream>
#include <iomanip>
#include <openssl/sha.h>
#include <iostream>


Block::Block(int idx, std::string prev_hash, std::vector<Transaction> txs, int n, double ts) 
    : index(idx), previous_hash(prev_hash), transactions(txs), nonce(n), timestamp(ts) {}


std::string Block::calculate_hash() const {

    json block_data = {
        {"index", index},
        {"nonce", nonce},
        {"previous_hash", previous_hash},
        {"transactions", transactions}
    };

    if (timestamp == std::floor(timestamp)) {
        block_data["timestamp"] = static_cast<int64_t>(timestamp);
    } else {
        block_data["timestamp"] = timestamp;
    }

    std::string raw_json = block_data.dump();
    std::string pythonic_json = "";
    
    bool in_string = false;
    for (char c : raw_json) {
        pythonic_json += c;
        if (c == '"') in_string = !in_string;
        if (!in_string) {
            if (c == ':') pythonic_json += " ";
            if (c == ',') pythonic_json += " ";
        }
    }

    if (index > 0) {
        std::cout << "\n[RAIO-X C++] String para hash: " << pythonic_json << "\n";
    }

    unsigned char hash_buffer[SHA256_DIGEST_LENGTH];
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, pythonic_json.c_str(), pythonic_json.size());
    SHA256_Final(hash_buffer, &sha256);

    std::stringstream ss;
    for(int i = 0; i < SHA256_DIGEST_LENGTH; i++) {
        ss << std::hex << std::setw(2) << std::setfill('0') << (int)hash_buffer[i];
    }
    return ss.str();
}

bool Block::is_valid_hash(const std::string& difficulty) const {
    return hash.substr(0, difficulty.length()) == difficulty;
}

Block Block::create_genesis() {
    Block genesis(0, std::string(64, '0'), std::vector<Transaction>(), 0, 0.0);
    genesis.hash = genesis.calculate_hash();
    return genesis;
}