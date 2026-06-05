/* Integration test for fockingServer.
 * Verifies the bounded-copy fixes: an oversized username used to overflow
 * name[30] via strcpy and crash the server. Now it must be handled safely
 * and the server must stay alive to serve subsequent requests.
 *
 * Protocol (see convertUserinfoToString): "flag|username|pass|success|error|"
 *   flag 0 = login, flag 1 = signup
 * Reply: buff[0]==5 success; buff[0]==4 fail (buff[1]=code).
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

static int fails = 0;

static int connect_server(void){
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    struct sockaddr_in a;
    a.sin_family = AF_INET;
    a.sin_port = htons(5500);
    inet_aton("127.0.0.1", &a.sin_addr);
    if (connect(fd, (struct sockaddr *)&a, sizeof(a)) < 0) { close(fd); return -1; }
    return fd;
}

/* Send one request, return reply code in buff[0] (or -99 on I/O failure). */
static int request(int flag, const char *user, const char *pass, signed char *code1){
    char msg[2048];
    char reply[1024];
    int fd = connect_server();
    if (fd < 0) return -99;
    snprintf(msg, sizeof(msg), "%d|%s|%s|2|0|", flag, user, pass);
    send(fd, msg, 1024, 0);
    int n = recv(fd, reply, 1024, 0);
    close(fd);
    if (n <= 0) return -99;
    if (code1) *code1 = (signed char)reply[1];
    return (unsigned char)reply[0];
}

static void check(const char *name, int got, int want){
    if (got == want) {
        printf("  PASS: %s (got %d)\n", name, got);
    } else {
        printf("  FAIL: %s (got %d, want %d)\n", name, got, want);
        fails++;
    }
}

int main(void){
    printf("== server integration tests ==\n");

    /* 1. signup a fresh account */
    check("signup new account -> 5", request(1, "tester_ci", "secretpw", NULL), 5);

    /* 2. login with correct credentials */
    check("login correct -> 5", request(0, "tester_ci", "secretpw", NULL), 5);

    /* 3. login with wrong password -> 4 (code 0) */
    signed char c = 99;
    check("login wrong pass -> 4", request(0, "tester_ci", "wrongpw", &c), 4);
    check("  wrong-pass code -> 0", c, 0);

    /* 4. login non-existent account -> 4 (code -1) */
    check("login unknown -> 4", request(0, "nobody_here", "x", &c), 4);

    /* 5. OVERFLOW ATTACK: 900-char username. Pre-fix this smashed name[30]
     *    via strcpy and crashed the child. Must be handled gracefully. */
    char huge[901];
    memset(huge, 'A', 900); huge[900] = '\0';
    int r = request(0, huge, "x", NULL);
    check("oversized username handled (no crash, reply received)", r >= 0 ? 1 : 0, 1);

    /* 6. SERVER STILL ALIVE after the attack: a normal request still works. */
    check("server alive after attack -> login still 5", request(0, "tester_ci", "secretpw", NULL), 5);

    printf("== %s ==\n", fails == 0 ? "ALL TESTS PASSED" : "SOME TESTS FAILED");
    return fails == 0 ? 0 : 1;
}
