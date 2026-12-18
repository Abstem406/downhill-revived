/* EFFECTS: motion blur, sharpening, bloom, FXAA, colour, vignette, sun rays, debanding,
   speed-linked colour and the weather overlay, a page of the PC settings (Graphics tab).
   Every effect is optional and saved at once. */
#include "hle.h"
#include "menu_page.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MenuPage page;
static char text[8];
static char title_text[32];
static char hint_text[160];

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

static int env_choice(const char *name, int fallback, int max)
{
    const char *v = host_getenv(name);
    if (!v || !*v) return fallback;
    if (same_ci(v, "off")) return 0;
    if (same_ci(v, "low")) return 1;
    if (same_ci(v, "high")) return 2;
    if (same_ci(v, "natural")) return 0;
    if (same_ci(v, "vivid")) return 1;
    if (same_ci(v, "cinematic")) return 2;
    int n = atoi(v);
    return n < 0 ? 0 : n > max ? max : n;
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
static int sharpen_amount(void) { return env_percent("DHD_SHARPEN", 0, 0, 100); }
static int bloom_amount(void) { return env_percent("DHD_BLOOM", 30, 0, 100); }
static int saturation(void) { return env_percent("DHD_SATURATION", 100, 50, 150); }
static int contrast(void) { return env_percent("DHD_CONTRAST", 100, 50, 150); }
static int vignette(void) { return env_percent("DHD_VIGNETTE", 35, 0, 100); }
static int fxaa(void) { return env_choice("DHD_FXAA", 2, 2); }
static int colour(void) { return env_choice("DHD_COLOR", 0, 2); }
static int sunrays(void) { return env_choice("DHD_SUNRAYS", 1, 2); }
static int deband(void) { return env_choice("DHD_DEBAND", 1, 1); }
static int dynamic(void) { return env_choice("DHD_DYNAMIC", 1, 1); }
static int weather(void) { return env_choice("DHD_WEATHER", 1, 1); }

/* A step that wraps at the ends (0 -> 100 on left, 100 -> 0 on right). */
static int wrap(int value, int step, int lo, int hi)
{
    value += step;
    if (value < lo) value = hi;
    else if (value > hi) value = lo;
    return value;
}

static void adjust(int row, int step)
{
    int amount = (row <= 3 || (row >= 6 && row <= 8)) ? step * 10 : step;
    if (row == 0) save_number("DHD_MOTION_BLUR", "motion blur", wrap(motion_amount(), amount, 0, 200));
    else if (row == 1) save_number("DHD_MOTION_FOCUS", "blur focus", wrap(blur_focus(), amount, 50, 150));
    else if (row == 2) save_number("DHD_SHARPEN", "sharpen", wrap(sharpen_amount(), amount, 0, 100));
    else if (row == 3) save_number("DHD_BLOOM", "bloom", wrap(bloom_amount(), amount, 0, 100));
    else if (row == 4) save_number("DHD_FXAA", "fxaa", (fxaa() + amount + 3) % 3);
    else if (row == 5) save_number("DHD_COLOR", "colour", (colour() + amount + 3) % 3);
    else if (row == 6) save_number("DHD_SATURATION", "saturation", wrap(saturation(), amount, 50, 150));
    else if (row == 7) save_number("DHD_CONTRAST", "contrast", wrap(contrast(), amount, 50, 150));
    else if (row == 8) save_number("DHD_VIGNETTE", "vignette", wrap(vignette(), amount, 0, 100));
    else if (row == 9) save_number("DHD_SUNRAYS", "sun rays", (sunrays() + amount + 3) % 3);
    else if (row == 10) save_number("DHD_DEBAND", "deband", deband() ? 0 : 1);
    else if (row == 11) save_number("DHD_DYNAMIC", "dynamic", dynamic() ? 0 : 1);
    else if (row == 12) save_number("DHD_WEATHER", "weather", weather() ? 0 : 1);
}

static const char *tr(const char *s) { return port_translate_text(s); }

static const char *choice_word(int value, const char *const *words, int count)
{
    if (value < 0) value = 0; else if (value >= count) value = count - 1;
    return tr(words[value]);
}

static const char *const hints[13] = {
    "Radial blur that grows with the bike's speed; the rider and HUD stay sharp.",
    "Size of the sharp centre of the blur.",
    "Edge sharpening; 0 turns it off.",
    "Glow around the sun, lights and sparks.",
    "FXAA smooths the edges of fences, trees and text.",
    "Natural, Vivid or Cinematic colour.",
    "Colour intensity.",
    "Light and dark contrast.",
    "Darkens the corners; it grows with speed and keeps the HUD clear.",
    "Light rays from the sun when it is on screen.",
    "Removes colour bands from the sky and shadows.",
    "Saturation and contrast also grow with speed; off keeps them static.",
    "Rain or snow on screen when the track's weather is active.",
};

static void build(MenuPage *p)
{
    snprintf(title_text, sizeof title_text, "%s", tr("EFFECTS"));
    p->title = title_text;
    static const char *labels[13] = {
        "Motion blur:", "Sharp area:", "Sharpen:", "Bloom:", "Antialiasing:", "Color:",
        "Saturation:", "Contrast:", "Vignette:", "Sun rays:", "Debanding:", "Dynamic:", "Weather:",
    };
    static const char *const off_low_high[3] = {"OFF", "LOW", "HIGH"};
    static const char *const colors[3] = {"Natural", "Vivid", "Cinematic"};
    static const char *const on_off[2] = {"OFF", "ON"};
    for (int i = 0; i < 13; i++) {
        int value = i == 0 ? motion_amount() : i == 1 ? blur_focus() : i == 2 ? sharpen_amount()
                  : i == 3 ? bloom_amount() : i == 4 ? fxaa() : i == 5 ? colour()
                  : i == 6 ? saturation() : i == 7 ? contrast() : i == 8 ? vignette()
                  : i == 9 ? sunrays() : i == 10 ? deband() : i == 11 ? dynamic() : weather();
        if (i == 4 || i == 9) {
            menu_page_value(p, tr(labels[i]), choice_word(value, off_low_high, 3), 1);
        } else if (i == 5) {
            menu_page_value(p, tr(labels[i]), choice_word(value, colors, 3), 1);
        } else if (i == 10 || i == 11 || i == 12) {
            menu_page_value(p, tr(labels[i]), choice_word(value, on_off, 2), 1);
        } else {
            snprintf(text, sizeof text, "%d%%", value);
            menu_page_value(p, tr(labels[i]), text, 1);
        }
    }
    menu_page_row(p, tr("< Back"), 1);
}

static void update(MenuPage *p, int cursor)
{
    p->footer = NULL;
    p->hints = 1;
    if (cursor >= 0 && cursor < 13) {
        snprintf(hint_text, sizeof hint_text, "%s", tr(hints[cursor]));
        p->hint = hint_text;
    } else {
        p->hint = NULL;
    }
}

static void accept(MenuPage *p, int row)
{
    if (row == 13) { menu_page_cancel(p); return; }
    adjust(row, 1);
    menu_page_sound(1);
    menu_page_rebuild_at(p, row);
}

static void left(MenuPage *p, int row)
{
    (void)p;
    if (row < 13) { adjust(row, -1); menu_page_sound(0); menu_page_rebuild_at(&page, row); }
}

static void right(MenuPage *p, int row)
{
    (void)p;
    if (row < 13) { adjust(row, 1); menu_page_sound(1); menu_page_rebuild_at(&page, row); }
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
