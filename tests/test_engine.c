/* Characterization test for the chess engine.
 * Locks in the engine's current observable behavior BEFORE refactoring so the
 * module extraction can be proven behavior-preserving. Includes the engine
 * implementation directly (server main() renamed away). */
#include <stdio.h>
#include <string.h>
#include "../engine.h"

static int fails = 0;
static void expect(const char *name, long got, long want){
    int ok = (got == want);
    printf("  %s: %s (got %ld, want %ld)\n", ok?"PASS":"FAIL", name, got, want);
    if(!ok) fails++;
}
static void expect_true(const char *name, int cond){
    printf("  %s: %s\n", cond?"PASS":"FAIL", name);
    if(!cond) fails++;
}

int main(void){
    printf("== engine characterization tests ==\n");

    /* legal moves from the initial position, for each side */
    InitGen();
    side = DARK; xside = LIGHT;
    Gen();
    long dark_moves = gen_end[ply] - gen_begin[ply];

    InitGen();
    side = LIGHT; xside = DARK;
    Gen();
    long light_moves = gen_end[ply] - gen_begin[ply];

    printf("  [info] initial legal moves: dark=%ld light=%ld\n", dark_moves, light_moves);
    expect("dark opening move count", dark_moves, 44);
    expect("light opening move count", light_moves, 44);

    /* MakeMove + UnMakeMove restores the board exactly */
    InitGen();
    side = DARK; xside = LIGHT;
    Gen();
    char piece_before[BOARD_SIZE], color_before[BOARD_SIZE];
    memcpy(piece_before, piece, BOARD_SIZE);
    memcpy(color_before, color, BOARD_SIZE);
    MakeMove(gen_dat[gen_begin[0]].m);
    MakeMove(gen_dat[gen_begin[1]].m);
    UnMakeMove();
    UnMakeMove();
    expect_true("make/unmake round-trip restores piece[]", memcmp(piece_before, piece, BOARD_SIZE)==0);
    expect_true("make/unmake round-trip restores color[]", memcmp(color_before, color, BOARD_SIZE)==0);

    /* search produces a legal-looking move from the start */
    InitGen();
    side = DARK; xside = LIGHT;
    computerside = DARK;
    ComputerThink();
    printf("  [info] ComputerThink move: %d -> %d\n", newmove.from, newmove.dest);
    expect_true("search picks a real move (from != dest)", newmove.from != newmove.dest);
    expect_true("search move in board range", newmove.from>=0 && newmove.from<BOARD_SIZE
                                           && newmove.dest>=0 && newmove.dest<BOARD_SIZE);
    /* deterministic search => exact golden move (catches any behavior drift) */
    expect("search golden move from", newmove.from, 1);
    expect("search golden move dest", newmove.dest, 18);

    printf("== %s ==\n", fails==0 ? "ALL ENGINE TESTS PASSED" : "SOME ENGINE TESTS FAILED");
    return fails==0 ? 0 : 1;
}
