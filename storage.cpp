// storage.cpp
// Save and load the whole program state to a text file. Owner: H.
//
// File layout (one field per line):
//   HEMOCHAIN_SAVE_V1
//   difficulty, miningReward
//   validator count, then one address per line
//   WALLETS: count, then 5 lines per wallet
//   MEMPOOL: maxSize, nextId, count, then 9 lines per transaction
//   BLOCKS:  count, then each block (10 lines) followed by its transactions

#include <iostream>
#include <fstream>
#include <string>
#include <cstdlib>
#include "storage.h"
#include "chain.h"
#include "transaction.h"
#include "mempool.h"
#include "verify.h"
using namespace std;

// ---------------------------------------------------------------
// Writing
// ---------------------------------------------------------------

void writeTransaction(ofstream& out, const Transaction& tx) {
    out << tx.id << endl;
    out << tx.sender << endl;
    out << tx.receiver << endl;
    out << tx.amount << endl;
    out << tx.fee << endl;
    out << tx.timestamp << endl;
    out << tx.signature << endl;
    out << tx.status << endl;
    out << tx.note << endl;
}

void saveAll(const Blockchain& chain, const WalletList& wallets, const Mempool& pool) {
    ofstream out(SAVE_FILE_NAME);
    if (!out) {
        cout << "Could not open " << SAVE_FILE_NAME << " for writing." << endl;
        return;
    }

    out << "HEMOCHAIN_SAVE_V1" << endl;
    out << chain.difficulty << endl;
    out << chain.miningReward << endl;

    // Validators
    out << chain.validatorCount << endl;
    for (int i = 0; i < chain.validatorCount; i++) {
        out << chain.validators[i] << endl;
    }

    // Wallets
    out << "WALLETS" << endl;
    out << wallets.count << endl;
    for (int i = 0; i < wallets.count; i++) {
        out << wallets.items[i].ownerName << endl;
        out << wallets.items[i].address << endl;
        out << wallets.items[i].publicKey << endl;
        out << wallets.items[i].privateKey << endl;
        out << wallets.items[i].balance << endl;
    }

    // Mempool
    out << "MEMPOOL" << endl;
    out << pool.maxSize << endl;
    out << pool.nextId << endl;
    out << pool.count << endl;
    for (int i = 0; i < pool.count; i++) {
        writeTransaction(out, pool.items[i]);
    }

    // Blocks (walk the chain with the next pointers)
    out << "BLOCKS" << endl;
    out << chain.length << endl;
    Block* current = chain.genesis;
    while (current != nullptr) {
        out << current->index << endl;
        out << current->timestamp << endl;
        out << current->previousHash << endl;
        out << current->merkleRoot << endl;
        out << current->nonce << endl;
        out << current->difficulty << endl;
        out << current->hash << endl;
        out << current->validator << endl;
        out << current->data << endl;
        out << current->txCount << endl;
        for (int i = 0; i < current->txCount; i++) {
            writeTransaction(out, current->transactions[i]);
        }
        current = current->next;
    }

    if (!out) {
        cout << "Something went wrong while writing the file." << endl;
        return;
    }
    out.close();
    cout << "Saved " << chain.length << " blocks, " << wallets.count << " wallets and "
         << pool.count << " pending transactions to " << SAVE_FILE_NAME << "." << endl;
}

// ---------------------------------------------------------------
// Reading helpers
// Every helper sets ok to false if the line is missing or has a wrong form.
// ---------------------------------------------------------------

// Read one line of text. Remove a "\r" at the end (Windows files).
string readTextLine(ifstream& in, bool& ok) {
    string line;
    if (!getline(in, line)) {
        ok = false;
        return "";
    }
    if (!line.empty() && line[line.length() - 1] == '\r') {
        line.erase(line.length() - 1);
    }
    return line;
}

// Is this text a whole number? (a "-" is only allowed if negativeOk is true)
bool looksLikeNumber(const string& text, bool negativeOk) {
    if (text.empty()) {
        return false;
    }
    int start = 0;
    if (text[0] == '-') {
        if (!negativeOk) {
            return false;
        }
        start = 1;
    }
    if (start == (int)text.length()) {
        return false;
    }
    for (int i = start; i < (int)text.length(); i++) {
        if (text[i] < '0' || text[i] > '9') {
            return false;
        }
    }
    return true;
}

int readIntLine(ifstream& in, bool& ok) {
    string line = readTextLine(in, ok);
    if (!ok || !looksLikeNumber(line, true)) {
        ok = false;
        return 0;
    }
    return atoi(line.c_str());
}

long long readLongLongLine(ifstream& in, bool& ok) {
    string line = readTextLine(in, ok);
    if (!ok || !looksLikeNumber(line, true)) {
        ok = false;
        return 0;
    }
    return strtoll(line.c_str(), nullptr, 10);
}

unsigned long long readUnsignedLine(ifstream& in, bool& ok) {
    string line = readTextLine(in, ok);
    if (!ok || !looksLikeNumber(line, false)) {
        ok = false;
        return 0;
    }
    return strtoull(line.c_str(), nullptr, 10);
}

