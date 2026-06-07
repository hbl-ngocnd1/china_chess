#ifndef CC_PROTOCOL_H
#define CC_PROTOCOL_H
/* Wire protocol shared by client and server.
 *
 * A request is the pipe-delimited string produced by the client:
 *     "flag|username|pass|success|error|"
 * A response is a small binary message whose first byte (buff[0]) is an opcode. */

/* ---- network configuration ---- */
#define SERVER_IP        "127.0.0.1"
#define SERVER_PORT      5500
#define MSG_BUFFER_SIZE  1024
#define LISTEN_BACKLOG   10

/* ---- response opcodes (buff[0]) ---- */
#define MSG_MOVE       3    /* a move: client->server request / server->client result */
#define MSG_AUTH_FAIL  4    /* auth or signup rejected; buff[1] carries a reason code */
#define MSG_AUTH_OK    5    /* auth or signup accepted */
#define MSG_LOG_END  'Q'    /* marks the end of the streamed game-log */

/* ---- request flags (userinfo.flag, first field of the request) ---- */
#define FLAG_LOGIN   0
#define FLAG_SIGNUP  1
#define FLAG_PLAY    2

/* ---- auth reason codes (login result, sent in buff[1]) ---- */
#define AUTH_NO_ACCOUNT  (-1)  /* account does not exist */
#define AUTH_BAD_PASS      0   /* wrong password */
#define AUTH_OK            1   /* credentials valid */
#define SIGNUP_EXISTS      1   /* signup: account name already taken */

/* ---- credential field sizes ---- */
#define USERNAME_MAX 30
#define PASSWORD_MAX 16

/* Login/signup payload exchanged between client and server. */
struct userinfo {
    int  flag;                   /* request type: FLAG_* */
    char username[USERNAME_MAX];
    char pass[PASSWORD_MAX];
    int  success;                /* 0 = fail, 1 = ok, 2 = default/none */
    int  errornumber;            /* error code (see client) */
};

#endif
