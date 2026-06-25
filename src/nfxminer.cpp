// NFX SHA3-512 Miner v3.0 - Full RPC Miner with Address Support
#include "sha3.h"
#include <curl/curl.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <pthread.h>
#include <string>
#include <vector>
#include <cstdint>
#include <cinttypes>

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
    std::string minerAddress;
    int threads;
    volatile bool running;
    uint32_t nBits;
    uint256 target;
    BlockHeader blockTemplate;
    uint8_t coinbasePrefix[64];
    size_t coinbasePrefixLen;
};

static size_t curlWrite(void* ptr, size_t size, size_t nmemb, void* userdata) {
    ((std::string*)userdata)->append((char*)ptr, size * nmemb);
    return size * nmemb;
}

static std::string curlRpc(const MiningContext& ctx, const std::string& method, const std::string& params) {
    CURL* curl = curl_easy_init();
    std::string response;
    if(!curl) return "";
    
    std::string auth = ctx.rpcUser + ":" + ctx.rpcPass;
    std::string postData = "{\"jsonrpc\":\"1.0\",\"id\":\"nfxminer\",\"method\":\"" + method + "\",\"params\":[" + params + "]}";
    
    struct curl_slist* headers = NULL;
    headers = curl_slist_append(headers, "Content-Type: application/json");
    
    curl_easy_setopt(curl, CURLOPT_URL, ctx.rpcUrl.c_str());
    curl_easy_setopt(curl, CURLOPT_POST, 1L);
    curl_easy_setopt(curl, CURLOPT_POSTFIELDS, postData.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, curlWrite);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &response);
    curl_easy_setopt(curl, CURLOPT_HTTPHEADER, headers);
    curl_easy_setopt(curl, CURLOPT_USERPWD, auth.c_str());
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 30L);
    
    CURLcode res = curl_easy_perform(curl);
    curl_slist_free_all(headers);
    curl_easy_cleanup(curl);
    
    if(res != CURLE_OK) return "";
    return response;
}

uint256 targetFromBits(uint32_t nBits) {
    uint256 target;
    if(nBits == 0) memset(target.data, 0xff, 32);
    else {
        int nShift = (nBits >> 24) & 0xff;
        uint32_t nWord = nBits & 0x007fffff;
        for(int i = 0; i < 4; i++) target.data[i] = (nWord >> (i * 8)) & 0xff;
        if(nShift >= 3) {
            int shiftBytes = (nShift - 3) * 8;
            if(shiftBytes < 32) {
                memmove(target.data + shiftBytes, target.data, 32 - shiftBytes);
                memset(target.data, 0, shiftBytes);
            } else memset(target.data, 0, 32);
        }
    }
    return target;
}

bool fetchBlockTemplate(MiningContext& ctx) {
    std::string resp = curlRpc(ctx, "getblocktemplate", "\"\"");
    printf("RPC response (first 500 chars): %.500s\n", resp.c_str());
    if(resp.empty()) {
        printf("Failed to get block template\n");
        return false;
    }
    
    ssize_t prevBlockPos = resp.find("\"previousblockhash\"");
    if(prevBlockPos == std::string::npos) {
        printf("No previousblockhash in template\n");
        return false;
    }
    
    ssize_t hashStart = resp.find('"', prevBlockPos + 20) + 1;
    std::string prevHash = resp.substr(hashStart, 64);
    for(int i = 0; i < 32 && i < (int)prevHash.length()/2; i++) {
        ctx.blockTemplate.hashPrevBlock[i] = (uint8_t)strtoul(prevHash.substr(i*2, 2).c_str(), NULL, 16);
    }
    
    ssize_t bitsPos = resp.find("\"bits\"");
    if(bitsPos != std::string::npos) {
        ssize_t bitsStart = resp.find('"', bitsPos + 7) + 1;
        std::string bitsStr = resp.substr(bitsStart, 8);
        ctx.nBits = (uint32_t)strtoul(bitsStr.c_str(), NULL, 16);
    }
    
    ctx.blockTemplate.nVersion = 1;
    ctx.blockTemplate.nTime = (uint32_t)time(NULL);
    memset(ctx.blockTemplate.hashMerkleRoot, 0, 32);
    ctx.target = targetFromBits(ctx.nBits);
    
    memset(ctx.coinbasePrefix, 0, sizeof(ctx.coinbasePrefix));
    ctx.coinbasePrefixLen = 0;
    
    return true;
}

bool submitBlock(const MiningContext& ctx, const uint8_t* blockData, size_t len) {
    std::string hexBlock;
    for(size_t i = 0; i < len; i++) {
        char buf[3];
        snprintf(buf, sizeof(buf), "%02x", blockData[i]);
        hexBlock += buf;
    }
    
    std::string resp = curlRpc(ctx, "submitblock", "\"" + hexBlock + "\"");
    printf("Submit response: %.200s\n", resp.c_str());
    
    if(resp.find("\"result\":true") != std::string::npos || 
       resp.find("\"result\":[]") != std::string::npos) {
        return true;
    }
    return false;
}