// Read a line and check that it is exactly the expected word.
void expectLine(ifstream& in, const string& word, bool& ok) {
    string line = readTextLine(in, ok);
    if (line != word) {
        ok = false;
    }
}

Transaction readTransaction(ifstream& in, bool& ok) {
    Transaction tx;
    tx.id = readIntLine(in, ok);
    tx.sender = readTextLine(in, ok);
    tx.receiver = readTextLine(in, ok);
    tx.amount = readIntLine(in, ok);
    tx.fee = readIntLine(in, ok);
    tx.timestamp = readLongLongLine(in, ok);
    tx.signature = readUnsignedLine(in, ok);
    tx.status = readIntLine(in, ok);
    tx.note = readTextLine(in, ok);
    return tx;
}

// ---------------------------------------------------------------
// Loading
// ---------------------------------------------------------------

void loadAll(Blockchain& chain, WalletList& wallets, Mempool& pool) {
    ifstream in(SAVE_FILE_NAME);
    if (!in) {
        cout << "Could not open " << SAVE_FILE_NAME << ". Save first." << endl;
        return;
    }

    // We read into NEW objects. The current data stays safe until the whole
    // file has been read without problems.
    bool ok = true;
    WalletList newWallets;
    Mempool newPool;
    Blockchain newChain;

    expectLine(in, "HEMOCHAIN_SAVE_V1", ok);
    int difficulty = readIntLine(in, ok);
    int reward = readIntLine(in, ok);
    initBlockchain(newChain, difficulty, reward);
    initWalletList(newWallets);
    initMempool(newPool, 20);

    // Validators
    int validatorCount = readIntLine(in, ok);
    if (ok && (validatorCount < 0 || validatorCount > MAX_VALIDATORS)) {
        ok = false;
    }
    for (int i = 0; ok && i < validatorCount; i++) {
        string address = readTextLine(in, ok);
        if (ok) {
            addValidator(newChain, address);
        }
    }

    // Wallets
    expectLine(in, "WALLETS", ok);
    int walletCount = readIntLine(in, ok);
    if (ok && (walletCount < 0 || walletCount > MAX_WALLETS)) {
        ok = false;
    }
    for (int i = 0; ok && i < walletCount; i++) {
        Wallet w;
        w.ownerName = readTextLine(in, ok);
        w.address = readTextLine(in, ok);
        w.publicKey = readUnsignedLine(in, ok);
        w.privateKey = readUnsignedLine(in, ok);
        w.balance = readIntLine(in, ok);
        if (ok) {
            addWalletToList(newWallets, w);
        }
    }

    // Mempool
    expectLine(in, "MEMPOOL", ok);
    int maxSize = readIntLine(in, ok);
    int nextId = readIntLine(in, ok);
    int poolCount = readIntLine(in, ok);
    if (ok && (maxSize < 1 || poolCount < 0 || poolCount > MAX_MEMPOOL || poolCount > maxSize)) {
        ok = false;
    }
    if (ok) {
        initMempool(newPool, maxSize);
        newPool.nextId = nextId;
    }
    for (int i = 0; ok && i < poolCount; i++) {
        Transaction tx = readTransaction(in, ok);
        if (ok) {
            newPool.items[newPool.count] = tx;
            newPool.count++;
        }
    }

    // Blocks
    expectLine(in, "BLOCKS", ok);
    int blockCount = readIntLine(in, ok);
    if (ok && blockCount < 1) {
        ok = false;      // there must be at least the genesis block
    }
    for (int b = 0; ok && b < blockCount; b++) {
        Block* block = new Block;
        block->next = nullptr;
        block->index = readIntLine(in, ok);
        block->timestamp = readLongLongLine(in, ok);
        block->previousHash = readUnsignedLine(in, ok);
        block->merkleRoot = readUnsignedLine(in, ok);
        block->nonce = readUnsignedLine(in, ok);
        block->difficulty = readIntLine(in, ok);
        block->hash = readUnsignedLine(in, ok);
        block->validator = readTextLine(in, ok);
        block->data = readTextLine(in, ok);
        block->txCount = readIntLine(in, ok);
        if (ok && (block->txCount < 0 || block->txCount > MAX_TX_PER_BLOCK)) {
            ok = false;
        }
        for (int i = 0; ok && i < block->txCount; i++) {
            block->transactions[i] = readTransaction(in, ok);
        }

        if (ok) {
            addBlockToChain(newChain, block);
        }
        else {
            delete block;      // this block was not finished, so it is not in the chain
        }
    }

    in.close();

    if (!ok) {
        cout << "Loading failed: the file is damaged or has a wrong format." << endl;
        cout << "Nothing was changed." << endl;
        freeChain(newChain);
        return;
    }

    // The file was read completely. Now replace the old data.
    freeChain(chain);
    chain = newChain;
    wallets = newWallets;
    pool = newPool;

    cout << "Loaded " << chain.length << " blocks, " << wallets.count << " wallets and "
         << pool.count << " pending transactions." << endl;

    // The file could have been edited by hand, so check the chain.
    if (!verifyChain(chain, wallets)) {
        cout << "WARNING: the loaded chain is not valid. The file may have been changed." << endl;
    }
}
