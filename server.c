/* Chinese-chess game server.
 *
 * One process per client (fork). Each connection handles login / signup /
 * play requests. During a game the server is the DARK (AI) side and the
 * client is the LIGHT (human) side; moves are relayed over a tiny binary
 * protocol (see protocol.h) and every game is logged to a per-user file. */
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <time.h>
#include "protocol.h"
#include "engine.h"
#include "auth.h"

static int  conn_sock;                 /* current client socket */
static char buff[MSG_BUFFER_SIZE];     /* shared request/response scratch buffer */

/* Reap terminated children. Async-signal-safe: NO printf() here (it is not
 * reentrant and racing it against the parent's stdio crashes the server). */
static void sig_chld(int signo)
{
    (void)signo;
    int saved_errno = errno;
    while (waitpid(-1, NULL, WNOHANG) > 0)
        ;
    errno = saved_errno;
}

/* Wait for the human's move. Returns 0 once a legal move is received (stored
 * in newmove), or -1 if the client disconnects. Rejected moves are answered
 * and we keep waiting. */
static int get_human_move(void)
{
    long int i;
    Gen();   /* refresh the legal-move list for the side to move */
    while (1) {
        int n = recv(conn_sock, buff, MSG_BUFFER_SIZE, 0);
        if (n <= 0) return -1;                 /* disconnected / error */
        if (buff[0] != MSG_MOVE) continue;
        if (n > MSG_BUFFER_SIZE - 1) n = MSG_BUFFER_SIZE - 1;
        buff[n] = '\0';

        int from = (int)buff[1];
        int dest = (int)buff[2];
        if (color[from] == side) {
            newmove.from = from; newmove.dest = dest;
            for (i = gen_begin[ply]; i < gen_end[ply]; i++)
                if (gen_dat[i].m.from == newmove.from && gen_dat[i].m.dest == newmove.dest)
                    return 0;
        }
        /* illegal move: tell the client and keep waiting */
        buff[0] = MSG_MOVE; buff[1] = 0; buff[2] = '\0';
        send(conn_sock, buff, MSG_BUFFER_SIZE, 0);
    }
}

/* Send a finished game's log file back to the client, then a terminator. */
static void stream_game_log(const char *username)
{
    FILE *log = fopen(username, "r");
    if (log != NULL) {
        while (fgets(buff, 81, log) != NULL)
            send(conn_sock, buff, MSG_BUFFER_SIZE, 0);
        fclose(log);
    }
    buff[0] = MSG_LOG_END; buff[1] = '\0';
    send(conn_sock, buff, MSG_BUFFER_SIZE, 0);
}

/* Send the AI's move to the client; returns 1 if the game is over. */
static int send_ai_move(FILE *log)
{
    ComputerThink();
    char *cfrom = square_label(newmove.from);
    char *cdest = square_label(newmove.dest);
    fprintf(log, "%s-%s\n", cfrom, cdest);
    free(cfrom); free(cdest);
    UpdateNewMove();

    buff[0] = MSG_MOVE;
    buff[1] = newmove.from;
    buff[2] = newmove.dest;
    buff[3] = human_lost();
    buff[4] = '\0';
    send(conn_sock, buff, MSG_BUFFER_SIZE, 0);
    return buff[3] == 1;
}

/* Apply and acknowledge the human's accepted move; returns 1 if game over. */
static int ack_human_move(FILE *log)
{
    char *cfrom = square_label(newmove.from);
    char *cdest = square_label(newmove.dest);
    fprintf(log, "%s-%s\t", cfrom, cdest);
    free(cfrom); free(cdest);
    UpdateNewMove();

    buff[0] = MSG_MOVE;
    buff[1] = 1;
    buff[2] = 0;
    buff[3] = human_won();
    buff[4] = '\0';
    send(conn_sock, buff, MSG_BUFFER_SIZE, 0);
    return buff[3] == 1;
}

