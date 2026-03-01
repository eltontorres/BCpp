#include <iostream>
#include <string>
#include <vector>
#include <cstring>
#include "../include/Node.hpp"

// --- ADAPTAÇÃO MULTIPLATAFORMA PARA REDE ---
#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <sys/socket.h>
    #include <arpa/inet.h>
    #include <unistd.h>
#endif
// -------------------------------------------

// Função para descobrir o IP local da máquina automaticamente
std::string get_local_ip() {
    std::string local_ip = "127.0.0.1"; // Fallback caso esteja offline

#ifdef _WIN32
    WSADATA wsaData;
    WSAStartup(MAKEWORD(2, 2), &wsaData);
#endif

    int sock = socket(AF_INET, SOCK_DGRAM, 0);
    if (sock != -1) {
        struct sockaddr_in serv;
        std::memset(&serv, 0, sizeof(serv));
        serv.sin_family = AF_INET;
        serv.sin_port = htons(53); // Porta DNS
        
        // Aponta para o Google DNS apenas para forçar o SO a escolher a interface de rede correta
        inet_pton(AF_INET, "8.8.8.8", &serv.sin_addr);

        if (connect(sock, (struct sockaddr*)&serv, sizeof(serv)) == 0) {
            struct sockaddr_in name;
            socklen_t namelen = sizeof(name);
            if (getsockname(sock, (struct sockaddr*)&name, &namelen) == 0) {
                char buffer[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &name.sin_addr, buffer, sizeof(buffer));
                local_ip = std::string(buffer);
            }
        }
#ifdef _WIN32
        closesocket(sock);
#else
        close(sock);
#endif
    }

#ifdef _WIN32
    WSACleanup();
#endif

    return local_ip;
}

int main(int argc, char* argv[]) {
    int port = 5001;
    std::string bootstrap = "";

    // Parse básico de argumentos da linha de comando
    for (int i = 1; i < argc; ++i) {
        std::string arg = argv[i];
        if (arg == "--port" && i + 1 < argc) {
            port = std::stoi(argv[++i]);
        } else if (arg == "--bootstrap" && i + 1 < argc) {
            bootstrap = argv[++i];
        }
    }

    // A MÁGICA ACONTECE AQUI: Em vez de "127.0.0.1", pegamos o IP real
    std::string my_ip = get_local_ip();

    std::cout << "Iniciando Blockchain Node (C++ Edition) em " << my_ip << ":" << port << "...\n";
    
    // Instancia e inicia o servidor do nó com o IP descoberto
    Node node(my_ip, port);
    node.start();

    // Se passamos um peer inicial, conecta a ele
    if (!bootstrap.empty()) {
        std::cout << "Conectando ao bootstrap node: " << bootstrap << "\n";
        node.connect_to_peer(bootstrap);
    }

    // Loop do Menu Interativo
    int choice = -1;
    while (choice != 0) {
        std::cout << "\n=========================================\n";
        std::cout << "BITCOIN BLOCKCHAIN - Menu de Comandos\n";
        std::cout << "=========================================\n";
        std::cout << "1. Criar transacao\n";
        std::cout << "2. Minerar bloco\n";
        std::cout << "3. Ver blockchain\n";
        std::cout << "4. Ver saldo\n";
        std::cout << "5. Ver peers conectados\n";
        std::cout << "6. Sincronizar blockchain (Manual)\n";
        std::cout << "0. Sair\n";
        std::cout << "=========================================\n";
        std::cout << "Escolha: ";
        
        // Proteção caso o utilizador digite uma letra em vez de número
        if (!(std::cin >> choice)) {
            std::cin.clear();
            std::cin.ignore(10000, '\n');
            continue;
        }

        switch (choice) {
            case 1: node.cli_create_transaction(); break;
            case 2: node.cli_mine_block(); break;
            case 3: node.cli_print_blockchain(); break;
            case 4: node.cli_print_balance(); break;
            case 5: node.cli_print_peers(); break;
            case 6: node.sync_chain(); break;
            case 0: std::cout << "Encerrando nó P2P graciosamente...\n"; break;
            default: std::cout << "Opcao invalida!\n";
        }
    }

    return 0;
}