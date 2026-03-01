#include "../include/Miner.hpp"
#include <iostream>
#include <chrono>


Miner::Miner(const std::string& address) : miner_address(address) {}

Miner::~Miner(){}

bool Miner::mine_block(Blockchain& blockchain) {
    std::vector<Transaction> txs_to_mine = blockchain.pending_transactions;

    Transaction reward_tx;
    reward_tx.id = "reward_" + std::to_string(std::chrono::system_clock::now().time_since_epoch().count());
    reward_tx.origem = "coinbase";
    reward_tx.destino = miner_address;
    reward_tx.valor = 50.0;
    
    reward_tx.timestamp = static_cast<int64_t>(
        std::chrono::duration_cast<std::chrono::seconds>(
            std::chrono::system_clock::now().time_since_epoch()
        ).count()
    );
    
    txs_to_mine.insert(txs_to_mine.begin(), reward_tx);

    
    Block last_block = blockchain.get_last_block();
    int new_index = last_block.index + 1;
    std::string prev_hash = last_block.hash;
    double current_time = reward_tx.timestamp;

    Block new_block(new_index, prev_hash, txs_to_mine, 0, current_time);

    
    std::cout << "\n[Miner] Iniciando mineracao do bloco " << new_index << "..." << std::endl;

    while (!new_block.is_valid_hash(blockchain.DIFFICULTY)) {
        new_block.nonce++;
        new_block.hash = new_block.calculate_hash();
    }

    std::cout << "[Miner] Bloco minerado com sucesso!" << std::endl;
    std::cout << "  -> Hash: " << new_block.hash << std::endl;
    std::cout << "  -> Nonce: " << new_block.nonce << std::endl;

    return blockchain.add_block(new_block);
}