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
#include "defs10.h"
#include <time.h>
#include <fcntl.h>
#include "user.h"
#include "sha256.c"

/* Generate a random 16-hex-char salt (NUL-terminated, 17 bytes). */
static void gen_salt(char out[17]){
    unsigned char raw[8];
    int got = 0, fd = open("/dev/urandom", O_RDONLY);
    if (fd >= 0){ got = (read(fd, raw, sizeof(raw)) == (ssize_t)sizeof(raw)); close(fd); }
    if (!got){ /* fallback: still varies per process/time */
        unsigned long seed = (unsigned long)time(NULL) ^ ((unsigned long)getpid() << 16);
        for (int i = 0; i < 8; i++){ raw[i] = (unsigned char)(seed & 0xff); seed = seed * 1103515245UL + 12345UL; }
    }
    static const char hx[] = "0123456789abcdef";
    for (int i = 0; i < 8; i++){ out[i*2] = hx[raw[i] >> 4]; out[i*2+1] = hx[raw[i] & 0xf]; }
    out[16] = '\0';
}

/* Compute hex SHA-256 of salt||password into out (65 bytes). */
static void hash_password(const char *salt, const char *pass, char out[65]){
    char buf[128];
    int n = snprintf(buf, sizeof(buf), "%s%s", salt, pass);
    if (n < 0) n = 0; else if (n > (int)sizeof(buf)) n = (int)sizeof(buf);
    sha256_hex(buf, (size_t)n, out);
}
int conn_sock;
char buff[1024];
char Recolor[BOARD_SIZE]= {
        0, 0, 0, 0, 0, 0, 0, 0, 0,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        7, 0, 7, 7, 7, 7, 7, 0, 7,
        0, 7, 0, 7, 0, 7, 0, 7, 0,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        1, 7, 1, 7, 1, 7, 1, 7, 1,
        7, 1, 7, 7, 7, 7, 7, 1, 7,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        1, 1, 1, 1, 1, 1, 1, 1, 1
};
char Repiece[BOARD_SIZE]= {
        5, 3, 2, 1, 6, 1, 2, 3, 5,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        7, 4, 7, 7, 7, 7, 7, 4, 7,
        0, 7, 0, 7, 0, 7, 0, 7, 0,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        0, 7, 0, 7, 0, 7, 0, 7, 0,
        7, 4, 7, 7, 7, 7, 7, 4, 7,
        7, 7, 7, 7, 7, 7, 7, 7, 7,
        5, 3, 2, 1, 6, 1, 2, 3, 5
};
char color[BOARD_SIZE];
char piece[BOARD_SIZE];

unsigned long   nodecount, brandtotal = 0, gencount = 0;
char    ply, side, xside, computerside=0;
move    newmove;
gen_rec gen_dat[MOVE_STACK];
short   gen_begin[HIST_STACK], gen_end[HIST_STACK];
hist_rec hist_dat[HIST_STACK];
short   hdp;
void Gen(void);
 
short GetHumanMove(int from,int t){
    int revedBytes;
    static short x = 4, y = 5;
    long int i;
    int count = 0;
    short ch,selecting = 0;
    Gen();       /* for check legal move only */
    while(1){
    //nhan du lieu tu client
    revedBytes = recv(conn_sock,buff,1024,0);
    if(revedBytes <= 0) return -1; /* client disconnected or error */
    if(buff[0] == 3){
    if(revedBytes > 1023) revedBytes = 1023;
    buff[revedBytes] = '\0';
    from = (int)buff[1];
    t = (int)buff[2];
    if(color[from]==side){
                newmove.from = from; newmove.dest = t;
                for (i=gen_begin[ply]; i<gen_end[ply]; i++)
                if (gen_dat[i].m.from==newmove.from && gen_dat[i].m.dest==newmove.dest) return 0;
            }
        buff[0] = 3;
        buff[1] = 0;
        buff[2] = '\0';
        send(conn_sock,buff,1024,0);//tra ve loi
        }
    }
}

