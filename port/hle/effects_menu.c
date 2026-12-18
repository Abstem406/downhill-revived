/* EFFECTS: the motion blur and the present pass's sharpening and bloom, a page of the PC
   settings (pc_settings.c, Graphics tab). Percentages, changed with left/right or Cross. */
#include "hle.h"
#include "menu_page.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MenuPage page;
static char text[8];
static char title_text[32];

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

static void set_percent(const char *name, const char *label, int value, int lo, int hi)
{
    if (value < lo) value = hi; else if (value > hi) value = lo;
    char value_text[8];
    snprintf(value_text, sizeof value_text, "%d", value);
    host_service_host_setting_save(GADDR(name), GADDR(value_text));
    host_putenv_s(name, value_text);
    hle_env_changed();
    hle_log("effects: %s %d%%\n", label, value);
}

static int motion_amount(void) { return env_percent("DHD_MOTION_BLUR", 140, 0, 200); }
static int blur_focus(void) { return env_percent("DHD_MOTION_FOCUS", 100, 50, 150); }
static int sharpen_amount(void) { return env_percent("DHD_SHARPEN", 0, 0, 100); }
static int bloom_amount(void) { return env_percent("DHD_BLOOM", 0, 0, 100); }

static void adjust(int row, int step)
{
    if (row == 0) set_percent("DHD_MOTION_BLUR", "motion blur", motion_amount() + step, 0, 200);
    else if (row == 1) set_percent("DHD_MOTION_FOCUS", "blur focus", blur_focus() + step, 50, 150);
    else if (row == 2) set_percent("DHD_SHARPEN", "sharpen", sharpen_amount() + step, 0, 100);
    else if (row == 3) set_percent("DHD_BLOOM", "bloom", bloom_amount() + step, 0, 100);
}

static const char *tr(const char *s) { return port_translate_text(s); }

static void build(MenuPage *p)
{
    snprintf(title_text, sizeof title_text, "%s", tr("EFFECTS"));
    p->title = title_text;
    static const char *labels[5] = {"Motion blur:", "Sharp area:", "Sharpen:", "Bloom:", "< Back"};
    int values[4] = {motion_amount(), blur_focus(), sharpen_amount(), bloom_amount()};
    for (int i = 0; i < 4; i++) {
        snprintf(text, sizeof text, "%d%%", values[i]);
        menu_page_value(p, tr(labels[i]), text, 1);
    }
    menu_page_row(p, tr(labels[4]), 1);
}

static void update(MenuPage *p, int cursor)
{
    (void)cursor;
    p->footer = NULL;
}

static void accept(MenuPage *p, int row)
{
    if (row == 4) { menu_page_cancel(p); return; }
    adjust(row, 10);
    menu_page_sound(1);
    menu_page_rebuild_at(p, row);
}

static void left(MenuPage *p, int row)
{
    (void)p;
    if (row < 4) { adjust(row, -10); menu_page_sound(0); menu_page_rebuild_at(&page, row); }
}

static void right(MenuPage *p, int row)
{
    (void)p;
    if (row < 4) { adjust(row, 10); menu_page_sound(1); menu_page_rebuild_at(&page, row); }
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
    menu_page_run(&page);
}
