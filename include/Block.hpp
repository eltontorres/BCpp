#pragma once
#include <string>
#include <vector>
#include "Transaction.hpp"
#include "json.hpp"
#include <cmath>

using json = nlohmann::json;

class Block {
public:
    int index;
    std::string previous_hash;
    std::vector<Transaction> transactions;
    int nonce;
    double timestamp;
    std::string hash;

    Block(int idx, std::string prev_hash, std::vector<Transaction> txs, int n, double ts);
    Block() = default;

    std::string calculate_hash() const;
    bool is_valid_hash(const std::string& difficulty = "000") const;
    static Block create_genesis();
};

inline void to_json(json& j, const Block& b) {
    j = json{
        {"index", b.index},
        {"previous_hash", b.previous_hash},
        {"transactions", b.transactions},
        {"nonce", b.nonce}
    };
    
    if (b.timestamp == std::floor(b.timestamp)) {
        j["timestamp"] = static_cast<int64_t>(b.timestamp);
    } else {
        j["timestamp"] = b.timestamp;
    }
    if (!b.hash.empty()) {
        j["hash"] = b.hash;
    }
}

inline void from_json(const json& j, Block& b) {
    j.at("index").get_to(b.index);
    j.at("previous_hash").get_to(b.previous_hash);
    j.at("transactions").get_to(b.transactions);
    j.at("nonce").get_to(b.nonce);
    b.timestamp = j.at("timestamp").get<double>();
    if (j.contains("hash")) {
        j.at("hash").get_to(b.hash);
    }
}