/* Play one game against the logged-in client. `log` is the open per-user log. */
static void run_game(const char *username, FILE *log, struct sockaddr_in client)
{
    time_t now;
    side = DARK; xside = LIGHT;
    time(&now);
    fprintf(log, "IP address is: %s\n", inet_ntoa(client.sin_addr));
    fprintf(log, "time start :%s\n", asctime(localtime(&now)));
    InitGen();

    for (;;) {
        int over;
        if (side == computerside) {
            over = send_ai_move(log);
        } else {
            int humanMove = get_human_move();
            if (humanMove < 0) break;        /* client disconnected */
            if (humanMove != 0) continue;    /* (defensive; get_human_move only returns 0/-1) */
            over = ack_human_move(log);
        }
        if (over) break;
        side = xside; xside = 1 - xside;
    }

    time(&now);
    fprintf(log, "time end :%s\n", asctime(localtime(&now)));
    fclose(log);
    stream_game_log(username);
}

/* Parse "username|password|..." from the already-tokenized request into the
 * provided buffers. Returns 0 on success, -1 if a field is missing. */
static int parse_credentials(char *name, size_t name_sz, char *pass, size_t pass_sz)
{
    char *tok = strtok(NULL, "|");
    if (tok == NULL) return -1;
    snprintf(name, name_sz, "%s", tok);
    tok = strtok(NULL, "|");
    if (tok == NULL) return -1;
    snprintf(pass, pass_sz, "%s", tok);
    return 0;
}

static void send_auth(int opcode, int reason)
{
    buff[0] = opcode;
    buff[1] = reason;
    buff[2] = '\0';
    send(conn_sock, buff, MSG_BUFFER_SIZE, 0);
}

/* Handle a single connected client until it disconnects. */
static void handle_client(struct sockaddr_in client)
{
    char name[USERNAME_MAX];
    char pass[PASSWORD_MAX];
    FILE *session_log = NULL;   /* opened on successful login, used for play */
    int n;

    while ((n = recv(conn_sock, buff, MSG_BUFFER_SIZE, 0)) > 0) {
        if (n > MSG_BUFFER_SIZE - 1) n = MSG_BUFFER_SIZE - 1;
        buff[n] = '\0';

        char *tok = strtok(buff, "|");
        if (tok == NULL) continue;
        int flag = atoi(tok);

        switch (flag) {
        case FLAG_LOGIN: {
            printf("Dang nhap\n");
            if (parse_credentials(name, sizeof(name), pass, sizeof(pass)) != 0) break;
            int login = check_login(name, pass);
            if (login == AUTH_OK) {
                session_log = fopen(name, "w");
                if (session_log == NULL) { send_auth(MSG_AUTH_FAIL, login); break; }
                send_auth(MSG_AUTH_OK, 0);
            } else {
                send_auth(MSG_AUTH_FAIL, login);
            }
            break;
        }
        case FLAG_SIGNUP: {
            if (parse_credentials(name, sizeof(name), pass, sizeof(pass)) != 0) break;
            if (register_account(name, pass) == 0)
                send_auth(MSG_AUTH_OK, 0);
            else
                send_auth(MSG_AUTH_FAIL, SIGNUP_EXISTS);
            break;
        }
        case FLAG_PLAY:
            if (session_log == NULL) break;   /* must log in first */
            run_game(name, session_log, client);
            session_log = NULL;               /* run_game closed it */
            break;
        default:
            break;
        }
    }
    if (session_log != NULL) fclose(session_log);
}

int main(void)
{
    int listen_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (listen_sock == -1) { printf("khong tao duoc socket\n"); return 1; }
    printf("Tao socket thanh cong\n");

    struct sockaddr_in server_address;
    server_address.sin_family = AF_INET;
    inet_aton(SERVER_IP, &server_address.sin_addr);
    server_address.sin_port = htons(SERVER_PORT);

    if (bind(listen_sock, (struct sockaddr *)&server_address, sizeof(server_address)) < 0) {
        printf("bind failed.\n"); return 1;
    }
    printf("bind done\n");
    if (listen(listen_sock, LISTEN_BACKLOG) == -1) { printf("error"); return 1; }
    printf("waiting connect ...\n");

    signal(SIGCHLD, sig_chld);

    for (;;) {
        struct sockaddr_in client_address;
        socklen_t client_len = sizeof(client_address);
        conn_sock = accept(listen_sock, (struct sockaddr *)&client_address, &client_len);
        if (conn_sock == -1) {
            if (errno == EINTR) continue;     /* interrupted by SIGCHLD; keep serving */
            printf("error connect\n");
            return 1;
        }
        printf("Accept new connection\n");

        if (fork() == 0) {
            close(listen_sock);
            handle_client(client_address);
            close(conn_sock);
            exit(0);
        }
        close(conn_sock);
    }
    return 0;
}
