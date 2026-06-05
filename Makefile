# China Chess (Xiangqi) over sockets
CC      = gcc
CFLAGS  = -Wall
GTK_CFLAGS = $(shell pkg-config --cflags gtk+-2.0 2>/dev/null)
GTK_LIBS   = $(shell pkg-config --libs   gtk+-2.0 2>/dev/null)

.PHONY: all server client test clean

all: server

# Server has no GUI dependency and builds anywhere.
server: fockingServer.c defs10.h user.h
	@mkdir -p bin
	$(CC) $(CFLAGS) -o bin/server fockingServer.c

# Client needs GTK2 (libgtk2.0-dev). Skipped automatically if GTK is absent.
client: client.c wiget.c wiget.h
	@if pkg-config --exists gtk+-2.0; then \
		mkdir -p bin; \
		$(CC) $(GTK_CFLAGS) -o bin/client client.c $(GTK_LIBS); \
	else \
		echo "GTK2 not found (install libgtk2.0-dev) -- skipping client build"; \
	fi

test:
	@sh tests/run_tests.sh

clean:
	rm -rf bin
