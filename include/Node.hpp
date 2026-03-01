#pragma once
#include "Blockchain.hpp"
#include "Miner.hpp"
#include "json.hpp"
#include <string>
#include <vector>
#include <set>
#include <thread>
#include <mutex>
#include <atomic>

using json = nlohmann::json;

class Node {
private:
    std::string host;
    int port;

    Blockchain blockchain;
    Miner miner;
    
    std::set<std::string> peers;

    std::atomic<bool> running;
    int server_socket;
    std::mutex chain_mutex;

    void accept_connections();
    void handle_client(int client_socket, std::string peer_address);
    std::string send_message_sync(const std::string& peer_ip, int peer_port, const std::string& message);
    std::vector<uint8_t> recvall(int sock, size_t n);
    void process_message(const json& msg, int client_socket, const std::string& peer_address);

public:
    Node(const std::string& host, int port);
    ~Node();
    
    void start();

    void connect_to_peer(const std::string& peer_address);
    void broadcast(const std::string& message);
    void sync_chain();
    
    void cli_create_transaction();
    void cli_mine_block();
    void cli_print_blockchain();
    void cli_print_balance();
    void cli_print_peers();
};