int findAcc(char name[30]){
    FILE *f;
    char filename[] = "data.txt";
    f=fopen(filename,"r");
    if(f == NULL) return 0;
    char buf[256];
    char str[30];
    char *token;
    while (fgets(buf,sizeof(buf),f) != NULL ){
    buf[strcspn(buf,"\r\n")] = '\0'; // eat the newline fgets() stores
    token=strtok(buf,"\t");
    if(token == NULL) continue;
    snprintf(str,sizeof(str),"%s",token);
    printf("%s-%s\n",name,str);
    if((strcmp(name,str))==0){
        fclose(f);
        return 1;
        }
  }
  fclose(f);
  return 0;
}
int checklogin(char name[30],char pass[30]){
    FILE *f;
    char filename[] = "data.txt";
    f=fopen(filename,"r");
    if(f == NULL) return -1;
    char buf[256];
    char str[30];
    char password[30];
    char *token;
    while (fgets(buf,sizeof(buf),f) != NULL ){
    buf[strcspn(buf,"\r\n")] = '\0'; // eat the newline fgets() stores
    token=strtok(buf,"\t");
    if(token == NULL) continue;
    snprintf(str,sizeof(str),"%s",token);
    if((strcmp(name,str))==0){
        token = strtok(NULL,"\n");
        if(token == NULL){ fclose(f); return 0; }
        fclose(f);
        /* Stored field is "salt$hash"; legacy entries are plaintext. */
        char *sep = strchr(token,'$');
        if(sep != NULL){
            char salt[17], calc[65];
            *sep = '\0';
            snprintf(salt,sizeof(salt),"%s",token);
            hash_password(salt,pass,calc);
            return (strcmp(calc,sep+1)==0) ? 1 : 0;
        }
        /* legacy plaintext fallback */
        snprintf(password,sizeof(password),"%s",token);
        return (strcmp(password,pass)==0) ? 1 : 0;
        }
  }
  fclose(f);
  return -1;
}
short offset[7][8] =
        {{-1, 1,13, 0, 0, 0, 0, 0},     /* PAWN {for DARK side} */
        {-12,-14,12,14,0,0,0,0},        /* BISHOP */
        {-28,-24,24,28, 0, 0, 0, 0 },   /* ELEPHAN */
        {-11,-15,-25,-27,11,15,25,27},  /* KNIGHT */
        {-1, 1,-13,13, 0, 0, 0, 0},     /* CANNON */
        {-1, 1,-13,13, 0, 0, 0, 0},     /* ROOK */
        {-1, 1,-13,13, 0, 0, 0, 0}};    /* KING */
 
short mailbox182[182] =
        {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1, 0, 1, 2, 3, 4, 5, 6, 7, 8,-1,-1,
        -1,-1, 9,10,11,12,13,14,15,16,17,-1,-1,
        -1,-1,18,19,20,21,22,23,24,25,26,-1,-1,
        -1,-1,27,28,29,30,31,32,33,34,35,-1,-1,
        -1,-1,36,37,38,39,40,41,42,43,44,-1,-1,
        -1,-1,45,46,47,48,49,50,51,52,53,-1,-1,
        -1,-1,54,55,56,57,58,59,60,61,62,-1,-1,
        -1,-1,63,64,65,66,67,68,69,70,71,-1,-1,
        -1,-1,72,73,74,75,76,77,78,79,80,-1,-1,
        -1,-1,81,82,83,84,85,86,87,88,89,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};
 
short mailbox90[90] =
        {28, 29, 30, 31, 32, 33, 34, 35, 36,
         41, 42, 43, 44, 45, 46, 47, 48, 49,
         54, 55, 56, 57, 58, 59, 60, 61, 62,
         67, 68, 69, 70, 71, 72, 73, 74, 75,
         80, 81, 82, 83, 84, 85, 86, 87, 88,
         93, 94, 95, 96, 97, 98, 99,100,101,
        106, 107,108,109,110,111,112,113,114,
        119, 120,121,122,123,124,125,126,127,
        132, 133,134,135,136,137,138,139,140,
        145, 146,147,148,149,150,151,152,153};
 
short legalposition[90] =
        {1, 1, 5, 3, 3, 3, 5, 1, 1,
        1, 1, 1, 3, 3, 3, 1, 1, 1,
        5, 1, 1, 3, 7, 3, 1, 1, 5,
        1, 1, 1, 1, 1, 1, 1, 1, 1,
        9, 1,13, 1, 9, 1,13, 1, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9};
 
short maskpiece[7] = {8, 2, 4, 1, 1, 1, 2},
    knightcheck[8] = {1,-1,-9,-9,-1,1,9,9},
    elephancheck[8] = {-10,-8,8,10,0,0,0,0},
    kingpalace[9] = {3,4,5,12,13,14,21,22,23},
    kingclient[9] = {66,67,68,75,76,77,84,85,86};
 
 
