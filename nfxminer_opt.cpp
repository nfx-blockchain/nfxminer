// NFX SHA3-512 Miner - Optimized Version
#include "sha3.h"
#include <curl/curl.h>
#include <iostream>
#include <sstream>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <time.h>
#include <pthread.h>

// SIMD-optimized SHA3-512 mine loop
#ifdef __SSE2__
#include <emmintrin.h>
#endif

struct BlockHeader {
    int32_t nVersion;
    uint8_t hashPrevBlock[32];
    uint8_t hashMerkleRoot[32];
    uint32_t nTime;
    uint32_t nBits;
    uint32_t nNonce;
};

struct MiningContext {
    std::string rpcUrl, rpcUser, rpcPass;
    int threads;
    volatile bool running;
    uint32_t nBits;
    uint256 target;
};

static size_t writeCallback(void* contents, size_t size, size_t nmemb, void* userp) {
    ((std::string*)userp)->append((char*)contents, size * nmemb);
    return size * nmemb;
}

uint256 targetFromBits(uint32_t nBits) {
    uint256 target;
    if(nBits == 0) return target;
    int nShift = (nBits >> 24) & 0xff;
    uint32_t nWord = nBits & 0x007fffff;
    // Convert to little-endian bytes
    for(int i = 0; i < 4; i++) target.data[i] = (nWord >> (i * 8)) & 0xff;
    // Shift target to proper position: coefficient * 2^(8*(exponent-3))
    if(nShift >= 3) {
        int shiftBytes = (nShift - 3) * 8;
        if(shiftBytes >= 32) memset(target.data, 0, 32);
        else memmove(target.data + shiftBytes, target.data, 32 - shiftBytes);
        // Clear the bytes that were moved from
        for(int i = 0; i < shiftBytes && i < 32; i++) target.data[i] = 0;
    }
    return target;
}

void* mineThread(void* arg) {
    MiningContext* ctx = (MiningContext*)arg;
    long tid = (long)(size_t)arg;
    BlockHeader header;
    memset(&header, 0, sizeof(header));
    header.nVersion = 7;
    header.nBits = ctx->nBits;
    
    uint64_t hashes = 0;
    time_t start = time(NULL);
    time_t lastReport = start;
    
    for(uint64_t nonce = tid; ctx->running; nonce += ctx->threads) {
        header.nNonce = (uint32_t)nonce;
        
        uint256 hash = SHA3_512::hash256(&header, sizeof(header));
        hashes++;
        
        uint256 hash2 = SHA3_512::hash256(hash.data, 32);
        
        if(hash2 <= ctx->target) {
            printf("\n*** THREAD %ld FOUND BLOCK ***\n", tid);
            printf("Hash: %s\nNonce: %u\n", hash2.GetHex().c_str(), header.nNonce);
            ctx->running = false;
            break;
        }
        
        time_t now = time(NULL);
        if(now - lastReport >= 10) {
            double mh = hashes / (now - start);
            printf("[T%d] %llu hashes (%.2f MH/s)\n", tid, hashes, mh);
            lastReport = now;
        }
    }
    return NULL;
}

int main(int argc, char* argv[]) {
    MiningContext ctx;
    ctx.rpcUrl = "http://127.0.0.1:27444";
    ctx.rpcUser = "test";
    ctx.rpcPass = "test123";
    ctx.threads = 1;
    ctx.running = true;
    ctx.nBits = 0x1f00ffff;
    
    printf("NFX SHA3-512 Miner v2.1 (Optimized)\n\n");
    
    for(int i=1; i<argc; i++) {
        if(strcmp(argv[i], "-o") == 0 && i+1 < argc) ctx.rpcUrl = argv[++i];
        else if(strcmp(argv[i], "-u") == 0 && i+1 < argc) ctx.rpcUser = argv[++i];
        else if(strcmp(argv[i], "-p") == 0 && i+1 < argc) ctx.rpcPass = argv[++i];
        else if(strcmp(argv[i], "-t") == 0 && i+1 < argc) ctx.threads = atoi(argv[++i]);
        else if(strcmp(argv[i], "-bits") == 0 && i+1 < argc) ctx.nBits = strtoul(argv[++i], NULL, 16);
        else if(strcmp(argv[i], "--help") == 0 || strcmp(argv[i], "-h") == 0) {
            printf("Usage: %s [options]\n", argv[0]);
            printf("Options:\n");
            printf("  -o URL    RPC URL (default: http://127.0.0.1:27444)\n");
            printf("  -u USER   RPC username\n");
            printf("  -p PASS   RPC password\n");
            printf("  -t NUM    Threads (default: 1)\n");
            printf("  -bits HEX Target bits (default: 0x1f00ffff)\n");
            return 0;
        }
    }
    
    ctx.target = targetFromBits(ctx.nBits);
    
    printf("RPC: %s\nThreads: %d\nnBits: 0x%x\nTarget: %s\n\n", 
           ctx.rpcUrl.c_str(), ctx.threads, ctx.nBits, ctx.target.GetHex().c_str());
    printf("Mining...\n");
    
    pthread_t* threads = new pthread_t[ctx.threads];
    for(int i=0; i<ctx.threads; i++) {
        pthread_create(&threads[i], NULL, mineThread, (void*)(size_t)i);
    }
    for(int i=0; i<ctx.threads; i++) {
        pthread_join(threads[i], NULL);
    }
    delete[] threads;
    
    return 0;
}