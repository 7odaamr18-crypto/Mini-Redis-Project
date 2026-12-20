# MINI Command Reference

The server listens on TCP port **6380**. Commands are entered in the terminal client or sent by the Windows GUI.

| Command | Example | Description |
|---|---|---|
| `SET key value` | `SET user Mahmoud Amr` | Insert a key or replace its value. Values may contain spaces. |
| `GET key` | `GET user` | Read a value; returns `(nil)` when absent. |
| `DEL key` | `DEL user` | Delete a key; returns `1` if deleted, otherwise `0`. |
| `EXISTS key` | `EXISTS user` | Check whether a key exists. |
| `KEYS` | `KEYS` | List all stored keys. |
| `COUNT` | `COUNT` | Return the number of stored keys. |
| `PREFIX prefix` | `PREFIX us` | List keys beginning with the prefix (case-insensitive). |
| `FUZZY key` | `FUZZY usr` | Find the closest key using Levenshtein distance. |
| `SORT` | `SORT` | Sort keys alphabetically using Merge Sort. |
| `PING` | `PING` | Check the server response (`PONG`). |
| `HELP` | `HELP` | Show the available commands. |
| `QUIT` | `QUIT` | Close the terminal client connection. |

## Example Session

```text
> PING
PONG
> SET course Data Structures
OK
> GET course
Data Structures
> EXISTS course
1
> COUNT
1
> PREFIX cou
course
> FUZZY cour
Closest key: course (Levenshtein distance: 2)
> SORT
course
> DEL course
1
> QUIT
BYE
```

## Concurrency

The server creates a separate client thread for each accepted connection. Shared database operations are protected by a Windows mutex, so connected clients access the same in-memory database safely.

## Data Lifetime

All records are held in RAM. Stopping the server clears the database; no disk persistence is implemented.
