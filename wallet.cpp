// wallet.cpp
// Wallets, signing, and signature verification using a simple toy key scheme.

#include <cstdlib>
#include <ctime>
#include "wallet.h"
#include "hash.h"
#include "transaction.h"

const unsigned long long TOY_MOD = 1000000007ULL;
const unsigned long long TOY_MULT = 1315423911ULL;

// Generates a private key and a matching public key
void generateKeyPair(Wallet& wallet) {
    static bool isSeeded = false;
    if (!isSeeded) {
        srand((unsigned int)time(nullptr));
        isSeeded = true;
    }

    unsigned long long r1 = (unsigned long long)(rand() % 30000) + 1ULL;
    unsigned long long r2 = (unsigned long long)(rand() % 30000) + 1ULL;
    wallet.privateKey = 100000ULL + (r1 * 30000ULL + r2);
    wallet.publicKey = (wallet.privateKey * TOY_MULT) % TOY_MOD;
}

// Signs a message using the private key
unsigned long long signMessage(const std::string& message, unsigned long long privateKey) {
    unsigned long long msgHash = customHash(message) % TOY_MOD;
    unsigned long long keyPart = privateKey % TOY_MOD;
    return (msgHash + keyPart) % TOY_MOD;
}

// Verifies a signature against the message and public key
bool verifySignature(const std::string& message, unsigned long long signature,
                     unsigned long long publicKey) {
    if (publicKey == 0ULL || publicKey >= TOY_MOD || signature >= TOY_MOD) {
        return false;
    }

    unsigned long long msgHash = customHash(message) % TOY_MOD;
    unsigned long long expectedKeyPart = (signature + TOY_MOD - msgHash) % TOY_MOD;
    unsigned long long expectedPublicKey = (expectedKeyPart * TOY_MULT) % TOY_MOD;

    return expectedPublicKey == publicKey;
}

// Signs a transaction if the sender wallet exists
bool signTransaction(Transaction& tx, const WalletList& wallets) {
    int index = findWalletIndex(wallets, tx.sender);
    if (index == -1) {
        return false;
    }

    std::string txText = transactionToString(tx);
    tx.signature = signMessage(txText, wallets.items[index].privateKey);
    return true;
}

// Verifies a transaction's signature using the sender's public key
bool verifyTransactionSignature(const Transaction& tx, const WalletList& wallets) {
    int index = findWalletIndex(wallets, tx.sender);
    if (index == -1) {
        return false;
    }

    std::string txText = transactionToString(tx);
    return verifySignature(txText, tx.signature, wallets.items[index].publicKey);
}
