// verify.cpp
// The full chain verifier. Owner: H.
//
// For every block we check:
//   (a) the hash is calculated correctly
//   (b) previousHash matches the hash of the block before
//   (c) the proof-of-work condition holds (not for the genesis block)
//   (d) the Merkle root matches the transactions
//   (e) every signature is valid
//   (f) no balance goes negative and no transaction ID is used twice
//   (g) the block validator is approved (Proof-of-Authority)

#include <iostream>
#include <string>
#include "verify.h"
#include "chain.h"
#include "transaction.h"
using namespace std;

// ---------------------------------------------------------------
// Switches for the parts that U is still writing.
// When U is done, change the switch to true and fill in the helper below.
// While a switch is false, that check is skipped (and the report says so).
// ---------------------------------------------------------------
const bool CHECK_PROOF_OF_WORK = false;   // TODO (U): turn on when mining loops for the nonce
const bool CHECK_MERKLE_ROOT = false;     // TODO (U): turn on when computeMerkleRoot exists
const bool CHECK_SIGNATURES = false;      // TODO (U): turn on when signing exists

// (c) Does the hash start with enough zeros?
// Here one "zero" means one hex digit (4 bits) that is 0.
// TODO (U): make sure this is the same rule that the mining loop uses.
bool hashMeetsDifficulty(unsigned long long hash, int difficulty) {
    if (difficulty > 16) {
        return false;
    }
    for (int i = 0; i < difficulty; i++) {
        int shift = 60 - 4 * i;                  // top hex digit first
        unsigned long long digit = (hash >> shift) & 0xF;
        if (digit != 0) {
            return false;
        }
    }
    return true;
}

// (d) Does the Merkle root of the block match its transactions?
bool merkleRootIsCorrect(const Block* block) {
    (void)block;
    // TODO (U): when computeMerkleRoot exists, use this line:
    //   return block->merkleRoot == computeMerkleRoot(block->transactions, block->txCount);
    return true;
}

// (e) Is the signature of this transaction valid?
bool signatureIsValid(const Transaction& tx, const WalletList& wallets) {
    (void)tx;
    (void)wallets;
    // TODO (U): find the sender wallet, then check tx.signature with its public key
    //   over transactionToString(tx).
    return true;
}

// ---------------------------------------------------------------
// Balance helpers
// ---------------------------------------------------------------

// Move the money of ONE transaction in the balances array.
// direction = 1 applies the transaction, direction = -1 undoes it.
// This follows the same rules as applyBlockToWallets in chain.cpp.
void moveMoney(int balances[], const WalletList& wallets, const Transaction& tx,
               int validatorIndex, int direction) {
    int senderIndex = findWalletIndex(wallets, tx.sender);
    int receiverIndex = findWalletIndex(wallets, tx.receiver);

    if (senderIndex != -1) {
        balances[senderIndex] -= direction * (tx.amount + tx.fee);
        if (validatorIndex != -1) {
            balances[validatorIndex] += direction * tx.fee;
        }
    }
    if (receiverIndex != -1) {
        balances[receiverIndex] += direction * tx.amount;
    }
}

// Has this transaction ID been used earlier in the chain?
// Looks at all blocks before "current" and at the transactions before
// position "position" inside the current block.
bool idUsedBefore(const Blockchain& chain, const Block* current, int position, int id) {
    Block* block = chain.genesis;
    while (block != nullptr && block != current) {
        for (int i = 0; i < block->txCount; i++) {
            if (block->transactions[i].id == id) {
                return true;
            }
        }
        block = block->next;
    }
    for (int i = 0; i < position; i++) {
        if (current->transactions[i].id == id) {
            return true;
        }
    }
    return false;
}

// Print the failure message. Always returns false, so we can write "return fail(...)".
bool fail(int blockIndex, const string& reason) {
    cout << "VERIFICATION FAILED at block " << blockIndex << ": " << reason << endl;
    return false;
}

// ---------------------------------------------------------------
// The verifier
// ---------------------------------------------------------------

