// storage.h
// Save and load the whole program state to a text file. Owner: H.

#ifndef STORAGE_H
#define STORAGE_H

#include "types.h"

// The name of the save file (it is created in the folder where the program runs).
const char* const SAVE_FILE_NAME = "hemochain_save.txt";

// Writes the chain, the validator list, the wallets and the mempool.
// The file has one field per line.
void saveAll(const Blockchain& chain, const WalletList& wallets, const Mempool& pool);

// Reads the file and rebuilds everything. The old data is replaced only if
// the whole file is read without problems. Runs verifyChain after loading.
void loadAll(Blockchain& chain, WalletList& wallets, Mempool& pool);

#endif
