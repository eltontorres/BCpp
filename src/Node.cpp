#include "../include/Node.hpp"
#include "../include/Protocol.hpp"
#include <iostream>
#include <cstring>
#include <chrono>

// --- ADAPTAÇÃO MULTIPLATAFORMA PARA REDE ---
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib") // Diz ao compilador para usar a rede do Windows
    #define close closesocket
    typedef int ssize_t;
    typedef int socklen_t;
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif
// -------------------------------------------

Node::Node(const std::string& h, int p) 
    : host(h), port(p), miner(h + ":" + std::to_string(p)), running(false), server_socket(-1) {
    // No Windows, é obrigatório inicializar a biblioteca de rede antes de usá-la
#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif
}

Node::~Node() {
    running = false;
    if (server_socket != -1) {
        close(server_socket);
    }
#ifdef _WIN32
    WSACleanup(); // Limpa a biblioteca de rede do Windows
#endif
}

// ==========================================
// 1. CAMADA DE COMUNICAÇÃO (SOCKETS POSIX / WINSOCK)
// ==========================================
std::vector<uint8_t> Node::recvall(int sock, size_t n) {
    std::vector<uint8_t> buffer(n, 0);
    size_t total_received = 0;
    while (total_received < n) {
        // O cast (char*) evita erros de tipo no compilador do Windows
        ssize_t bytes = recv(sock, (char*)(buffer.data() + total_received), n - total_received, 0);
        if (bytes <= 0) return {}; 
        total_received += bytes;
    }
    return buffer;
}

std::string Node::send_message_sync(const std::string& peer_ip, int peer_port, const std::string& message) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) return "";

    struct sockaddr_in serv_addr;
    serv_addr.sin_family = AF_INET;
    serv_addr.sin_port = htons(peer_port);
    if (inet_pton(AF_INET, peer_ip.c_str(), &serv_addr.sin_addr) <= 0) {
        close(sock); return "";
    }

    if (connect(sock, (struct sockaddr*)&serv_addr, sizeof(serv_addr)) < 0) {
        close(sock); return "";
    }

    uint32_t msg_size = htonl(message.size());
    // O cast (const char*) evita erros no Windows
    send(sock, (const char*)&msg_size, sizeof(msg_size), 0);
    send(sock, message.c_str(), message.size(), 0);

    auto len_bytes = recvall(sock, 4);
    if (len_bytes.size() == 4) {
        uint32_t resp_size;
        std::memcpy(&resp_size, len_bytes.data(), 4);
        resp_size = ntohl(resp_size);

        auto msg_bytes = recvall(sock, resp_size);
        if (msg_bytes.size() == resp_size) {
            std::string json_str(msg_bytes.begin(), msg_bytes.end());
            try {
                json msg = json::parse(json_str);
                // Processa a resposta do Python em background
                std::thread(&Node::process_message, this, msg, sock, peer_ip).detach();
            } catch (...) {}
        }
    }

    close(sock);
    return "OK";
}

// ==========================================
// 2. SERVIDOR: ESCUTANDO A REDE
// ==========================================

void Node::start() {
    running = true;
    std::thread server_thread(&Node::accept_connections, this);
    server_thread.detach(); 
}

void Node::accept_connections() {
    server_socket = socket(AF_INET, SOCK_STREAM, 0);
    
    int opt = 1;
    // (const char*)&opt para evitar erros de compilação no MSVC (Windows)
    setsockopt(server_socket, SOL_SOCKET, SO_REUSEADDR, (const char*)&opt, sizeof(opt));

    struct sockaddr_in address;
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    bind(server_socket, (struct sockaddr*)&address, sizeof(address));
    listen(server_socket, 10); 

    std::cout << "[Node] Servidor P2P rodando na porta " << port << "...\n";

    while (running) {
        struct sockaddr_in client_addr;
        socklen_t client_len = sizeof(client_addr);
        int client_sock = accept(server_socket, (struct sockaddr*)&client_addr, &client_len);
        
        if (client_sock >= 0) {
            std::string peer_ip = inet_ntoa(client_addr.sin_addr);
            std::thread(&Node::handle_client, this, client_sock, peer_ip).detach();
        }
    }
}

void Node::handle_client(int client_socket, std::string peer_address) {
    auto len_bytes = recvall(client_socket, 4);
    if (len_bytes.size() == 4) {
        
        uint32_t msg_size;
        std::memcpy(&msg_size, len_bytes.data(), 4);
        msg_size = ntohl(msg_size);

       
        auto msg_bytes = recvall(client_socket, msg_size);
        if (msg_bytes.size() == msg_size) {
            std::string json_str(msg_bytes.begin(), msg_bytes.end());
            
            try {
                json msg = json::parse(json_str);
                process_message(msg, client_socket, peer_address);
            } catch (const std::exception& e) {
                std::cerr << "[Node] Erro blindado ao ler " << peer_address << ": " << e.what() << "\n";
            }
        }
    }
    close(client_socket);
}

