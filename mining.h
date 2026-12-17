// mining.h
// The reward is made by createCoinbaseTransaction and the validator check
// is isValidator. 

#ifndef MINING_H
#define MINING_H

#include "types.h"

// Difficulty = how many hex digits at the start of the hash must be 0.
// A 64-bit hash has 16 hex digits. Difficulty 0 accepts every hash.
bool hashMeetsDifficulty(unsigned long long hash, int difficulty);

// Try nonce 0, 1, 2, ... until the block hash meets block->difficulty.
// Before calling, set the other block fields, including merkleRoot.
// Sets block->nonce and block->hash.
// Returns the number of hash attempts. seconds gets the time used.
unsigned long long findNonce(Block* block, double& seconds);

#endif