bool verifyChain(const Blockchain& chain, const WalletList& wallets) {
    cout << "Verifying the chain..." << endl;

    if (chain.genesis == nullptr) {
        cout << "VERIFICATION FAILED: the chain has no blocks." << endl;
        return false;
    }

    // Step 1: find the starting balances.
    // We take the current balances and undo every block, one by one.
    int startBalances[MAX_WALLETS];
    for (int i = 0; i < wallets.count; i++) {
        startBalances[i] = wallets.items[i].balance;
    }
    Block* walker = chain.genesis;
    while (walker != nullptr) {
        int validatorIndex = findWalletIndex(wallets, walker->validator);
        // txCount could be broken in a changed file, so keep it in range
        int count = walker->txCount;
        if (count < 0 || count > MAX_TX_PER_BLOCK) {
            count = 0;
        }
        for (int i = 0; i < count; i++) {
            moveMoney(startBalances, wallets, walker->transactions[i], validatorIndex, -1);
        }
        walker = walker->next;
    }

    // Step 2: check the blocks from the genesis block to the latest block.
    int balances[MAX_WALLETS];
    for (int i = 0; i < wallets.count; i++) {
        balances[i] = startBalances[i];
    }

    Block* current = chain.genesis;
    Block* previous = nullptr;
    int expectedIndex = 0;
    int blocksChecked = 0;

    while (current != nullptr) {
        bool isGenesis = (previous == nullptr);

        // The index must count up 0, 1, 2, ...
        if (current->index != expectedIndex) {
            return fail(current->index, "block index should be " + to_string(expectedIndex));
        }

        // (a) The hash must match the block fields.
        if (calculateBlockHash(current) != current->hash) {
            return fail(current->index, "hash does not match the block contents (block was changed)");
        }

        // (b) The link to the block before.
        if (isGenesis) {
            if (current->previousHash != 0) {
                return fail(current->index, "genesis block must have previous hash 0");
            }
        }
        else if (current->previousHash != previous->hash) {
            return fail(current->index, "previous hash does not match the hash of block "
                + to_string(previous->index));
        }

        // (c) Proof of work. The genesis block is not mined.
        if (!isGenesis && CHECK_PROOF_OF_WORK) {
            if (!hashMeetsDifficulty(current->hash, current->difficulty)) {
                return fail(current->index, "hash does not meet the difficulty "
                    + to_string(current->difficulty));
            }
        }

        // (d) The Merkle root stands for the transactions.
        if (CHECK_MERKLE_ROOT) {
            if (!merkleRootIsCorrect(current)) {
                return fail(current->index, "Merkle root does not match the transactions");
            }
        }

        // (g) Only approved validators can make blocks. The genesis block is exempt.
        if (!isGenesis && !isValidator(chain, current->validator)) {
            return fail(current->index, "validator " + current->validator + " is not approved");
        }

        // The number of transactions must be in range.
        if (current->txCount < 0 || current->txCount > MAX_TX_PER_BLOCK) {
            return fail(current->index, "transaction count is out of range");
        }

        // (e) and (f): look at every transaction
        int validatorIndex = findWalletIndex(wallets, current->validator);
        int coinbaseCount = 0;

        for (int i = 0; i < current->txCount; i++) {
            const Transaction& tx = current->transactions[i];
            string label = "transaction #" + to_string(tx.id);

            // No transaction ID may appear twice.
            if (idUsedBefore(chain, current, i, tx.id)) {
                return fail(current->index, label + " appears more than once");
            }

            if (tx.sender == "COINBASE") {
                // The reward transaction: one per block, with the right amount.
                coinbaseCount++;
                if (coinbaseCount > 1) {
                    return fail(current->index, "more than one reward transaction");
                }
                if (tx.amount != chain.miningReward) {
                    return fail(current->index, label + " pays a wrong mining reward");
                }
            }
            else {
                // (e) The signature.
                if (CHECK_SIGNATURES && !signatureIsValid(tx, wallets)) {
                    return fail(current->index, label + " has an invalid signature");
                }

                // (f) The sender must exist and must be able to pay.
                int senderIndex = findWalletIndex(wallets, tx.sender);
                if (senderIndex == -1) {
                    return fail(current->index, label + " has an unknown sender " + tx.sender);
                }
                if (tx.amount <= 0 || tx.fee < 0) {
                    return fail(current->index, label + " has an invalid amount or fee");
                }
                if (balances[senderIndex] < tx.amount + tx.fee) {
                    return fail(current->index, label + ": " + tx.sender
                        + " does not have enough balance (double-spend or changed amount)");
                }
            }

            moveMoney(balances, wallets, tx, validatorIndex, 1);
        }

        blocksChecked++;
        expectedIndex++;
        previous = current;
        current = current->next;
    }

    // The chain length must match the number of blocks we found.
    if (blocksChecked != chain.length) {
        cout << "VERIFICATION FAILED: the chain says it has " << chain.length
             << " blocks but " << blocksChecked << " were found." << endl;
        return false;
    }

    // Step 3: a wallet cannot have started with a negative balance.
    // If it did, the history does not add up (for example, an amount was changed).
    for (int i = 0; i < wallets.count; i++) {
        if (startBalances[i] < 0) {
            cout << "VERIFICATION FAILED: the history does not add up. Wallet "
                 << wallets.items[i].address << " would have started with "
                 << startBalances[i] << "." << endl;
            return false;
        }
    }

    cout << "Chain is VALID. " << blocksChecked << " blocks checked." << endl;

    // Be honest about what was not checked yet.
    if (!CHECK_PROOF_OF_WORK || !CHECK_MERKLE_ROOT || !CHECK_SIGNATURES) {
        cout << "Note: these checks are skipped until U finishes them:";
        if (!CHECK_PROOF_OF_WORK) {
            cout << " proof-of-work";
        }
        if (!CHECK_MERKLE_ROOT) {
            cout << " Merkle-root";
        }
        if (!CHECK_SIGNATURES) {
            cout << " signatures";
        }
        cout << endl;
    }
    return true;
}
