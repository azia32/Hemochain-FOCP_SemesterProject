// chain.h
// The blockchain: genesis block, linking blocks, validators, memory. Owner: A.

#ifndef CHAIN_H
#define CHAIN_H

#include <string>
#include "types.h"

void initBlockchain(Blockchain& chain, int difficulty, int miningReward);

// ----- Proof-of-Authority list -----
bool addValidator(Blockchain& chain, const std::string& address);
bool isValidator(const Blockchain& chain, const std::string& address);

// ----- Block hash -----
// Joins the block fields into one text (the transactions are not in it;
// the Merkle root stands for them).
std::string blockToString(const Block* block);
// Hash of the block fields. Uses U's hash function.
unsigned long long calculateBlockHash(const Block* block);

// ----- Making blocks -----
// Makes the first block. The text holds the team name, the member names and the message.
void createGenesisBlock(Blockchain& chain, const std::string& genesisText);
// Makes an empty block after the latest block. Returns nullptr if there is no genesis block.
// U fills in the transactions, the Merkle root, the nonce and the hash.
Block* createNewBlock(const Blockchain& chain, const std::string& validatorAddress);
// Links the block at the end of the chain.
void addBlockToChain(Blockchain& chain, Block* newBlock);

// ----- Other -----
Block* findBlockByIndex(const Blockchain& chain, int index);   // nullptr if not found
// Moves the money of one block into the wallets and marks its transactions as confirmed.
void applyBlockToWallets(WalletList& wallets, Block* block);
// Frees all blocks. Call this before the program ends.
void freeChain(Blockchain& chain);

#endif
