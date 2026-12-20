# Command reference

Commands are case-insensitive. Keys cannot contain whitespace. Values may contain spaces.

| Command | Example | Description |
|---|---|---|
| `PING` | `PING` | Check that the server responds (`PONG`). |
| `SET key value` | `SET user Mahmoud Amr` | Insert a key or replace its value. |
| `GET key` | `GET user` | Read a value; returns `(nil)` when absent. |
| `DEL key` | `DEL user` | Delete a key; returns `1` if deleted, otherwise `0`. |
| `EXISTS key` | `EXISTS user` | Test whether a key exists. |
| `COUNT` | `COUNT` | Return the number of stored keys. |
| `KEYS` | `KEYS` | List all keys. |
| `PREFIX text` | `PREFIX us` | List keys beginning with a prefix. |
| `HELP` | `HELP` | Show a short command summary. |
| `QUIT` | `QUIT` | Close the client connection. |

## Example session

```text
mini> PING
PONG
mini> SET course Data Structures
OK
mini> GET course
Data Structures
mini> EXISTS course
1
mini> COUNT
1
mini> PREFIX cou
course
mini> DEL course
1
mini> QUIT
BYE
```

The database is in-memory and shared by clients connected to the same server process. The current server handles clients sequentially.
