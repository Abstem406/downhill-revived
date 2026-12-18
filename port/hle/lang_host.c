/* Languages for the text hook (port/hle/lang.c): the files in lang/ beside dhd.ini.
   A file is UTF-8, one line per text:
       ENGLISH SOURCE<TAB>TRADUCCION
   '#' starts a comment; \n, \t, \\ and \xNN are escapes. Blank lines are ignored. English (no
   file) is always index 0. The game's font is upper-case ASCII, so the translation is converted
   to it here: accents are folded to their base letter (SELECCION, ANADIR) and the few Spanish
   marks become their ASCII forms (¿ -> ?, ¡ -> !). A source string with no line falls back to
   itself.

   The loader and the table live in the native host; the game core asks through
   host_service_translate (host_api.h). The dump tool writes lang/template.txt with every string
   the game draws from its tables. */
#include "hle.h"
#include "../runtime/portable.h"

#include <SDL3/SDL.h>
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Entry {
    const char *source, *translation;
    struct Entry *next;
} Entry;

enum { HASH = 2048, LANGS = 64 };
static Entry *table[HASH];
static Entry **owned;                 /* every entry, for freeing; table chains point to these */
static int owned_count, owned_capacity;
static char *codes[LANGS];
static char *names[LANGS];
static int code_count;
static int current;
static char directory[HOST_PATH_MAX];

static unsigned hash(const char *s)
{
    unsigned h = 2166136261u;
    for (; *s; s++) h = (h ^ (unsigned char)*s) * 16777619u;
    return h % HASH;
}

static Entry *entry_new(const char *source, const char *translation)
{
    if (owned_count == owned_capacity) {
        int more = owned_capacity ? owned_capacity * 2 : 64;
        Entry **grown = realloc(owned, (size_t)more * sizeof *grown);
        if (!grown) return NULL;
        owned = grown;
        owned_capacity = more;
    }
    Entry *e = calloc(1, sizeof *e);
    if (!e) return NULL;
    e->source = dhd_strdup(source);
    e->translation = dhd_strdup(translation);
    if (!e->source || !e->translation) {
        free((void *)e->source);
        free((void *)e->translation);
        free(e);
        return NULL;
    }
    owned[owned_count++] = e;
    return e;
}

static void clear_entries(void)
{
    for (int i = 0; i < owned_count; i++) {
        free((void *)owned[i]->source);
        free((void *)owned[i]->translation);
        free(owned[i]);
    }
    owned_count = 0;
    memset(table, 0, sizeof table);
}

static void add_entry(const char *source, const char *translation)
{
    if (!*source) return;
    unsigned h = hash(source);
    for (Entry *e = table[h]; e; e = e->next)
        if (!strcmp(e->source, source)) {
            char *copy = dhd_strdup(translation);
            if (copy) {
                free((void *)e->translation);
                e->translation = copy;
            }
            return;
        }
    Entry *e = entry_new(source, translation);
    if (!e) return;
    e->next = table[h];
    table[h] = e;
}

/* A code from a file name: "es.txt" -> "es"; letters, digits, '-' and '_' only. */
static void game_text(const char *in, char *out, size_t size);

static void add_language(const char *name)
{
    size_t n = strlen(name);
    if (n < 4 || dhd_stricmp(name + n - 4, ".txt")) return;
    n -= 4;
    if (n == 0 || n >= 16) return;
    char code[16];
    for (size_t i = 0; i < n; i++) {
        unsigned char c = (unsigned char)name[i];
        if (!isalnum(c) && c != '-' && c != '_') return;
        code[i] = (char)tolower(c);
    }
    code[n] = 0;
    if (!strcmp(code, "template")) return;  /* the dump's empty template is not a language */
    for (int i = 0; i < code_count; i++)
        if (!strcmp(codes[i], code)) return;
    if (code_count >= LANGS) return;
    char *copy = dhd_strdup(code);
    if (!copy) return;
    char display[64] = "";
    char path[HOST_PATH_MAX];
    snprintf(path, sizeof path, "%s/lang/%s.txt", directory, code);
    FILE *f = fopen(path, "rb");
    if (f) {
        char line[512];
        while (fgets(line, sizeof line, f)) {
            if (strncmp(line, "# name:", 7)) continue;
            char *at = line + 7;
            while (*at == ' ' || *at == '\t') at++;
            char *end = at + strlen(at);
            while (end > at && (end[-1] == '\n' || end[-1] == '\r' || end[-1] == ' ')) end--;
            *end = 0;
            game_text(at, display, sizeof display);
            break;
        }
        fclose(f);
    }
    if (!*display) snprintf(display, sizeof display, "%s", code);
    for (char *c = display; *c; c++) *c = (char)toupper((unsigned char)*c);
    codes[code_count] = copy;
    names[code_count] = dhd_strdup(display);
    code_count++;
}

