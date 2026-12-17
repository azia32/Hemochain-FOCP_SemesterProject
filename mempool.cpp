// mempool.cpp
// The waiting list of pending transactions. Owner: A.

#include "mempool.h"

// Start with an empty mempool.
void initMempool(Mempool& pool, int maxSize) {
    if (maxSize > MAX_MEMPOOL) {
        maxSize = MAX_MEMPOOL;
    }
    pool.count = 0;
    pool.maxSize = maxSize;
    pool.nextId = 1;
}

// Give out the next transaction ID.
int getNextTransactionId(Mempool& pool) {
    int id = pool.nextId;
    pool.nextId++;
    return id;
}

// Add one transaction to the end of the list.
bool addToMempool(Mempool& pool, const Transaction& tx, std::string& reason) {
    if (pool.count >= pool.maxSize) {
        reason = "Mempool is full";
        return false;
    }
    pool.items[pool.count] = tx;
    pool.items[pool.count].status = STATUS_PENDING;
    pool.count++;
    reason = "";
    return true;
}

// Remove one transaction. The items after it move one place to the left.
void removeFromMempool(Mempool& pool, int index) {
    if (index < 0 || index >= pool.count) {
        return;
    }
    for (int i = index; i < pool.count - 1; i++) {
        pool.items[i] = pool.items[i + 1];
    }
    pool.count--;
}

// Find the highest fee. If two fees are equal, the older transaction wins.
int findHighestFeeIndex(const Mempool& pool) {
    if (pool.count == 0) {
        return -1;
    }
    int best = 0;
    for (int i = 1; i < pool.count; i++) {
        if (pool.items[i].fee > pool.items[best].fee) {
            best = i;
        }
    }
    return best;
}

// Take transactions out of the mempool, highest fee first.
int selectTransactions(Mempool& pool, Transaction chosen[], int maxCount) {
    int taken = 0;
    while (taken < maxCount && pool.count > 0) {
        int best = findHighestFeeIndex(pool);
        chosen[taken] = pool.items[best];
        removeFromMempool(pool, best);
        taken++;
    }
    return taken;
}
