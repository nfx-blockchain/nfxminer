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

### Solo mining (local node)
```bash
./nfxminer -o http://127.0.0.1:27444 -u user -p pass -a NFX_ADDRESS -t 4
```

### Remote mining (VPS)
```bash
./nfxminer -o http://IP_DA_VPS:28444 -u rpcuser -p rpcpass -a NFX_ADDRESS -t 4
```

### Options
- `-o URL`    RPC URL (default: http://127.0.0.1:27444) — use IP da VPS para minerar remotamente
- `-u USER`   RPC username
- `-p PASS`   RPC password
- `-a ADDR`   Miner NFX address (coinbase)
- `-t NUM`    Threads (default: 1)
- `-bits HEX` Target bits (default: 0x1f00ffff)

## Network Ports

| Network | RPC Port |
|---------|----------|
| Mainnet | 28444    |
| Testnet | 27444    |

## Remote Mining

Point the miner to any NFX node with RPC enabled:

```bash
./nfxminer -o http://192.168.1.100:28444 -u rpcuser -p rpcpass -a SEU_ENDEREÇO_NFX -t 8
```

Make sure the VPS has `rpcallowip` configured in `nfx.conf` and the RPC port is open.

## License

MIT License - see LICENSE file