static SDL_EnumerationResult SDLCALL language_file(void *userdata, const char *dirname, const char *fname)
{
    (void)userdata, (void)dirname;
    add_language(fname);
    return SDL_ENUM_CONTINUE;
}

static int compare_codes(const void *a, const void *b)
{
    const char *const *aa = a, *const *bb = b;
    /* English first, then alphabetically. */
    int ea = !strcmp(*aa, "en"), eb = !strcmp(*bb, "en");
    if (ea != eb) return eb - ea;
    return strcmp(*aa, *bb);
}

static void scan_languages(void)
{
    for (int i = 0; i < code_count; i++) free(codes[i]), free(names[i]);
    code_count = 0;
    if (code_count < LANGS) {
        codes[code_count] = dhd_strdup("en");
        names[code_count] = dhd_strdup("ENGLISH");
        code_count++;
    }
    char path[HOST_PATH_MAX];
    snprintf(path, sizeof path, "%s/lang", directory);
    SDL_EnumerateDirectory(path, language_file, NULL);
    qsort(codes, (size_t)code_count, sizeof *codes, compare_codes);
}

static int find_code(const char *code)
{
    for (int i = 0; i < code_count; i++)
        if (!dhd_stricmp(codes[i], code)) return i;
    return 0;  /* English */
}

/* UTF-8 one code point at *s. */
static unsigned utf8(const char **s)
{
    const unsigned char *p = (const unsigned char *)*s;
    unsigned c = *p++;
    int more = c >= 0xF0 ? 3 : c >= 0xE0 ? 2 : c >= 0xC0 ? 1 : 0;
    if (more) c &= (unsigned)(0x3F >> more);
    for (int i = 0; i < more && (*p & 0xC0) == 0x80; i++) c = c << 6 | (*p++ & 0x3F);
    *s = (const char *)p;
    return c;
}

/* Spanish and the common Latin accents, as the game's upper-case ASCII font. */
static const char *fold(unsigned c)
{
    switch (c) {
    case 0xC1: case 0xC0: case 0xC2: case 0xC4: case 0xE1: case 0xE0: case 0xE2: case 0xE4: return "A";
    case 0xC9: case 0xC8: case 0xCA: case 0xCB: case 0xE9: case 0xE8: case 0xEA: case 0xEB: return "E";
    case 0xCD: case 0xCC: case 0xCE: case 0xCF: case 0xED: case 0xEC: case 0xEE: case 0xEF: return "I";
    case 0xD3: case 0xD2: case 0xD4: case 0xD6: case 0xF3: case 0xF2: case 0xF4: case 0xF6: return "O";
    case 0xDA: case 0xD9: case 0xDB: case 0xDC: case 0xFA: case 0xF9: case 0xFB: case 0xFC: return "U";
    case 0xD1: case 0xF1: return "N";
    case 0xC7: case 0xE7: return "C";
    case 0xBF: return "?";
    case 0xA1: return "!";
    case 0xAB: return "<";
    case 0xBB: return ">";
    case 0x2013: case 0x2014: return "-";
    case 0x2018: case 0x2019: return "'";
    case 0x201C: case 0x201D: return "\"";
    case 0xB0: return "O";
    default: return NULL;
    }
}

/* The source keys compare without case: the game's font folds lower case anyway, and a
   translator's file can then use the same upper-case words the screen shows. */
