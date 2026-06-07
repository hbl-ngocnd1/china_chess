# LTMang — Chinese Chess (Xiangqi) over sockets

A networked Xiangqi game: a GTK2 desktop client plays against a forking TCP
server whose alpha-beta engine is the opponent. Accounts are stored server-side
with salted SHA-256 password hashing.

## Layout

| File | Responsibility |
|------|----------------|
| `protocol.h` | Wire protocol shared by client & server (opcodes, flags, config, `userinfo`) |
| `engine.c/.h` | Move generation + alpha-beta search (server-side) |
| `auth.c/.h` | User credential store with salted SHA-256 (`data.txt`) |
| `sha256.c/.h` | Self-contained SHA-256 (no external crypto dependency) |
| `server.c` | Forking TCP server: login / signup / play dispatch |
| `client.c` | GTK2 client: dialogs, board, move exchange |
| `board.c/.h` | Board geometry and GTK rendering for the client |
| `tests/` | Build/run scripts and unit + integration tests |

## Build

Install GTK2 (client only):

```
sudo apt-get install build-essential libgtk2.0-dev
```

Then:

```
make server     # builds bin/server (no GUI dependency)
make client     # builds bin/client (needs GTK2; auto-skips if absent)
make test       # builds and runs the full test suite
```

## Run

```
./bin/server    # listens on 127.0.0.1:5500
./bin/client    # connect, sign up / log in, then "Vao choi" to play
```
