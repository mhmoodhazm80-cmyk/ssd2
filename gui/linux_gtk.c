/*
 * Genius SSD & Battery Lab v2.0 — Native Ubuntu / Debian / HorusOS GTK3 GUI
 * 5-second animated greeting countdown + hot-plug monitor + 16 MiB fast rewrite.
 */
#include <gtk/gtk.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include "../core/genius_core.h"

static GtkWidget *g_stack, *g_splash_title, *g_splash_cd, *g_combo, *g_log_view, *g_prog, *g_status;
static GeniusDriveInfo g_drives[GENIUS_MAX_DRIVES];
static int g_drive_count = 0;
static int g_countdown = 5;
static const char *GREETING_UTF8 = "مرحباً بك جينس (م/احمد شريف) ف عالم بتاعك";
static const char *COUNTDOWN_UTF8 = "سيتم فتح عالمك خلال";

typedef struct { char *text; int pct; int is_prog; } UiMsg;

static gboolean ui_idle_apply(gpointer data) {
    UiMsg *m = (UiMsg *)data;
    if (m->is_prog) {
        gtk_progress_bar_set_fraction(GTK_PROGRESS_BAR(g_prog), (double)m->pct / 100.0);
        gtk_progress_bar_set_text(GTK_PROGRESS_BAR(g_prog), m->text);
        gtk_label_set_text(GTK_LABEL(g_status), m->text);
    } else {
        GtkTextBuffer *buf = gtk_text_view_get_buffer(GTK_TEXT_VIEW(g_log_view));
        GtkTextIter end;
        gtk_text_buffer_get_end_iter(buf, &end);
        gtk_text_buffer_insert(buf, &end, m->text, -1);
        gtk_text_buffer_insert(buf, &end, "\n", -1);
    }
    g_free(m->text); g_free(m);
    return G_SOURCE_REMOVE;
}

static void gtk_log_cb(const char *line, void *ud) {
    (void)ud;
    UiMsg *m = g_new0(UiMsg, 1); m->text = g_strdup(line); m->is_prog = 0;
    g_idle_add(ui_idle_apply, m);
}

static void gtk_prog_cb(int pct, const char *status, void *ud) {
    (void)ud;
    UiMsg *m = g_new0(UiMsg, 1); m->pct = pct; m->text = g_strdup(status); m->is_prog = 1;
    g_idle_add(ui_idle_apply, m);
}

static void refresh_drives(int announce_new) {
    int prev = g_drive_count;
    g_drive_count = genius_enumerate_drives(g_drives, GENIUS_MAX_DRIVES);
    if (announce_new && g_drive_count == prev) return;
    gtk_combo_box_text_remove_all(GTK_COMBO_BOX_TEXT(g_combo));
    for (int i = 0; i < g_drive_count; i++) {
        char row[320];
        snprintf(row, sizeof(row), "%s | %s | %.1f GB | %s%s",
                 g_drives[i].path, g_drives[i].model,
                 (double)g_drives[i].size_bytes / (1024.0 * 1024.0 * 1024.0),
                 g_drives[i].bus, g_drives[i].is_os_disk ? " [OS PROTECTED]" : "");
        gtk_combo_box_text_append_text(GTK_COMBO_BOX_TEXT(g_combo), row);
    }
    if (g_drive_count > 0) gtk_combo_box_set_active(GTK_COMBO_BOX(g_combo), g_drive_count > 1 ? 1 : 0);
    if (announce_new && g_drive_count > prev) gtk_log_cb("[HOT-PLUG] تم اكتشاف هارد جديد تلقائياً!", NULL);
}

static gboolean on_hotplug_tick(gpointer ud) { (void)ud; refresh_drives(1); return G_SOURCE_CONTINUE; }

static gboolean on_splash_tick(gpointer ud) {
    (void)ud;
    if (g_countdown > 0) {
        char buf[256];
        snprintf(buf, sizeof(buf), "<span size='x-large' foreground='#60A5FA'>%s  <b>%d</b></span>", COUNTDOWN_UTF8, g_countdown);
        gtk_label_set_markup(GTK_LABEL(g_splash_cd), buf);
        g_countdown--;
        return G_SOURCE_CONTINUE;
    }
    gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "main");
    refresh_drives(0);
    if (geteuid() != 0) {
        gtk_log_cb("[تنبيه صلاحية] يُفضّل تشغيل البرنامج عبر: sudo genius-ssd-lab أو pkexec للحصول على أعلى صلاحية.", NULL);
    } else {
        gtk_log_cb("[OK] يعمل البرنامج بأعلى صلاحية (ROOT) — جاهز للإصلاح السريع!", NULL);
    }
    g_timeout_add(2000, on_hotplug_tick, NULL);
    return G_SOURCE_REMOVE;
}

typedef struct { GeniusDriveInfo drive; int mode; } WorkerArgs;

static gpointer worker_thread(gpointer data) {
    WorkerArgs *a = (WorkerArgs *)data;
    if (a->mode == 1) genius_analyze_drive(&a->drive, gtk_log_cb, NULL);
    else if (a->mode == 2) genius_auto_repair_drive(&a->drive, "/usr/share/genius-ssd-lab/scripts", 0, gtk_log_cb, gtk_prog_cb, NULL);
    else if (a->mode == 3) genius_full_rewrite(&a->drive, 0x00, 0, 128, gtk_log_cb, gtk_prog_cb, NULL);
    else if (a->mode == 4) genius_force_partition(&a->drive, 1, gtk_log_cb, NULL);
    g_free(a);
    return NULL;
}

