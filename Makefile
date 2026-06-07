# China Chess (Xiangqi) over sockets
CC      = gcc
CFLAGS  = -Wall
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-2.0 2>/dev/null)
GTK_LIBS   = $(shell pkg-config --libs   gtk+-2.0 2>/dev/null)

SERVER_SRC = server.c engine.c auth.c sha256.c
SERVER_HDR = protocol.h engine.h auth.h sha256.h
CLIENT_SRC = client.c board.c
CLIENT_HDR = protocol.h board.h

.PHONY: all server client test clean

all: server

# Server has no GUI dependency and builds anywhere.
server: $(SERVER_SRC) $(SERVER_HDR)
	@mkdir -p bin
	$(CC) $(CFLAGS) -o bin/server $(SERVER_SRC)

# Client needs GTK2 (libgtk2.0-dev). Skipped automatically if GTK is absent.
client: $(CLIENT_SRC) $(CLIENT_HDR)
	@if pkg-config --exists gtk+-2.0; then \
		mkdir -p bin; \
		$(CC) $(GTK_CFLAGS) -o bin/client $(CLIENT_SRC) $(GTK_LIBS); \
	else \
		echo "GTK2 not found (install libgtk2.0-dev) -- skipping client build"; \
	fi

test:
	@sh tests/run_tests.sh

clean:
	rm -rf bin
