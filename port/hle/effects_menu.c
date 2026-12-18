/* EFFECTS: the radial motion blur, its sharp centre and the speed vignette, a page of the PC
   settings (Graphics tab). Every effect is optional and saved at once. */
#include "hle.h"
#include "menu_page.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MenuPage page;
static char text[8];
static char title_text[32];
static char hint_text[128];

static int same_ci(const char *a, const char *b)
{
    while (*a && *b) {
        char x = *a++, y = *b++;
        if (x >= 'A' && x <= 'Z') x += 'a' - 'A';
        if (y >= 'A' && y <= 'Z') y += 'a' - 'A';
        if (x != y) return 0;
    }
    return *a == *b;
}

static int env_percent(const char *name, int fallback, int lo, int hi)
{
    const char *v = host_getenv(name);
    int n = fallback;
    if (v && *v) {
        if (same_ci(v, "off")) n = 0;
        else if (same_ci(v, "low")) n = 35;
        else if (same_ci(v, "medium")) n = 70;
        else if (same_ci(v, "high")) n = 110;
        else n = atoi(v);
    }
    if (n < lo) n = lo; else if (n > hi) n = hi;
    return n;
}

static void save_number(const char *name, const char *label, int value)
{
    char value_text[8];
    snprintf(value_text, sizeof value_text, "%d", value);
    host_service_host_setting_save(GADDR(name), GADDR(value_text));
    host_putenv_s(name, value_text);
    hle_env_changed();
    hle_log("effects: %s %d\n", label, value);
}

static int motion_amount(void) { return env_percent("DHD_MOTION_BLUR", 140, 0, 200); }
static int blur_focus(void) { return env_percent("DHD_MOTION_FOCUS", 100, 50, 150); }
static int saturation(void) { return env_percent("DHD_SATURATION", 100, 0, 200); }
static int vignette(void) { return env_percent("DHD_VIGNETTE", 70, 0, 200); }

/* A step that wraps at the ends (0 -> 200 on left, 200 -> 0 on right). */
static int wrap(int value, int step, int lo, int hi)
{
    value += step;
    if (value < lo) value = hi;
    else if (value > hi) value = lo;
    return value;
}

static void adjust(int row, int step)
{
    int amount = step * 10;
    if (row == 0) save_number("DHD_MOTION_BLUR", "motion blur", wrap(motion_amount(), amount, 0, 200));
    else if (row == 1) save_number("DHD_MOTION_FOCUS", "blur focus", wrap(blur_focus(), amount, 50, 150));
    else if (row == 2) save_number("DHD_SATURATION", "saturation", wrap(saturation(), amount, 0, 200));
    else if (row == 3) save_number("DHD_VIGNETTE", "vignette", wrap(vignette(), amount, 0, 200));
}

static const char *tr(const char *s) { return port_translate_text(s); }

static const char *const hints[4] = {
    "Radial blur that grows with the bike's speed; the rider and side HUD stay sharp.",
    "Size of the sharp centre of the blur.",
    "Saturation with speed; 100 % leaves it unchanged.",
    "Darkens the corners with speed, HUD included.",
};

static void build(MenuPage *p)
{
    snprintf(title_text, sizeof title_text, "%s", tr("EFFECTS"));
    p->title = title_text;
    static const char *labels[4] = {"Motion blur:", "Sharp area:", "Saturation:", "Vignette:"};
    int values[4] = {motion_amount(), blur_focus(), saturation(), vignette()};
    for (int i = 0; i < 4; i++) {
        snprintf(text, sizeof text, "%d%%", values[i]);
        menu_page_value(p, tr(labels[i]), text, 1);
    }
    menu_page_row(p, tr("< Back"), 1);
}

static void update(MenuPage *p, int cursor)
{
    p->footer = NULL;
    p->hints = 1;
    if (cursor >= 0 && cursor < 4) {
        snprintf(hint_text, sizeof hint_text, "%s", tr(hints[cursor]));
        p->hint = hint_text;
    } else {
        p->hint = NULL;
    }
}

static void accept(MenuPage *p, int row)
{
    if (row == 4) { menu_page_cancel(p); return; }
    adjust(row, 1);
    menu_page_sound(1);
    menu_page_rebuild_at(p, row);
}

static void left(MenuPage *p, int row)
{
    (void)p;
    if (row < 4) { adjust(row, -1); menu_page_sound(0); menu_page_rebuild_at(&page, row); }
}

static void right(MenuPage *p, int row)
{
    (void)p;
    if (row < 4) { adjust(row, 1); menu_page_sound(1); menu_page_rebuild_at(&page, row); }
}

static void back(MenuPage *p) { menu_page_cancel(p); }

void port_effects_menu(void)
{
    snprintf(title_text, sizeof title_text, "%s", "EFFECTS");
    page.title = title_text;
    page.build = build;
    page.update = update;
    page.accept = accept;
    page.left = left;
    page.right = right;
    page.back = back;
    page.hints = 1;
    menu_page_run(&page);
}