static void launch_mode(int mode) {
    int idx = gtk_combo_box_get_active(GTK_COMBO_BOX(g_combo));
    if (idx < 0 || idx >= g_drive_count) return;
    WorkerArgs *a = g_new0(WorkerArgs, 1); a->drive = g_drives[idx]; a->mode = mode;
    g_thread_new("genius-worker", worker_thread, a);
}

static void on_btn_refresh(GtkWidget *w, gpointer d) { (void)w; (void)d; refresh_drives(0); }
static void on_btn_analyze(GtkWidget *w, gpointer d) { (void)w; (void)d; launch_mode(1); }
static void on_btn_repair(GtkWidget *w, gpointer d)  { (void)w; (void)d; launch_mode(2); }
static void on_btn_rewrite(GtkWidget *w, gpointer d) { (void)w; (void)d; launch_mode(3); }
static void on_btn_part(GtkWidget *w, gpointer d)    { (void)w; (void)d; launch_mode(4); }

int main(int argc, char **argv) {
    gtk_init(&argc, &argv);
    GtkWidget *win = gtk_window_new(GTK_WINDOW_TOPLEVEL);
    gtk_window_set_title(GTK_WINDOW(win), "جينس SSD & Battery Lab v2.0");
    gtk_window_set_default_size(GTK_WINDOW(win), 880, 580);
    g_signal_connect(win, "destroy", G_CALLBACK(gtk_main_quit), NULL);

    g_stack = gtk_stack_new();
    gtk_stack_set_transition_type(GTK_STACK(g_stack), GTK_STACK_TRANSITION_TYPE_CROSSFADE);
    gtk_container_add(GTK_CONTAINER(win), g_stack);

    /* Splash Screen with 5-second countdown */
    GtkWidget *splash = gtk_box_new(GTK_ORIENTATION_VERTICAL, 18);
    gtk_widget_set_valign(splash, GTK_ALIGN_CENTER);
    GtkWidget *logo = gtk_image_new_from_file("/usr/share/icons/hicolor/scalable/apps/genius-ssd-lab.svg");
    gtk_box_pack_start(GTK_BOX(splash), logo, FALSE, FALSE, 0);
    g_splash_title = gtk_label_new(NULL);
    char mk[512];
    snprintf(mk, sizeof(mk), "<span size='xx-large' weight='bold'>%s</span>", GREETING_UTF8);
    gtk_label_set_markup(GTK_LABEL(g_splash_title), mk);
    gtk_box_pack_start(GTK_BOX(splash), g_splash_title, FALSE, FALSE, 0);
    g_splash_cd = gtk_label_new("");
    gtk_box_pack_start(GTK_BOX(splash), g_splash_cd, FALSE, FALSE, 0);
    gtk_stack_add_named(GTK_STACK(g_stack), splash, "splash");

    /* Main Workspace */
    GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
    gtk_container_set_border_width(GTK_CONTAINER(box), 14);

    GtkWidget *top_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    g_combo = gtk_combo_box_text_new();
    gtk_box_pack_start(GTK_BOX(top_row), g_combo, TRUE, TRUE, 0);
    GtkWidget *b_ref = gtk_button_new_with_label("تحديث الأقراص");
    g_signal_connect(b_ref, "clicked", G_CALLBACK(on_btn_refresh), NULL);
    gtk_box_pack_start(GTK_BOX(top_row), b_ref, FALSE, FALSE, 0);
    gtk_box_pack_start(GTK_BOX(box), top_row, FALSE, FALSE, 0);

    GtkWidget *btn_row = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 8);
    GtkWidget *b1 = gtk_button_new_with_label("تحليل عميق");
    GtkWidget *b2 = gtk_button_new_with_label("تصليح تلقائي شامل");
    GtkWidget *b3 = gtk_button_new_with_label("إعادة كتابة سريعة 16MB");
    GtkWidget *b4 = gtk_button_new_with_label("تقسيم GPT قسري");
    g_signal_connect(b1, "clicked", G_CALLBACK(on_btn_analyze), NULL);
    g_signal_connect(b2, "clicked", G_CALLBACK(on_btn_repair), NULL);
    g_signal_connect(b3, "clicked", G_CALLBACK(on_btn_rewrite), NULL);
    g_signal_connect(b4, "clicked", G_CALLBACK(on_btn_part), NULL);
    gtk_box_pack_start(GTK_BOX(btn_row), b1, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), b2, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), b3, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(btn_row), b4, TRUE, TRUE, 0);
    gtk_box_pack_start(GTK_BOX(box), btn_row, FALSE, FALSE, 0);

    g_prog = gtk_progress_bar_new();
    gtk_progress_bar_set_show_text(GTK_PROGRESS_BAR(g_prog), TRUE);
    gtk_box_pack_start(GTK_BOX(box), g_prog, FALSE, FALSE, 0);

    g_status = gtk_label_new("وصّل هارد SSD باللابتوب لبدء الفحص التلقائي...");
    gtk_box_pack_start(GTK_BOX(box), g_status, FALSE, FALSE, 0);

    GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
    g_log_view = gtk_text_view_new();
    gtk_text_view_set_editable(GTK_TEXT_VIEW(g_log_view), FALSE);
    gtk_text_view_set_monospace(GTK_TEXT_VIEW(g_log_view), TRUE);
    gtk_container_add(GTK_CONTAINER(scroll), g_log_view);
    gtk_box_pack_start(GTK_BOX(box), scroll, TRUE, TRUE, 0);

    gtk_stack_add_named(GTK_STACK(g_stack), box, "main");
    gtk_stack_set_visible_child_name(GTK_STACK(g_stack), "splash");
    gtk_widget_show_all(win);
    on_splash_tick(NULL);
    g_timeout_add(1000, on_splash_tick, NULL);
    gtk_main();
    return 0;
}
