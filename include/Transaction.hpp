#pragma once
#include <string>
#include "json.hpp"
#include <cmath>

using json = nlohmann::json;

struct Transaction {
    std::string id;
    std::string origem;
    std::string destino;
    double valor;
    double timestamp;

    bool operator==(const Transaction& other) const {
        return id == other.id;
    }
};

inline void to_json(json& j, const Transaction& t) {
    j = json{{"id", t.id}, {"origem", t.origem}, {"destino", t.destino}, {"valor", t.valor}};
    
    if (t.timestamp == std::floor(t.timestamp)) {
        j["timestamp"] = static_cast<int64_t>(t.timestamp);
    } else {
        j["timestamp"] = t.timestamp;
    }
}

inline void from_json(const json& j, Transaction& t) {
    j.at("id").get_to(t.id);
    j.at("origem").get_to(t.origem);
    j.at("destino").get_to(t.destino);
    j.at("valor").get_to(t.valor);
    t.timestamp = j.at("timestamp").get<double>();
}