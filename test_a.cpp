// test_a.cpp
// Small test for A's files. It is not part of the final project.
//
// Compile:
//   g++ -std=c++11 test_a.cpp transaction.cpp mempool.cpp chain.cpp hash_stub.cpp -o test_a

#include <iostream>
#include "types.h"
#include "transaction.h"
#include "mempool.h"
#include "chain.h"
using namespace std;

// Make a wallet with a name, an address and a balance.
Wallet makeWallet(const string& name, const string& address, int balance) {
    Wallet w;
    w.ownerName = name;
    w.address = address;
    w.publicKey = 0;      // U makes the real keys later
    w.privateKey = 0;
    w.balance = balance;
    return w;
}

// Print the balance of every wallet.
void printWallets(const WalletList& wallets) {
    for (int i = 0; i < wallets.count; i++) {
        cout << "  " << wallets.items[i].ownerName << " ("
             << wallets.items[i].address << "): "
             << wallets.items[i].balance << endl;
    }
}

int main() {
    // 1. Wallets
    WalletList wallets;
    initWalletList(wallets);
    addWalletToList(wallets, makeWallet("City Hospital", "HOSP01", 100));
    addWalletToList(wallets, makeWallet("Central Lab", "LAB01", 100));
    addWalletToList(wallets, makeWallet("Blood Bank HQ", "BANK01", 100));

    // 2. Chain, validators and genesis block
    Blockchain chain;
    initBlockchain(chain, 2, 10);
    addValidator(chain, "HOSP01");
    addValidator(chain, "LAB01");
    createGenesisBlock(chain, "HemoChain | A, U, H | Every bag has a story");

    // 3. Mempool and transactions
    Mempool pool;
    initMempool(pool, 20);

    Transaction list[3];
    list[0] = createTransaction(getNextTransactionId(pool), "BANK01", "LAB01", 10, 2, "BAG-001 sent for testing");
    list[1] = createTransaction(getNextTransactionId(pool), "LAB01", "HOSP01", 5, 5, "BAG-001 tested, sent to hospital");
    list[2] = createTransaction(getNextTransactionId(pool), "BANK01", "BANK01", 5, 1, "Self transfer (bad)");

    for (int i = 0; i < 3; i++) {
        string reason;
        if (validateTransaction(list[i], wallets, reason)) {
            addToMempool(pool, list[i], reason);
            cout << "Transaction " << list[i].id << " added to mempool" << endl;
        } else {
            cout << "Transaction " << list[i].id << " rejected: " << reason << endl;
        }
    }

    // 4. Make a block (only an approved validator can do this)
    string miner = "HOSP01";
    if (!isValidator(chain, miner)) {
        cout << "This wallet is not approved to make blocks" << endl;
        freeChain(chain);
        return 0;
    }

    Block* block = createNewBlock(chain, miner);
    block->txCount = selectTransactions(pool, block->transactions, MAX_TX_PER_BLOCK - 1);
    block->transactions[block->txCount] = createCoinbaseTransaction(getNextTransactionId(pool), miner, chain.miningReward);
    block->txCount++;
    // U will set the Merkle root and find the nonce. Here we only hash once.
    block->hash = calculateBlockHash(block);

    addBlockToChain(chain, block);
    applyBlockToWallets(wallets, block);

    // 5. Print the chain by following the pointers
    cout << endl << "Chain length: " << chain.length << endl;
    Block* current = chain.genesis;
    while (current != nullptr) {
        cout << "Block " << current->index
             << " | transactions: " << current->txCount
             << " | hash: " << current->hash
             << " | previous: " << current->previousHash << endl;
        current = current->next;
    }

    cout << endl << "Balances:" << endl;
    printWallets(wallets);
    cout << "Left in mempool: " << pool.count << endl;

    // 6. Free all memory
    freeChain(chain);
    cout << endl << "Chain freed. Length now: " << chain.length << endl;
    return 0;
}
