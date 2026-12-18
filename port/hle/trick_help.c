/* TRICKS: the pause menu's TRICK LIST. A hub with the basic tricks, the advanced tricks and the
   special moves, each with its buttons for the device in use (keyboard, Xbox, PlayStation or
   Nintendo). The game's full list (Downhill Domination's trick table). */
#include "hle.h"
#include "menu_page.h"
#include "controls_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MenuPage page;
static char title_text[32];
static char row_text[24][128];
static char l1[16], r1[16], l2[16], r2[16], tri[16];

enum { PAGE_HUB, PAGE_BASIC, PAGE_ADV, PAGE_SPECIAL };
static int shown_page = PAGE_HUB;

typedef struct { const char *name; uint16_t buttons; } Trick;
static const Trick basic[] = {
    {"ONE HANDER", PAD_L1},
    {"SARAN WRAP", PAD_L2},
    {"ONE LEGGER", PAD_R1},
    {"TABLE TOP", PAD_L1 | PAD_L2},
    {"SUPERMAN", PAD_L1 | PAD_R1},
    {"NAC NAC", PAD_L1 | PAD_R2},
    {"BAR KNEEL", PAD_L2 | PAD_R2},
    {"CANDY BAR", PAD_L2 | PAD_R1},
    {"CAN CAN", PAD_R1 | PAD_R2},
    {"CLIFF HANGER", PAD_L1 | PAD_L2 | PAD_R1},
    {"SCISSORS", PAD_L1 | PAD_L2 | PAD_R2},
    {"SWITCHBLADE", PAD_L1 | PAD_R1 | PAD_R2},
    {"INDIAN AIR", PAD_L2 | PAD_R1 | PAD_R2},
    {"MCMETZ", PAD_L1 | PAD_L2 | PAD_R1 | PAD_R2},
};
static const Trick advanced[] = {
    {"NO FOOTER", PAD_R1},
    {"BARNEY", PAD_R2},
    {"NO HANDER", PAD_L1},
    {"HEEL CLICKER", PAD_L2},
    {"DOUBLE CAN CAN", PAD_R1 | PAD_R2},
    {"BAR HOP", PAD_R1 | PAD_L1},
    {"SPREAD EAGLE", PAD_R1 | PAD_L2},
    {"TOBOGGAN", PAD_R2 | PAD_L1},
    {"CORDOVA", PAD_R2 | PAD_L2},
    {"LOOK DOWN", PAD_L1 | PAD_L2},
    {"HART ATTACK", PAD_R1 | PAD_R2 | PAD_L1},
    {"WHIPPED CAT NAC", PAD_R1 | PAD_R2 | PAD_L2},
    {"LAZY BOY", PAD_R1 | PAD_L1 | PAD_L2},
    {"AIR WALK", PAD_R2 | PAD_L1 | PAD_L2},
};
enum { BASIC = sizeof basic / sizeof *basic, ADVANCED = sizeof advanced / sizeof *advanced };

static const char *tr(const char *s) { return port_translate_text(s); }

static void keyboard_labels(void)
{
    ControlsLayout layout;
    if (!host_service_controls_layout(CONTROL_KEYBOARD, GADDR(&layout))) {
        snprintf(l1, sizeof l1, "Q"); snprintf(r1, sizeof r1, "E");
        snprintf(l2, sizeof l2, "SHIFT"); snprintf(r2, sizeof r2, "SPACE");
        snprintf(tri, sizeof tri, "S");
        return;
    }
    const char *names[5] = {"?", "?", "?", "?", "?"};
    int targets[5] = {3, 4, 5, 6, 7};  /* Triangle, L1, R1, L2, R2 */
    for (int t = 0; t < 5; t++) {
        int code = layout.input[targets[t]][0];
        for (int k = 0; k < CONTROL_KEYS; k++)
            if (control_keys[k].vk == code) { names[t] = control_keys[k].label; break; }
    }
    snprintf(tri, sizeof tri, "%s", names[0]);
    snprintf(l1, sizeof l1, "%s", names[1]);
    snprintf(r1, sizeof r1, "%s", names[2]);
    snprintf(l2, sizeof l2, "%s", names[3]);
    snprintf(r2, sizeof r2, "%s", names[4]);
}

