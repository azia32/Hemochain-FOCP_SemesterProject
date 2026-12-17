// ui.cpp
// Menu, input helpers, chain explorer, statistics and tamper demo. Owner: H.

#include <iostream>
#include <string>
#include <cstdlib>
#include "ui.h"
#include "chain.h"
#include "verify.h"
using namespace std;

// ---------------------------------------------------------------
// Statistics
// ---------------------------------------------------------------

void initStatistics(Statistics& stats) {
    stats.blocksMined = 0;
    stats.totalTransactions = 0;
    stats.totalAttempts = 0;
    stats.totalMiningSeconds = 0;
    stats.totalFees = 0;
    stats.rejectedCount = 0;
}

void recordRejected(Statistics& stats, int txId, const string& reason) {
    if (stats.rejectedCount < MAX_REJECTED) {
        stats.rejectedReasons[stats.rejectedCount] =
            "Transaction " + to_string(txId) + ": " + reason;
    }
    stats.rejectedCount++;
}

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

    // Find the richest wallet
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

    // Rejected transactions (only the first MAX_REJECTED reasons are stored)
    cout << "Rejected transactions: " << stats.rejectedCount << endl;
    for (int i = 0; i < stats.rejectedCount && i < MAX_REJECTED; i++) {
        cout << "  " << stats.rejectedReasons[i] << endl;
    }
}

// ---------------------------------------------------------------
// Input helpers
// ---------------------------------------------------------------

string readLine(const string& prompt) {
    string line;
    cout << prompt;
    if (!getline(cin, line)) {
        cout << endl;
        return "0";
    }
    return line;
}

int readInt(const string& prompt) {
    while (true) {
        string line = readLine(prompt);

        // Check that the text is a whole number (with an optional "-")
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

// ---------------------------------------------------------------
// Chain explorer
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

// Print every transaction where the wallet is the sender or the receiver.
void showTransactionHistory(const Blockchain& chain) {
    string address = readLine("Wallet address: ");
    int found = 0;

    Block* current = chain.genesis;
    while (current != nullptr) {
        for (int i = 0; i < current->txCount; i++) {
            const Transaction& tx = current->transactions[i];
            if (tx.sender == address || tx.receiver == address) {
                cout << "  Block " << current->index << " | Tx #" << tx.id << " "
                    << tx.sender << " -> " << tx.receiver
                    << " | amount " << tx.amount << " | fee " << tx.fee
                    << " | " << tx.note << endl;
                found++;
            }
        }
        current = current->next;
    }

    if (found == 0) {
        cout << "No transactions found for " << address << "." << endl;
    }
    else {
        cout << found << " transaction(s) found." << endl;
    }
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
// Tamper demo
// ---------------------------------------------------------------

void tamperDemo(Blockchain& chain, const WalletList& wallets) {
    cout << endl << "--- Tamper demo ---" << endl;
    cout << "First, the chain as it is now:" << endl;
    verifyChain(chain, wallets);

    int index = readInt("Block index to change: ");
    Block* block = findBlockByIndex(chain, index);
    if (block == nullptr) {
        cout << "There is no block with this index." << endl;
        return;
    }

    cout << "  1. Change the amount of a transaction" << endl;
    cout << "  2. Change the validator of the block" << endl;
    cout << "  3. Change the timestamp of the block" << endl;
    int choice = readInt("What should be changed? ");

    // We remember the old value, so we can put it back later.
    int txPosition = -1;
    int oldAmount = 0;
    string oldValidator = block->validator;
    long long oldTimestamp = block->timestamp;

    if (choice == 1) {
        if (block->txCount == 0) {
            cout << "This block has no transactions." << endl;
            return;
        }
        int number = readInt("Transaction number in this block (1 to "
            + to_string(block->txCount) + "): ");
        if (number < 1 || number > block->txCount) {
            cout << "Invalid transaction number." << endl;
            return;
        }
        txPosition = number - 1;
        oldAmount = block->transactions[txPosition].amount;
        int newAmount = readInt("New amount (old amount is " + to_string(oldAmount) + "): ");
        block->transactions[txPosition].amount = newAmount;
        cout << "Amount changed from " << oldAmount << " to " << newAmount << "." << endl;
    }
    else if (choice == 2) {
        block->validator = "HACKER";
        cout << "Validator changed from " << oldValidator << " to HACKER." << endl;
    }
    else if (choice == 3) {
        block->timestamp = block->timestamp + 1;
        cout << "Timestamp changed by 1 second." << endl;
    }
    else {
        cout << "Invalid choice. Nothing was changed." << endl;
        return;
    }

    cout << endl << "Now the chain after the change:" << endl;
    verifyChain(chain, wallets);

    // Put the original value back, unless the user wants to keep the damage.
    string answer = readLine("Restore the original value? (y/n): ");
    if (answer == "n" || answer == "N") {
        cout << "The change was kept. Use 'Verify chain' to see it again." << endl;
        return;
    }
    if (choice == 1) {
        block->transactions[txPosition].amount = oldAmount;
    }
    else if (choice == 2) {
        block->validator = oldValidator;
    }
    else {
        block->timestamp = oldTimestamp;
    }
    cout << "Original value restored." << endl;
}
