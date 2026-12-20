# MINI - In-Memory Key-Value Database

MINI is a Redis-inspired in-memory key-value database written in C for Windows. This repository follows the original project structure and features from the supplied ZIP archive.

## Features

- In-memory key-value storage using a hash table with **101 buckets**.
- DJB2 hash function and separate chaining with linked lists.
- TCP server and terminal client over Winsock on port **6380**.
- A dedicated client thread for each connected client using `_beginthreadex`.
- A Windows mutex protects shared database operations.
- Native Windows GUI client with buttons for the database commands.
- Prefix search (case-insensitive).
- Fuzzy key search using Levenshtein distance.
- Alphabetical key sorting using Merge Sort.

## Supported Commands

| Command | Description |
|---|---|
| `SET key value` | Insert a key or update its value. |
| `GET key` | Retrieve a value. |
| `DEL key` | Delete a key. |
| `EXISTS key` | Check whether a key exists. |
| `KEYS` | List stored keys. |
| `COUNT` | Return the number of stored keys. |
| `PREFIX prefix` | Find keys beginning with a prefix. |
| `FUZZY key` | Find the closest key using Levenshtein distance. |
| `SORT` | Sort keys alphabetically using Merge Sort. |
| `PING` | Check the server connection. |
| `HELP` | Display available commands. |
| `QUIT` | Close the terminal client connection. |

Commands are documented in [docs/COMMANDS.md](docs/COMMANDS.md).

## Requirements

- Windows
- MinGW-w64 GCC (or a compatible Windows C compiler)
- Winsock 2 (included with Windows)

## Build and Run

The easiest way is to open a terminal in the project folder and run:

```bat
scripts\build_windows.bat
```

To build the two programs manually:

```bat
gcc src\main.c -o mini.exe -Wall -Wextra -lws2_32
gcc src\gui.c -o mini_gui.exe -Wall -Wextra -lws2_32 -mwindows
```

Start the server:

```bat
mini.exe server
```

Then start the GUI:

```bat
mini_gui.exe
```

You can also run `mini.exe` without arguments to use its terminal menu and select the server or terminal client.

The GUI connects to `127.0.0.1:6380`. Keep the server window running while using either client.

## Project Structure

```text
Mini-Redis-Project/
|-- src/
|   |-- main.c       # Database, TCP server/client, commands and algorithms
|   |-- gui.c        # Native Windows GUI client
|-- docs/
|   |-- COMMANDS.md
|-- scripts/
|   |-- build_windows.bat
|-- .github/
|   |-- workflows/
|       |-- build.yml
|-- README.md
|-- LICENSE
```

## Algorithms and Data Structures

1. **DJB2 Hashing** maps each key to one of the 101 hash-table buckets.
2. **Separate Chaining** stores colliding entries in linked lists.
3. **Linked-List Search** traverses the selected bucket to find a key.
4. **Prefix Search** scans stored keys and compares the requested prefix without case sensitivity.
5. **Levenshtein Distance** uses dynamic programming to identify the closest stored key.
6. **Merge Sort** sorts a copied list of keys alphabetically.

## Notes

The database is stored in RAM and is cleared when the server process stops. This is an educational project, not a production Redis replacement. It does not implement persistence, authentication, TLS, or Redis protocol compatibility.
