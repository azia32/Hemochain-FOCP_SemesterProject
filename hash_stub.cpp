// hash_stub.cpp
// TEMPORARY hash so A can compile and test now.
// This is NOT the project hash. U replaces this file with the real hash
// (seeded with the roll numbers). Do not submit this file.

#include "hash.h"

unsigned long long customHash(const std::string& text) {
    unsigned long long h = 5381;
    for (size_t i = 0; i < text.length(); i++) {
        h = h * 33 + (unsigned char)text[i];
    }
    return h;
}
