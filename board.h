#ifndef CC_BOARD_H
#define CC_BOARD_H
/* GTK board rendering and pixel<->square-index geometry for the client. */
#include <gtk/gtk.h>
#include <stdlib.h>

/* Board layout in pixels. Square i (0..89) sits at
 * (BOARD_ORIGIN + col*BOARD_CELL, BOARD_ORIGIN + row*BOARD_CELL). */
#define BOARD_COLS    9
#define BOARD_ROWS    10
#define BOARD_CELL    60                       /* px between square centers */
#define BOARD_ORIGIN  25                       /* px to the first square center */
#define BOARD_HALF    (BOARD_CELL / 2)
#define BOARD_MAX_X   (BOARD_ORIGIN + BOARD_CELL * BOARD_COLS)   /* click bound */
#define BOARD_MAX_Y   (BOARD_ORIGIN + BOARD_CELL * BOARD_ROWS)

/* One board square's piece image (NULL if empty). */
typedef struct { GtkWidget *image; } Chess;

/* A board location: square index plus its pixel coordinates. */
typedef struct { int index; int x; int y; } point;

int   xy_to_index(int x, int y);                /* pixel -> square index */
point index_to_xy(int i);                       /* square index -> pixel point */
point snap_to_cell(int x, int y);               /* snap a raw click to its square */
Chess *init_board(GtkWidget *fixed);            /* build the starting board */
void  move_piece(int x, int y, Chess *board, GtkWidget *fixed, int from);

#endif
