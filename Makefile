# Linux Makefile for NFX SHA3-512 Miner

CC = g++
CFLAGS = -O3 -march=native -std=c++11
LDFLAGS = -lcurl -lpthread

TARGET = nfxminer

all: $(TARGET)

$(TARGET): sha3.cpp nfxminer.cpp
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

clean:
	rm -f $(TARGET)

install: $(TARGET)
	cp $(TARGET) /usr/local/bin/

.PHONY: all clean install