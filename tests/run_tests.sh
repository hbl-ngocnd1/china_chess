#!/bin/sh
# Build and run the test suites for the china-chess project.
# - Server integration tests: start the real server, exercise the protocol,
#   including an oversized-username overflow attack, and verify it survives.
# - Client unit tests: compile the real client.c (GTK stubbed) and test the
#   buffer-safety of convertUserinfoToString().
set -e

ROOT=$(cd "$(dirname "$0")/.." && pwd)
CC=${CC:-gcc}
PORT=5500
WORK=$(mktemp -d)
trap 'kill -9 "$SRV" 2>/dev/null; rm -rf "$WORK"' EXIT

echo ">> building server"
"$CC" -Wall -o "$WORK/server" "$ROOT/fockingServer.c"

echo ">> building tests"
"$CC" -Wall -o "$WORK/test_server" "$ROOT/tests/test_server.c"
"$CC" -Wall -I"$ROOT/tests/stub" -o "$WORK/test_client" "$ROOT/tests/test_client.c"
"$CC" -Wall -o "$WORK/test_sha256" "$ROOT/tests/test_sha256.c"

echo ">> running sha256 unit tests"
"$WORK/test_sha256"; SHA_RC=$?

# free the port if a previous run left something behind
PIDS=$(lsof -nP -iTCP:$PORT -sTCP:LISTEN -t 2>/dev/null || true)
[ -n "$PIDS" ] && kill -9 $PIDS 2>/dev/null || true
sleep 1

echo ">> starting server"
printf 'existing\t1234567\n' > "$WORK/data.txt"
( cd "$WORK" && ./server >server.log 2>&1 ) &
SRV=$!
sleep 1

echo ">> running server integration tests"
( cd "$WORK" && ./test_server ); SRV_RC=$?

echo ">> running client unit tests"
"$WORK/test_client"; CLI_RC=$?

echo ">> verifying password is stored hashed, not plaintext"
HASH_RC=0
LINE=$(grep '^tester_ci	' "$WORK/data.txt" || true)
if echo "$LINE" | grep -q 'secretpw'; then
	echo "  FAIL: plaintext password found on disk: $LINE"; HASH_RC=1
elif echo "$LINE" | grep -Eq '	[0-9a-f]{16}\$[0-9a-f]{64}$'; then
	echo "  PASS: stored as salt\$sha256 ($LINE)"
else
	echo "  FAIL: unexpected stored format: $LINE"; HASH_RC=1
fi

if [ "$SHA_RC" -eq 0 ] && [ "$SRV_RC" -eq 0 ] && [ "$CLI_RC" -eq 0 ] && [ "$HASH_RC" -eq 0 ]; then
	echo ">> ALL SUITES PASSED"
	exit 0
fi
echo ">> FAILURES (sha256=$SHA_RC server=$SRV_RC client=$CLI_RC hash=$HASH_RC)"
exit 1
