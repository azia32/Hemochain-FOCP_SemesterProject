// main.cpp
// HemoChain: a blood-bank blockchain simulator.
//
// How to read the TODO notes:
//   PLACEHOLDER = the function only prints a message. The owner writes it.
//   TODO (U) or TODO (H) = a small part inside a working function.
// When a placeholder is finished, move it to its own .cpp file
// (for example verify.cpp, storage.cpp, ui.cpp) and keep the same function name.
//
// Compile for now:
//   g++ -std=c++11 main.cpp transaction.cpp mempool.cpp chain.cpp hash_stub.cpp verify.cpp storage.cpp ui.cpp -o hemochain

#include <iostream>
#include <string>
#include "types.h"
#include "transaction.h"
#include "mempool.h"
#include "chain.h"
#include "verify.h"      // H: verifyChain
#include "storage.h"     // H: saveAll, loadAll
#include "ui.h"  // H: menu, explorer, statistics, tamper demo, readLine, readInt
#include "mining.h" //U: mine chain
#include"merkle.h" //U: hash of merkle
#include"hash.h" //U:Hash function
#include"wallet.h" //U:Wallets
using namespace std;

// ---------------------------------------------------------------
// Setup (A)
// ---------------------------------------------------------------

Wallet makeWallet(const string& name, const string& address, int balance) {
    Wallet w;
    w.ownerName = name;
    w.address = address;
    w.balance = balance;
    generateKeyPair(w);
    return w;
}

// Three starting wallets. They are also the approved validators.
void setupDefaultData(WalletList& wallets, Blockchain& chain) {
    addWalletToList(wallets, makeWallet("City Hospital", "HOSP01", 100));
    addWalletToList(wallets, makeWallet("Central Lab", "LAB01", 100));
    addWalletToList(wallets, makeWallet("Blood Bank HQ", "BANK01", 100));

    addValidator(chain, "HOSP01");
    addValidator(chain, "LAB01");
    addValidator(chain, "BANK01");
}

// ---------------------------------------------------------------
// Menu options that work now (A)
// ---------------------------------------------------------------

void createWalletMenu(WalletList& wallets) {
    string name = readLine("Owner name: ");
    string address = readLine("Address (a short ID, for example HOSP02): ");
    if (name.empty() || address.empty()) {
        cout << "Name and address cannot be empty." << endl;
        return;
    }
    if (findWalletIndex(wallets, address) != -1) {
        cout << "This address is already in use." << endl;
        return;
    }
    int balance = readInt("Starting balance: ");
    if (balance < 0) {
        cout << "Balance cannot be negative." << endl;
        return;
    }

    Wallet w = makeWallet(name, address, balance);
    if (addWalletToList(wallets, w)) {
        cout << "Wallet created." << endl;
    }
    else {
        cout << "The wallet list is full." << endl;
    }
}

void createTransactionMenu(const WalletList& wallets, Mempool& pool, Statistics& stats) {
    string sender = readLine("Sender address: ");
    string receiver = readLine("Receiver address: ");
    int amount = readInt("Amount: ");
    int fee = readInt("Fee: ");
    string note = readLine("Note (for example BAG-001 collected): ");

    Transaction tx = createTransaction(getNextTransactionId(pool), sender,
        receiver, amount, fee, note);

    // Sign the transaction with the sender's private key
    if (!signTransaction(tx, wallets)) {
        cout << "Transaction rejected: sender wallet does not exist." << endl;
        return;
    }

    string reason;
    if (!validateTransaction(tx, wallets, reason)) {
        tx.status = STATUS_REJECTED;
        recordRejected(stats, tx.id, reason);
        cout << "Transaction rejected: " << reason << endl;
        return;
    }
    if (!addToMempool(pool, tx, reason)) {
        tx.status = STATUS_REJECTED;
        recordRejected(stats, tx.id, reason);
        cout << "Transaction rejected: " << reason << endl;
        return;
    }
    cout << "Transaction " << tx.id << " added to the mempool." << endl;
}

