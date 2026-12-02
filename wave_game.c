#include "wave_core.h"
#include <gtk/gtk.h>
#include <cairo.h>
#include <stdlib.h>

#define WAVE_SAMPLES 200
#define MAX_ERR_REF 1.5
#define CLEAR_THRESHOLD 95.0

typedef struct {
    WaveParams target;
    WaveParams player;
    ScopeConfig scope;
    MatchResult match;
    int stage;

    double target_trigger_t;
    int target_trigger_locked;
    double player_trigger_t;
    int player_trigger_locked;

    GtkWidget *drawing_area;
    GtkWidget *amp_scale;
    GtkWidget *freq_scale;
    GtkWidget *volt_div_scale;
    GtkWidget *time_div_scale;
    GtkWidget *trig_level_scale;
    GtkWidget *status_label;
    GtkWidget *next_button;
} GameState;

static void update_triggers(GameState *g) {
    double search_end = g->scope.time_per_div * (double)g->scope.h_divs * 4.0;
    if (search_end <= 0.0) {
        search_end = 4.0;
    }

    g->target_trigger_t = 0.0;
    g->target_trigger_locked = wave_find_rising_trigger(
        g->target, 0.0, search_end, 1000, g->scope.trigger_level, &g->target_trigger_t);

    g->player_trigger_t = 0.0;
    g->player_trigger_locked = wave_find_rising_trigger(
        g->player, 0.0, search_end, 1000, g->scope.trigger_level, &g->player_trigger_t);
}

static void pick_next_target(GameState *g) {
    g->stage++;
    g->target.amp = 0.4 + (rand() % 11) * 0.1;
    g->target.freq = 1.0 + (rand() % 13) * 0.25;
    g->target.dc_offset = 0.0;
    g->target.phase_rad = (rand() % 8) * 0.4;

    gtk_widget_set_sensitive(g->next_button, FALSE);
    update_triggers(g);
    gtk_widget_queue_draw(g->drawing_area);
}

static void refresh_match_ui(GameState *g) {
    update_triggers(g);
    g->match = scope_evaluate_match(g->target, g->player, g->scope,
                                    WAVE_SAMPLES, MAX_ERR_REF, CLEAR_THRESHOLD);

    const char *trig_state = g->target_trigger_locked ? "TRIG:LOCKED" : "TRIG:UNLOCKED";

    char buf[224];
    if (g->match.cleared) {
        gtk_widget_set_sensitive(g->next_button, TRUE);
        g_snprintf(buf, sizeof(buf),
                   "Stage %d [%s] | 一致率: %.1f%% — クリア！「次の問題へ」を押してください",
                   g->stage, trig_state, g->match.match_rate);
    } else {
        gtk_widget_set_sensitive(g->next_button, FALSE);
        g_snprintf(buf, sizeof(buf),
                   "Stage %d [%s] | V/div:%.2f T/div:%.2f Trig:%.2f | 一致率: %.1f%%（目標: %.1f%%）",
                   g->stage, trig_state,
                   g->scope.volt_per_div, g->scope.time_per_div, g->scope.trigger_level,
                   g->match.match_rate, CLEAR_THRESHOLD);
    }
    gtk_label_set_text(GTK_LABEL(g->status_label), buf);
}

static void draw_scope_wave(cairo_t *cr,
                            int width,
                            double mid_y,
                            double v_scale,
                            double t_trigger,
                            const ScopeConfig *scope,
                            WaveParams params) {
    int denom = (width > 1) ? (width - 1) : 1;
    for (int px = 0; px < width; px++) {
        double u = (double)px / (double)denom;
        double val = scope_eval_visible(u, t_trigger,
                                        scope->time_per_div, scope->h_divs, params);
        double y = mid_y - val * v_scale;
        if (px == 0) {
            cairo_move_to(cr, px, y);
        } else {
            cairo_line_to(cr, px, y);
        }
    }
    cairo_stroke(cr);
}

