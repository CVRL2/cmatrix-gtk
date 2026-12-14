/*
    main.c — cmatrix-gtk: native GNOME frontend for the cmatrix simulation
    core. Own window, own application identity (io.github.cvrl2.cmatrix) —
    no terminal involved.

    Rendering mirrors the terminal frontend's default mode exactly (see
    glyphs.h for the contract): green ASCII rain on black, white heads,
    columns spaced two cells apart (the classic double-spaced rain).

    Keys: q / Escape close, p pauses, 0-9 set the frame pace (floored at 2,
    same floor as the terminal app: unbounded repaint is the session-wedge
    vector). -u N does the same from the command line.
*/
#include <gtk/gtk.h>
#include <pango/pango.h>
#include <stdlib.h>
#include <time.h>

#include "cmatrix-core.h"
#include "glyphs.h"

#define APP_ID "io.github.cvrl2.cmatrix"
#define CELL_ASPECT 2.0   /* core columns occupy two monospace cells wide */

typedef struct {
    cm_state state;
    int update;        /* frame pace in napms-style units; floored at 2 */
    gboolean paused;
    gint64 last_step;  /* monotonic usec of the last simulation step */
    double cell_w, cell_h;
    PangoFontDescription *font;
} Rain;

/* (re)initialize the core when the window size changes the grid shape */
static void ensure_grid(Rain *r, int cols, int rows) {
    if (r->state.rows == rows && r->state.cols == cols &&
        r->state.matrix != NULL) {
        return;
    }
    cm_state_init(&r->state, rows, cols);
}

static void draw_cell(cairo_t *cr, PangoLayout *layout, Rain *r,
                      int col, int row, double x, double y) {
    cm_glyph g = cm_glyph_of(r->state.matrix[row][col].val,
                             r->state.matrix[row][col].is_head);
    if (g.ch == ' ') {
        return;   /* blank cells need no paint */
    }
    if (g.color == CM_COLOR_WHITE) {
        cairo_set_source_rgb(cr, 0.92, 0.95, 0.95);
    } else {
        cairo_set_source_rgb(cr, 0.10, 0.85, 0.30);
    }
    cairo_move_to(cr, x, y);
    char s[2] = { g.ch, 0 };
    pango_layout_set_text(layout, s, 1);
    pango_cairo_show_layout(cr, layout);
}

static void on_draw(GtkDrawingArea *area, cairo_t *cr,
                    int width, int height, gpointer data) {
    Rain *r = data;

    cairo_set_source_rgb(cr, 0.0, 0.0, 0.0);
    cairo_paint(cr);

    int cols = (int) (width / (r->cell_w * CELL_ASPECT));
    int rows = (int) (height / r->cell_h);
    if (cols < 2 || rows < 4) {
        return;
    }
    ensure_grid(r, cols, rows);

    PangoLayout *layout = gtk_widget_create_pango_layout(GTK_WIDGET(area), NULL);
    pango_layout_set_font_description(layout, r->font);

    int i, j;
    for (j = 0; j < cols; j++) {
        for (i = 0; i < rows; i++) {
            draw_cell(cr, layout, r, j, i,
                      j * r->cell_w * CELL_ASPECT, i * r->cell_h);
        }
    }
    g_object_unref(layout);
}

/* Simulation step, paced from the frame clock: one core step per
 * update*10 ms, same floor and same pacing units as the terminal app. */
static gboolean on_tick(GtkWidget *widget, GdkFrameClock *clock,
                        gpointer data) {
    Rain *r = data;
    gint64 now = gdk_frame_clock_get_frame_time(clock);
    gint64 pace = (gint64) r->update * 10 * 1000;  /* ms -> usec */

    if (!r->paused && now - r->last_step >= pace) {
        r->last_step = now;
        int j;
        for (j = 0; j < r->state.cols; j++) {
            /* asynch=0, pause=0, classic ASCII range — mirrors the
               terminal frontend's defaults (randmin 33, randnum 90) */
            cm_step_column(&r->state, j, 0, 0, 1, 0, 33, 90, 123);
        }
        gtk_widget_queue_draw(widget);
    }
    return G_SOURCE_CONTINUE;
}

