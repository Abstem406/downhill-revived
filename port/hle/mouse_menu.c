/* MOUSE: the mouse steering settings, a page of the PC settings (pc_settings.c, Controls tab). */
#include "hle.h"
#include "menu_page.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../runtime/portable.h"

static MenuPage page;
static char value[16];
static char title_text[32];

static int env_bool(const char *name, int fallback)
{
    const char *v = host_getenv(name);
    if (!v || !*v) return fallback;
    return !(atoi(v) == 0 || !dhd_stricmp(v, "off") || !dhd_stricmp(v, "false") || !dhd_stricmp(v, "no"));
}

static void save(const char *name, const char *text)
{
    host_service_host_setting_save(GADDR(name), GADDR(text));
    host_putenv_s(name, text);
    hle_env_changed();
}

static const char *on_off(int on) { return port_translate_text(on ? "ON" : "OFF"); }

static void build(MenuPage *p)
{
    snprintf(title_text, sizeof title_text, "%s", port_translate_text("MOUSE"));
    p->title = title_text;
    menu_page_value(p, port_translate_text("Mouse steering:"), on_off(env_bool("DHD_MOUSE_STEER", 0)), 1);
    snprintf(value, sizeof value, "%d", atoi(host_getenv("DHD_MOUSE_SENS")) ? atoi(host_getenv("DHD_MOUSE_SENS")) : 5);
    menu_page_value(p, port_translate_text("Sensitivity:"), value, 1);
    const char *r = host_getenv("DHD_MOUSE_RECENTER");
    int recenter = 2;
    if (r) {
        if (!dhd_stricmp(r, "off") || !strcmp(r, "0")) recenter = 0;
        else if (!dhd_stricmp(r, "slow") || !strcmp(r, "1")) recenter = 1;
        else if (!dhd_stricmp(r, "fast") || !strcmp(r, "3")) recenter = 3;
    }
    static const char *const returns[] = {"OFF", "SLOW", "NORMAL", "FAST"};
    menu_page_value(p, port_translate_text("Return to centre:"), port_translate_text(returns[recenter]), 1);
    menu_page_value(p, port_translate_text("Mouse lean:"), on_off(env_bool("DHD_MOUSE_LEAN", 0)), 1);
    menu_page_value(p, port_translate_text("Mouse buttons:"), on_off(env_bool("DHD_MOUSE_BUTTONS", 1)), 1);
    menu_page_row(p, port_translate_text("< Back"), 1);
}

static void update(MenuPage *p, int cursor) { (void)cursor; p->footer = NULL; }

static void accept(MenuPage *p, int row)
{
    if (row == 5) { menu_page_cancel(p); return; }
    if (row == 0) { save("DHD_MOUSE_STEER", env_bool("DHD_MOUSE_STEER", 0) ? "0" : "1"); }
    else if (row == 1) {
        int n = atoi(host_getenv("DHD_MOUSE_SENS"));
        if (!n) n = 5;
        n = n >= 10 ? 1 : n + 1;
        snprintf(value, sizeof value, "%d", n);
        save("DHD_MOUSE_SENS", value);
    } else if (row == 2) {
        const char *r = host_getenv("DHD_MOUSE_RECENTER");
        int m = r && !dhd_stricmp(r, "off") ? 0 : r && !dhd_stricmp(r, "slow") ? 1 : r && !dhd_stricmp(r, "fast") ? 3 : 2;
        static const char *const names[] = {"off", "slow", "normal", "fast"};
        save("DHD_MOUSE_RECENTER", names[(m + 1) % 4]);
    } else if (row == 3) { save("DHD_MOUSE_LEAN", env_bool("DHD_MOUSE_LEAN", 0) ? "0" : "1"); }
    else if (row == 4) { save("DHD_MOUSE_BUTTONS", env_bool("DHD_MOUSE_BUTTONS", 1) ? "0" : "1"); }
    menu_page_sound(1);
    menu_page_rebuild_at(p, row);
}

static void left(MenuPage *p, int row) { (void)p; if (row == 1) accept(p, row); else if (row < 5) accept(p, row); }
static void right(MenuPage *p, int row) { (void)p; if (row < 5) accept(p, row); }
static void back(MenuPage *p) { menu_page_cancel(p); }

void port_mouse_menu(void)
{
    snprintf(title_text, sizeof title_text, "%s", "MOUSE");
    page.title = title_text;
    page.build = build;
    page.update = update;
    page.accept = accept;
    page.left = left;
    page.right = right;
    page.back = back;
    menu_page_run(&page);
}