static void on_draw(GtkDrawingArea *area,
                    cairo_t *cr,
                    int width,
                    int height,
                    gpointer user_data) {
    (void)area;
    GameState *g = (GameState *)user_data;

    double mid_y = height / 2.0;
    double px_per_div_y = (g->scope.v_divs > 0) ? ((double)height / (double)g->scope.v_divs) : (height / 8.0);
    double v_scale = (g->scope.volt_per_div > 0.0) ? (px_per_div_y / g->scope.volt_per_div) : (height * 0.30);

    cairo_set_source_rgb(cr, 0.08, 0.10, 0.13);
    cairo_paint(cr);

    cairo_set_source_rgba(cr, 0.35, 0.42, 0.50, 0.35);
    cairo_set_line_width(cr, 1.0);
    for (int gx = 1; gx < g->scope.h_divs; gx++) {
        double x = ((double)width / (double)g->scope.h_divs) * gx;
        cairo_move_to(cr, x, 0);
        cairo_line_to(cr, x, height);
    }
    for (int gy = 1; gy < g->scope.v_divs; gy++) {
        double y = ((double)height / (double)g->scope.v_divs) * gy;
        cairo_move_to(cr, 0, y);
        cairo_line_to(cr, width, y);
    }
    cairo_stroke(cr);

    cairo_set_source_rgba(cr, 0.6, 0.7, 0.8, 0.5);
    cairo_move_to(cr, 0, mid_y);
    cairo_line_to(cr, width, mid_y);
    cairo_stroke(cr);

    double trig_y = mid_y - g->scope.trigger_level * v_scale;
    const double trig_dash[] = {4.0, 4.0};
    cairo_set_source_rgba(cr, 0.95, 0.45, 0.45, 0.75);
    cairo_set_line_width(cr, 1.2);
    cairo_set_dash(cr, trig_dash, 2, 0.0);
    cairo_move_to(cr, 0, trig_y);
    cairo_line_to(cr, width, trig_y);
    cairo_stroke(cr);

    const double wave_dash[] = {8.0, 6.0};
    cairo_set_source_rgb(cr, 0.25, 0.85, 0.95);
    cairo_set_line_width(cr, 2.5);
    cairo_set_dash(cr, wave_dash, 2, 0.0);
    draw_scope_wave(cr, width, mid_y, v_scale, g->target_trigger_t, &g->scope, g->target);

    cairo_set_dash(cr, NULL, 0, 0.0);
    cairo_set_source_rgb(cr, 1.0, 0.70, 0.20);
    cairo_set_line_width(cr, 2.5);
    draw_scope_wave(cr, width, mid_y, v_scale, g->player_trigger_t, &g->scope, g->player);
}

static void on_param_changed(GtkRange *range, gpointer user_data) {
    (void)range;
    GameState *g = (GameState *)user_data;
    g->player.amp = gtk_range_get_value(GTK_RANGE(g->amp_scale));
    g->player.freq = gtk_range_get_value(GTK_RANGE(g->freq_scale));
    g->scope.volt_per_div = gtk_range_get_value(GTK_RANGE(g->volt_div_scale));
    g->scope.time_per_div = gtk_range_get_value(GTK_RANGE(g->time_div_scale));
    g->scope.trigger_level = gtk_range_get_value(GTK_RANGE(g->trig_level_scale));

    refresh_match_ui(g);
    gtk_widget_queue_draw(g->drawing_area);
}

static void on_next_clicked(GtkButton *button, gpointer user_data) {
    (void)button;
    GameState *g = (GameState *)user_data;
    pick_next_target(g);
    refresh_match_ui(g);
}

static GtkWidget *add_slider_row(GtkWidget *parent,
                                 const char *label_text,
                                 double min_val,
                                 double max_val,
                                 double step_val,
                                 double init_val,
                                 GCallback cb,
                                 gpointer user_data,
                                 GtkWidget **out_scale) {
    GtkWidget *row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    gtk_box_append(GTK_BOX(parent), row);

    GtkWidget *lbl = gtk_label_new(label_text);
    gtk_widget_set_size_request(lbl, 150, -1);
    gtk_widget_set_halign(lbl, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(row), lbl);

    GtkWidget *scale = gtk_scale_new_with_range(GTK_ORIENTATION_HORIZONTAL, min_val, max_val, step_val);
    gtk_range_set_value(GTK_RANGE(scale), init_val);
    gtk_widget_set_hexpand(scale, TRUE);
    g_signal_connect(scale, "value-changed", cb, user_data);
    gtk_box_append(GTK_BOX(row), scale);

    *out_scale = scale;
    return row;
}

