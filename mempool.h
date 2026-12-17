// mempool.h
// The waiting list of pending transactions. Owner: A.

#ifndef MEMPOOL_H
#define MEMPOOL_H

#include <string>
#include "types.h"

void initMempool(Mempool& pool, int maxSize);
int getNextTransactionId(Mempool& pool);

// Add a transaction. Returns false (and a reason) if the mempool is full.
bool addToMempool(Mempool& pool, const Transaction& tx, std::string& reason);

// Remove the transaction at this index.
void removeFromMempool(Mempool& pool, int index);

// Index of the transaction with the highest fee. Returns -1 if the mempool is empty.
int findHighestFeeIndex(const Mempool& pool);

// Take up to maxCount transactions, highest fee first.
// They are copied into "chosen" and removed from the mempool.
// Returns how many were taken.
int selectTransactions(Mempool& pool, Transaction chosen[], int maxCount);

#endif
