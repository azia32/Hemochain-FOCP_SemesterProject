// transaction.cpp
// Wallet list helpers and transaction functions. Owner: A.

#include "transaction.h"
#include <ctime>

// Make the wallet list empty.
void initWalletList(WalletList& list) {
    list.count = 0;
}

// Add one wallet. Returns false if the list is full.
bool addWalletToList(WalletList& list, const Wallet& wallet) {
    if (list.count >= MAX_WALLETS) {
        return false;
    }
    list.items[list.count] = wallet;
    list.count++;
    return true;
}

// Find a wallet by address. Returns its index, or -1 if not found.
int findWalletIndex(const WalletList& list, const std::string& address) {
    for (int i = 0; i < list.count; i++) {
        if (list.items[i].address == address) {
            return i;
        }
    }
    return -1;
}

// Make a new pending transaction. U adds the signature later.
Transaction createTransaction(int id, const std::string& sender,
                              const std::string& receiver, int amount,
                              int fee, const std::string& note) {
    Transaction tx;
    tx.id = id;
    tx.sender = sender;
    tx.receiver = receiver;
    tx.amount = amount;
    tx.fee = fee;
    tx.timestamp = time(nullptr);
    tx.signature = 0;
    tx.status = STATUS_PENDING;
    tx.note = note;
    return tx;
}

// Make the special transaction that pays the miner.
// It has no real sender, so the sender is "COINBASE".
Transaction createCoinbaseTransaction(int id, const std::string& minerAddress, int reward) {
    Transaction tx;
    tx.id = id;
    tx.sender = "COINBASE";
    tx.receiver = minerAddress;
    tx.amount = reward;
    tx.fee = 0;
    tx.timestamp = time(nullptr);
    tx.signature = 0;
    tx.status = STATUS_CONFIRMED;
    tx.note = "Mining reward";
    return tx;
}

// Check the transaction. Do not use this for coinbase transactions.
bool validateTransaction(const Transaction& tx, const WalletList& wallets,
                         std::string& reason) {
    if (tx.amount <= 0) {
        reason = "Amount must be more than 0";
        return false;
    }
    if (tx.fee < 0) {
        reason = "Fee cannot be negative";
        return false;
    }
    if (tx.sender == tx.receiver) {
        reason = "Sender and receiver are the same wallet";
        return false;
    }

    int senderIndex = findWalletIndex(wallets, tx.sender);
    if (senderIndex == -1) {
        reason = "Sender wallet does not exist";
        return false;
    }
    int receiverIndex = findWalletIndex(wallets, tx.receiver);
    if (receiverIndex == -1) {
        reason = "Receiver wallet does not exist";
        return false;
    }

    // The sender must have enough for the amount and the fee.
    if (wallets.items[senderIndex].balance < tx.amount + tx.fee) {
        reason = "Not enough balance";
        return false;
    }

    reason = "";
    return true;
}

// Join the transaction fields into one text, with "|" between them.
std::string transactionToString(const Transaction& tx) {
    std::string text = "";
    text += std::to_string(tx.id) + "|";
    text += tx.sender + "|";
    text += tx.receiver + "|";
    text += std::to_string(tx.amount) + "|";
    text += std::to_string(tx.fee) + "|";
    text += std::to_string(tx.timestamp) + "|";
    text += tx.note;
    return text;
}
