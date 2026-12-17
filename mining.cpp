// mining.cpp

#include <ctime>
#include "mining.h"
#include "chain.h"

bool hashMeetsDifficulty(unsigned long long hash, int difficulty) {
    // A 64-bit hash has 16 hex digits. Cut off the last (16 - difficulty)
    // digits. If nothing is left, the first "difficulty" digits were all 0.
    unsigned long long value = hash;
    for (int i = 0; i < 16 - difficulty; i++) {
        value = value / 16;
    }
    return value == 0;
}

unsigned long long findNonce(Block* block, double& seconds) {
    clock_t start = clock();

    // Try the first nonce
    block->nonce = 0;
    block->hash = calculateBlockHash(block);
    unsigned long long attempts = 1;

    // Try the next nonces until the hash is good enough
    while (!hashMeetsDifficulty(block->hash, block->difficulty)) {
        block->nonce++;
        block->hash = calculateBlockHash(block);
        attempts++;
    }

    seconds = (double)(clock() - start) / CLOCKS_PER_SEC;
    return attempts;
}
