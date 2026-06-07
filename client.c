/* GTK client for the Chinese-chess server: login/signup dialogs, a clickable
 * board, and the move exchange with the server (see protocol.h). */
#include <stdio.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <gtk/gtk.h>
#include "protocol.h"
#include "board.h"

#define NO_SELECTION 91   /* `selected` sentinel: no source square chosen yet */

static int sockfd;
static struct sockaddr_in inAddr;
static char buff[MSG_BUFFER_SIZE];

static Chess *board;
static GtkWidget *event_box;
static GtkWidget *fixed;
static GtkWidget *window1;
static GtkWidget *entry1, *entry2, *entry3;

static int selected = NO_SELECTION;   /* source square of an in-progress move */
static int session = 0;               /* 1 once logged in */
static int check_play = 0;            /* 1 once a game is in progress */
static FILE *fpt;
static struct userinfo acc;

/* Serialize a login/signup request into "flag|username|pass|success|error|". */
void convertUserinfoToString(struct userinfo acc, char str[MSG_BUFFER_SIZE])
{
    char field[12];
    memset(str, 0, MSG_BUFFER_SIZE);
    snprintf(field, sizeof(field), "%d", acc.flag);
    strcat(str, field);   strcat(str, "|");
    strcat(str, acc.username); strcat(str, "|");
    strcat(str, acc.pass);     strcat(str, "|");
    snprintf(field, sizeof(field), "%d", acc.success);
    strcat(str, field);   strcat(str, "|");
    snprintf(field, sizeof(field), "%d", acc.errornumber);
    strcat(str, field);   strcat(str, "|");
}

static void login_function(GtkButton *button, gpointer data)
{
    (void)button;
    GtkLabel *label_result = (GtkLabel *)data;
    const char *accl = gtk_entry_get_text(GTK_ENTRY(entry1));
    const char *pass = gtk_entry_get_text(GTK_ENTRY(entry2));
    if (strcmp(accl, "") == 0) { gtk_label_set_text(label_result, "tai khoan khong duoc de trong"); return; }
    if (strcmp(pass, "") == 0) { gtk_label_set_text(label_result, "Mat khau khong duoc de trong"); return; }

    acc.flag = FLAG_LOGIN;
    snprintf(acc.username, sizeof(acc.username), "%s", accl);
    snprintf(acc.pass, sizeof(acc.pass), "%s", pass);
    convertUserinfoToString(acc, buff);
    send(sockfd, buff, MSG_BUFFER_SIZE, 0);
    if (recv(sockfd, buff, MSG_BUFFER_SIZE, 0) <= 0) {
        gtk_label_set_text(label_result, "Mat ket noi toi server"); return;
    }

    if (buff[0] == MSG_AUTH_OK) {
        gtk_label_set_text(label_result, "Dang nhap thanh cong");
        session = 1;
    } else if (buff[0] == MSG_AUTH_FAIL) {
        switch (buff[1]) {
            case AUTH_NO_ACCOUNT: gtk_label_set_text(label_result, "Khong ton tai tai khoan"); break;
            case AUTH_BAD_PASS:   gtk_label_set_text(label_result, "Mat khau khong dung"); break;
            default: break;
        }
    }
}

