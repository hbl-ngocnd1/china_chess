/* Minimal GTK2 stub — ONLY for compile-verifying client.c/wiget.c where the
 * real GTK2 dev libs are unavailable. Declarations are intentionally loose
 * (unprototyped K&R functions) so existing call sites type-check. Not for
 * linking a real GUI. */
#ifndef CC_TEST_GTK_STUB_H
#define CC_TEST_GTK_STUB_H
#include <stddef.h>

#ifndef TRUE
#define TRUE 1
#endif
#ifndef FALSE
#define FALSE 0
#endif

typedef struct _GtkWidget GtkWidget;
typedef struct _GtkWindow GtkWindow;
typedef struct _GtkButton GtkButton;
typedef struct _GtkEntry  GtkEntry;
typedef struct _GtkLabel  GtkLabel;
typedef void  *gpointer;
typedef char   gchar;
typedef int    gboolean;
typedef struct { double x, y; } GdkEventButton;

/* cast / pass-through macros */
#define GTK_ENTRY(x)     ((GtkEntry *)(x))
#define GTK_WINDOW(x)    ((GtkWindow *)(x))
#define GTK_BUTTON(x)    (x)
#define GTK_BOX(x)       (x)
#define GTK_CONTAINER(x) (x)
#define GTK_DIALOG(x)    (x)
#define GTK_FIXED(x)     (x)
#define GTK_TABLE(x)     (x)
#define G_OBJECT(x)      (x)
#define G_CALLBACK(x)    (x)
#define GTK_SIGNAL_FUNC(x) (x)

/* enum-ish constants */
#define GTK_WINDOW_TOPLEVEL          0
#define GTK_WIN_POS_CENTER           0
#define GTK_FILL                     1
#define GTK_SHRINK                   2
#define GTK_RESPONSE_NONE            0
#define GTK_DIALOG_DESTROY_WITH_PARENT 0
#define GTK_STOCK_OK                 "gtk-ok"

/* functions whose return value is used must carry the right type */
const char *gtk_entry_get_text();
GtkWidget *gtk_window_new();
GtkWidget *gtk_table_new();
GtkWidget *gtk_label_new();
GtkWidget *gtk_entry_new();
GtkWidget *gtk_button_new_with_label();
GtkWidget *gtk_event_box_new();
GtkWidget *gtk_fixed_new();
GtkWidget *gtk_vbox_new();
GtkWidget *gtk_dialog_new_with_buttons();
GtkWidget *gtk_dialog_get_content_area();
GtkWidget *gtk_image_new_from_file();

/* everything else: loose void-returning declarations */
void gtk_init();
void gtk_main();
void gtk_main_quit();
void gtk_widget_show_all();
void gtk_widget_destroy();
void gtk_widget_set_size_request();
void gtk_window_set_title();
void gtk_window_set_position();
void gtk_window_set_modal();
void gtk_container_add();
void gtk_container_set_border_width();
void gtk_table_attach();
void gtk_box_pack_start();
void gtk_entry_set_visibility();
void gtk_label_set_text();
void gtk_fixed_put();
void gtk_fixed_move();
void g_print();
void g_signal_connect();
void g_signal_connect_swapped();

#endif
