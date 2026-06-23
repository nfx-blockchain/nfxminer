#include "sha3.h"

static const uint64_t keccakf_rndc[24]={0x0000000000000001ULL,0x0000000000008082ULL,0x800000000000808aULL,0x8000000080008000ULL,0x000000000000808bULL,0x0000000080000001ULL,0x8000000080008081ULL,0x8000000000008009ULL,0x000000000000008aULL,0x0000000000000088ULL,0x0000000080008009ULL,0x000000008000000aULL,0x000000008000808bULL,0x800000000000008bULL,0x8000000000008089ULL,0x8000000000008003ULL,0x8000000000008002ULL,0x8000000080000003ULL,0x8000000080008002ULL,0x8000000080000080ULL,0x000000000000800aULL,0x800000008000000aULL,0x8000000080008081ULL,0x8000000000000080ULL};
static const int keccakf_rotc[24]={1,3,6,10,15,21,28,36,45,55,2,14,27,41,56,8,25,39,61,20,44,9,23,37};
static const int keccakf_piln[24]={10,7,11,17,18,3,5,16,11,8,13,13,4,12,17,9,14,10,15,7,3,2,5,12};

SHA3_512::SHA3_512():pos(0),finalized(false){memset(state,0,sizeof(state));}
void SHA3_512::keccakf(){for(int r=0;r<24;r++){uint64_t bc[5];for(int i=0;i<5;i++)bc[i]=0;for(int i=0;i<5;i++)for(int j=0;j<5;j++)bc[i]^=state[i+5*j];for(int i=0;i<5;i++){uint64_t t=bc[(i+4)%5]^((bc[(i+1)%5]<<1)|(bc[(i+1)%5]>>63));for(int j=0;j<25;j+=5)state[j+i]^=t;}uint64_t t=state[1];int x=0,y=1;for(int t=0;t<24;t++){int p=keccakf_piln[t];uint64_t tmp=state[p];state[p]=((tmp<<keccakf_rotc[t])|(tmp>>(64-keccakf_rotc[t]));t=tmp;}for(int j=0;j<25;j+=5){uint64_t ts[5];for(int i=0;i<5;i++)ts[i]=state[j+i];for(int i=0;i<5;i++)state[j+i]^=(~ts[(i+1)%5])&ts[(i+2)%5];}state[0]^=keccakf_rndc[r];}
void SHA3_512::pad(){buffer[pos]=0x06;for(size_t i=pos+1;i<71;i++)buffer[i]=0;buffer[71]=0x80;uint64_t*p=(uint64_t*)buffer;for(size_t i=0;i<9;i++)state[i]^=p[i];keccakf();finalized=true;}
void SHA3_512::update(const void*d,size_t len){if(finalized)return;auto data=(const uint8_t*)d;while(len>0){size_t c=72-pos;if(c>len)c=len;memcpy(buffer+pos,data,c);pos+=c;data+=c;len-=c;if(pos>=72){uint64_t*p=(uint64_t*)buffer;for(size_t i=0;i<9;i++)state[i]^=p[i];keccakf();pos=0;}}}
uint8_t* SHA3_512::digest(uint8_t*out){if(!finalized)pad();for(int i=0;i<8;i++){uint64_t v=state[i];for(int b=0;b<8;b++)out[i*8+b]=(v>>(b*8))&0xff;}return out;}
void SHA3_512::hash(const void*in,size_t len,uint8_t*out){SHA3_512 h;h.update(in,len);h.digest(out);}
uint256 SHA3_512::hash256(const void*in,size_t len){uint8_t out[64];hash(in,len,out);uint256 r;memcpy(r.data,out,32);return r;}