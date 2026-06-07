#ifndef CC_ENGINE_H
#define CC_ENGINE_H
/* Xiangqi (Chinese chess) move generation and alpha-beta search.
 * Board squares are indexed 0..89 (9 columns x 10 rows). */

/* ---- board geometry ---- */
#define SIZE_X      9
#define SIZE_Y      10
#define BOARD_SIZE  (SIZE_X * SIZE_Y)

/* ---- search parameters ---- */
#define MAX_PLY     4
#define MOVE_STACK  4096
#define HIST_STACK  50
#define ENGINE_INF  20000

/* ---- cell state / sides ---- */
#define EMPTY  7
#define DARK   0    /* server / AI side (top of board) */
#define LIGHT  1    /* client / human side (bottom of board) */

/* ---- piece types ---- */
#define PAWN     0
#define BISHOP   1
#define ELEPHAN  2
#define KNIGHT   3
#define CANNON   4
#define ROOK     5
#define KING     6

typedef struct { short from, dest; } move;
typedef struct { move m; }            gen_rec;
typedef struct { move m; int capture; } hist_rec;

/* ---- shared engine state (defined in engine.c) ---- */
extern char    color[BOARD_SIZE];   /* DARK / LIGHT / EMPTY per square */
extern char    piece[BOARD_SIZE];   /* piece type per square */
extern int     ply;                 /* current search/game depth (used as an index) */
extern char    side, xside, computerside;
extern move    newmove;             /* best move chosen by the search / last accepted move */
extern gen_rec gen_dat[MOVE_STACK]; /* generated-move stack */
extern short   gen_begin[HIST_STACK], gen_end[HIST_STACK];

/* ---- engine API ---- */
void  InitGen(void);                /* reset board to the starting position */
void  Gen(void);                    /* generate pseudo-legal moves for `side` at `ply` */
short MakeMove(move m);             /* apply m, push history; returns 1 if a KING was captured */
void  UnMakeMove(void);             /* undo the last MakeMove */
short UpdateNewMove(void);          /* commit `newmove` to the board (no history) */
short Eval(void);                   /* material score from `side`'s perspective */
short AlphaBeta(short alpha, short beta, short depth);
void  ComputerThink(void);          /* run the search; result in `newmove` */

int   human_won(void);              /* 1 if the server (DARK) king is gone */
int   human_lost(void);             /* 1 if the client (LIGHT) king is gone */
char *square_label(int i);          /* heap-allocated 4-byte notation for square i; caller frees */

#endif
