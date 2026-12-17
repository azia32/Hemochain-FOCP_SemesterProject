// transaction.h
// Wallet list helpers and transaction functions. Owner: A.

#ifndef TRANSACTION_H
#define TRANSACTION_H

#include <string>
#include "types.h"

// ----- Wallet list helpers -----
void initWalletList(WalletList& list);
bool addWalletToList(WalletList& list, const Wallet& wallet);
int findWalletIndex(const WalletList& list, const std::string& address);   // -1 if not found

// ----- Transactions -----
Transaction createTransaction(int id, const std::string& sender,
                              const std::string& receiver, int amount,
                              int fee, const std::string& note);
Transaction createCoinbaseTransaction(int id, const std::string& minerAddress, int reward);

// Returns true if the transaction is valid.
// If it is not valid, "reason" tells why.
bool validateTransaction(const Transaction& tx, const WalletList& wallets,
                         std::string& reason);

// Turns the transaction into text. U signs and hashes this text.
// The signature and the status are not part of the text.
std::string transactionToString(const Transaction& tx);

#endif
