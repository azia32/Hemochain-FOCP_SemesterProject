// wallet.h
// Keys, signing and signature check. Owner: U.
//
// This is a small teaching version of RSA signatures.
// It is NOT safe for real money: the numbers are small and
// all wallets use the same modulus.

#ifndef WALLET_H
#define WALLET_H

#include <string>
#include "types.h"

// Make a new public key and private key and store them in the wallet.
void generateKeyPair(Wallet& wallet);

// Sign a text with a private key. Returns the signature.
unsigned long long signMessage(const std::string& message, unsigned long long privateKey);

// Check a signature with a public key. Returns true if it is correct.
bool verifySignature(const std::string& message, unsigned long long signature,
    unsigned long long publicKey);

// Sign a transaction with the private key of its sender.
// Call this after all other fields of the transaction are set.
// Returns false if the sender wallet does not exist.
bool signTransaction(Transaction& tx, const WalletList& wallets);

// Check the signature of a transaction with the public key of its sender.
// Returns false if the sender wallet does not exist or the signature is wrong.
// The coinbase (reward) transaction has no real sender, so H skips it.
bool verifyTransactionSignature(const Transaction& tx, const WalletList& wallets);

#endif