void viewMempool(const Mempool& pool) {
    cout << "Mempool: " << pool.count << " of " << pool.maxSize << endl;
    for (int i = 0; i < pool.count; i++) {
        const Transaction& tx = pool.items[i];
        cout << "  #" << tx.id << " " << tx.sender << " -> " << tx.receiver
            << " | amount " << tx.amount << " | fee " << tx.fee
            << " | " << tx.note << endl;
    }
}

// ---------------------------------------------------------------
// Mining (U). The steps work now. U adds the TODO parts.
// ---------------------------------------------------------------

void mineBlock(Blockchain& chain, WalletList& wallets, Mempool& pool, Statistics& stats) {
    string minerAddress = readLine("Validator wallet address: ");

    // Proof-of-Authority: only approved wallets can make blocks.
    if (!isValidator(chain, minerAddress)) {
        cout << "Refused: this wallet is not an approved validator." << endl;
        return;
    }
    if (pool.count == 0) {
        cout << "The mempool is empty. Nothing to mine." << endl;
        return;
    }

    Block* block = createNewBlock(chain, minerAddress);

    // Take the highest-fee transactions. One place stays free for the coinbase.
    int chosenCount = selectTransactions(pool, block->transactions, MAX_TX_PER_BLOCK - 1);
    int fees = 0;
    for (int i = 0; i < chosenCount; i++) {
        fees += block->transactions[i].fee;
    }
    block->txCount = chosenCount;

    // The reward for the miner
    block->transactions[block->txCount] =
        createCoinbaseTransaction(getNextTransactionId(pool), minerAddress, chain.miningReward);
    block->txCount++;

    block->merkleRoot = computeMerkleRoot(block->transactions, block->txCount);

    double miningSeconds = 0;
    unsigned long long attempts = findNonce(block, miningSeconds);

    addBlockToChain(chain, block);
    applyBlockToWallets(wallets, block);

    stats.blocksMined++;
    stats.totalTransactions += chosenCount;
    stats.totalAttempts += attempts;
    stats.totalFees += fees;
    stats.totalMiningSeconds += miningSeconds;

    cout << "Block " << block->index << " added with " << chosenCount
        << " transactions + 1 reward." << endl;
    cout << "Mining took " << attempts << " attempts and " << miningSeconds << " seconds." << endl;
}

// The verifier, the tamper demo, saving, loading, the explorer, the statistics
// and the menu now live in verify.cpp, storage.cpp and ui.cpp (H).

int main() {
    WalletList wallets;
    Blockchain chain;
    Mempool pool;
    Statistics stats;

    initWalletList(wallets);
    initBlockchain(chain, 2, 10);      // difficulty 2, mining reward 10
    initMempool(pool, 20);             // the mempool holds up to 20 transactions
    initStatistics(stats);
    setupDefaultData(wallets, chain);

    createGenesisBlock(chain, "HemoChain | Abdul Hadi, Ahmed Zia, Usman Umar | Every drop counts, every record is permanent.");

    int choice = -1;
    while (choice != 0) {
        printMenu();
        choice = readInt("Your choice: ");

        if (choice == 1) {
            createWalletMenu(wallets);
        }
        else if (choice == 2) {
            createTransactionMenu(wallets, pool, stats);
        }
        else if (choice == 3) {
            viewMempool(pool);
        }
        else if (choice == 4) {
            mineBlock(chain, wallets, pool, stats);
        }
        else if (choice == 5) {
            verifyChain(chain, wallets);
        }
        else if (choice == 6) {
            tamperDemo(chain, wallets);
        }
        else if (choice == 7) {
            explorerMenu(chain, wallets);
        }
        else if (choice == 8) {
            saveAll(chain, wallets, pool);
        }
        else if (choice == 9) {
            loadAll(chain, wallets, pool);
            // Ensure default validators are restored if the loaded chain has none
            if (chain.validatorCount == 0) {
                cout << "No validators found in saved file. Restoring default validators." << endl;
                addValidator(chain, "HOSP01");
                addValidator(chain, "LAB01");
                addValidator(chain, "BANK01");
            }
        }
        else if (choice == 10) {
            showStatistics(stats, wallets);
        }
        else if (choice != 0) {
            cout << "Invalid choice. Please try again." << endl;
        }
    }

    showStatistics(stats, wallets);
    freeChain(chain);      // free all blocks before the program ends
    cout << "Goodbye." << endl;
    return 0;
}