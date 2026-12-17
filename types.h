// types.h
// All structs for HemoChain (blood-bank blockchain).
// Owner: A. U and H also use these structs.

#ifndef TYPES_H
#define TYPES_H

#include <string>

// ----- Size limits -----
const int MAX_WALLETS = 50;
const int MAX_MEMPOOL = 100;
const int MAX_TX_PER_BLOCK = 10;   // includes the coinbase transaction
const int MAX_VALIDATORS = 10;

// ----- Transaction status values -----
const int STATUS_PENDING = 0;
const int STATUS_CONFIRMED = 1;
const int STATUS_REJECTED = 2;

// A wallet belongs to one owner (hospital, lab, blood bank, ...).
struct Wallet {
    std::string ownerName;
    std::string address;
    unsigned long long publicKey;
    unsigned long long privateKey;
    int balance;
};

// A list of all wallets in the program.
struct WalletList {
    Wallet items[MAX_WALLETS];
    int count;
};

// One record on the chain.
// The note holds the blood-bag step, for example "BAG-001 collected".
struct Transaction {
    int id;
    std::string sender;      // sender address
    std::string receiver;    // receiver address
    int amount;
    int fee;
    long long timestamp;
    unsigned long long signature;
    int status;              // STATUS_PENDING, STATUS_CONFIRMED, STATUS_REJECTED
    std::string note;
};

// The waiting list of transactions.
struct Mempool {
    Transaction items[MAX_MEMPOOL];
    int count;
    int maxSize;
    int nextId;              // next transaction ID to give out
};

// One block of the chain. Blocks are linked with the next pointer.
struct Block {
    int index;
    long long timestamp;
    unsigned long long previousHash;
    unsigned long long merkleRoot;
    unsigned long long nonce;
    int difficulty;
    Transaction transactions[MAX_TX_PER_BLOCK];
    int txCount;
    unsigned long long hash;
    std::string validator;   // address of the wallet that made this block
    std::string data;        // extra text (used by the genesis block)
    Block* next;
};

// The whole chain.
struct Blockchain {
    Block* genesis;
    Block* latest;
    int length;
    int difficulty;
    int miningReward;
    std::string validators[MAX_VALIDATORS];   // approved wallets (Proof-of-Authority)
    int validatorCount;
};

#endif
