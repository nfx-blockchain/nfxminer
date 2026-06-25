#include "sha3.h"

static const uint64_t keccakf_rndc[24] = {
    0x0000000000000001ULL, 0x0000000000008082ULL, 0x800000000000808aULL, 0x8000000080008000ULL,
    0x000000000000808bULL, 0x0000000080000001ULL, 0x8000000080008081ULL, 0x8000000000008009ULL,
    0x000000000000008aULL, 0x0000000000000088ULL, 0x0000000080008009ULL, 0x000000008000000aULL,
    0x000000008000808bULL, 0x800000000000008bULL, 0x8000000000008089ULL, 0x8000000000008003ULL,
    0x8000000000008002ULL, 0x8000000080000003ULL, 0x8000000080008002ULL, 0x8000000080000080ULL,
    0x000000000000800aULL, 0x800000008000000aULL, 0x8000000080008081ULL, 0x8000000000000080ULL
};

static const uint8_t keccakf_rotc[24] = {1,3,6,10,15,21,28,36,45,55,2,14,27,41,56,8,25,39,61,20,44,9,23,37};
static const uint8_t keccakf_piln[24] = {10,7,11,17,18,3,5,16,11,8,13,13,4,12,17,9,14,10,15,7,3,2,5,12};

SHA3_512::SHA3_512() : pos(0), finalized(false) {
    memset(state, 0, sizeof(state));
}

void SHA3_512::keccakf() {
    for(int round = 0; round < 24; round++) {
        // θ (theta)
        uint64_t bc[5], t;
        for(int i = 0; i < 5; i++) {
            bc[i] = 0;
            for(int j = 0; j < 5; j++) bc[i] ^= state[i + 5 * j];
        }
        for(int i = 0; i < 5; i++) {
            t = bc[(i + 4) % 5] ^ ((bc[(i + 1) % 5] << 1) | (bc[(i + 1) % 5] >> 63));
            for(int j = 0; j < 5; j++) state[i + 5 * j] ^= t;
        }
        
        // ρ (rho) and π (pi) combined
        t = state[1];
        for(int i = 0; i < 24; i++) {
            uint64_t u = t;
            t = state[keccakf_piln[i]];
            state[keccakf_piln[i]] = rol64(u, keccakf_rotc[i]);
        }
        
        // χ (chi)
        for(int j = 0; j < 5; j++) {
            for(int i = 0; i < 5; i++) {
                uint64_t t0 = state[i + 5 * j];
                uint64_t t1 = state[(i + 1) % 5 + 5 * j];
                uint64_t t2 = state[(i + 2) % 5 + 5 * j];
                state[i + 5 * j] = t0 ^ ((~t1) & t2);
            }
        }
        
        // ι (iota)
        state[0] ^= keccakf_rndc[round];
    }
}

void SHA3_512::pad() {
    buffer[pos] = 0x06;  // SHA3-512 padding (Keccak uses 0x01)
    memset(buffer + pos + 1, 0, 71 - pos);
    buffer[71] = 0x80;
    uint64_t* p = (uint64_t*)buffer;
    for(size_t i = 0; i < 9; i++) state[i] ^= p[i];
    keccakf();
    finalized = true;
}

void SHA3_512::update(const void* d, size_t len) {
    if(finalized) return;
    const uint8_t* data = (const uint8_t*)d;
    while(len > 0) {
        size_t c = 72 - pos;
        if(c > len) c = len;
        memcpy(buffer + pos, data, c);
        pos += c;
        data += c;
        len -= c;
        if(pos >= 72) {
            uint64_t* p = (uint64_t*)buffer;
            for(size_t i = 0; i < 9; i++) state[i] ^= p[i];
            keccakf();
            pos = 0;
        }
    }
}

uint8_t* SHA3_512::digest(uint8_t* out) {
    if(!finalized) pad();
    for(int i = 0; i < 8; i++) {
        uint64_t v = state[i];
        for(int b = 0; b < 8; b++) {
            out[i * 8 + b] = (v >> (b * 8)) & 0xff;
        }
    }
    return out;
}

void SHA3_512::hash(const void* in, size_t len, uint8_t* out) {
    SHA3_512 h;
    h.update(in, len);
    h.digest(out);
}

uint256 SHA3_512::hash256(const void* in, size_t len) {
    uint8_t out[64];
    hash(in, len, out);
    uint256 r;
    memcpy(r.data, out, 32);
    return r;
}