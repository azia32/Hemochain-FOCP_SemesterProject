// verify.h
// The full chain verifier. Owner: H.

#ifndef VERIFY_H
#define VERIFY_H

#include "types.h"

// Walks the whole chain and checks every block.
// Prints "valid" or the FIRST failing block with the exact reason.
// Returns true if the chain is valid, false if not.
// "wallets" holds the current balances. The verifier goes back in time from
// these balances to find the starting balances, then replays every block.
bool verifyChain(const Blockchain& chain, const WalletList& wallets);

#endif
