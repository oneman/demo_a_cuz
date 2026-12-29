/* Analog Demo Cousins, the X11 program. Needs only libxcb.
 *   demo [console command]...      for example: demo "look acad" "mode larry"
 * ~ console   1 2 3 view   L look   P place   M mode   F fit   arrows and wheel move and zoom */
#include "draw.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <xcb/xcb.h>
#define SIDE 330

static xcb_connection_t *X; static xcb_window_t win; static xcb_pixmap_t pix; static xcb_gcontext_t gc; static xcb_screen_t *scr; static xcb_font_t font[2];
static xcb_get_keyboard_mapping_reply_t *keys; static int min_code;
static int console_open, scroll; static char input[200], past[32][200]; static int npast, at_past;
static struct { int x, y, w, h; char cmd[64]; } BTN[160]; static int NBTN;

static double now(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (double)t.tv_sec + (double)t.tv_nsec / 1e9; }
static void nap(double s) { struct timespec t = {0, (long)(s * 1e9)}; nanosleep(&t, NULL); }

/* ---- side panel ------------------------------------------------------------------ */
static void button(int x, int y, int w, int h, const char *label, uint32_t bg, uint32_t ink, const char *cmd) {
    Chrome c = chrome(); fill(x, y, w, h, bg, 1); frame_rect(x, y, w, h, c.line); if (MX >= x && MX < x + w && MY >= y && MY < y + h) frame_rect(x + 1, y + 1, w - 2, h - 2, c.hot);
    int fit = (w - 2) / 6, len = (int)strlen(label), rows = len > fit && h > 26 ? 2 : 1, cut = len; char a[64], b[64] = "";
    if (rows == 2) { cut = fit < len ? fit : len; while (cut > 0 && label[cut] != ' ') cut--; if (!cut) cut = fit; }
    if (cut > fit) cut = fit;
    snprintf(a, sizeof a, "%.*s", cut, label); if (rows == 2) snprintf(b, sizeof b, "%.*s", fit, label + cut + (label[cut] == ' '));
    text(x + (w - (int)strlen(a) * 6) / 2, y + h / 2 - (rows == 2 ? 14 : 7), ink, 0, "%s", a); if (*b) text(x + (w - (int)strlen(b) * 6) / 2, y + h / 2, ink, 0, "%s", b);
    if (NBTN < COUNT(BTN)) { BTN[NBTN].x = x; BTN[NBTN].y = y; BTN[NBTN].w = w; BTN[NBTN].h = h; snprintf(BTN[NBTN++].cmd, 64, "%s", cmd); }
}
static void toggle(int x, int y, int w, const char *label, int on, const char *cmd) { Chrome c = chrome(); button(x, y, w, 22, label, on ? c.hot : c.bg, on ? c.hotink : c.ink, cmd); }
static int wrap(int x, int y, int w, uint32_t col, const char *s) { /* returns the next free line */
    int n = w / 6; if (n > 150) n = 150;
    while (*s) { int k = (int)strlen(s); if (k > n) { k = n; while (k > 0 && s[k] != ' ') k--; if (!k) k = n; } if (y > FH - 14) return y; text(x, y, col, 0, "%.*s", k, s); s += k; while (*s == ' ') s++; y += 14; }
    return y;
}
static int gear_panel(int x, int y, int w) {
    Chrome c = chrome(); int g = R.selected; char t[600]; if (g < 0) return y; const Gear *G = &GEAR[g];
    text(x, y, c.ink, 1, "%s", G->name); y += 20;
    if (is(g, "tv") || is(g, "cam")) { int h = FH > 760 ? 180 : 132, pw = h * 4 / 3; picture(g, x, y, pw, h); y += h + 6; }
    if (is(g, "tv")) { screen_text(g, t, sizeof t); y = wrap(x, y, w, c.dim, t) + 2; Signal s = screen_signal(g); for (int i = 0; i < s.n; i++) if (!strncmp(s.path[i], "sw.out", 6)) { int o = s.path[i][6] - 'A'; for (int k = 1; k <= 12; k++) { char lab[16], cmd[32]; snprintf(lab, sizeof lab, "%d", k); snprintf(cmd, sizeof cmd, "route %c %d", 'A' + o, k); toggle(x + (k - 1) * 25, y, 23, lab, R.sel[o] == k, cmd); } y += 28; break; } }
    if (is(g, "cam")) {
        static const char *name[] = {"zoom", "rot", "gain", "hue"}; static const double step[] = {0.02, 2, 0.02, 4}; double v[] = {R.cam[g].zoom, R.cam[g].rot, R.cam[g].gain, R.cam[g].hue};
        for (int i = 0; i < (G->color ? 4 : 3); i++) { char cmd[64]; snprintf(cmd, sizeof cmd, "%s %s %.3f", name[i], G->id, v[i] - step[i]); toggle(x + 40, y, 24, "-", 0, cmd); snprintf(cmd, sizeof cmd, "%s %s %.3f", name[i], G->id, v[i] + step[i]); toggle(x + 116, y, 24, "+", 0, cmd); text(x, y + 4, c.ink, 0, "%s", name[i]); text(x + 70, y + 4, c.ink, 0, i & 1 ? "%.0f" : "%.2f", v[i]); y += 24; }
        static const char *aim[] = {"party", "trin", "emer", "plas", "7dw", "q71"}; for (int i = 0; i < 6; i++) { char cmd[64]; snprintf(cmd, sizeof cmd, "aim %s %s", G->id, aim[i]); toggle(x + i * 50, y, 48, aim[i], R.cam[g].aim == gear_id(aim[i]), cmd); } y += 28;
    }
    if (is(g, "switch")) for (int o = 0; o < 4; o++) { text(x, y + 4, c.ink, 0, "%c", 'A' + o); for (int k = 1; k <= 12; k++) { char lab[16], cmd[32]; snprintf(lab, sizeof lab, "%d", k); snprintf(cmd, sizeof cmd, "route %c %d", 'A' + o, k); toggle(x + 14 + (k - 1) * 24, y, 22, lab, R.sel[o] == k, cmd); } y += 25; }
    if (is(g, "mixer")) for (int k = 1; k <= 4; k++) { text(x, y + 4, c.ink, 0, "ch %d", k); for (int v = 0; v <= 10; v++) { char cmd[40]; snprintf(cmd, sizeof cmd, "fader %d %d", k, v); toggle(x + 34 + v * 24, y, 22, "", v <= R.fader[k] && R.fader[k], cmd); } y += 25; }
    if (is(g, "spk") || is(g, "sub")) { hear_text(g, t, sizeof t); y = wrap(x, y, w, c.ink, t); }
    if (!is(g, "wall") && !is(g, "spk")) { char cmd[32]; snprintf(cmd, sizeof cmd, "%s %s", R.on[g] ? "off" : "on", G->id); toggle(x, y, 90, R.on[g] ? "Switch off" : "Switch on", 0, cmd); if (is(g, "deck")) { snprintf(cmd, sizeof cmd, "play %s", G->id); toggle(x + 96, y, 60, "Play", 0, cmd); snprintf(cmd, sizeof cmd, "stop %s", G->id); toggle(x + 160, y, 60, "Stop", 0, cmd); } y += 28; }
    y = wrap(x, y, w, c.ink, G->note); snprintf(t, sizeof t, "%s%s%s. %g x %g x %g in, %d W max. %s", G->maker, *G->maker ? " " : "", G->model, G->w, G->d, G->h, G->watts, powered(g) ? "Has power." : "No power."); y = wrap(x, y + 2, w, c.dim, t);
    for (int i = 0; i < R.nwire; i++) if (R.wire[i].a == g || R.wire[i].b == g) { wire_text(&R.wire[i], t, sizeof t); if (y > FH - 14) break; fill(x, y + 3, 8, 8, R.wire[i].on ? wire_color(R.wire[i].kind) : c.panel, 1); frame_rect(x, y + 3, 8, 8, c.line); text(x + 14, y, R.wire[i].on ? c.ink : c.dim, 0, "%s", t); y += 14; }
    return y;
}
static int mode_panel(int x, int y, int w) {
    Chrome c = chrome(); char t[300];
    if (R.mode == M_LARRY) {
        int l = minutes_left(), m = minutes_total(), n = next_step(); text(x, y, c.ink, 1, "%d h %02d min left", l / 60, l % 60); y += 18; snprintf(t, sizeof t, "of %d h %02d min with a crew of %d. Estimates.", m / 60, m % 60, R.crew); y = wrap(x, y, w, c.dim, t) + 4;
        fill(x, y, w, 8, c.bg, 1); fill(x, y, w * (m - l) / m, 8, c.hot, 1); frame_rect(x, y, w, 8, c.line); y += 14;
        if (n >= 0) { snprintf(t, sizeof t, "%d. %s", n + 1, STEPS[n].what); y = wrap(x, y, w, c.ink, t); y = wrap(x, y, w, c.dim, STEPS[n].why) + 4; toggle(x, y, 120, "Do it and check", 1, "next"); toggle(x + 126, y, 50, "Skip", 0, "skip"); } else { y = wrap(x, y, w, c.good, "Checklist complete. Doors can open.") + 4; }
        toggle(x + 196, y, 50, "Crew -", 0, R.crew > 1 ? (snprintf(t, sizeof t, "crew %d", R.crew - 1), t) : "crew 1"); snprintf(t, sizeof t, "crew %d", R.crew + 1); toggle(x + 250, y, 50, "Crew +", 0, t); y += 30;
        const char *ph = ""; int first = n > 3 ? n - 3 : 0; if (FH > 1000) first = 0;
        for (int i = first; i < NSTEP && y < FH - 30; i++) { if (strcmp(ph, STEPS[i].phase)) { ph = STEPS[i].phase; text(x, y + 2, c.ink, 1, "%s", ph); y += 18; } int s = step_state(i); text(x, y, s == 1 ? c.good : s == 2 ? c.bad : c.ink, 0, s == 1 ? "x" : s == 2 ? "!" : i == n ? ">" : "."); text(x + w - 36, y, c.dim, 0, "%2d min", step_minutes(i)); y = wrap(x + 12, y, w - 54, i == n ? c.ink : c.dim, STEPS[i].what) + 3; }
        return y;
    }
    if (R.mode == M_RYAN) { text(x, y, c.ink, 1, "Just patch it"); y += 22; static const char *b[][2] = {{"Jam", "jam"}, {"Quad damage", "quad"}, {"Roflcopter", "rofl"}, {"Spiral", "config spiral"}, {"Tunnel", "config tunnel"}, {"Madness", "config madness"}}; for (int i = 0; i < 6; i++) toggle(x + i % 3 * 102, y + i / 3 * 26, 98, b[i][0], i == 0, b[i][1]); return wrap(x, y + 58, w, c.dim, "Re-jams itself every 15 seconds. No checklist, no nagging."); }
    int wild = R.mode == M_CARLTON; if (wild) text(x, y, c.ink, 1, "%d thing%s broken so far", R.oops_count, R.oops_count == 1 ? "" : "s"); else text(x, y, c.ink, 1, R.mistakes ? "Carlton is helping" : "Carlton is getting snacks"); y += 22;
    int n = NFAULT + (wild ? NGREM : 0), cw = (w - 8) / 3;
    for (int i = 0; i < n; i++) { char cmd[64] = "fix all"; const char *s; uint32_t bg = c.bg, ink = c.dim; if (i < NFAULT) { s = MISTAKES[i].title; snprintf(cmd, sizeof cmd, "%s %s", R.fault[i] ? "fix" : "oops", MISTAKES[i].id); if (R.fault[i]) { bg = 0xc9211e; ink = 0xffffff; } } else { s = GREMLINS[i - NFAULT].title; if (R.grem[i - NFAULT]) { bg = 0xf2b01e; ink = 0x241700; } } button(x + i % 3 * (cw + 4), y + i / 3 * 36, cw, 33, s, bg, ink, cmd); }
    y += (n + 2) / 3 * 36 + 2; toggle(x, y, cw, "Fix everything", 0, "fix all"); toggle(x + cw + 4, y, cw, "Break something", 0, "oops"); toggle(x + 2 * cw + 8, y, cw, R.mistakes ? "Mistakes off" : "Mistakes on", 0, R.mistakes ? "mistakes off" : "mistakes on"); y += 26;
    toggle(x, y, cw, "Add a cowgirl", 0, "cowgirls"); toggle(x + cw + 4, y, cw, "Add a drone", 0, "drones"); toggle(x + 2 * cw + 8, y, cw, "Roflcopter", 0, "rofl"); return y + 30;
}
static void side(void) {
    Chrome c = chrome(); int x = FW - SIDE, w = SIDE - 24, y = 10; CLIP_W = FW;
    for (int i = 0; i < NTEXT; i++) { int room = (x - 4 - TEXT[i].x) / (TEXT[i].big ? 9 : 6); if (room < 0) room = 0; if (room < (int)strlen(TEXT[i].s)) TEXT[i].s[room] = 0; } /* scene words stop at the panel */ fill(x, 0, SIDE, FH, c.panel, 1); fill(x, 0, 1, FH, c.line, 1); x += 12; char t[64];
    static const char *v[] = {"room", "plan", "wiring"}, *V[] = {"Room", "Plan", "Wiring"}, *m[] = {"off", "larry", "ryan", "carlton"}, *M[] = {"Party", "Larry", "Ryan", "Carlton"};
    for (int i = 0; i < 3; i++) { snprintf(t, sizeof t, "view %s", v[i]); toggle(x + i * 58, y, 56, V[i], R.view == i, t); } snprintf(t, sizeof t, "venue %s", VENUES[!R.venue].id); toggle(x + 180, y, 60, R.venue ? "Airport" : "House", 0, t); toggle(x + 244, y, 62, "Console ~", 0, "~"); y += 26;
    static const char *look[NLOOK] = {"Party", "AutoCAD", "Win 3.1", "Chart", "Blue", "Scope"};
    for (int i = 0; i < NLOOK; i++) { snprintf(t, sizeof t, "look %s", LOOKS[i].id); toggle(x + i * 51, y, 49, look[i], R.look == i, t); } y += 26;
    for (int i = 0; i < 4; i++) { snprintf(t, sizeof t, "mode %s", m[i]); toggle(x + i * 77, y, 75, M[i], R.mode == i, t); } y += 32;
    if (R.mode == M_LARRY) { mode_panel(x, y, w); return; }
    if (R.mode == M_CARLTON) { y = mode_panel(x, y, w); gear_panel(x, y + 6, w); return; }
    y = gear_panel(x, y, w); if (y < FH - 60) mode_panel(x, y + 10, w);
}
static void draw_console(void) {
    CLIP_W = FW - SIDE; int h = FH * 62 / 100, n = 0, cols = (CLIP_W - 24) / 6; if (cols > 150) cols = 150; if (cols < 20) cols = 20;
    for (int i = 0; i < NTEXT; i++) if (TEXT[i].y >= h || TEXT[i].x >= CLIP_W) TEXT[n++] = TEXT[i]; NTEXT = n; /* the console covers scene labels */
    for (int y = 0; y < h; y++) for (int x = 0; x < CLIP_W; x++) { double r = hypot(x - CLIP_W * 0.2, y - h * 1.3), k = fmod(r, 22); uint32_t c = k < 7 ? 0x2a1a10 : k < 15 ? 0x23150c : 0x2f1d11; uint32_t *p = FB + y * FW + x; *p = (c & 0xfefefe) - ((c >> 4) & 0x0f0f0f) + ((*p >> 4) & 0x0f0f0f); }
    fill(0, h, CLIP_W, 3, 0xb5561c, 1); int y = h - 20; text(12, y, 0xffffff, 0, "]%s%s", input, fmod(now(), 1) < 0.5 ? "_" : "");
    for (int i = R.nline - 1 - scroll; i >= 0 && y > 14; i--) { const char *s = R.line[i]; int len = (int)strlen(s), rows = len ? (len + cols - 1) / cols : 1; uint32_t c = !strncmp(s, "***", 3) ? 0xffb04a : !strncmp(s, "+++", 3) ? 0xa8e08a : *s == ']' ? 0xffffff : 0xe8d9b8; y -= rows * 14; for (int k = 0; k < rows; k++) if (y + k * 14 > 0) text(12, y + k * 14, c, 0, "%.*s", cols, s + k * cols); }
}
static void toast(double t) {
    static int seen; static char msg[150]; static double until; if (R.nline < seen) seen = 0;
    for (; seen < R.nline; seen++) if (!strncmp(R.line[seen], "***", 3) || !strncmp(R.line[seen], "+++", 3)) { snprintf(msg, sizeof msg, "%s", R.line[seen] + 4); until = t + 6; }
    if (t < until && !console_open) { int n = (int)strlen(msg), room = (FW - SIDE - 40) / 6; if (n > room) n = room; if (n < 1) return; CLIP_W = FW - SIDE; fill(12, FH - 36, n * 6 + 16, 24, chrome().panel, 1); frame_rect(12, FH - 36, n * 6 + 16, 24, chrome().hot); text(20, FH - 31, chrome().ink, 0, "%.*s", n, msg); }
}