void InitGen(void)
{
    int i;
    for (i = 0; i < 90; i++)
    {
        color[i] = Recolor[i];
        piece[i] = Repiece[i];
        /* code */
    }
    gen_begin[0] = 0; ply = 0; hdp = 0;
}
//Kiem tra doi mat tuong
short KingFace(short from, short dest)
{
    short i, k, t, r = 0;
    i = from % SIZE_X;
    if (i>=3 && i<=5 && piece[dest]!=KING) {
        t = piece[dest]; piece[dest] = piece[from]; piece[from] = EMPTY;
        i = 0;
        for (k=kingpalace[i]; piece[k]!=KING; k++) ;
        for (k += SIZE_X; k<BOARD_SIZE && piece[k]==EMPTY; k += SIZE_X);
        if (piece[k]==KING) r = 1;
        piece[from] = piece[dest]; piece[dest] = t;
    }
    return r;
}

void Gen_push(short from, short dest)
{
    if (!KingFace(from, dest)) {
        gen_dat[gen_end[ply]].m.from = from;
        gen_dat[gen_end[ply]].m.dest = dest;
        gen_end[ply]++;
    }
}

void Gen(void)
{
    short i, j, k, n, p, x, y, t, fcannon;
    gen_end[ply] = gen_begin[ply];
    for(i=0; i < BOARD_SIZE; i++)
        if (color[i]==side) {
            p = piece[i];
            for(j=0; j<8; j++) {
                if (!offset[p][j]) break;
                x = mailbox90[i]; fcannon = 0;
                if (p==ROOK || p==CANNON) n = 9; else n = 1;
                for (k=0; k<n; k++) {
                    if (p==PAWN && side==LIGHT) x -= offset[p][j]; else x += offset[p][j];
 
                    y = mailbox182[x];
                    if (side == DARK) t = y; else t = 89-y;
                    if (y==-1 || (legalposition[t] & maskpiece[p])==0) break;
                    if (!fcannon) {
                        if (color[y]!=side)
                            switch (p) {
                            case KNIGHT: if (color[i+knightcheck[j]]==EMPTY) Gen_push(i, y); break;
                            case ELEPHAN:if (color[i+elephancheck[j]]==EMPTY) Gen_push(i, y); break;
                            case CANNON: if (color[y]==EMPTY) Gen_push(i, y); break;
                            default: Gen_push(i, y);
                            }
                        if (color[y]!=EMPTY) { if (p==CANNON) fcannon++; else break; }
                    }
                    else {  /* CANNON switch */
                        if (color[y] != EMPTY) {
                            if (color[y]==xside) Gen_push(i, y);
                            break;
                        }
                    }
                } /* for k */
            } /* for j */
    }
 
    gen_end[ply+1] = gen_end[ply]; gen_begin[ply+1] = gen_end[ply];
    brandtotal += gen_end[ply] - gen_begin[ply]; gencount++;
}
short MakeMove(move m)
{
    short from, dest, p;
    nodecount++;
    from = m.from; dest = m.dest;
    hist_dat[hdp].m = m; hist_dat[hdp].capture = p = piece[dest];
    piece[dest] = piece[from]; piece[from] = EMPTY;
    color[dest] = color[from]; color[from] = EMPTY;
    hdp++; ply++; side = xside; xside = 1-xside;
    return p == KING;
}
 
 
void UnMakeMove(void)
{
    short from, dest;
    hdp--; ply--; side = xside; xside = 1-xside;
    from = hist_dat[hdp].m.from; dest = hist_dat[hdp].m.dest;
    piece[from] = piece[dest]; color[from] = color[dest];
    piece[dest] = hist_dat[hdp].capture;
    if (piece[dest] == EMPTY) color[dest] = EMPTY; else color[dest] = xside;
}
 
 
short UpdateNewMove(void)
{
    short from, dest, p;
    from = newmove.from; dest = newmove.dest; p = piece[dest];
    piece[dest] = piece[from]; piece[from] = EMPTY;
    color[dest] = color[from]; color[from] = EMPTY;
    return p == KING;
}
 
 
/***** EVALUATE *****/
short Eval(void)
{
    static short piecevalue[7] = {10, 20, 20, 40, 45, 90, 1000};
    short   i, s = 0;
    for (i=0; i<BOARD_SIZE; i++)
        if (color[i]==side) s += piecevalue[piece[i]];
        else if (color[i]==xside) s -= piecevalue[piece[i]];
    return s;
}

