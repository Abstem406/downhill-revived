/* TRICKS: the pause menu's TRICK LIST, with the controls for the air tricks and every trick the
   game has, labelled for the device in use (the keyboard's keys, or the pad's buttons). */
#include "hle.h"
#include "menu_page.h"
#include "controls_table.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static MenuPage page;
static char title_text[32];
static char row_text[16][96];
static char l1[16], r1[16], l2[16], r2[16];

typedef struct { const char *name; uint16_t buttons; } Trick;
static const Trick tricks[] = {
    {"ONE HANDER", PAD_L1},
    {"SUPERMAN", PAD_L1 | PAD_R1},
    {"ONE LEGGER", PAD_R1},
    {"CAN CAN", PAD_R1 | PAD_R2},
    {"SARAN WRAP", PAD_L2},
    {"BAR KNEEL", PAD_L2 | PAD_R2},
    {"TABLE TOP", PAD_L1 | PAD_L2},
    {"NAC NAC", PAD_L1 | PAD_R2},
    {"CANDY BAR", PAD_L2 | PAD_R1},
    {"CLIFF HANGER", PAD_L1 | PAD_L2 | PAD_R1},
    {"SCISSORS", PAD_L1 | PAD_L2 | PAD_R2},
    {"SIGNATURE", PAD_L1 | PAD_L2 | PAD_R1 | PAD_R2},
};
enum { TRICKS = sizeof tricks / sizeof *tricks };

static const char *tr(const char *s) { return port_translate_text(s); }

static void keyboard_labels(void)
{
    ControlsLayout layout;
    if (!host_service_controls_layout(CONTROL_KEYBOARD, GADDR(&layout))) {
        snprintf(l1, sizeof l1, "Q"); snprintf(r1, sizeof r1, "E");
        snprintf(l2, sizeof l2, "SHIFT"); snprintf(r2, sizeof r2, "SPACE");
        return;
    }
    const char *names[4] = {"?", "?", "?", "?"};
    int targets[4] = {4, 5, 6, 7};  /* L1, R1, L2, R2 */
    for (int t = 0; t < 4; t++) {
        int code = layout.input[targets[t]][0];
        for (int k = 0; k < CONTROL_KEYS; k++)
            if (control_keys[k].vk == code) { names[t] = control_keys[k].label; break; }
    }
    snprintf(l1, sizeof l1, "%s", names[0]);
    snprintf(r1, sizeof r1, "%s", names[1]);
    snprintf(l2, sizeof l2, "%s", names[2]);
    snprintf(r2, sizeof r2, "%s", names[3]);
}

static void pad_labels(int kind)
{
    if (kind == PAD_KIND_XBOX) {
        snprintf(l1, sizeof l1, "LB"); snprintf(r1, sizeof r1, "RB");
        snprintf(l2, sizeof l2, "LT"); snprintf(r2, sizeof r2, "RT");
    } else if (kind == PAD_KIND_NINTENDO) {
        snprintf(l1, sizeof l1, "L"); snprintf(r1, sizeof r1, "R");
        snprintf(l2, sizeof l2, "ZL"); snprintf(r2, sizeof r2, "ZR");
    } else {
        snprintf(l1, sizeof l1, "L1"); snprintf(r1, sizeof r1, "R1");
        snprintf(l2, sizeof l2, "L2"); snprintf(r2, sizeof r2, "R2");
    }
}

static void labels(void)
{
    const char *keyboard = host_getenv("DHD_BUTTONS");
    int pad = host_service_controls_pad(1);
    if ((keyboard && !strcmp(keyboard, "keyboard")) || pad <= 0) keyboard_labels();
    else pad_labels(pad - 1);
}

static void combo(uint16_t b, char *out, size_t size)
{
    size_t at = 0;
    out[0] = 0;
    const char *parts[4] = {b & PAD_L1 ? l1 : NULL, b & PAD_R1 ? r1 : NULL,
                            b & PAD_L2 ? l2 : NULL, b & PAD_R2 ? r2 : NULL};
    for (int i = 0; i < 4; i++) {
        if (!parts[i]) continue;
        at += (size_t)snprintf(out + at, size - at, "%s%s", at ? " + " : "", parts[i]);
    }
}

static void build(MenuPage *p)
{
    labels();
    snprintf(title_text, sizeof title_text, "%s", tr("TRICKS"));
    p->title = title_text;
    char header[96];
    snprintf(header, sizeof header, "%s: %s %s %s %s", tr("Trick buttons"), l1, r1, l2, r2);
    menu_page_text(p, header);
    for (int i = 0; i < TRICKS; i++) {
        char c[32];
        combo(tricks[i].buttons, c, sizeof c);
        snprintf(row_text[i], sizeof row_text[i], "%s   %s", tr(tricks[i].name), c);
        menu_page_row(p, row_text[i], 1);
    }
    menu_page_row(p, tr("< Back"), 1);
}

static void update(MenuPage *p, int cursor) { (void)cursor; p->footer = NULL; }

static void accept(MenuPage *p, int row)
{
    if (row == TRICKS + 1) { menu_page_cancel(p); return; }
    menu_page_sound(1);  /* the trick rows are a list; Cross only keeps the cursor */
}

static void back(MenuPage *p) { menu_page_cancel(p); }

void port_trick_help(void)
{
    snprintf(title_text, sizeof title_text, "%s", "TRICKS");
    page.title = title_text;
    page.build = build;
    page.update = update;
    page.accept = accept;
    page.back = back;
    menu_page_run(&page);
}
