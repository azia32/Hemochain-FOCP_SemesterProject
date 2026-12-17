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
//   g++ -std=c++11 main.cpp transaction.cpp mempool.cpp chain.cpp hash_stub.cpp -o hemochain

#include <iostream>
#include <string>
#include <cstdlib>
#include "types.h"
#include "transaction.h"
#include "mempool.h"
#include "chain.h"
using namespace std;

// ---------------------------------------------------------------
// Statistics (H). Move this struct to types.h when the team agrees.
// ---------------------------------------------------------------
const int MAX_REJECTED = 50;

struct Statistics {
    int blocksMined;
    int totalTransactions;               // transactions mined (without coinbase)
    unsigned long long totalAttempts;    // hash attempts while mining
    double totalMiningSeconds;
    int totalFees;
    int rejectedCount;
    string rejectedReasons[MAX_REJECTED];
};

void initStatistics(Statistics& stats) {
    stats.blocksMined = 0;
    stats.totalTransactions = 0;
    stats.totalAttempts = 0;
    stats.totalMiningSeconds = 0;
    stats.totalFees = 0;
    stats.rejectedCount = 0;
}

// Remember a rejected transaction and the reason.
void recordRejected(Statistics& stats, int txId, const string& reason) {
    if (stats.rejectedCount < MAX_REJECTED) {
        stats.rejectedReasons[stats.rejectedCount] =
            "Transaction " + to_string(txId) + ": " + reason;
    }
    stats.rejectedCount++;
}

// ---------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------

// Read one line of text. If the input ends, return "0" so the menu can exit.
string readLine(const string& prompt) {
    string line;
    cout << prompt;
    if (!getline(cin, line)) {
        cout << endl;
        return "0";
    }
    return line;
}

// Read a whole number. Ask again until the input is valid.
int readInt(const string& prompt) {
    while (true) {
        string line = readLine(prompt);
        bool ok = !line.empty() && line.length() <= 9;
        int start = 0;
        if (ok && line[0] == '-') {
            start = 1;
        }
        if (start == (int)line.length()) {
            ok = false;
        }
        for (int i = start; i < (int)line.length(); i++) {
            if (line[i] < '0' || line[i] > '9') {
                ok = false;
            }
        }
        if (ok) {
            return atoi(line.c_str());
        }
        cout << "Please enter a whole number." << endl;
    }
}

// ---------------------------------------------------------------
// Setup (A)
// ---------------------------------------------------------------

Wallet makeWallet(const string& name, const string& address, int balance) {
    Wallet w;
    w.ownerName = name;
    w.address = address;
    w.publicKey = 0;       // TODO (U): real key pair
    w.privateKey = 0;
    w.balance = balance;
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
    // TODO (U): make the public and private key here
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
    // TODO (U): sign the transaction with the sender's private key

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

    // TODO (U): block->merkleRoot = computeMerkleRoot(block->transactions, block->txCount);
    // TODO (U): start a timer
    // TODO (U): loop: nonce++, hash the block, stop when the hash meets the difficulty
    unsigned long long attempts = 1;   // TODO (U): count the real attempts
    block->hash = calculateBlockHash(block);
    // TODO (U): stop the timer and print the attempts and the time

    addBlockToChain(chain, block);
    applyBlockToWallets(wallets, block);

    stats.blocksMined++;
    stats.totalTransactions += chosenCount;
    stats.totalAttempts += attempts;
    stats.totalFees += fees;
    // TODO (U): stats.totalMiningSeconds += seconds;

    cout << "Block " << block->index << " added with " << chosenCount
        << " transactions + 1 reward." << endl;
}

// ---------------------------------------------------------------
// PLACEHOLDERS for H: verification and tamper demo (verify.cpp)
// ---------------------------------------------------------------

void verifyChain(const Blockchain& chain, const WalletList& wallets) {
    (void)chain;
    (void)wallets;
    cout << "[PLACEHOLDER - H] Chain verification is not written yet." << endl;
    // TODO (H): walk the chain with pointers. For each block check:
    //   (a) the hash is calculated correctly (calculateBlockHash)
    //   (b) previousHash matches the hash of the block before
    //   (c) the proof-of-work condition holds (skip the genesis block)
    //   (d) the Merkle root matches the transactions
    //   (e) every signature is valid
    //   (f) no balance goes negative and no double-spend exists
    //   (g) the block validator is approved (isValidator)
    // Print the first failing block and the exact reason.
}

void tamperDemo(Blockchain& chain) {
    (void)chain;
    cout << "[PLACEHOLDER - H] Tamper demo is not written yet." << endl;
    // TODO (H): let the user pick a block and change one value
    //   (for example a transaction amount), then call verifyChain
    //   to show that the change is found.
}

// ---------------------------------------------------------------
// PLACEHOLDERS for H: files (storage.cpp)
// ---------------------------------------------------------------

void saveAll(const Blockchain& chain, const WalletList& wallets, const Mempool& pool) {
    (void)chain;
    (void)wallets;
    (void)pool;
    cout << "[PLACEHOLDER - H] Saving is not written yet." << endl;
    // TODO (H): write the chain, the wallets, the validator list and the mempool
    //   to a text file. Use one field per line, so the file is easy to read.
}

void loadAll(Blockchain& chain, WalletList& wallets, Mempool& pool) {
    (void)chain;
    (void)wallets;
    (void)pool;
    cout << "[PLACEHOLDER - H] Loading is not written yet." << endl;
    // TODO (H): freeChain(chain) first, then read the file and rebuild the
    //   blocks with new and with next pointers. Run verifyChain after loading.
}

