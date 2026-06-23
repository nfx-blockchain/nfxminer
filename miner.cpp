#include "sha3.h"
#include <iostream>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>

int main(int argc, char* argv[]){
    struct BlockHeader{
        int32_t nVersion;
        uint8_t hashPrevBlock[32];
        uint8_t hashMerkleRoot[32];
        uint32_t nTime;
        uint32_t nBits;
        uint32_t nNonce;
    } h;
    
    memset(&h, 0, sizeof(h));
    h.nVersion = 1;
    h.nBits = 0x1f00ffff;
    h.nTime = (uint32_t)time(NULL);
    
    printf("NFX SHA3-512 Miner - Mining nBits=0x%x\n", h.nBits);
    
    uint64_t hashes = 0;
    time_t start = time(NULL);
    
    for(uint32_t nonce = 0; ; nonce++) {
        h.nNonce = nonce;
        uint256 hash = SHA3_512::hash256(&h, sizeof(h));
        hashes++;
        
        bool found = true;
        for(int i = 7; i >= 0; i--) {
            if(hash.data[i] != 0) { found = false; break; }
        }
        
        if(found && hashes > 100) {
            printf("\n*** BLOCK FOUND ***\n");
            printf("Hash: %s\n", hash.GetHex().c_str());
            printf("Nonce: %u\n", nonce);
            break;
        }
        
        if((nonce & 0x3fffff) == 0) {
            printf("Hashes: %llu (nonce 0x%x)\n", hashes, nonce);
        }
    }
    
    return 0;
}