static void signup_function(GtkButton *button, gpointer data)
{
    (void)button;
    const char *accl   = gtk_entry_get_text(GTK_ENTRY(entry1));
    const char *pass   = gtk_entry_get_text(GTK_ENTRY(entry2));
    const char *repass = gtk_entry_get_text(GTK_ENTRY(entry3));
    GtkLabel *label_result = (GtkLabel *)data;
    if (strcmp(accl, "") == 0)   { gtk_label_set_text(label_result, "tai khoan khong duoc de trong"); return; }
    if (strlen(pass) <= 6)       { gtk_label_set_text(label_result, "Mat khau phai nhieu hon 6 ky tu"); return; }
    if (strcmp(pass, repass) != 0) { gtk_label_set_text(label_result, "go lai mat khau sai"); return; }

    acc.flag = FLAG_SIGNUP;
    snprintf(acc.username, sizeof(acc.username), "%s", accl);
    snprintf(acc.pass, sizeof(acc.pass), "%s", pass);
    convertUserinfoToString(acc, buff);
    send(sockfd, buff, MSG_BUFFER_SIZE, 0);
    if (recv(sockfd, buff, MSG_BUFFER_SIZE, 0) <= 0) {
        gtk_label_set_text(label_result, "Mat ket noi toi server"); return;
    }
    if (buff[0] == MSG_AUTH_OK)        gtk_label_set_text(label_result, "dang ky thanh cong");
    else if (buff[0] == MSG_AUTH_FAIL) gtk_label_set_text(label_result, "Da ton tai tai khoan");
}

void quick_message(gchar *message)
{
    GtkWidget *dialog, *label, *content_area;
    dialog = gtk_dialog_new_with_buttons("Message", (GtkWindow *)window1,
                                          GTK_DIALOG_DESTROY_WITH_PARENT,
                                          GTK_STOCK_OK, GTK_RESPONSE_NONE, NULL);
    gtk_widget_set_size_request(dialog, 150, 100);
    content_area = gtk_dialog_get_content_area(GTK_DIALOG(dialog));
    label = gtk_label_new(message);
    g_signal_connect_swapped(dialog, "response", G_CALLBACK(gtk_widget_destroy), dialog);
    gtk_container_add(GTK_CONTAINER(content_area), label);
    gtk_widget_show_all(dialog);
}

