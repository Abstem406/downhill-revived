/* The mouse as player 1's left stick and, optionally, its buttons while a race is ridden.

   The port's mouse steering: the pointer's movement adds to the steering, and after the movement
   stops the stick returns to the centre over the chosen time. The pointer is hidden while riding
   (present.c); it stays in the window, so the absolute position is read and its change used. The
   game's own stick curve (keyboard_game_axis) makes the mouse and the keys steer alike. Moving the
   mouse up/down leans, when "Mouse Lean" is on. The left, right and middle buttons are Cross,
   Triangle and R3 while riding. */
#include "hle.h"
#include "../runtime/portable.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

static double steer, lean;
static double last_time;
static int32_t last_x, last_y;
static int started;

static int env_bool(const char *name, int fallback)
{
    const char *v = host_getenv(name);
    if (!v || !*v) return fallback;
    return !(atoi(v) == 0 || !dhd_stricmp(v, "off") || !dhd_stricmp(v, "false") || !dhd_stricmp(v, "no"));
}

static int env_int(const char *name, int fallback, int lo, int hi)
{
    const char *v = host_getenv(name);
    int n = v && *v ? atoi(v) : fallback;
    return n < lo ? lo : n > hi ? hi : n;
}

/* The raw byte for a fraction (0..1] of full steering in direction dir, the game's stick curve. */
static uint8_t axis_raw(double value)
{
    if (value > 1) value = 1;
    if (value < -1) value = -1;
    double magnitude = fabs(value);
    if (magnitude < 0.03) return 128;
    int dir = value < 0 ? -1 : 1;
    int want = (int)ceil(magnitude * 127.0 - 1e-9), raw = 128;
    if (want < 1) want = 1;
    for (int step = 1; step <= 128; step++) {
        raw = dir > 0 ? 127 + step : 128 - step;
        if (raw > 255) raw = 255;
        if (raw < 0) raw = 0;
        int v = abs(keyboard_game_axis(raw));
        if (v * v / 127 >= want || v >= 127) break;
    }
    return (uint8_t)raw;
}

static void merge_axis(HostPad *out, int axis, uint8_t raw)
{
    uint8_t *value = axis == 1 ? &out->left_x : &out->left_y;
    int now = raw > 128 ? raw - 128 : 128 - raw;
    int had = *value > 128 ? *value - 128 : 128 - *value;
    if (now > had) *value = raw;
}

static void merge_button(HostPad *out, uint16_t button)
{
    out->buttons |= button;
    static const uint16_t order[12] = {PAD_RIGHT, PAD_LEFT, PAD_UP, PAD_DOWN, PAD_TRIANGLE, PAD_CIRCLE,
                                       PAD_CROSS, PAD_SQUARE, PAD_L1, PAD_R1, PAD_L2, PAD_R2};
    for (int i = 0; i < 12; i++)
        if (button & order[i]) out->pressure[i] = 255;
}

static double recenter_scale(double dt, int mode)
{
    double tau = mode == 1 ? 0.85 : mode == 2 ? 0.38 : mode == 3 ? 0.18 : 0.0;
    if (tau <= 0) return 1.0;
    return exp(-dt / tau);
}

void mouse_ride_merge(HostPad *out, int riding, double now)
{
    int steering = env_bool("DHD_MOUSE_STEER", 0);
    int sens = env_int("DHD_MOUSE_SENS", 5, 1, 10);
    int recenter = 2;
    const char *r = host_getenv("DHD_MOUSE_RECENTER");
    if (r) {
        if (!dhd_stricmp(r, "off") || !strcmp(r, "0")) recenter = 0;
        else if (!dhd_stricmp(r, "slow") || !strcmp(r, "1")) recenter = 1;
        else if (!dhd_stricmp(r, "fast") || !strcmp(r, "3")) recenter = 3;
    }
    int lean_on = env_bool("DHD_MOUSE_LEAN", 0);
    int buttons = env_bool("DHD_MOUSE_BUTTONS", 1);

    HostMouse m;
    host_mouse_read(&m);
    if (!riding) {
        steer = lean = 0;
        last_time = now;
        last_x = m.x;
        last_y = m.y;
        started = 1;
        return;
    }
    double dt = 0;
    if (started && now > last_time) {
        dt = now - last_time;
        if (dt > 0.05) dt = 0.05;
    }
    int32_t dx = m.x - last_x, dy = m.y - last_y;
    last_x = m.x;
    last_y = m.y;
    last_time = now;
    started = 1;

    if (steering && keyboard_focused()) {
        double step = 0.000035 * sens;
        steer += dx * step;
        if (lean_on) lean += dy * step;
        if (steer > 1) steer = 1;
        else if (steer < -1) steer = -1;
        if (lean > 1) lean = 1;
        else if (lean < -1) lean = -1;
        double scale = recenter_scale(dt, recenter);
        steer *= scale;
        lean *= scale;
        if (steer > -0.03 && steer < 0.03) steer = 0;
        if (lean > -0.03 && lean < 0.03) lean = 0;
        if (steer != 0) merge_axis(out, 1, axis_raw(steer));
        if (lean_on && lean != 0) merge_axis(out, 2, axis_raw(lean));
    } else {
        steer = lean = 0;
    }

    if (buttons && (m.buttons & 7)) {
        if (m.buttons & 1) merge_button(out, PAD_CROSS);
        if (m.buttons & 2) merge_button(out, PAD_TRIANGLE);
        if (m.buttons & 4) merge_button(out, PAD_R3);
    }
}