static void source_key(const char *in, char *out, size_t size)
{
    size_t at = 0;
    while (*in && at + 1 < size) {
        unsigned char c = (unsigned char)*in++;
        out[at++] = c >= 'a' && c <= 'z' ? (char)(c - 'a' + 'A') : (char)c;
    }
    out[at] = 0;
}

/* \n, \t, \\ and \xNN in a source line. */
static void unescape(const char *in, char *out, size_t size)
{
    size_t at = 0;
    while (*in && at + 1 < size) {
        if (*in == '\\' && in[1]) {
            in++;
            if (*in == 'n') out[at++] = '\n';
            else if (*in == 't') out[at++] = '\t';
            else if (*in == 'r') out[at++] = '\r';
            else if (*in == '\\') out[at++] = '\\';
            else if (*in == 'x' && isxdigit((unsigned char)in[1]) && isxdigit((unsigned char)in[2])) {
                char hex[3] = {in[1], in[2], 0};
                out[at++] = (char)strtol(hex, NULL, 16);
                in += 2;
            } else out[at++] = *in;
            in++;
        } else out[at++] = *in++;
    }
    out[at] = 0;
}

/* An accented letter as the font's own marks: 1 acute, 2 tilde, 3 diaeresis. The draw loop
   draws the mark above the base letter; the character's width is the base letter's. */
static int accent(unsigned c, char *base)
{
    switch (c) {
    case 0xC1: case 0xC0: case 0xC2: case 0xC4: case 0xE1: case 0xE0: case 0xE2: case 0xE4: *base = 'A'; return 1;
    case 0xC9: case 0xC8: case 0xCA: case 0xCB: case 0xE9: case 0xE8: case 0xEA: case 0xEB: *base = 'E'; return 1;
    case 0xCD: case 0xCC: case 0xCE: case 0xCF: case 0xED: case 0xEC: case 0xEE: case 0xEF: *base = 'I'; return 1;
    case 0xD3: case 0xD2: case 0xD4: case 0xD6: case 0xF3: case 0xF2: case 0xF4: case 0xF6: *base = 'O'; return 1;
    case 0xDA: case 0xD9: case 0xDB: case 0xFA: case 0xF9: case 0xFB: *base = 'U'; return 1;
    case 0xD1: case 0xF1: *base = 'N'; return 2;
    case 0xDC: case 0xFC: *base = 'U'; return 3;
    default: return 0;
    }
}

/* The translation as the game's font can draw: upper-case ASCII, accent marks as codes 1-3
   before their base letter, escapes expanded. */
static void game_text(const char *in, char *out, size_t size)
{
    size_t at = 0;
    while (*in && at + 1 < size) {
        char escaped = 0;
        if (*in == '\\' && in[1]) {
            in++;
            if (*in == 'n') escaped = '\n';
            else if (*in == 't') escaped = '\t';
            else if (*in == 'r') escaped = '\r';
            else if (*in == '\\') escaped = '\\';
            else if (*in == 'x' && isxdigit((unsigned char)in[1]) && isxdigit((unsigned char)in[2])) {
                char hex[3] = {in[1], in[2], 0};
                escaped = (char)strtol(hex, NULL, 16);
                in += 2;
            } else escaped = *in;
            out[at++] = escaped;
            in++;
            continue;
        }
        unsigned c = utf8(&in);
        if (c == '\n' || c == '\t') out[at++] = (char)c;
        else if (c >= 0x20 && c < 0x7F) out[at++] = (char)toupper((int)c);
        else {
            char base = 0;
            int mark = accent(c, &base);
            if (mark && at + 2 < size) {
                out[at++] = (char)mark;
                out[at++] = base;
            } else if (!mark) {
                const char *folded = fold(c);
                if (folded) while (*folded && at + 1 < size) out[at++] = *folded++;
            }
        }
    }
    out[at] = 0;
}