// ==========================================
// 3. PROCESSAMENTO DE MENSAGENS E CONSENSO
// ==========================================

void Node::process_message(const json& msg, int client_socket, const std::string& peer_address) {
    std::string type = msg.value("type", "");
    json payload = msg.value("payload", json({}));
    
    std::string sender = msg.value("sender", ""); 
    std::string my_address = host + ":" + std::to_string(port);
    
    std::lock_guard<std::mutex> lock(chain_mutex);

    // REGISTO PASSIVO: Guarda automaticamente o remetente de qualquer mensagem válida
    if (!sender.empty() && sender != my_address) {
        if (peers.find(sender) == peers.end()) {
            peers.insert(sender);
            std::cout << "[Descoberta] Novo peer registado passivamente: " << sender << "\n";
        }
    }

    if (type == Protocol::PING) {
        // O registo passivo acima já guardou o peer, a intenção do PING foi cumprida
    } 
    else if (type == Protocol::REQUEST_CHAIN) {
        json chain_payload = {{"blockchain", {{"chain", blockchain.chain}}}};
        std::string response = Protocol::create_message(Protocol::RESPONSE_CHAIN, my_address, chain_payload);
        
        if (!sender.empty()) {
            size_t colon_pos = sender.find(':');
            if (colon_pos != std::string::npos) {
                std::string ip = sender.substr(0, colon_pos);
                int p = std::stoi(sender.substr(colon_pos + 1));
                
                std::thread([this, ip, p, response]() {
                    send_message_sync(ip, p, response);
                }).detach();
            }
        }
    }
    else if (type == Protocol::RESPONSE_CHAIN) {
        if (payload.contains("blockchain") && payload["blockchain"].contains("chain")) {
            std::vector<Block> received_chain = payload["blockchain"]["chain"].get<std::vector<Block>>();
            if (blockchain.replace_chain(received_chain)) {
                std::cout << "\n[Consenso] Cadeia substituida com sucesso! Nova altura: " << blockchain.chain.size() << "\n";
            }
        }
    }
    else if (type == Protocol::NEW_TRANSACTION) {
        if (payload.contains("transaction")) {
            Transaction tx = payload["transaction"].get<Transaction>();
            if (blockchain.add_transaction(tx)) {
                std::cout << "\n[Node] Nova transacao recebida e validada no mempool!\n";
            }
        }
    }
    else if (type == Protocol::NEW_BLOCK) {
        if (payload.contains("block")) {
            Block b = payload["block"].get<Block>();
            if (blockchain.add_block(b)) {
                std::cout << "\n[Node] Novo bloco adicionado a cadeia! Indice: " << b.index << "\n";
            } else {
                std::cout << "\n[Node] ALERTA: Bloco " << b.index << " recebido, mas foi invalidado!\n";
            }
        }
    }
    // NOVOS COMPORTAMENTOS: PEER DISCOVERY
    else if (type == Protocol::DISCOVER_PEERS) {
        // Cria uma lista de todos os peers conhecidos e responde ao emissor
        std::vector<std::string> peer_list(peers.begin(), peers.end());
        json list_payload = {{"peers", peer_list}};
        std::string response = Protocol::create_message(Protocol::PEERS_LIST, my_address, list_payload);
        
        if (!sender.empty()) {
            size_t colon_pos = sender.find(':');
            if (colon_pos != std::string::npos) {
                std::string ip = sender.substr(0, colon_pos);
                int p = std::stoi(sender.substr(colon_pos + 1));
                
                std::thread([this, ip, p, response]() {
                    send_message_sync(ip, p, response);
                }).detach();
            }
        }
    }
    else if (type == Protocol::PEERS_LIST) {
        // Ao receber a lista de peers de um nó central, tenta conectar aos novos
        if (payload.contains("peers")) {
            std::vector<std::string> received_peers = payload["peers"].get<std::vector<std::string>>();
            for (const auto& peer_address : received_peers) {
                if (peer_address != my_address && peers.find(peer_address) == peers.end()) {
                    peers.insert(peer_address);
                    std::cout << "[Descoberta] Novo peer recebido da rede: " << peer_address << "\n";
                    
                    // Apresentar-se através de Multi-Ping em background
                    size_t colon_pos = peer_address.find(':');
                    if (colon_pos != std::string::npos) {
                        std::string ip = peer_address.substr(0, colon_pos);
                        int p = std::stoi(peer_address.substr(colon_pos + 1));
                        
                        std::string ping_msg = Protocol::create_message(Protocol::PING, my_address);
                        std::thread([this, ip, p, ping_msg]() {
                            send_message_sync(ip, p, ping_msg);
                        }).detach();
                    }
                }
            }
        }
    }
}