static gboolean on_key(GtkEventControllerKey *ctrl, guint keyval,
                       guint keycode, GdkModifierType mods, gpointer data) {
    Rain *r = data;
    guint kv = gdk_keyval_to_lower(keyval);

    if (kv == 'q' || kv == GDK_KEY_Escape) {
        gtk_window_destroy(GTK_WINDOW(
            gtk_event_controller_get_widget(GTK_EVENT_CONTROLLER(ctrl))));
        return TRUE;
    }
    if (kv == 'p') {
        r->paused = !r->paused;
        return TRUE;
    }
    if (kv >= '0' && kv <= '9') {
        r->update = kv - '0';
        if (r->update < 2) {
            r->update = 2;   /* same floor: unbounded repaint wedges sessions */
        }
        return TRUE;
    }
    return FALSE;
}

static void on_activate(GtkApplication *app, gpointer data) {
    Rain *r = g_new0(Rain, 1);
    r->update = *(int *) data;   /* parsed in main, floored there */
    r->last_step = 0;

    {
        char *seed = getenv("CMATRIX_SEED");   /* parity with the terminal app */
        srand((unsigned) (seed ? atoi(seed) : time(NULL)));
    }

    GtkWindow *win = GTK_WINDOW(gtk_application_window_new(app));
    gtk_window_set_title(win, "CMatrix");
    gtk_window_set_default_size(win, 900, 600);

    GtkDrawingArea *area = GTK_DRAWING_AREA(gtk_drawing_area_new());
    gtk_widget_set_vexpand(GTK_WIDGET(area), TRUE);
    gtk_widget_set_hexpand(GTK_WIDGET(area), TRUE);
    gtk_window_set_child(win, GTK_WIDGET(area));

    /* Measure the monospace cell once; the grid derives from it. */
    PangoLayout *probe = gtk_widget_create_pango_layout(GTK_WIDGET(area), "M");
    PangoFontDescription *fd = pango_font_description_from_string("Monospace 12");
    pango_layout_set_font_description(probe, fd);
    int pw, ph;
    pango_layout_get_pixel_size(probe, &pw, &ph);
    r->cell_w = pw > 2 ? pw : 9;
    r->cell_h = ph > 4 ? ph : 16;
    r->font = fd;
    g_object_unref(probe);

    gtk_drawing_area_set_draw_func(area, on_draw, r, NULL);
    gtk_widget_add_tick_callback(GTK_WIDGET(area), on_tick, r, NULL);

    GtkEventController *keys = gtk_event_controller_key_new();
    gtk_event_controller_set_propagation_phase(keys, GTK_PHASE_CAPTURE);
    g_signal_connect(keys, "key-pressed", G_CALLBACK(on_key), r);
    gtk_widget_add_controller(GTK_WIDGET(win), keys);

    gtk_window_present(win);
}

int main(int argc, char **argv) {
    /* Parity with the terminal app's -u floor: 2 is the minimum pace. */
    int update = 4;
    GOptionEntry opts[] = {
        { "update", 'u', 0, G_OPTION_ARG_INT, &update,
          "Frame pace, 2-9 (floored at 2)", "N" },
        { NULL }
    };
    GOptionContext *ctx = g_option_context_new("- digital rain, native GNOME");
    g_option_context_add_main_entries(ctx, opts, NULL);
    GError *err = NULL;
    if (!g_option_context_parse(ctx, &argc, &argv, &err)) {
        g_printerr("%s\n", err->message);
        return 1;
    }
    if (update < 2) {
        update = 2;
    }

    GtkApplication *app = gtk_application_new(APP_ID, G_APPLICATION_DEFAULT_FLAGS);
    static int s_update;
    s_update = update;
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &s_update);
    int rc = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);
    return rc;
}
