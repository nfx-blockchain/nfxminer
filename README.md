# NFX SHA3-512 Miner

Standalone miner for NFXBlockChain using SHA3-512 (Keccak-512) algorithm.

## Features

- Compatible with NFXBlockChain PoW consensus
- SHA3-512 (Keccak-512) hashing algorithm
- Multi-threaded mining
- RPC interface support
- Cross-platform (Linux/Windows)

## Building

### Linux
```bash
# Debian/Ubuntu
sudo apt install build-essential libcurl4-openssl-dev

# RHEL/CentOS/Fedora
sudo dnf install gcc-c++ make libcurl-devel
```

```bash
make -f Makefile.unix
```

### Windows (cross-compile from Linux)
```bash
sudo apt install gcc-mingw-w64 g++-mingw-w64 make
make -f Makefile.win CC=x86_64-w64-mingw32-g++ clean all
```

### Windows (native MinGW)
```bash
make -f Makefile.win
```

## Usage

```bash
./nfxminer -o http://127.0.0.1:27444 -u user -p pass -t 4
```

### Options
- `-o URL`    RPC URL (default: http://127.0.0.1:27444)
- `-u USER`   RPC username
- `-p PASS`   RPC password
- `-t NUM`    Threads (default: 1)
- `-bits HEX` Target bits (default: 0x1f00ffff)

## Network Ports

| Network | RPC Port |
|---------|----------|
| Mainnet | 28444    |
| Testnet | 27444    |

## License

MIT License - see LICENSE file