/* ---- X ----------------------------------------------------------------------------- */
static void resize(int w, int h) {
    if (w < 700) w = 700;
    if (h < 420) h = 420;
    if (w == FW && h == FH) return;
    FW = w; FH = h; FB = realloc(FB, (size_t)w * (size_t)h * 4); if (!FB) exit(1);
    if (pix) xcb_free_pixmap(X, pix);
    pix = xcb_generate_id(X); xcb_create_pixmap(X, scr->root_depth, pix, win, (uint16_t)w, (uint16_t)h);
}
static void present(void) {
    size_t max = (size_t)xcb_get_maximum_request_length(X) * 4 - 64; int rows = (int)(max / ((size_t)FW * 4)); if (rows < 1) rows = 1;
    for (int y = 0; y < FH; y += rows) { int n = FH - y < rows ? FH - y : rows; xcb_put_image(X, XCB_IMAGE_FORMAT_Z_PIXMAP, pix, gc, (uint16_t)FW, (uint16_t)n, 0, (int16_t)y, 0, scr->root_depth, (uint32_t)(FW * n * 4), (uint8_t *)(FB + y * FW)); }
    for (int i = 0; i < NTEXT; i++) { Text *t = &TEXT[i]; uint32_t v[] = {t->color, font[t->big ? 1 : 0]}; int n = (int)strlen(t->s); if (!n) continue; xcb_change_gc(X, gc, XCB_GC_FOREGROUND | XCB_GC_FONT, v); xcb_void_cookie_t k = {0}; (void)k;
        /* PolyText8 leaves the background alone; ImageText8 would paint a box. */
        uint8_t item[168]; item[0] = (uint8_t)n; item[1] = 0; memcpy(item + 2, t->s, (size_t)n); xcb_poly_text_8(X, pix, gc, t->x, (int16_t)(t->y + 11), (uint32_t)n + 2, item); }
    xcb_copy_area(X, pix, win, gc, 0, 0, 0, 0, (uint16_t)FW, (uint16_t)FH); xcb_flush(X);
}
static xcb_font_t open_font(const char *const *names) {
    for (; *names; names++) { xcb_font_t f = xcb_generate_id(X); xcb_generic_error_t *e = xcb_request_check(X, xcb_open_font_checked(X, f, (uint16_t)strlen(*names), *names)); if (!e) return f; free(e); }
    fprintf(stderr, "No X core fonts. Install xfonts-base.\n"); exit(1);
}
static uint32_t keysym(int code, int state) {
    if (!keys) return 0; int n = keys->keysyms_per_keycode; xcb_keysym_t *s = xcb_get_keyboard_mapping_keysyms(keys) + (code - min_code) * n; uint32_t a = s[0], b = n > 1 && s[1] ? s[1] : a; int shift = state & XCB_MOD_MASK_SHIFT, caps = state & XCB_MOD_MASK_LOCK;
    if (a >= 'a' && a <= 'z') return (!!shift ^ !!caps) ? a - 32 : a; return shift ? b : a;
}
static void command(const char *s) { if (!strcmp(s, "~")) { console_open = !console_open; return; } rig_exec(s); scroll = 0; if (R.quit && console_open) return; }
static void complete(void) { /* Tab: finish a gear id */
    char *w = strrchr(input, ' '); w = w ? w + 1 : input; int hit = -1, n = 0; if (!*w) return;
    for (int i = 0; i < NGEAR; i++) if (!strncmp(GEAR[i].id, w, strlen(w))) { hit = i; n++; }
    if (n == 1) snprintf(w, sizeof input - (size_t)(w - input), "%s ", GEAR[hit].id); else if (n > 1) { char t[300] = ""; size_t k = 0; for (int i = 0; i < NGEAR; i++) if (!strncmp(GEAR[i].id, w, strlen(w))) k += (size_t)snprintf(t + k, sizeof t - k, "%s  ", GEAR[i].id); say("%s", t); }
}
static void key(uint32_t k) {
    size_t n = strlen(input);
    if (k == '`' || k == '~') { console_open = !console_open; return; }
    if (console_open) {
        if (k == 0xff1b) console_open = 0;
        else if (k == 0xff0d || k == 0xff8d) { if (*input) { snprintf(past[npast++ % 32], 200, "%s", input); at_past = npast; command(input); *input = 0; } }
        else if (k == 0xff08) { if (n) input[n - 1] = 0; }
        else if (k == 0xff09) complete();
        else if (k == 0xff52) { if (at_past > 0 && at_past > npast - 32) snprintf(input, sizeof input, "%s", past[--at_past % 32]); }
        else if (k == 0xff54) { if (at_past < npast - 1) snprintf(input, sizeof input, "%s", past[++at_past % 32]); else { at_past = npast; *input = 0; } }
        else if (k == 0xff55) scroll = scroll + 10 < R.nline ? scroll + 10 : scroll;
        else if (k == 0xff56) scroll = scroll > 10 ? scroll - 10 : 0;
        else if (k >= 32 && k < 127 && n < sizeof input - 1) { input[n] = (char)k; input[n + 1] = 0; }
        return;
    }
    char t[64]; static const char *m[] = {"off", "larry", "ryan", "carlton"};
    if (k == '1') command("view room"); if (k == '2') command("view plan"); if (k == '3') command("view wiring");
    if (k == 'l') { snprintf(t, sizeof t, "look %s", LOOKS[(R.look + 1) % NLOOK].id); command(t); }
    if (k == 'm') { snprintf(t, sizeof t, "mode %s", m[(R.mode + 1) % 4]); command(t); }
    if (k == 'p') { snprintf(t, sizeof t, "venue %s", VENUES[!R.venue].id); command(t); }
    if (k == 'f') draw_fit();
    if (k == 'q') R.quit = 1;
    if (k == ' ' && R.mode == M_LARRY) command("next");
    if (k == ' ' && R.mode == M_RYAN) command("jam");
    if (k == '+' || k == '=') draw_zoom(1.2, (FW - SIDE) / 2.0, FH / 2.0); if (k == '-') draw_zoom(1 / 1.2, (FW - SIDE) / 2.0, FH / 2.0);
    if (k == 0xff51) OX += 40; if (k == 0xff53) OX -= 40; if (k == 0xff52) OY += 40; if (k == 0xff54) OY -= 40;
}

