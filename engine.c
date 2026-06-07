/* Xiangqi move generation and alpha-beta search.
 * Extracted verbatim (behavior-preserving) from the original server; see
 * tests/test_engine.c for the characterization tests that lock its output. */
#include "engine.h"
#include <stdlib.h>

/* ---- starting position ---- */
static const char Recolor[BOARD_SIZE] = {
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
static const char Repiece[BOARD_SIZE] = {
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

/* ---- shared engine state ---- */
char    color[BOARD_SIZE];
char    piece[BOARD_SIZE];
int     ply;
char    side, xside, computerside = 0;
move    newmove;
gen_rec gen_dat[MOVE_STACK];
short   gen_begin[HIST_STACK], gen_end[HIST_STACK];

/* ---- engine-private state ---- */
static unsigned long nodecount, brandtotal = 0, gencount = 0;
static hist_rec hist_dat[HIST_STACK];
static short    hdp;

/* Move offsets in the 182-cell padded "mailbox" representation. */
static const short offset[7][8] = {
        {-1, 1,13, 0, 0, 0, 0, 0},      /* PAWN (for DARK side) */
        {-12,-14,12,14,0,0,0,0},        /* BISHOP */
        {-28,-24,24,28, 0, 0, 0, 0 },   /* ELEPHAN */
        {-11,-15,-25,-27,11,15,25,27},  /* KNIGHT */
        {-1, 1,-13,13, 0, 0, 0, 0},     /* CANNON */
        {-1, 1,-13,13, 0, 0, 0, 0},     /* ROOK */
        {-1, 1,-13,13, 0, 0, 0, 0}};    /* KING */

static const short mailbox182[182] = {
        -1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,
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

static const short mailbox90[90] = {
        28, 29, 30, 31, 32, 33, 34, 35, 36,
        41, 42, 43, 44, 45, 46, 47, 48, 49,
        54, 55, 56, 57, 58, 59, 60, 61, 62,
        67, 68, 69, 70, 71, 72, 73, 74, 75,
        80, 81, 82, 83, 84, 85, 86, 87, 88,
        93, 94, 95, 96, 97, 98, 99,100,101,
       106, 107,108,109,110,111,112,113,114,
       119, 120,121,122,123,124,125,126,127,
       132, 133,134,135,136,137,138,139,140,
       145, 146,147,148,149,150,151,152,153};

static const short legalposition[90] = {
        1, 1, 5, 3, 3, 3, 5, 1, 1,
        1, 1, 1, 3, 3, 3, 1, 1, 1,
        5, 1, 1, 3, 7, 3, 1, 1, 5,
        1, 1, 1, 1, 1, 1, 1, 1, 1,
        9, 1,13, 1, 9, 1,13, 1, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9,
        9, 9, 9, 9, 9, 9, 9, 9, 9};

static const short maskpiece[7]    = {8, 2, 4, 1, 1, 1, 2};
static const short knightcheck[8]  = {1,-1,-9,-9,-1,1,9,9};
static const short elephancheck[8] = {-10,-8,8,10,0,0,0,0};
static const short kingpalace[9]   = {3,4,5,12,13,14,21,22,23};
static const short kingclient[9]   = {66,67,68,75,76,77,84,85,86};

void InitGen(void)
{
    int i;
    for (i = 0; i < BOARD_SIZE; i++) {
        color[i] = Recolor[i];
        piece[i] = Repiece[i];
    }
    gen_begin[0] = 0; ply = 0; hdp = 0;
}

/* Detect the "flying generals" rule: the two kings facing each other on an
 * otherwise-empty file makes the move illegal. */
static short KingFace(short from, short dest)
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

static void Gen_push(short from, short dest)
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
                    else {  /* CANNON jump-capture */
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

short Eval(void)
{
    static const short piecevalue[7] = {10, 20, 20, 40, 45, 90, 1000};
    short i, s = 0;
    for (i=0; i<BOARD_SIZE; i++)
        if (color[i]==side) s += piecevalue[(int)piece[i]];
        else if (color[i]==xside) s -= piecevalue[(int)piece[i]];
    return s;
}

short AlphaBeta(short alpha, short beta, short depth)
{
    short i, value, best;
    if (!depth) return Eval();
    Gen();
    best = -ENGINE_INF;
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
    nodecount = 0;
    AlphaBeta(-ENGINE_INF, ENGINE_INF, MAX_PLY);
}

int human_won(void)
{
    int i;
    for (i=0; i<9; i++)
        if (piece[kingpalace[i]]==KING) return 0;
    return 1;
}

int human_lost(void)
{
    int i;
    for (i=0; i<9; i++)
        if (piece[kingclient[i]]==KING) return 0;
    return 1;
}

char *square_label(int i)
{
    int temp = i % 9;
    int j = 65 + (i - temp) / 9;
    char *nuoc = (char *) malloc(4);
    if (!nuoc) return NULL;
    switch (piece[i]) {
        case KING:    nuoc[0] = 'T'; break;
        case PAWN:    nuoc[0] = 't'; break;
        case BISHOP:  nuoc[0] = 'S'; break;
        case ELEPHAN: nuoc[0] = 'V'; break;
        case KNIGHT:  nuoc[0] = 'M'; break;
        case CANNON:  nuoc[0] = 'P'; break;
        case ROOK:    nuoc[0] = 'X'; break;
        default:      nuoc[0] = 'Z'; break;
    }
    nuoc[1] = (char) j;
    nuoc[2] = (char) (temp + 48);
    nuoc[3] = '\0';
    return nuoc;
}
