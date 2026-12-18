/* LANGUAGE: the page PC SETTINGS' Language row opens. It lists the lang/*.txt files the native
   host found beside dhd.ini (English first) and selects one; the choice is saved as
   DHD_LANGUAGE and the translation table reloads at once.

   The text hook translates the rows themselves, so once a language is picked its own page is
   drawn in it too. */
#include "hle.h"
#include "menu_page.h"

#include <stdio.h>
#include <string.h>

static MenuPage page;
static int count;
static char title_text[32];
static char row_text[MENU_PAGE_ROWS][64];

static void build(MenuPage *p)
{
    snprintf(title_text, sizeof title_text, "%s", port_translate_text("LANGUAGE"));
    p->title = title_text;
    count = host_service_language_count();
    if (count > MENU_PAGE_ROWS - 1) count = MENU_PAGE_ROWS - 1;
    int current = host_service_language_current();
    for (int i = 0; i < count; i++) {
        char name[48];
        host_service_language_name(i, GADDR(name), sizeof name);
        snprintf(row_text[i], sizeof row_text[i], "%s%s", i == current ? "* " : "  ", name);
        menu_page_row(p, row_text[i], 1);
    }
    snprintf(row_text[count], sizeof row_text[0], "%s", port_translate_text("< Back"));
    menu_page_row(p, row_text[count], 1);
}

static void accept(MenuPage *p, int row)
{
    if (row >= count) {
        menu_page_cancel(p);
        return;
    }
    host_service_language_set(row);
    menu_page_sound(1);
    menu_page_rebuild_at(p, row);
}

static void back(MenuPage *p) { menu_page_cancel(p); }

static void update(MenuPage *p, int cursor) { (void)cursor; p->footer = NULL; }

void port_language_menu(void)
{
    snprintf(title_text, sizeof title_text, "%s", "LANGUAGE");
    page.title = title_text;
    page.build = build;
    page.update = update;
    page.accept = accept;
    page.back = back;
    page.left = NULL;
    page.right = NULL;
    menu_page_run(&page);
}