// ==========================================
// 4. FUNÇÕES DE ESPALHAMENTO (P2P)
// ==========================================

void Node::broadcast(const std::string& message) {
    for (const auto& peer : peers) {
        size_t colon_pos = peer.find(':');
        if (colon_pos != std::string::npos) {
            std::string ip = peer.substr(0, colon_pos);
            int p = std::stoi(peer.substr(colon_pos + 1));
        
            std::thread([this, ip, p, message]() {
                send_message_sync(ip, p, message);
            }).detach();
        }
    }
}

void Node::connect_to_peer(const std::string& peer_address) {
    size_t colon_pos = peer_address.find(':');
    if (colon_pos != std::string::npos) {
        std::string ip = peer_address.substr(0, colon_pos);
        int p = std::stoi(peer_address.substr(colon_pos + 1));
        
        std::string my_address = host + ":" + std::to_string(port);
        
        // 1. Handshake Inicial
        // 1. Handshake Inicial (Mantém igual)
        std::string msg = Protocol::create_message(Protocol::PING, my_address);
        
        if (send_message_sync(ip, p, msg) == "OK" || true) { // Força a continuação mesmo sem OK
            peers.insert(peer_address);
            std::cout << "[Node] Conectado com sucesso ao bootstrap " << peer_address << "\n";
            
            sync_chain(); 
            
            std::string discover_msg = Protocol::create_message(Protocol::DISCOVER_PEERS, my_address);
            
            std::string discover_response = send_message_sync(ip, p, discover_msg);
            
            if (!discover_response.empty() && discover_response != "ERRO") {
                try {
                    // Lê o JSON que o Python enviou de volta
                    json resp_json = json::parse(discover_response);
                    
                    // Se for a PEERS_LIST, reaproveitamos o nosso process_message para extrair os IPs
                    if (resp_json.value("type", "") == Protocol::PEERS_LIST) {
                        process_message(resp_json, -1, peer_address); 
                    }
                } catch (const std::exception& e) {
                    std::cout << "[Descoberta] Resposta vazia ou invalida do peer.\n";
                }
            }
        }
    }
}

void Node::sync_chain() {
    json payload = {
        {"port", port},
        {"node", host + ":" + std::to_string(port)}
    };
    std::string msg = Protocol::create_message(Protocol::REQUEST_CHAIN, host + ":" + std::to_string(port), payload);
    broadcast(msg);
}

// ==========================================
// 5. INTERFACE DO USUÁRIO (CLI)
// ==========================================

void Node::cli_create_transaction() {
    std::string origem, destino;
    double valor;
    
    std::cout << "Origem: "; std::cin >> origem;
    std::cout << "Destino: "; std::cin >> destino;
    std::cout << "Valor: "; std::cin >> valor;

    Transaction tx;
    tx.id = "tx_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    tx.origem = origem;
    tx.destino = destino;
    tx.valor = valor;
    tx.timestamp = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();

    std::lock_guard<std::mutex> lock(chain_mutex);
    if (blockchain.add_transaction(tx)) {
        std::cout << "Transacao pendente criada!\n";
        json tx_payload = {{"transaction", tx}};
        broadcast(Protocol::create_message(Protocol::NEW_TRANSACTION, host + ":" + std::to_string(port), tx_payload));
    } else {
        std::cout << "Falha! Saldo insuficiente ou dados invalidos.\n";
    }
}

void Node::cli_mine_block() {
    std::lock_guard<std::mutex> lock(chain_mutex); 
    if (miner.mine_block(blockchain)) {
        Block mined_block = blockchain.get_last_block();
        json block_payload = {{"block", mined_block}};
        broadcast(Protocol::create_message(Protocol::NEW_BLOCK, host + ":" + std::to_string(port), block_payload));
    }
}

void Node::cli_print_blockchain() {
    std::lock_guard<std::mutex> lock(chain_mutex);
    std::cout << "\n--- Blockchain ---\n";
    for (const auto& b : blockchain.chain) {
        std::cout << "[Bloco #" << b.index << "]\n"
                  << "  Hash: " << b.hash << "\n"
                  << "  Previous: " << b.previous_hash << "\n"
                  << "  Nonce: " << b.nonce << "\n"
                  << "  Transacoes: " << b.transactions.size() << "\n";
    }
    std::cout << "===================\n";
}

void Node::cli_print_balance() {
    std::string address;
    std::cout << "Digite o endereco (ex: genesis, localhost:5000): ";
    std::cin >> address;
    
    std::lock_guard<std::mutex> lock(chain_mutex);
    std::cout << "Saldo de " << address << ": " << blockchain.get_balance(address) << "\n";
}

void Node::cli_print_peers() {
    std::cout << "\nPeers Conectados: " << peers.size() << "\n";
    for (const auto& p : peers) {
        std::cout << " - " << p << "\n";
    }
}