// ---------------------------------------------------------------
// Chain explorer (H). Some parts work now.
// ---------------------------------------------------------------

void showBlockList(const Blockchain& chain) {
    cout << "Chain length: " << chain.length << endl;
    Block* current = chain.genesis;
    while (current != nullptr) {
        cout << "  Block " << current->index << " | transactions: " << current->txCount
            << " | validator: " << current->validator
            << " | hash: " << current->hash << endl;
        current = current->next;
    }
}

void showBlockDetails(const Blockchain& chain) {
    int index = readInt("Block index: ");
    Block* block = findBlockByIndex(chain, index);
    if (block == nullptr) {
        cout << "There is no block with this index." << endl;
        return;
    }
    cout << "Block " << block->index << endl;
    cout << "  Timestamp:     " << block->timestamp << endl;
    cout << "  Previous hash: " << block->previousHash << endl;
    cout << "  Merkle root:   " << block->merkleRoot << endl;
    cout << "  Nonce:         " << block->nonce << endl;
    cout << "  Difficulty:    " << block->difficulty << endl;
    cout << "  Validator:     " << block->validator << endl;
    cout << "  Hash:          " << block->hash << endl;
    if (block->data != "") {
        cout << "  Data:          " << block->data << endl;
    }
    for (int i = 0; i < block->txCount; i++) {
        const Transaction& tx = block->transactions[i];
        cout << "  Tx #" << tx.id << " " << tx.sender << " -> " << tx.receiver
            << " | amount " << tx.amount << " | fee " << tx.fee
            << " | " << tx.note << endl;
    }
}

void showWalletBalances(const WalletList& wallets) {
    for (int i = 0; i < wallets.count; i++) {
        cout << "  " << wallets.items[i].ownerName << " ("
            << wallets.items[i].address << "): " << wallets.items[i].balance << endl;
    }
}

void showTransactionHistory(const Blockchain& chain) {
    (void)chain;
    cout << "[PLACEHOLDER - H] Transaction history is not written yet." << endl;
    // TODO (H): ask for a wallet address. Walk the chain and print every
    //   transaction where this wallet is the sender or the receiver.
}

void explorerMenu(const Blockchain& chain, const WalletList& wallets) {
    cout << endl;
    cout << "  1. Block list" << endl;
    cout << "  2. Block details" << endl;
    cout << "  3. Wallet balances" << endl;
    cout << "  4. Transaction history of a wallet" << endl;
    int choice = readInt("Explorer choice: ");

    if (choice == 1) {
        showBlockList(chain);
    }
    else if (choice == 2) {
        showBlockDetails(chain);
    }
    else if (choice == 3) {
        showWalletBalances(wallets);
    }
    else if (choice == 4) {
        showTransactionHistory(chain);
    }
    else {
        cout << "Invalid choice." << endl;
    }
}

// ---------------------------------------------------------------
// Statistics report (H). Works now with the numbers we have.
// ---------------------------------------------------------------

void showStatistics(const Statistics& stats, const WalletList& wallets) {
    cout << endl << "===== Session summary =====" << endl;
    cout << "Blocks mined:        " << stats.blocksMined << endl;
    cout << "Transactions mined:  " << stats.totalTransactions << endl;
    cout << "Hash attempts:       " << stats.totalAttempts << endl;
    if (stats.blocksMined > 0) {
        cout << "Average mining time: " << stats.totalMiningSeconds / stats.blocksMined
            << " seconds" << endl;
    }
    else {
        cout << "Average mining time: no blocks mined yet" << endl;
    }
    cout << "Total fees:          " << stats.totalFees << endl;

    // Richest wallet
    if (wallets.count > 0) {
        int richest = 0;
        for (int i = 1; i < wallets.count; i++) {
            if (wallets.items[i].balance > wallets.items[richest].balance) {
                richest = i;
            }
        }
        cout << "Richest wallet:      " << wallets.items[richest].ownerName
            << " (" << wallets.items[richest].balance << ")" << endl;
    }

    cout << "Rejected transactions: " << stats.rejectedCount << endl;
    for (int i = 0; i < stats.rejectedCount && i < MAX_REJECTED; i++) {
        cout << "  " << stats.rejectedReasons[i] << endl;
    }
}

// ---------------------------------------------------------------
// Main menu
// ---------------------------------------------------------------

void printMenu() {
    cout << endl << "===== HemoChain =====" << endl;
    cout << " 1. Create wallet" << endl;
    cout << " 2. Create transaction" << endl;
    cout << " 3. View mempool" << endl;
    cout << " 4. Mine a block" << endl;
    cout << " 5. Verify chain" << endl;
    cout << " 6. Tamper demo" << endl;
    cout << " 7. Chain explorer" << endl;
    cout << " 8. Save to file" << endl;
    cout << " 9. Load from file" << endl;
    cout << "10. Statistics" << endl;
    cout << " 0. Exit" << endl;
}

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

    // TODO (H): put the real team name, the member names and the message here.
    createGenesisBlock(chain, "HemoChain | TODO: member names | TODO: our message");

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
            tamperDemo(chain);
        }
        else if (choice == 7) {
            explorerMenu(chain, wallets);
        }
        else if (choice == 8) {
            saveAll(chain, wallets, pool);
        }
        else if (choice == 9) {
            loadAll(chain, wallets, pool);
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