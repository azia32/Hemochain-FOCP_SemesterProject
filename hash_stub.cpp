// hash.cpp
// Our own hash function.

#include "hash.h"

// Move the bits to the left
// The bits that fall off the left side come back on the right side
// amount must be between 1 and 63
unsigned long long rotateLeft(unsigned long long value, int amount) {
    return (value << amount) | (value >> (64 - amount));
}

unsigned long long customHash(const std::string& text) {
    // Start with a fixed number derived from our cms ids
    unsigned long long h = (587754ULL * 1000003ULL) ^ (584503ULL * 1000033ULL) ^ (623110ULL * 1000037ULL);

    // A small checksum that always stays between 0 and 255
    unsigned int checksum = 0;

    for (size_t i = 0; i < text.length(); i++) {
        unsigned int c = (unsigned char)text[i];

        // Bit rotation, then XOR, then multiply
        h = rotateLeft(h, 5);
        h = h ^ c;
        h = h * 1099511628211ULL;

        // Mod 256: add the character times its position (starting at 1)
        checksum = (checksum + c * (unsigned int)(i + 1)) % 256;
    }

    // Mix the checksum into the hash
    h = h ^ ((unsigned long long)checksum << 56);


    // Final mixing, so a small change spreads over all the bits
    h = rotateLeft(h, 31);
    h = h ^ (h >> 33);
    h = h * 0xff51afd7ed558ccdULL;
    h = h ^ (h >> 33);

    return h;
}
