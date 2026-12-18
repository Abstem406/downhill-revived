/* The text hook's translation (the game core's side). The game's draw functions call
   port_translate_text before measuring and drawing a line; lang_host.c, in the native host,
   holds the selected language's file and answers the lookup. A line that has no translation
   comes back unchanged, so English is always the fallback.

   Four buffers: the centring wrappers translate once to measure and again to draw, and a draw
   can translate a line while another is still in use. The host copies the translation into the
   buffer, so the game can read it as an ordinary guest string. */
#include "hle.h"

#include <string.h>

enum { TRANSLATE_BUFFERS = 4, TRANSLATE_SIZE = 512 };

const char *port_translate_text(const char *text)
{
    static char buffers[TRANSLATE_BUFFERS][TRANSLATE_SIZE];
    static int next;
    if (!text || !*text) return text;
    char *out = buffers[next];
    next = (next + 1) % TRANSLATE_BUFFERS;
    if (!host_service_translate(GADDR(text), GADDR(out), sizeof buffers[0])) return text;
    return out;
}
