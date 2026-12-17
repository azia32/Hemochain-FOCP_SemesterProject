// chain.cpp
// The blockchain: genesis block, linking blocks, validators, memory. Owner: A.

#include "chain.h"
#include "hash.h"
#include "transaction.h"
#include <ctime>

// Start with an empty chain.
void initBlockchain(Blockchain& chain, int difficulty, int miningReward) {
    chain.genesis = nullptr;
    chain.latest = nullptr;
    chain.length = 0;
    chain.difficulty = difficulty;
    chain.miningReward = miningReward;
    chain.validatorCount = 0;
}

// Add an approved validator wallet. Returns false if the list is full.
bool addValidator(Blockchain& chain, const std::string& address) {
    if (chain.validatorCount >= MAX_VALIDATORS) {
        return false;
    }
    chain.validators[chain.validatorCount] = address;
    chain.validatorCount++;
    return true;
}

// Check if the wallet is on the approved list.
bool isValidator(const Blockchain& chain, const std::string& address) {
    for (int i = 0; i < chain.validatorCount; i++) {
        if (chain.validators[i] == address) {
            return true;
        }
    }
    return false;
}

// Join the block fields into one text, with "|" between them.
std::string blockToString(const Block* block) {
    std::string text = "";
    text += std::to_string(block->index) + "|";
    text += std::to_string(block->timestamp) + "|";
    text += std::to_string(block->previousHash) + "|";
    text += std::to_string(block->merkleRoot) + "|";
    text += std::to_string(block->nonce) + "|";
    text += std::to_string(block->difficulty) + "|";
    text += std::to_string(block->txCount) + "|";
    text += block->validator + "|";
    text += block->data;
    return text;
}

// The hash of the block fields.
unsigned long long calculateBlockHash(const Block* block) {
    return customHash(blockToString(block));
}

// Make the first block and put it in the chain.
void createGenesisBlock(Blockchain& chain, const std::string& genesisText) {
    Block* block = new Block;
    block->index = 0;
    block->timestamp = 0;          // fixed, so the same text always gives the same hash
    block->previousHash = 0;       // there is no block before the genesis block
    block->merkleRoot = 0;
    block->nonce = 0;
    block->difficulty = 0;         // the genesis block needs no mining
    block->txCount = 0;
    block->validator = "GENESIS";
    block->data = genesisText;
    block->next = nullptr;
    block->hash = calculateBlockHash(block);

    addBlockToChain(chain, block);
}

// Make an empty block that comes after the latest block.
Block* createNewBlock(const Blockchain& chain, const std::string& validatorAddress) {
    if (chain.latest == nullptr) {
        return nullptr;
    }
    Block* block = new Block;
    block->index = chain.latest->index + 1;
    block->timestamp = time(nullptr);
    block->previousHash = chain.latest->hash;
    block->merkleRoot = 0;
    block->nonce = 0;
    block->difficulty = chain.difficulty;
    block->txCount = 0;
    block->hash = 0;
    block->validator = validatorAddress;
    block->data = "";
    block->next = nullptr;
    return block;
}

// Put the block at the end of the chain.
void addBlockToChain(Blockchain& chain, Block* newBlock) {
    if (chain.latest == nullptr) {
        chain.genesis = newBlock;
        chain.latest = newBlock;
    } else {
        chain.latest->next = newBlock;
        chain.latest = newBlock;
    }
    chain.length++;
}

// Walk the chain and find the block with this index.
Block* findBlockByIndex(const Blockchain& chain, int index) {
    Block* current = chain.genesis;
    while (current != nullptr) {
        if (current->index == index) {
            return current;
        }
        current = current->next;
    }
    return nullptr;
}

// Move the money of one block into the wallets.
// The sender pays the amount and the fee. The receiver gets the amount.
// The validator of the block gets the fees.
// A coinbase transaction has no real sender, so nobody pays for it.
void applyBlockToWallets(WalletList& wallets, Block* block) {
    int validatorIndex = findWalletIndex(wallets, block->validator);

    for (int i = 0; i < block->txCount; i++) {
        Transaction& tx = block->transactions[i];
        int senderIndex = findWalletIndex(wallets, tx.sender);
        int receiverIndex = findWalletIndex(wallets, tx.receiver);

        if (senderIndex != -1) {
            wallets.items[senderIndex].balance -= (tx.amount + tx.fee);
            if (validatorIndex != -1) {
                wallets.items[validatorIndex].balance += tx.fee;
            }
        }
        if (receiverIndex != -1) {
            wallets.items[receiverIndex].balance += tx.amount;
        }
        tx.status = STATUS_CONFIRMED;
    }
}

// Delete every block, one by one.
void freeChain(Blockchain& chain) {
    Block* current = chain.genesis;
    while (current != nullptr) {
        Block* nextBlock = current->next;   // save the pointer before delete
        delete current;
        current = nextBlock;
    }
    chain.genesis = nullptr;
    chain.latest = nullptr;
    chain.length = 0;
}