short AlphaBeta(short alpha, short beta, short depth)
{
    short i, value, best;
    if (!depth) return Eval();
    Gen();
    best = -INFINITY;
    for (i=gen_begin[ply]; i<gen_end[ply] && best<beta; i++) {
        if (best > alpha) alpha = best;
        if (MakeMove(gen_dat[i].m)) value = 1000-ply;
        else value = -AlphaBeta(-beta, -alpha, depth-1);
        UnMakeMove();
        if (value > best) {
            best = value; if (!ply) newmove = gen_dat[i].m;
        }
    }
 	
    return best;
}
void ComputerThink(void)
{
    short best;
    nodecount = 0;
    best = AlphaBeta(-INFINITY, INFINITY, MAX_PLY);
    //printf("%ld\n",nodecount);
}

void sig_chld(int signo){
    /* Reap all terminated children. Keep this async-signal-safe:
     * do NOT call printf() here (it is not reentrant and races with the
     * parent's own stdio, which corrupts state and crashes the server). */
    (void)signo;
    int saved_errno = errno;
    while(waitpid(-1, NULL, WNOHANG) > 0)
        ;
    errno = saved_errno;
}
int check_thang(){
    int k;
    int i=0;
    for (i=0;i<9;i++){
        k = kingpalace[i];
        if(piece[k]==KING) return 0;
    }
    return 1;
}
int check_thua(){
    int k;
    int i=0;
    for (i=0;i<9;i++){
        k = kingclient[i];
        if(piece[k]==KING) return 0;
    }
    return 1;
}
char *indexChar(int i) //Tu xy xac dinh diem
{
    int temp;
    int j;
    char *nuoc;
    nuoc = (char*) malloc (4);
    temp = i%9;
    j = (i-temp)/9;
    j = 65 + j;
    switch(piece[i]){
        case KING : nuoc[0] = 'T';break;
        case PAWN : nuoc[0] = 't';break;
        case BISHOP : nuoc[0] = 'S';break;
        case ELEPHAN : nuoc[0] = 'V';break;
        case KNIGHT : nuoc[0] = 'M';break;
        case CANNON : nuoc[0] = 'P';break;
        case ROOK : nuoc[0] = 'X';break;
        default:
        nuoc[0]='Z';
        break;
    }
    nuoc[1] = j;
    nuoc[2] = temp+48;
    nuoc[3] = '\0';
    return nuoc;
}
int main(){
int listen_sock;
int server_len;
socklen_t client_len;
struct sockaddr_in server_address;
struct sockaddr_in client_address;

listen_sock = socket(AF_INET, SOCK_STREAM, 0);
if (listen_sock == -1)
 {
    printf("khong tao duoc socket\n");
    return 0;
 }
 printf("Tao socket thanh cong\n");

server_address.sin_family = AF_INET;
inet_aton("127.0.0.1",&server_address.sin_addr);
server_address.sin_port = htons(5500);
server_len = sizeof(server_address);

if(bind(listen_sock, (struct sockaddr *)&server_address,server_len)<0)
{
	printf("bind failed.\n");
    return 0;
}
printf("bind done\n");
int check = listen(listen_sock, 10);
if (check == -1)
 {
 printf("error");
 return 0;
 }
printf("waiting connect ...\n");
signal(SIGCHLD,sig_chld);
while(1) {

client_len = sizeof(client_address);
conn_sock = accept(listen_sock,(struct sockaddr *)&client_address, &client_len);
if(conn_sock==-1){
	if(errno==EINTR) continue; /* interrupted by SIGCHLD; keep serving */
	printf("error connect\n");
	return 0;
}else{
	printf("Accept new connection\n");
}
if(fork() == 0){
	close(listen_sock);
    //thiet lap truyen nhan giu lieu lien tuc
	int sentBytes,revedBytes,i;
    time_t start;
    struct tm * timeinfo;
    char name[30];
    char pass[16];
    struct userinfo acc1;
    char s[2]="|";
    char *token;
    int flag;
    char str_flag[3];
    char filename[]="data.txt";
    int stop = 0;
    FILE *f;
    FILE *result = NULL;
    int login;
    while((revedBytes = recv(conn_sock,buff,1024,0)) > 0){
        if(revedBytes > 1023) revedBytes = 1023;
        buff[revedBytes]='\0';
        token = strtok(buff, s);
        if(token == NULL) continue;
        snprintf(str_flag,sizeof(str_flag),"%s",token);
        flag=atoi(str_flag);
        //nhan va kiem tra co bao
        switch(flag){
            case 0:
                //kiem tra dang nhap neu dang nhap thang cong tra ve buff[0] = 5 
                //neu khong dung tra ve buff[0]=4 va buff[1] la ma loi
                printf("Dang nhap\n");
                token =strtok(NULL,s);
                if(token == NULL) break;
                snprintf(name,sizeof(name),"%s",token);
                token=strtok(NULL,s);
                if(token == NULL) break;
                snprintf(pass,sizeof(pass),"%s",token);
                login = checklogin(name,pass);
                if(login==1){
                result =fopen(name,"w");
                if(result == NULL){ buff[0] = 4; buff[1] = login; send(conn_sock,buff,1024,0); break; }
                buff[0] = 5;
                sentBytes = send(conn_sock,buff,1024,0);
                }else{
                    buff[0] = 4;
                    buff[1] = login;
                    sentBytes = send(conn_sock,buff,1024,0);
                }
            break;
            case 1:
                token =strtok(NULL,s);
                if(token == NULL) break;
                snprintf(name,sizeof(name),"%s",token);
                token=strtok(NULL,s);
                if(token == NULL) break;
                snprintf(pass,sizeof(pass),"%s",token);
                if(findAcc(name)==1){
                    buff[0] = 4;
                    buff[1] = 1;
                    buff[2] = '\0';
                    sentBytes = send(conn_sock,buff,1024,0);
                    break;
                }
                f =fopen(filename,"a");
                if(f == NULL){ buff[0] = 4; buff[1] = 1; send(conn_sock,buff,1024,0); break; }
                {
                char salt[17], hash[65];
                gen_salt(salt);
                hash_password(salt, pass, hash);
                fprintf(f, "%s\t%s$%s\n", name, salt, hash);
                }
                fclose(f);
                buff[0] = 5;
                buff[1] = '\0';
                sentBytes = send(conn_sock,buff,1024,0);
            break;
            case 2:
                if(result == NULL) break; /* must log in (case 0) before playing */
                side = 1 ;xside = 0;
                time (&start );
                timeinfo = localtime ( &start );
                fprintf(result,"IP address is: %s\n", inet_ntoa(client_address.sin_addr));
                fprintf (result,"time start :%s\n", asctime (timeinfo) );
                InitGen();
                while(1){
                    if(side == computerside){
                        ComputerThink();
                        printf("%d may choi\n",side);
                        {
                        char *cfrom = indexChar(newmove.from);
                        char *cdest = indexChar(newmove.dest);
                        fprintf(result,"%s-%s\n",cfrom,cdest);
                        free(cfrom); free(cdest);
                        }
                        UpdateNewMove();
                        buff[0] = 3;
                        buff[1] = newmove.from;
                        buff[2] = newmove.dest;
                        buff[3] = check_thua();stop = buff[3];
                        buff[4] = '\0';
                        send(conn_sock,buff,1024,0);
                        if(stop == 1)  break;
                    }
                    else {
                        int humanMove = GetHumanMove(0,1);
                        if(humanMove < 0) break; /* client disconnected */
                        if(humanMove==0){
                        char *cfrom = indexChar(newmove.from);
                        char *cdest = indexChar(newmove.dest);
                        fprintf(result,"%s-%s\t",cfrom,cdest);
                        free(cfrom); free(cdest);
                        UpdateNewMove();
                        printf("%d nguoi choi\n",side);                     
                        buff[0] = 3;
                        buff[1] = 1;
                        buff[2] = 0;
                        buff[3] = check_thang(); stop = buff[3];
                        buff[4] = '\0';
                        send(conn_sock,buff,1024,0);
                        //tra ve neu di thanh cong
                        if(stop == 1) break;
                        }
                    }
                    side = xside; xside = 1-xside;
                    printf("%d-%d-%d\n",side,newmove.from,newmove.dest);
            	}
            printf("Dung choi\n");
            time (&start );
            timeinfo = localtime ( &start );
            fprintf (result,"time end :%s\n", asctime (timeinfo));
            fclose(result);
            result = fopen(name,"r");
            if(result != NULL){
                while (fgets(buff,81,result) != NULL ){
                    sentBytes=send(conn_sock,buff,1024,0);
                }
                fclose(result);
                result = NULL;
            }
            buff[0] = 'Q';
            buff[1] = '\0';
            sentBytes=send(conn_sock,buff,1024,0);
            break;
            default:
            break;
        	    
        }
    }
    close(conn_sock);
    exit(0);
}
close(conn_sock);
}
return 0;
}