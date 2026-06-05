/* Unit test for client.c's convertUserinfoToString().
 * Pre-fix, str_succe[1] (and mis-sized snprintf bounds) overflowed the stack.
 * We compile the REAL client.c here (main renamed) and call the real function,
 * with no-op GTK stub bodies so it links without the GTK runtime. */
#include <stdio.h>
#include <string.h>

/* pull in the real client implementation, neutralising its main() */
#define main client_unused_main
#include "../client.c"
#undef main

/* ---- no-op GTK stub bodies (declarations come from tests/stub/gtk/gtk.h) ---- */
const char *gtk_entry_get_text(){ return ""; }
GtkWidget *gtk_window_new(){ return NULL; }
GtkWidget *gtk_table_new(){ return NULL; }
GtkWidget *gtk_label_new(){ return NULL; }
GtkWidget *gtk_entry_new(){ return NULL; }
GtkWidget *gtk_button_new_with_label(){ return NULL; }
GtkWidget *gtk_event_box_new(){ return NULL; }
GtkWidget *gtk_fixed_new(){ return NULL; }
GtkWidget *gtk_vbox_new(){ return NULL; }
GtkWidget *gtk_dialog_new_with_buttons(){ return NULL; }
GtkWidget *gtk_dialog_get_content_area(){ return NULL; }
GtkWidget *gtk_image_new_from_file(){ return NULL; }
void gtk_init(){}
void gtk_main(){}
void gtk_main_quit(){}
void gtk_widget_show_all(){}
void gtk_widget_destroy(){}
void gtk_widget_set_size_request(){}
void gtk_window_set_title(){}
void gtk_window_set_position(){}
void gtk_window_set_modal(){}
void gtk_container_add(){}
void gtk_container_set_border_width(){}
void gtk_table_attach(){}
void gtk_box_pack_start(){}
void gtk_entry_set_visibility(){}
void gtk_label_set_text(){}
void gtk_fixed_put(){}
void gtk_fixed_move(){}
void g_print(){}
void g_signal_connect(){}
void g_signal_connect_swapped(){}

static int fails = 0;
static void expect(const char *name, int cond){
    printf("  %s: %s\n", cond ? "PASS" : "FAIL", name);
    if(!cond) fails++;
}

int main(void){
    printf("== client convertUserinfoToString tests ==\n");
    char out[1024];
    struct userinfo u;

    /* normal case */
    u.flag = 0; u.success = 2; u.errornumber = 0;
    snprintf(u.username, sizeof(u.username), "%s", "alice");
    snprintf(u.pass, sizeof(u.pass), "%s", "pw12345");
    convertUserinfoToString(u, out);
    expect("formats flag|user|pass|success|error|", strcmp(out, "0|alice|pw12345|2|0|") == 0);

    /* max-length username/password must not overflow the 1024 buffer */
    u.flag = 1; u.success = 1; u.errornumber = 30;
    memset(u.username, 'U', sizeof(u.username)); u.username[sizeof(u.username)-1] = '\0';
    memset(u.pass, 'P', sizeof(u.pass)); u.pass[sizeof(u.pass)-1] = '\0';
    convertUserinfoToString(u, out);
    /* expected: "1|" + 29 U + "|" + 15 P + "|1|30|" */
    expect("handles full-length fields, NUL-terminated", strlen(out) < sizeof(out));
    expect("max-field content correct",
           strncmp(out, "1|UUUUUUUUUUUUUUUUUUUUUUUUUUUUU|PPPPPPPPPPPPPPP|1|30|", sizeof(out)) == 0);

    printf("== %s ==\n", fails == 0 ? "ALL CLIENT TESTS PASSED" : "SOME CLIENT TESTS FAILED");
    return fails == 0 ? 0 : 1;
}
