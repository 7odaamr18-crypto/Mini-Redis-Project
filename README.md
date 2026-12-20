# Mini Redis Project

A lightweight Redis-inspired key-value store written in C. It demonstrates hash tables, linked-list collision handling, TCP client/server communication, command parsing, and basic data operations.

## Features
- Hash-table storage with separate chaining
- TCP server and interactive client
- Commands: `SET`, `GET`, `DEL`, `EXISTS`, `COUNT`, `KEYS`, `PREFIX`, `PING`, `HELP`, `QUIT`
- Input validation and bounded buffers
- Portable socket layer for Windows (Winsock) and Linux/macOS (BSD sockets)

## Build

### Windows (MinGW-w64)
```bash
gcc -std=c11 -Wall -Wextra -O2 src/mini_redis.c -o mini-redis.exe -lws2_32
```

### Linux / macOS
```bash
gcc -std=c11 -Wall -Wextra -O2 src/mini_redis.c -o mini-redis
```

## Run

Start the server in one terminal:
```bash
./mini-redis server
``
On Windows:
```powershell
.\mini-redis.exe server
``

Connect from another terminal:
```bash
./mini-redis client
``
Then enter commands, for example:
```text
SET language C
GET language
EXISTS language
COUNT
KEYS
PREFIX lang
DEL language
QUIT
``

The server listens on TCP port **6380** by default. Set the `MINI_REDIS_PORT` environment variable to use another port.

## Project structure
- `src/mini_redis.c` — server, client, hash table, and command handling
- `scripts/build_windows.bat` — Windows build helper
- `.github/workflows/build.yml` — continuous build check
- `docs/COMMANDS.md` — command reference

## Notes
This is an educational in-memory database. Data is held in RAM and is cleared when the server stops. It is not a production Redis replacement and does not implement persistence, authentication, TLS, or Redis protocol compatibility.

## License
MIT — see [LICENSE](LICENSE).
