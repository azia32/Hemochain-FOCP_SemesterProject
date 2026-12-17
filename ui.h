// ui.h
// Menu, input helpers, chain explorer, statistics and tamper demo. Owner: H.

#ifndef UI_H
#define UI_H

#include <string>
#include "types.h"

// ----- Statistics -----
const int MAX_REJECTED = 50;

struct Statistics {
    int blocksMined;
    int totalTransactions;               // transactions mined (without coinbase)
    unsigned long long totalAttempts;    // hash attempts while mining
    double totalMiningSeconds;
    int totalFees;
    int rejectedCount;
    std::string rejectedReasons[MAX_REJECTED];
};

void initStatistics(Statistics& stats);
// Remember a rejected transaction and the reason.
void recordRejected(Statistics& stats, int txId, const std::string& reason);
void showStatistics(const Statistics& stats, const WalletList& wallets);

// ----- Input helpers -----
// Read one line of text. If the input ends, it returns "0" so the menu can exit.
std::string readLine(const std::string& prompt);
// Read a whole number. Asks again until the input is valid.
int readInt(const std::string& prompt);

// ----- Menus -----
void printMenu();
void explorerMenu(const Blockchain& chain, const WalletList& wallets);

// ----- Chain explorer -----
void showBlockList(const Blockchain& chain);
void showBlockDetails(const Blockchain& chain);
void showWalletBalances(const WalletList& wallets);
void showTransactionHistory(const Blockchain& chain);

// ----- Tamper demo -----
// Changes one value in a block, runs verifyChain to show it is found,
// then (if the user wants) puts the original value back.
void tamperDemo(Blockchain& chain, const WalletList& wallets);

#endif
