#ifndef SHA3_H
#define SHA3_H
#include <stdint.h>
#include <string.h>
#include <string>
#include <cstdio>

struct uint256 {
    uint8_t data[32];
    uint256() { memset(data, 0, 32); }
    uint256(const uint8_t* d) { memcpy(data, d, 32); }
    bool operator<=(const uint256& o) const {
        for(int i=31; i>=0; i--) { if(data[i] < o.data[i]) return true; if(data[i] > o.data[i]) return false; }
        return true;
    }
    bool isZero() const { for(int i=0; i<32; i++) if(data[i]) return false; return true; }
    std::string GetHex() const { char s[65]; for(int i=0; i<32; i++) sprintf(s+i*2, "%02x", data[i]); return std::string(s); }
};

#ifdef __cplusplus
extern "C" {
#endif
static inline uint64_t rol64(uint64_t x, int r) {
    return (x << r) | (x >> (64 - r));
}
#ifdef __cplusplus
}
#endif

class SHA3_512 {
private:
    uint64_t state[25]; size_t pos; uint8_t buffer[72]; bool finalized;
    void keccakf(); void pad();
public:
    SHA3_512(); void update(const void* d, size_t len); uint8_t* digest(uint8_t* out);
    static void hash(const void* in, size_t len, uint8_t* out); static uint256 hash256(const void* in, size_t len);
};
#endif