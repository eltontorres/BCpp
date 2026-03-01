#pragma once
#include "Blockchain.hpp"
#include "Block.hpp"
#include <string>

class Miner
{
public:
    Miner(const std::string& address);
    ~Miner();

    std::string miner_address;
    bool mine_block(Blockchain& blockchain);
    
};