struct ThreadArgs {
    MiningContext* ctx;
    long tid;
};

void* mineThread(void* arg) {
    ThreadArgs* args = (ThreadArgs*)arg;
    MiningContext* ctx = args->ctx;
    long tid = args->tid;
    
    uint64_t hashes = 0;
    time_t start = time(NULL);
    time_t lastReport = start;
    
    BlockHeader header = ctx->blockTemplate;
    
    for(uint64_t nonce = tid; ctx->running; nonce += ctx->threads) {
        header.nNonce = (uint32_t)nonce;
        header.nTime = (uint32_t)time(NULL);
        
        uint256 hash = SHA3_512::hash256(&header, sizeof(header));
        hashes++;
        
        uint256 hash2 = SHA3_512::hash256(hash.data, 32);
        
        if(hash2 <= ctx->target) {
            printf("\n*** THREAD %ld FOUND BLOCK ***\n", tid);
            printf("Hash: %s\nNonce: %u\n", hash2.GetHex().c_str(), header.nNonce);
            
            size_t blockLen = sizeof(header) + ctx->coinbasePrefixLen;
            uint8_t* blockData = new uint8_t[blockLen];
            memcpy(blockData, ctx->coinbasePrefix, ctx->coinbasePrefixLen);
            memcpy(blockData + ctx->coinbasePrefixLen, &header, sizeof(header));
            
            if(submitBlock(*ctx, blockData, blockLen)) {
                printf("Block submitted successfully!\n");
            } else {
                printf("Failed to submit block\n");
            }
            delete[] blockData;
            ctx->running = false;
            break;
        }
        
        time_t now = time(NULL);
        if(now - lastReport >= 10) {
            double mh = hashes / (now - start);
            printf("[T%ld] %" PRIu64 " hashes (%.2f MH/s)\n", tid, hashes, mh);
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
    ctx.minerAddress = "";
    ctx.threads = 1;
    ctx.running = true;
    ctx.nBits = 0x1f00ffff;
    ctx.target = targetFromBits(ctx.nBits);
    memset(&ctx.blockTemplate, 0, sizeof(ctx.blockTemplate));
    memset(ctx.coinbasePrefix, 0, sizeof(ctx.coinbasePrefix));
    ctx.coinbasePrefixLen = 0;
    
    printf("NFX SHA3-512 Miner v3.0 (Full RPC)\n\n");
    
    for(int i=1; i<argc; i++) {
        if(strcmp(argv[i], "-o") == 0 && i+1 < argc) ctx.rpcUrl = argv[++i];
        else if(strcmp(argv[i], "-u") == 0 && i+1 < argc) ctx.rpcUser = argv[++i];
        else if(strcmp(argv[i], "-p") == 0 && i+1 < argc) ctx.rpcPass = argv[++i];
        else if(strcmp(argv[i], "-a") == 0 && i+1 < argc) ctx.minerAddress = argv[++i];
        else if(strcmp(argv[i], "-t") == 0 && i+1 < argc) ctx.threads = atoi(argv[++i]);
        else if(strcmp(argv[i], "-bits") == 0 && i+1 < argc) ctx.nBits = strtoul(argv[++i], NULL, 16);
        else if(strcmp(argv[i], "-h") == 0 || strcmp(argv[i], "--help") == 0) {
            printf("Usage: %s [options]\n", argv[0]);
            printf("Options:\n");
            printf("  -o URL    RPC URL (default: http://127.0.0.1:27444)\n");
            printf("  -u USER   RPC username\n");
            printf("  -p PASS   RPC password\n");
            printf("  -a ADDR   Miner NFX address (for coinbase)\n");
            printf("  -t NUM    Threads (default: 1)\n");
            printf("  -bits HEX Target bits (default: 0x1f00ffff)\n");
            return 0;
        }
    }
    
    printf("RPC: %s\nThreads: %d\nnBits: 0x%x\nMiner Address: %s\n\n", 
           ctx.rpcUrl.c_str(), ctx.threads, ctx.nBits, 
           ctx.minerAddress.empty() ? "(none - solo mining)" : ctx.minerAddress.c_str());
    
    printf("Fetching block template...\n");
    if(!fetchBlockTemplate(ctx)) {
        printf("Failed to fetch block template. Using static target.\n");
    } else {
        printf("Block template fetched. nBits: 0x%x\n", ctx.nBits);
    }
    
    ctx.target = targetFromBits(ctx.nBits);
    printf("Target: %s\n\n", ctx.target.GetHex().c_str());
    printf("Mining...\n");
    
    pthread_t* threadHandles = new pthread_t[ctx.threads];
    ThreadArgs* threadArgs = new ThreadArgs[ctx.threads];
    for(int i=0; i<ctx.threads; i++) {
        threadArgs[i].ctx = &ctx;
        threadArgs[i].tid = i;
        pthread_create(&threadHandles[i], NULL, mineThread, &threadArgs[i]);
    }
    for(int i=0; i<ctx.threads; i++) {
        pthread_join(threadHandles[i], NULL);
    }
    delete[] threadHandles;
    delete[] threadArgs;
    
    return 0;
}