void login_popup(void)
{
    GtkWidget *window_login = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_position(GTK_WINDOW(window_login), GTK_WIN_POS_CENTER);
    gtk_window_set_title(GTK_WINDOW(window_login), "Log In");
    gtk_window_set_modal(GTK_WINDOW(window_login), TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(window_login), 10);

    GtkWidget *table_login = gtk_table_new(4, 2, FALSE);
    GtkWidget *label_result = gtk_label_new(NULL);
    gtk_table_attach(GTK_TABLE(table_login), label_result, 0,2,0,1, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    GtkWidget *label_name = gtk_label_new("Tai khoan : ");
    gtk_table_attach(GTK_TABLE(table_login), label_name, 0,1,1,2, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    entry1 = gtk_entry_new();
    gtk_table_attach(GTK_TABLE(table_login), entry1, 1,2,1,2, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    GtkWidget *label_pass = gtk_label_new("Mat Khau :");
    gtk_table_attach(GTK_TABLE(table_login), label_pass, 0,1,2,3, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    entry2 = gtk_entry_new();
    gtk_entry_set_visibility((GtkEntry *)entry2, FALSE);
    gtk_table_attach(GTK_TABLE(table_login), entry2, 1,2,2,3, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    GtkWidget *button_login = gtk_button_new_with_label("LOG IN");
    gtk_table_attach(GTK_TABLE(table_login), button_login, 1,2,3,4, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    g_signal_connect(GTK_BUTTON(button_login), "clicked", G_CALLBACK(login_function), label_result);
    gtk_container_add(GTK_CONTAINER(window_login), table_login);
    gtk_widget_show_all(window_login);
}

void signup_popup(void)
{
    GtkWidget *window_signup = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_position(GTK_WINDOW(window_signup), GTK_WIN_POS_CENTER);
    gtk_window_set_title(GTK_WINDOW(window_signup), "signup");
    gtk_window_set_modal(GTK_WINDOW(window_signup), TRUE);
    gtk_container_set_border_width(GTK_CONTAINER(window_signup), 10);

    GtkWidget *table_register = gtk_table_new(5, 2, FALSE);
    GtkWidget *label_result = gtk_label_new(NULL);
    gtk_table_attach(GTK_TABLE(table_register), label_result, 0,2,0,1, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    GtkWidget *label_name = gtk_label_new("Tai khoan : ");
    gtk_table_attach(GTK_TABLE(table_register), label_name, 0,1,1,2, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    entry1 = gtk_entry_new();
    gtk_table_attach(GTK_TABLE(table_register), entry1, 1,2,1,2, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    GtkWidget *label_pass = gtk_label_new("Mat Khau :");
    gtk_table_attach(GTK_TABLE(table_register), label_pass, 0,1,2,3, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    entry2 = gtk_entry_new();
    gtk_entry_set_visibility((GtkEntry *)entry2, FALSE);
    gtk_table_attach(GTK_TABLE(table_register), entry2, 1,2,2,3, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    GtkWidget *label_re = gtk_label_new("Go lai MK :");
    gtk_table_attach(GTK_TABLE(table_register), label_re, 0,1,3,4, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    entry3 = gtk_entry_new();
    gtk_entry_set_visibility((GtkEntry *)entry3, FALSE);
    gtk_table_attach(GTK_TABLE(table_register), entry3, 1,2,3,4, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    GtkWidget *button_register = gtk_button_new_with_label("signup");
    gtk_table_attach(GTK_TABLE(table_register), button_register, 1,2,4,5, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    g_signal_connect(GTK_BUTTON(button_register), "clicked", G_CALLBACK(signup_function), label_result);
    gtk_container_add(GTK_CONTAINER(window_signup), table_register);
    gtk_widget_show_all(window_signup);
}

void createSocket(void)
{
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd == -1) { printf("khong tao duoc socket\n"); exit(1); }
    printf("Tao socket thanh cong\n");
    inAddr.sin_family = AF_INET;
    inAddr.sin_port = htons(SERVER_PORT);
    inet_aton(SERVER_IP, &inAddr.sin_addr);
    if (connect(sockfd, (struct sockaddr *)&inAddr, sizeof(struct sockaddr)) < 0) {
        printf("connect failed.\n"); exit(1);
    }
}

void exit_play(GtkWidget *widget, gpointer data)
{
    (void)widget; (void)data;
    close(sockfd);
    gtk_main_quit();
}

/* Read the streamed end-of-game log into logfile.txt until MSG_LOG_END. */
static void save_game_log(void)
{
    fpt = fopen("logfile.txt", "w");
    while (1) {
        int n = recv(sockfd, buff, MSG_BUFFER_SIZE, 0);
        if (n <= 0) break;
        if (n > MSG_BUFFER_SIZE - 1) n = MSG_BUFFER_SIZE - 1;
        buff[n] = '\0';
        if (buff[0] == MSG_LOG_END) break;
        if (fpt) fprintf(fpt, "%s", buff);
    }
    if (fpt) fclose(fpt);
    check_play = 0;
}

static gboolean button_press_callback(GtkWidget *widget, GdkEventButton *event, gpointer data)
{
    (void)widget;
    if (session == 0) return 0;
    int x = (int)event->x;
    int y = (int)event->y;
    GtkWidget *fixed_area = (GtkWidget *)data;
    point clicked = snap_to_cell(x, y);
    int i = clicked.index;

    if (x >= BOARD_MAX_X || y >= BOARD_MAX_Y) return TRUE;
    g_print("Event box clicked at coordinates %d,%d\n", clicked.x, clicked.y);

    if (board[i].image != NULL && selected == NO_SELECTION) {
        selected = i;                       /* pick up a piece */
        g_print("Event box clicked vao o %d\n", i);
        return TRUE;
    }
    if (selected == NO_SELECTION || selected == i) return TRUE;

    /* send the move (selected -> i) to the server */
    int count = 0;
    buff[count++] = MSG_MOVE;
    buff[count++] = selected;
    buff[count++] = i;
    buff[count] = '\0';
    send(sockfd, buff, MSG_BUFFER_SIZE, 0);
    g_print("Event box clicked vao o %d\n", i);
    if (recv(sockfd, buff, MSG_BUFFER_SIZE, 0) <= 0) { selected = NO_SELECTION; return TRUE; }

    if (buff[0] == MSG_MOVE && buff[1] == 1) {
        move_piece(x, y, board, fixed_area, selected);   /* our move accepted */
        if (buff[3] == 1) { quick_message("ban da thang"); save_game_log(); return TRUE; }

        /* receive and render the server's reply move */
        if (recv(sockfd, buff, MSG_BUFFER_SIZE, 0) <= 0) { selected = NO_SELECTION; return TRUE; }
        selected = buff[1];
        i = buff[2];
        printf("%d - %d\n", selected, i);
        clicked = index_to_xy(i);
        move_piece(clicked.x, clicked.y, board, fixed_area, selected);
        if (buff[3] == 1) { quick_message("ban da thua"); save_game_log(); return TRUE; }
    }
    selected = NO_SELECTION;
    return TRUE;
}

void button_clicked(GtkWidget *widget, gpointer data)
{
    (void)widget; (void)data;
    if (session == 0) login_popup();
}

void signup_show(GtkWidget *widget, gpointer data)
{
    (void)widget; (void)data;
    if (session == 0) signup_popup();
}

void play(GtkWidget *widget, gpointer data)
{
    (void)widget; (void)data;
    if (session == 1 && check_play == 0) {
        acc.flag = FLAG_PLAY;
        convertUserinfoToString(acc, buff);
        send(sockfd, buff, MSG_BUFFER_SIZE, 0);
        board = init_board(fixed);
        gtk_widget_show_all(event_box);
        check_play = 1;
        selected = NO_SELECTION;
    } else if (session == 0) {
        quick_message("ban chua dang nhap");
    }
}

int main(void)
{
    gtk_init(NULL, NULL);
    window1 = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_position(GTK_WINDOW(window1), GTK_WIN_POS_CENTER);

    GtkWidget *table = gtk_table_new(100, 100, FALSE);
    gtk_container_add(GTK_CONTAINER(window1), table);
    event_box = gtk_event_box_new();
    fixed = gtk_fixed_new();
    gtk_container_add(GTK_CONTAINER(event_box), fixed);

    GtkWidget *btn  = gtk_button_new_with_label("Dang nhap");
    GtkWidget *btn3 = gtk_button_new_with_label("Dang ky");
    GtkWidget *btn2 = gtk_button_new_with_label("Vao choi");

    GtkWidget *play_box1 = gtk_vbox_new(TRUE, 1);
    GtkWidget *play_box2 = gtk_vbox_new(TRUE, 1);
    GtkWidget *label1 = gtk_label_new("Server");
    GtkWidget *label2 = gtk_label_new("Client");

    g_signal_connect(G_OBJECT(btn),  "clicked", G_CALLBACK(button_clicked), NULL);
    g_signal_connect(G_OBJECT(btn2), "clicked", G_CALLBACK(play), NULL);
    g_signal_connect(G_OBJECT(btn3), "clicked", G_CALLBACK(signup_show), NULL);

    gtk_box_pack_start(GTK_BOX(play_box1), label1, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(play_box2), label2, TRUE, TRUE, 0);

    gtk_table_attach(GTK_TABLE(table), btn,  0,20,0,30, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    gtk_table_attach(GTK_TABLE(table), btn2, 20,40,0,30, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    gtk_table_attach(GTK_TABLE(table), btn3, 40,60,0,30, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    gtk_table_attach(GTK_TABLE(table), event_box, 0,70,30,100, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    gtk_table_attach(GTK_TABLE(table), play_box1, 70,100,30,75, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);
    gtk_table_attach(GTK_TABLE(table), play_box2, 70,100,75,100, GTK_FILL|GTK_SHRINK, GTK_FILL|GTK_SHRINK, 5, 5);

    g_signal_connect(G_OBJECT(event_box), "button_press_event", GTK_SIGNAL_FUNC(button_press_callback), fixed);
    g_signal_connect(window1, "destroy", G_CALLBACK(exit_play), NULL);

    gtk_widget_show_all(window1);
    createSocket();
    gtk_main();
    return 0;
}