/* Read one whole file. NULL when it can't be opened. */
static char *read_file(const char *path)
{
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;
    if (fseek(f, 0, SEEK_END) != 0) { fclose(f); return NULL; }
    long size = ftell(f);
    if (size < 0 || size > (1 << 22)) { fclose(f); return NULL; }
    rewind(f);
    char *text = malloc((size_t)size + 1);
    if (!text) { fclose(f); return NULL; }
    size_t got = fread(text, 1, (size_t)size, f);
    fclose(f);
    text[got] = 0;
    return text;
}

static void load_current(void)
{
    clear_entries();
    if (current <= 0 || !strcmp(codes[current], "en")) return;
    char path[HOST_PATH_MAX];
    snprintf(path, sizeof path, "%s/lang/%s.txt", directory, codes[current]);
    char *text = read_file(path);
    if (!text) {
        hle_log("lang: no %s; English stays\n", path);
        return;
    }
    char *at = text;
    if ((unsigned char)at[0] == 0xEF && (unsigned char)at[1] == 0xBB && (unsigned char)at[2] == 0xBF) at += 3;
    int lines = 0;
    while (*at) {
        char *line = at;
        char *end = strchr(at, '\n');
        if (end) *end = 0, at = end + 1;
        else at += strlen(at);
        size_t n = strlen(line);
        if (n && line[n - 1] == '\r') line[--n] = 0;
        while (*line == ' ' || *line == '\t') line++;
        if (!*line || *line == '#' || !strncmp(line, "//", 2)) continue;
        char *tab = strchr(line, '\t');
        char *eq = NULL;
        if (!tab) {
            eq = strstr(line, " = ");
            if (eq) {
                *eq = 0;
                tab = eq + 3;
            }
        }
        if (!tab) continue;
        *tab++ = 0;
        char raw[512], source[512], translation[512];
        unescape(line, raw, sizeof raw);
        source_key(raw, source, sizeof source);
        game_text(tab, translation, sizeof translation);
        if (*source && *translation) {
            add_entry(source, translation);
            lines++;
        }
    }
    free(text);
    hle_log("lang: %s, %d lines\n", codes[current], lines);
}

/* The first run's language: the system locale's (es_ES -> es) when lang/<code>.txt exists, so a
   Spanish desktop starts in Spanish; the Language page changes it and saves the choice. */
static int system_language(void)
{
    const char *loc = host_getenv("LC_ALL");
    if (!loc || !*loc) loc = host_getenv("LC_MESSAGES");
    if (!loc || !*loc) loc = host_getenv("LANG");
    char code[16];
    int n = 0;
    if (loc)
        while (loc[n] && loc[n] != '_' && loc[n] != '.' && loc[n] != '@' && n < (int)sizeof code - 1) {
            code[n] = (char)tolower((unsigned char)loc[n]);
            n++;
        }
    code[n] = 0;
    if (n >= 2 && strcmp(code, "c") && strcmp(code, "posix")) return find_code(code);
    return 0;
}

void lang_load(void)
{
    host_settings_directory(directory, sizeof directory);
    scan_languages();
    const char *wanted = host_getenv("DHD_LANGUAGE");
    if (wanted && *wanted) current = find_code(wanted);
    else {
        current = system_language();
        if (current > 0 && host_setting_save("DHD_LANGUAGE", codes[current])) {
            host_putenv_s("DHD_LANGUAGE", codes[current]);
            hle_env_changed();
        }
    }
    load_current();
    if (current <= 0) hle_log("lang: English\n");
}

/* DHD_BUTTONS=keyboard: the game's PS2 prompts show the player's keys. Otherwise the game's
   own button icons (0.7.7's DHD_PROMPTS: PlayStation/Xbox/Nintendo) are left untouched. */
static int keyboard_labels(void)
{
    const char *v = getenv("DHD_BUTTONS");
    return v && !dhd_stricmp(v, "keyboard");
}

/* The Playstation glyphs and button names as the player's keys or as Xbox labels. The game's menus
   and tutorials draw Cross/Triangle/Square/Circle as glyph bytes and L1..R3 as words. */