static void on_activate(GtkApplication *app, gpointer user_data) {
    GameState *game = (GameState *)user_data;

    GtkWidget *window = gtk_application_window_new(app);
    gtk_window_set_title(GTK_WINDOW(window), "擬似オシロスコープ 波形合わせゲーム");
    gtk_window_set_default_size(GTK_WINDOW(window), 820, 560);

    GtkWidget *vbox = gtk_box_new(GTK_ORIENTATION_VERTICAL, 6);
    gtk_widget_set_margin_top(vbox, 10);
    gtk_widget_set_margin_bottom(vbox, 10);
    gtk_widget_set_margin_start(vbox, 10);
    gtk_widget_set_margin_end(vbox, 10);
    gtk_window_set_child(GTK_WINDOW(window), vbox);

    game->status_label = gtk_label_new("");
    gtk_widget_set_halign(game->status_label, GTK_ALIGN_START);
    gtk_box_append(GTK_BOX(vbox), game->status_label);

    game->drawing_area = gtk_drawing_area_new();
    gtk_widget_set_hexpand(game->drawing_area, TRUE);
    gtk_widget_set_vexpand(game->drawing_area, TRUE);
    gtk_drawing_area_set_draw_func(GTK_DRAWING_AREA(game->drawing_area), on_draw, game, NULL);
    gtk_box_append(GTK_BOX(vbox), game->drawing_area);

    add_slider_row(vbox, "信号 振幅:", 0.2, 1.6, 0.05, game->player.amp,
                   G_CALLBACK(on_param_changed), game, &game->amp_scale);
    add_slider_row(vbox, "信号 周波数:", 0.5, 4.5, 0.05, game->player.freq,
                   G_CALLBACK(on_param_changed), game, &game->freq_scale);
    add_slider_row(vbox, "Volt/Div (縦):", 0.2, 1.0, 0.05, game->scope.volt_per_div,
                   G_CALLBACK(on_param_changed), game, &game->volt_div_scale);
    add_slider_row(vbox, "Time/Div (横):", 0.05, 1.0, 0.05, game->scope.time_per_div,
                   G_CALLBACK(on_param_changed), game, &game->time_div_scale);
    add_slider_row(vbox, "Trigger Level:", -1.5, 1.5, 0.05, game->scope.trigger_level,
                   G_CALLBACK(on_param_changed), game, &game->trig_level_scale);

    game->next_button = gtk_button_new_with_label("次の問題へ");
    gtk_widget_set_halign(game->next_button, GTK_ALIGN_END);
    g_signal_connect(game->next_button, "clicked", G_CALLBACK(on_next_clicked), game);
    gtk_box_append(GTK_BOX(vbox), game->next_button);

    pick_next_target(game);
    refresh_match_ui(game);

    gtk_window_present(GTK_WINDOW(window));
}

int main(int argc, char *argv[]) {
    srand(1);

    GameState game = {
        .target = {1.0, 2.0, 0.0, 0.0},
        .player = {0.7, 1.0, 0.0, 0.0},
        .scope = {
            .time_per_div = 0.25,
            .volt_per_div = 0.50,
            .trigger_level = 0.0,
            .h_divs = 10,
            .v_divs = 8
        },
        .match = {0.0, 0.0, 0},
        .stage = 0,
        .target_trigger_t = 0.0,
        .target_trigger_locked = 0,
        .player_trigger_t = 0.0,
        .player_trigger_locked = 0
    };

    GtkApplication *app = gtk_application_new("com.example.wavegame", G_APPLICATION_DEFAULT_FLAGS);
    g_signal_connect(app, "activate", G_CALLBACK(on_activate), &game);
    int status = g_application_run(G_APPLICATION(app), argc, argv);
    g_object_unref(app);

    return status;
}