int main(int argc, char **argv) {
    if (argc > 1 && (!strcmp(argv[1], "-h") || !strcmp(argv[1], "--help"))) { puts("demo [console command]...\n  demo \"look acad\" \"venue airport\" \"mode larry\"\nKeys: ~ console, 1 2 3 view, L look, P place, M mode, F fit, Q quit, arrows and wheel to move."); return 0; }
    X = xcb_connect(NULL, NULL); if (xcb_connection_has_error(X)) { fprintf(stderr, "Cannot open the X display. Is DISPLAY set?\n"); return 1; }
    const xcb_setup_t *setup = xcb_get_setup(X); scr = xcb_setup_roots_iterator(setup).data;
    if (scr->root_depth != 24 && scr->root_depth != 32) { fprintf(stderr, "Needs a 24-bit display.\n"); return 1; }
    win = xcb_generate_id(X); uint32_t v[] = {0, XCB_EVENT_MASK_EXPOSURE | XCB_EVENT_MASK_KEY_PRESS | XCB_EVENT_MASK_BUTTON_PRESS | XCB_EVENT_MASK_BUTTON_RELEASE | XCB_EVENT_MASK_POINTER_MOTION | XCB_EVENT_MASK_STRUCTURE_NOTIFY};
    int w = scr->width_in_pixels < 1280 ? scr->width_in_pixels : 1280, h = scr->height_in_pixels < 800 ? scr->height_in_pixels : 800;
    xcb_create_window(X, XCB_COPY_FROM_PARENT, win, scr->root, 0, 0, (uint16_t)w, (uint16_t)h, 0, XCB_WINDOW_CLASS_INPUT_OUTPUT, scr->root_visual, XCB_CW_BACK_PIXEL | XCB_CW_EVENT_MASK, v);
    static const char title[] = "Analog Demo Cousins"; xcb_change_property(X, XCB_PROP_MODE_REPLACE, win, XCB_ATOM_WM_NAME, XCB_ATOM_STRING, 8, sizeof title - 1, title);
    xcb_intern_atom_reply_t *proto = xcb_intern_atom_reply(X, xcb_intern_atom(X, 0, 12, "WM_PROTOCOLS"), NULL), *del = xcb_intern_atom_reply(X, xcb_intern_atom(X, 0, 16, "WM_DELETE_WINDOW"), NULL);
    if (proto && del) xcb_change_property(X, XCB_PROP_MODE_REPLACE, win, proto->atom, XCB_ATOM_ATOM, 32, 1, &del->atom);
    static const char *small[] = {"6x13", "-misc-fixed-medium-r-semicondensed--13-*-*-*-c-60-iso8859-1", "fixed", 0}, *big[] = {"-misc-fixed-bold-r-normal--15-*-*-*-c-90-iso8859-1", "9x15bold", "8x13bold", "9x15", "fixed", 0}; font[0] = open_font(small); font[1] = open_font(big);
    gc = xcb_generate_id(X); uint32_t gv[] = {0}; xcb_create_gc(X, gc, win, XCB_GC_GRAPHICS_EXPOSURES, gv);
    min_code = setup->min_keycode; keys = xcb_get_keyboard_mapping_reply(X, xcb_get_keyboard_mapping(X, setup->min_keycode, (uint8_t)(setup->max_keycode - setup->min_keycode + 1)), NULL);
    xcb_map_window(X, win); xcb_flush(X); resize(w, h);

    rig_init(); while (R.nline) free(R.line[--R.nline]);
    say("ANALOG DEMO COUSINS  1.0"); say("Type help. Tab completes, up arrow repeats, ~ closes."); R.selected = gear_id("trin"); draw_layout();
    for (int i = 1; i < argc; i++) { if (!strcmp(argv[i], "~")) console_open = 1; else rig_exec(argv[i]); }
    for (int i = 0; i < 90; i++) video_step(1 / 30.0);

    double last = now(); int drag = 0, moved = 0, grab = -1;
    while (!R.quit) {
        xcb_generic_event_t *e;
        while ((e = xcb_poll_for_event(X))) {
            switch (e->response_type & 0x7f) {
            case XCB_CONFIGURE_NOTIFY: { xcb_configure_notify_event_t *c = (void *)e; resize(c->width, c->height); break; }
            case XCB_KEY_PRESS: { xcb_key_press_event_t *k = (void *)e; key(keysym(k->detail, k->state)); break; }
            case XCB_BUTTON_PRESS: { xcb_button_press_event_t *b = (void *)e; int over = b->event_x < FW - SIDE;
                if (b->detail == 1) { int hit = 0; for (int i = 0; i < NBTN && !hit; i++) if (b->event_x >= BTN[i].x && b->event_x < BTN[i].x + BTN[i].w && b->event_y >= BTN[i].y && b->event_y < BTN[i].y + BTN[i].h) { command(BTN[i].cmd); hit = 1; } if (!hit && over && !(console_open && b->event_y < FH * 62 / 100)) { drag = 1; moved = 0; grab = R.view == V_WIRING ? draw_pick(b->event_x, b->event_y) : -1; } }
                else if ((b->detail == 4 || b->detail == 5) && over) { if (console_open) scroll = b->detail == 4 ? (scroll + 3 < R.nline ? scroll + 3 : scroll) : scroll > 3 ? scroll - 3 : 0; else draw_zoom(b->detail == 4 ? 1.15 : 1 / 1.15, b->event_x, b->event_y); } break; }
            case XCB_BUTTON_RELEASE: { xcb_button_release_event_t *b = (void *)e; if (drag && b->detail == 1) { drag = 0; if (moved < 6) { int g = draw_pick(b->event_x, b->event_y); if (g >= 0) R.selected = g; } } break; }
            case XCB_MOTION_NOTIFY: { xcb_motion_notify_event_t *m = (void *)e; int dx = m->event_x - MX, dy = m->event_y - MY; MX = m->event_x; MY = m->event_y;
                if (drag) { moved += abs(dx) + abs(dy); if (grab >= 0) { NODE[grab][0] += (float)(dx / SCALE); NODE[grab][1] += (float)(dy / SCALE); } else { OX += dx; OY += dy; } } else HOVER = MX < FW - SIDE && !console_open ? draw_pick(MX, MY) : -1; break; }
            case XCB_CLIENT_MESSAGE: { xcb_client_message_event_t *c = (void *)e; if (del && c->data.data32[0] == del->atom) R.quit = 1; break; }
            default: break;
            }
            free(e);
        }
        if (xcb_connection_has_error(X)) return 1;
        double t = now(), dt = fmin(0.1, t - last); last = t;
        rig_tick(dt); video_step(dt);
        NTEXT = NBTN = 0; CLIP_W = FW - SIDE; CLIP_H = FH; draw_scene(dt); if (console_open) draw_console(); toast(t); side(); present();
        double spent = now() - t; if (spent < 1 / 30.0) nap(1 / 30.0 - spent);
    }
    xcb_disconnect(X); return 0;
}
