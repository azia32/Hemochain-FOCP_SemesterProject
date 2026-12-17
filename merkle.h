// merkle.h
// Merkle root of the transactions in a block.

#ifndef MERKLE_H
#define MERKLE_H

#include "types.h"

// Hash every transaction, then hash the hashes in pairs until one number is left.
// count must be between 0 and MAX_TX_PER_BLOCK. Returns 0 if count is 0.
// If one hash has no partner, it is paired with itself.
unsigned long long computeMerkleRoot(const Transaction transactions[], int count);

#endif