void lang_key_text(const char *in, char *out, size_t size)
{
    if (!keyboard_labels()) {  /* leave the game's glyphs for 0.7.7's button icons */
        size_t n = strlen(in);
        if (n >= size) n = size - 1;
        memcpy(out, in, n);
        out[n] = 0;
        return;
    }
    /* The keyboard layout the port ships (and the player's, when they use the defaults). */
    const char *cross = "W", *triangle = "S", *square = "X", *circle = "C";
    const char *l1 = "Q", *r1 = "E", *l2 = "SHIFT", *r2 = "SPACE", *l3 = "B", *r3 = "V";
    size_t at = 0;
    while (*in && at + 1 < size) {
        const char *word = NULL;
        size_t n = 0;
        struct { const char *name, *key; } words[] = {
            {"L1", l1}, {"R1", r1}, {"L2", l2}, {"R2", r2}, {"L3", l3}, {"R3", r3},
            {"CROSS", cross}, {"TRIANGLE", triangle}, {"SQUARE", square}, {"CIRCLE", circle},
        };
        for (unsigned i = 0; i < 6; i++) {
            size_t m = strlen(words[i].name);
            if (m <= 2 && !SDL_strncasecmp(in, words[i].name, m) &&
                (in[m] == 0 || !isalnum((unsigned char)in[m]))) { word = words[i].key; n = m; break; }
        }
        if (!word && !SDL_strncasecmp(in, "D-pad", 5) &&
            (in[5] == 0 || !isalnum((unsigned char)in[5]))) { word = "FLECHAS"; n = 5; }
        if (!word && !SDL_strncasecmp(in, "left analog stick", 17)) { word = "FLECHAS"; n = 17; }
        if (!word && !SDL_strncasecmp(in, "right analog stick", 18)) { word = "FLECHAS"; n = 18; }
        if (word) {
            size_t m = strlen(word);
            if (at + m >= size) m = size - at - 1;
            memcpy(out + at, word, m);
            at += m;
            in += n;
            continue;
        }
        unsigned char c = (unsigned char)*in++;
        if (c == 0xAD) word = cross;
        else if (c == 0xA7) word = triangle;
        else if (c == 0xA0) word = square;
        else if (c == 0xAB) word = circle;
        if (word) {
            size_t m = strlen(word);
            if (at + m >= size) m = size - at - 1;
            memcpy(out + at, word, m);
            at += m;
        } else
            out[at++] = (char)c;
    }
    out[at] = 0;
}

const char *lang_lookup(const char *text)
{
    if (!text || !*text || current <= 0) return NULL;
    char key[512];
    source_key(text, key, sizeof key);
    for (Entry *e = table[hash(key)]; e; e = e->next)
        if (!strcmp(e->source, key)) return e->translation;
    return NULL;
}

/* A source that is the beginning of the line, followed by a space or punctuation: a dynamic
   label such as "BANK: $0" or "Arcade Pro Bike (16/41)" uses the translated label and keeps the
   rest. used is the source length in bytes. */
const char *lang_lookup_prefix(const char *text, size_t *used)
{
    *used = 0;
    if (!text || !*text || current <= 0) return NULL;
    char key[512];
    source_key(text, key, sizeof key);
    Entry *best = NULL;
    size_t best_len = 0;
    for (int i = 0; i < owned_count; i++) {
        Entry *e = owned[i];
        size_t n = strlen(e->source);
        if (n < 3 || n >= sizeof key || n <= best_len) continue;
        if (strncmp(key, e->source, n)) continue;
        unsigned char next = (unsigned char)key[n];
        if (next && (isalnum(next) || next == '_')) continue;
        best = e;
        best_len = n;
    }
    if (!best) return NULL;
    *used = best_len;
    return best->translation;
}

int lang_language_count(void) { return code_count; }

const char *lang_language_name(int index)
{
    if (index < 0 || index >= code_count) return "ENGLISH";
    return names[index] ? names[index] : codes[index];
}

int lang_language_current(void) { return current; }

void lang_language_select(int index)
{
    if (index < 0 || index >= code_count) return;
    current = index;
    const char *code = codes[current];
    if (host_setting_save("DHD_LANGUAGE", code)) {
        host_putenv_s("DHD_LANGUAGE", code);
    }
    load_current();
    hle_log("lang: selected %s\n", code);
}
