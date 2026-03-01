#include "../include/Blockchain.hpp"
#include <algorithm>
#include <iostream>

Blockchain::Blockchain(){
    chain.push_back(Block::create_genesis());
}

Blockchain::~Blockchain(){

}

Block Blockchain::get_last_block() const{
    return chain.back();
}

double Blockchain::get_balance(const std::string& address) const{
    double balance = 0.0;

    for (const auto& block : chain) {
        for (const auto& tx : block.transactions) {
            if (tx.destino == address) balance += tx.valor;
            if (tx.origem == address) balance -= tx.valor;
        }
    }
    
    for (const auto& tx : pending_transactions) {
        if (tx.destino == address) balance += tx.valor;
        if (tx.origem == address) balance -= tx.valor;
    }
    
    return balance;
}


bool Blockchain::add_transaction(const Transaction& tx) {
    if (tx.valor <= 0) return false;

    if (tx.origem == "coinbase" || tx.origem == "genesis") {
        return false; 
    }

    auto it = std::find(pending_transactions.begin(), pending_transactions.end(), tx);
    if (it != pending_transactions.end()) return false;

    double current_balance = get_balance(tx.origem);
    if (current_balance < tx.valor) {
        return false; 
    }

    pending_transactions.push_back(tx);
    return true;
}

bool Blockchain::is_valid_block(const Block& block) const {
    if (static_cast<size_t>(block.index) != chain.size()) {
        std::cout << "\n[Rejeitado] Indice errado. Esperado: " << chain.size() << ", Recebido: " << block.index << "\n";
        return false;
    }
    
    if (block.previous_hash != get_last_block().hash) {
        std::cout << "\n[Rejeitado] Previous hash nao bate com o nosso ultimo bloco.\n";
        return false;
    }
    
    if (!block.is_valid_hash(DIFFICULTY)) {
        std::cout << "\n[Rejeitado] Proof of Work (000) falhou.\n";
        return false;
    }
    
    std::string calc_hash = block.calculate_hash();
    if (block.hash != calc_hash) {
        std::cout << "\n[Rejeitado] Fraude ou divergencia de Hash detectada!\n";
        std::cout << "  -> Hash enviado pelo Python: " << block.hash << "\n";
        std::cout << "  -> Hash recalculado no C++ : " << calc_hash << "\n";
        return false;
    }
    
    return true;
}

bool Blockchain::add_block(const Block& block) {
    if (!is_valid_block(block)) return false;
    

    for (const auto& tx : block.transactions) {
        pending_transactions.erase(
            std::remove(pending_transactions.begin(), pending_transactions.end(), tx),
            pending_transactions.end()
        );
    }
    
    chain.push_back(block);
    return true;
}


bool Blockchain::is_valid_chain(const std::vector<Block>& test_chain) const {
    if (test_chain.empty()) return false;
    

    Block genesis = Block::create_genesis();
    if (test_chain[0].hash != genesis.hash) return false;
    
  
    for (size_t i = 1; i < test_chain.size(); i++) {
        const Block& current = test_chain[i];
        const Block& previous = test_chain[i - 1];
        
        if (current.previous_hash != previous.hash) return false;
        if (current.hash != current.calculate_hash()) return false;
        if (!current.is_valid_hash(DIFFICULTY)) return false;
    }
    
    return true;
}

bool Blockchain::replace_chain(const std::vector<Block>& new_chain) {
    if (new_chain.size() <= chain.size()) return false;
    if (!is_valid_chain(new_chain)) return false;
    
    chain = new_chain;
    return true;
}