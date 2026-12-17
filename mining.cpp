// mining.cpp
// Proof-of-work: the nonce search. Owner: U.
//
// hashMeetsDifficulty is declared in mining.h and written in verify.cpp.

#include <ctime>
#include "mining.h"
#include "chain.h"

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
