/* Dunes Linux: GTK apps follow Appearance changes (Light/Dark, accent colour, highlight colour,
 * sidebar icon size) while they are open.
 *
 * GTK reads ~/.config/gtk-3.0/gtk.css and ~/.config/gtk-4.0/gtk.css once, when an app starts.
 * Dunes keeps its Mojave look and the accent colour in those files, so a change in System
 * Preferences only reached apps opened afterwards. This small GIO module is loaded by GIO into
 * every GTK app on the system; in a GTK 3 or GTK 4 app it watches that app's gtk.css and, when
 * it changes, loads the new one on top of the old (one priority level above it).
 *
 * It does nothing in a program that isn't a GTK 3/4 app, links against no GTK version (the few
 * GTK calls are looked up at run time, so one module serves both), and is switched off with
 * DUNES_NO_STYLE_FOLLOW=1.
 */
#include <dlfcn.h>
#include <stdlib.h>
#include <string.h>
#include <gio/gio.h>

#define PRIORITY_USER_PLUS_ONE 801
#define MAX_TRIES 60            /* wait up to 30 s for the app to open its display */

typedef guint (*major_fn)(void);
typedef gpointer (*ptr_void_fn)(void);
typedef void (*add_provider_fn)(gpointer, gpointer, guint);
typedef void (*load_string4_fn)(gpointer, const char *);
typedef void (*load_data4_fn)(gpointer, const char *, gssize);
typedef gboolean (*load_data3_fn)(gpointer, const gchar *, gssize, GError **);

static guint gtk_major;
static gpointer provider;
static GFileMonitor *monitor;
static char *css_path;
static guint reload_id;
static int tries;
static gboolean debug;
#define DBG(...) do { if (debug) g_message("dunes-style-follow: " __VA_ARGS__); } while (0)

static gpointer sym(const char *name)
{
    return dlsym(RTLD_DEFAULT, name);
}

static void load_css(void)
{
    char *text = NULL;
    gsize len = 0;
    if (!g_file_get_contents(css_path, &text, &len, NULL)) {
        text = g_strdup("");
        len = 0;
    }
    if (gtk_major == 4) {
        load_string4_fn from_string = (load_string4_fn) sym("gtk_css_provider_load_from_string");
        load_data4_fn from_data = (load_data4_fn) sym("gtk_css_provider_load_from_data");
        if (from_string)
            from_string(provider, text);
        else if (from_data)
            from_data(provider, text, (gssize) len);
    } else {
        load_data3_fn from_data = (load_data3_fn) sym("gtk_css_provider_load_from_data");
        if (from_data)
            from_data(provider, text, (gssize) len, NULL);
    }
    g_free(text);
}

static gboolean reload(gpointer data)
{
    (void) data;
    reload_id = 0;
    if (!provider) {
        ptr_void_fn new_provider = (ptr_void_fn) sym("gtk_css_provider_new");
        if (!new_provider)
            return G_SOURCE_REMOVE;
        provider = new_provider();
        if (gtk_major == 4) {
            ptr_void_fn get_display = (ptr_void_fn) sym("gdk_display_get_default");
            add_provider_fn add = (add_provider_fn) sym("gtk_style_context_add_provider_for_display");
            gpointer display = get_display ? get_display() : NULL;
            if (!display || !add)
                return G_SOURCE_REMOVE;
            add(display, provider, PRIORITY_USER_PLUS_ONE);
        } else {
            ptr_void_fn get_screen = (ptr_void_fn) sym("gdk_screen_get_default");
            add_provider_fn add = (add_provider_fn) sym("gtk_style_context_add_provider_for_screen");
            gpointer screen = get_screen ? get_screen() : NULL;
            if (!screen || !add)
                return G_SOURCE_REMOVE;
            add(screen, provider, PRIORITY_USER_PLUS_ONE);
        }
    }
    load_css();
    DBG("reloaded %s", css_path);
    return G_SOURCE_REMOVE;
}

static void on_changed(GFileMonitor *m, GFile *f, GFile *other, GFileMonitorEvent ev, gpointer data)
{
    (void) m; (void) f; (void) other; (void) data;
    DBG("event %d", ev);
    if (ev == G_FILE_MONITOR_EVENT_ATTRIBUTE_CHANGED || ev == G_FILE_MONITOR_EVENT_PRE_UNMOUNT ||
        ev == G_FILE_MONITOR_EVENT_UNMOUNTED)
        return;
    if (reload_id)
        g_source_remove(reload_id);
    reload_id = g_timeout_add(150, reload, NULL);
}

static gboolean start(gpointer data)
{
    (void) data;
    /* the desktop itself is not a GTK app, even when GTK is loaded into it */
    const char *prg = g_get_prgname();
    if (prg && (g_str_has_prefix(prg, "gnome-shell") || g_str_has_prefix(prg, "gdm") ||
                g_str_has_prefix(prg, "mutter") || strcmp(prg, "Xwayland") == 0))
        return G_SOURCE_REMOVE;
    major_fn major = (major_fn) sym("gtk_get_major_version");
    if (!major) {
        DBG("no gtk");
        return G_SOURCE_REMOVE;          /* not a GTK app */
    }
    gtk_major = major();
    if (gtk_major != 3 && gtk_major != 4)
        return G_SOURCE_REMOVE;
    ptr_void_fn get_display = (ptr_void_fn) sym("gdk_display_get_default");
    if (!get_display || !get_display())
        return ++tries < MAX_TRIES ? G_SOURCE_CONTINUE : G_SOURCE_REMOVE;

    css_path = g_build_filename(g_get_user_config_dir(), gtk_major == 4 ? "gtk-4.0" : "gtk-3.0", "gtk.css", NULL);
    GFile *file = g_file_new_for_path(css_path);
    monitor = g_file_monitor_file(file, G_FILE_MONITOR_WATCH_MOVES, NULL, NULL);
    g_object_unref(file);
    DBG("gtk %u, watching %s (%s)", gtk_major, css_path, monitor ? "ok" : "failed");
    if (monitor)
        g_signal_connect(monitor, "changed", G_CALLBACK(on_changed), NULL);
    return G_SOURCE_REMOVE;
}

G_MODULE_EXPORT void g_io_module_load(GIOModule *module)
{
    /* stay loaded: the watch below lives for the whole run of the app */
    g_type_module_use(G_TYPE_MODULE(module));
    debug = getenv("DUNES_STYLE_FOLLOW_DEBUG") != NULL;
    const char *off = getenv("DUNES_NO_STYLE_FOLLOW");
    if (off && *off && strcmp(off, "0") != 0)
        return;
    static gsize once = 0;
    if (g_once_init_enter(&once)) {
        GSource *s = g_timeout_source_new(500);
        g_source_set_callback(s, start, NULL, NULL);
        g_source_attach(s, NULL);
        g_source_unref(s);
        g_once_init_leave(&once, 1);
    }
}

G_MODULE_EXPORT void g_io_module_unload(GIOModule *module)
{
    (void) module;
}
