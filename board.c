/* Board geometry and GTK rendering for the client.
 * Squares are indexed 0..89 (BOARD_COLS x BOARD_ROWS), row-major. */
#include "board.h"

/* Pixel coordinate -> square index. */
int xy_to_index(int x, int y)
{
    int col = (x - BOARD_ORIGIN) / BOARD_CELL;
    int row = (y - BOARD_ORIGIN) / BOARD_CELL;
    return row * BOARD_COLS + col;
}

/* Square index -> pixel coordinate of its center. */
point index_to_xy(int i)
{
    point p;
    int col = i % BOARD_COLS;
    int row = i / BOARD_COLS;
    p.x = col * BOARD_CELL + BOARD_ORIGIN;
    p.y = row * BOARD_CELL + BOARD_ORIGIN;
    p.index = i;
    return p;
}

/* Snap a raw click (x,y) to the nearest square center. */
point snap_to_cell(int x, int y)
{
    point cell;
    int dx = (x - (BOARD_ORIGIN + BOARD_HALF)) % BOARD_CELL;
    int dy = (y - (BOARD_ORIGIN + BOARD_HALF)) % BOARD_CELL;
    x = (dx < BOARD_HALF) ? x - dx - BOARD_HALF : x - dx + BOARD_HALF;
    y = (dy < BOARD_HALF) ? y - dy - BOARD_HALF : y - dy + BOARD_HALF;
    cell.x = x;
    cell.y = y;
    cell.index = xy_to_index(x, y);
    return cell;
}

/* Move the piece image from square `from` to the square under (x,y). */
void move_piece(int x, int y, Chess *board, GtkWidget *fixed, int from)
{
    point clicked = snap_to_cell(x, y);
    int to = clicked.index;
    if (board[to].image != NULL)
        gtk_widget_destroy(board[to].image);
    board[to].image = board[from].image;
    board[from].image = NULL;
    gtk_fixed_move(GTK_FIXED(fixed), board[to].image, clicked.x, clicked.y);
}

/* Starting-position image for square i, or NULL if the square is empty. */
static const char *piece_image(int i)
{
    switch (i) {
        /* dark (top) side */
        case 0: case 8:                       return "images/007.gif"; /* rook  */
        case 1: case 7:                       return "images/005.gif"; /* horse */
        case 2: case 6:                       return "images/004.gif"; /* elephant */
        case 3: case 5:                       return "images/002.gif"; /* advisor */
        case 4:                               return "images/000.gif"; /* general */
        case 19: case 25:                     return "images/009.gif"; /* cannon */
        case 27: case 29: case 31:
        case 33: case 35:                     return "images/011.gif"; /* pawn   */
        /* red (bottom) side */
        case 54: case 56: case 58:
        case 60: case 62:                     return "images/111.gif"; /* pawn   */
        case 64: case 70:                     return "images/109.gif"; /* cannon */
        case 81: case 89:                     return "images/107.gif"; /* rook   */
        case 82: case 88:                     return "images/105.gif"; /* horse  */
        case 83: case 87:                     return "images/104.gif"; /* elephant */
        case 84: case 86:                     return "images/102.gif"; /* advisor */
        case 85:                              return "images/100.gif"; /* general */
        default:                              return NULL;
    }
}

/* Build the starting board: place the background and every piece image. */
Chess *init_board(GtkWidget *fixed)
{
    Chess *board = (Chess *) malloc(BOARD_COLS * BOARD_ROWS * sizeof(Chess));
    GtkWidget *bg = gtk_image_new_from_file("images/bg.gif");
    gtk_fixed_put(GTK_FIXED(fixed), bg, 0, 0);

    for (int i = 0; i < BOARD_COLS * BOARD_ROWS; i++) {
        const char *img = piece_image(i);
        board[i].image = img ? gtk_image_new_from_file(img) : NULL;
        if (board[i].image != NULL) {
            int x = i % BOARD_COLS;
            int y = i / BOARD_COLS;
            gtk_fixed_put(GTK_FIXED(fixed), board[i].image,
                          BOARD_ORIGIN + BOARD_CELL * x, BOARD_ORIGIN + BOARD_CELL * y);
        }
    }
    return board;
}