static void pad_labels(int kind)
{
    if (kind == PAD_KIND_XBOX) {
        snprintf(l1, sizeof l1, "LB"); snprintf(r1, sizeof r1, "RB");
        snprintf(l2, sizeof l2, "LT"); snprintf(r2, sizeof r2, "RT");
        snprintf(tri, sizeof tri, "Y");
    } else if (kind == PAD_KIND_NINTENDO) {
        snprintf(l1, sizeof l1, "L"); snprintf(r1, sizeof r1, "R");
        snprintf(l2, sizeof l2, "ZL"); snprintf(r2, sizeof r2, "ZR");
        snprintf(tri, sizeof tri, "X");
    } else {
        snprintf(l1, sizeof l1, "L1"); snprintf(r1, sizeof r1, "R1");
        snprintf(l2, sizeof l2, "L2"); snprintf(r2, sizeof r2, "R2");
        snprintf(tri, sizeof tri, "TRIANGULO");
    }
}

static void labels(void)
{
    const char *keyboard = host_getenv("DHD_BUTTONS");
    int pad = host_service_controls_pad(1);
    if ((keyboard && !strcmp(keyboard, "keyboard")) || pad <= 0) keyboard_labels();
    else pad_labels(pad - 1);
}

static void combo(uint16_t b, int with_triangle, char *out, size_t size)
{
    size_t at = 0;
    out[0] = 0;
    const char *parts[5] = {with_triangle ? tri : NULL, b & PAD_L1 ? l1 : NULL, b & PAD_R1 ? r1 : NULL,
                            b & PAD_L2 ? l2 : NULL, b & PAD_R2 ? r2 : NULL};
    for (int i = 0; i < 5; i++) {
        if (!parts[i]) continue;
        at += (size_t)snprintf(out + at, size - at, "%s%s", at ? " + " : "", parts[i]);
    }
}

static void add_tricks(MenuPage *p, const Trick *list, int count, int with_triangle)
{
    for (int i = 0; i < count; i++) {
        char c[40];
        combo(list[i].buttons, with_triangle, c, sizeof c);
        snprintf(row_text[i], sizeof row_text[i], "%s   %s", tr(list[i].name), c);
        menu_page_row(p, row_text[i], 1);
    }
}

