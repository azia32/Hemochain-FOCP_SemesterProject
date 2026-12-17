// merkle.cpp

#include <string>
#include "merkle.h"
#include "hash.h"
#include "transaction.h"

// Hash two numbers together into one number.
unsigned long long combineHashes(unsigned long long left, unsigned long long right) {
    return customHash(std::to_string(left) + "|" + std::to_string(right));
}

unsigned long long computeMerkleRoot(const Transaction transactions[], int count) {
    if (count <= 0) {
        return 0;
    }

    // Level 0: one hash per transaction.
    // The signature is part of the text, so a changed signature changes the root.
    unsigned long long level[MAX_TX_PER_BLOCK];
    for (int i = 0; i < count; i++) {
        level[i] = customHash(transactionToString(transactions[i]) + "|"
            + std::to_string(transactions[i].signature));
    }

    // Combine the hashes in pairs until only one is left.
    int size = count;
    while (size > 1) {
        int newSize = 0;
        for (int i = 0; i < size; i += 2) {
            unsigned long long left = level[i];
            unsigned long long right = left;       // no partner: use itself
            if (i + 1 < size) {
                right = level[i + 1];
            }
            level[newSize] = combineHashes(left, right);
            newSize++;
        }
        size = newSize;
    }

    return level[0];
}
