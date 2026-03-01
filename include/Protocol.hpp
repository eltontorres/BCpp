#pragma once
#include "json.hpp"
#include <string>

using json = nlohmann::json;

namespace Protocol {
    const std::string NEW_TRANSACTION = "NEW_TRANSACTION";
    const std::string NEW_BLOCK = "NEW_BLOCK";
    const std::string REQUEST_CHAIN = "REQUEST_CHAIN";
    const std::string RESPONSE_CHAIN = "RESPONSE_CHAIN";
    const std::string PING = "PING";
    const std::string PONG = "PONG";
    const std::string DISCOVER_PEERS = "DISCOVER_PEERS";
    const std::string PEERS_LIST = "PEERS_LIST";

    inline std::string create_message(const std::string& type, const std::string& sender, const json& payload = json({})) {
        json msg;
        msg["type"] = type;
        msg["sender"] = sender; 
        msg["payload"] = payload;
        return msg.dump();
    }
}