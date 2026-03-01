#pragma once
#include <vector>
#include <string>
#include "Block.hpp"
#include "Transaction.hpp"
#include "json.hpp"

using json = nlohmann::json;

class Blockchain
{
private:
    /* data */
public:
    Blockchain();
    ~Blockchain();

    const std::string DIFFICULTY = "000";
    std::vector<Block> chain;
    std::vector<Transaction> pending_transactions;

    Block get_last_block() const;
    double get_balance(const std::string& address) const;

    bool add_transaction(const Transaction& tx);
    bool add_block(const Block& block);

    bool is_valid_block(const Block& block) const;
    bool is_valid_chain(const std::vector<Block>& test_chain) const;
    bool replace_chain(const std::vector<Block>& new_chain);

    NLOHMANN_DEFINE_TYPE_INTRUSIVE(Blockchain, chain, pending_transactions);
};