static void build(MenuPage *p)
{
    labels();
    int rows = 0;
    if (shown_page == PAGE_HUB) {
        snprintf(title_text, sizeof title_text, "%s", tr("TRICKS"));
        p->title = title_text;
        snprintf(row_text[0], sizeof row_text[0], "%s  >", tr("Basic tricks"));
        snprintf(row_text[1], sizeof row_text[1], "%s  >", tr("Advanced tricks"));
        snprintf(row_text[2], sizeof row_text[2], "%s  >", tr("Special moves"));
        snprintf(row_text[3], sizeof row_text[3], "%s", tr("< Back"));
        for (int i = 0; i < 4; i++) menu_page_row(p, row_text[i], 1);
        return;
    }
    if (shown_page == PAGE_BASIC) {
        snprintf(title_text, sizeof title_text, "%s", tr("BASIC TRICKS"));
        p->title = title_text;
        snprintf(row_text[0], sizeof row_text[0], "%s: %s %s %s %s   %s: %s",
                 tr("Trick buttons"), l1, r1, l2, r2, tr("SuperStyle"), tri);
        menu_page_text(p, row_text[0]);
        add_tricks(p, basic, BASIC, 0);
        rows = BASIC;
    } else if (shown_page == PAGE_ADV) {
        snprintf(title_text, sizeof title_text, "%s", tr("ADVANCED TRICKS"));
        p->title = title_text;
        snprintf(row_text[0], sizeof row_text[0], "%s: %s + %s %s %s %s", tr("In the air"),
                 tri, l1, r1, l2, r2);
        menu_page_text(p, row_text[0]);
        add_tricks(p, advanced, ADVANCED, 1);
        rows = ADVANCED;
    } else {
        snprintf(title_text, sizeof title_text, "%s", tr("SPECIAL MOVES"));
        p->title = title_text;
        static const char *special[][2] = {
            {"Signature Trick", "SIGNATURE"},
            {"Stoppie", "STOPPIE"},
            {"Manual", "MANUAL"},
            {"Grind", "GRIND"},
            {"Spin Left", "SPIN LEFT"},
            {"Spin Right", "SPIN RIGHT"},
            {"Front Flip", "FRONT FLIP"},
            {"Back Flip", "BACK FLIP"},
        };
        for (int i = 0; i < 8; i++) {
            const char *name = tr(special[i][0]);
            char c[96];
            if (i == 0) snprintf(c, sizeof c, "%s + %s + %s + %s + %s", tri, l1, l2, r1, r2);
            else if (i == 1) snprintf(c, sizeof c, "%s x2", tr("UP"));
            else if (i == 2) snprintf(c, sizeof c, "%s x2", tr("DOWN"));
            else if (i == 3) snprintf(c, sizeof c, "%s", tr("HOP ONTO A RAIL"));
            else if (i == 4) snprintf(c, sizeof c, "%s %s, %s, %s %s", tr("HOLD"), r2, tr("LEFT"), tr("THEN"), tr("RIGHT"));
            else if (i == 5) snprintf(c, sizeof c, "%s %s, %s, %s %s", tr("HOLD"), r2, tr("RIGHT"), tr("THEN"), tr("LEFT"));
            else if (i == 6) snprintf(c, sizeof c, "%s %s, %s, %s %s", tr("HOLD"), r2, tr("DOWN"), tr("THEN"), tr("UP"));
            else snprintf(c, sizeof c, "%s %s, %s, %s %s", tr("HOLD"), r2, tr("UP"), tr("THEN"), tr("DOWN"));
            snprintf(row_text[i], sizeof row_text[i], "%s   %s", name, c);
            menu_page_row(p, row_text[i], 1);
        }
        rows = 8;
    }
    snprintf(row_text[rows], sizeof row_text[rows], "%s", tr("< Back"));
    menu_page_row(p, row_text[rows], 1);
}

static void update(MenuPage *p, int cursor) { (void)cursor; p->footer = NULL; }

static void accept(MenuPage *p, int row)
{
    if (shown_page == PAGE_HUB) {
        if (row == 0) shown_page = PAGE_BASIC;
        else if (row == 1) shown_page = PAGE_ADV;
        else if (row == 2) shown_page = PAGE_SPECIAL;
        else { menu_page_cancel(p); return; }
        menu_page_sound(1);
        menu_page_rebuild_at(p, 0);
        return;
    }
    int back_row = (shown_page == PAGE_BASIC) ? BASIC : (shown_page == PAGE_ADV) ? ADVANCED : 8;
    if (row == back_row) {
        shown_page = PAGE_HUB;
        menu_page_sound(0);
        menu_page_rebuild_at(p, 0);
        return;
    }
    menu_page_sound(1);  /* the trick rows are a list; Cross keeps the cursor */
}

static void back(MenuPage *p)
{
    if (shown_page != PAGE_HUB) {
        shown_page = PAGE_HUB;
        menu_page_rebuild_at(p, 0);
    } else menu_page_cancel(p);
}

void port_trick_help(void)
{
    shown_page = PAGE_HUB;
    snprintf(title_text, sizeof title_text, "%s", "TRICKS");
    page.title = title_text;
    page.build = build;
    page.update = update;
    page.accept = accept;
    page.back = back;
    menu_page_run(&page);
}
