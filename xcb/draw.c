#include "draw.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

uint32_t *FB; int FW, FH, CLIP_W, CLIP_H, NTEXT, HOVER = -1, MX = -1, MY = -1;
Text TEXT[1200]; double SCALE = 2, OX, OY; float NODE[NGEAR][2];
static double T;
typedef struct { double x, y; } Pt;
#define NONE 0xff000000u
#define EQ(a, b) (!strcmp(a, b))

/* ---- looks: the same six palettes as web/draw.js ------------------------------- */
enum { C_WALL, C_STRIP, C_XFMR, C_CAM, C_DECK, C_MIC, C_SWITCH, C_MIXER, C_CONV, C_AMP, C_TV, C_SPK, C_SUB, C_TABLE, C_WOOD, C_SHELF, C_SOFA, C_CHAIR, C_POST, C_RED, NCAT };
static const char *CAT[NCAT] = {"wall", "strip", "xfmr", "cam", "deck", "mic", "switch", "mixer", "conv", "amp", "tv", "spk", "sub", "table", "wood", "shelf", "sofa", "chair", "post", "red"};
typedef struct { uint32_t bg, floor, floor2, rug, wall_l, wall_b, trim, ink, edge, ramp, grass, runway, paint, skin, plane, plane_trim, node, node_head, node_ink; int solid, icons, cross, dims, rose, glow, grid; uint32_t cat[NCAT], wire[NKINDS]; Chrome ui; } LookPal;
#define ONE(c) {c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c, c}
static const LookPal PAL[] = {
    {.bg = 0x0f4a4c, .floor = 0xa4502a, .floor2 = 0x9b9a8e, .rug = 0xd9772f, .wall_l = 0x176163, .wall_b = 0x1d7072, .trim = 0xf4c04e, .ink = 0xfff4dc, .edge = 0x3a1e10, .ramp = 0x5f6462, .grass = 0x5d7a3a, .runway = 0x3c4042, .paint = 0xfff4dc, .skin = 0xd9a07a, .plane = 0xf7f3e8, .plane_trim = 0xc8322b, .node = 0x0b3839, .node_head = 0xf4c04e, .node_ink = 0x231200, .solid = 1,
     .cat = {0xefe6cf, 0xe9dfc6, 0xc97a2b, 0xd8d4c8, 0x3b3d42, 0x26282b, 0x5a6f86, 0x4b4f57, 0x6f7b52, 0x2d2f33, 0x4a443d, 0x7a4a24, 0x33302d, 0xc79a5b, 0x8a5a2e, 0x8a5a2e, 0xc9a227, 0x7f8c8a, 0x5c625f, 0xc8322b}, .wire = {0xd6ccb4, 0xff9d3b, 0xffd23e, 0xcfd6d8, 0xffe54a, 0x5aa0ff, 0xff5b4a, 0xff7ad1, 0xd99a5b},
     .ui = {0x0f4a4c, 0x0b3839, 0xfff4dc, 0xa9cfc8, 0x2b6e6d, 0xf08a24, 0x231200, 0x7ee08a, 0xff6b57}},
    {.bg = 0, .floor = NONE, .rug = NONE, .wall_l = NONE, .wall_b = NONE, .trim = 0x808080, .ink = 0xffffff, .ramp = NONE, .grass = NONE, .runway = NONE, .paint = 0x808080, .skin = 0xffff00, .plane = NONE, .plane_trim = 0x00ffff, .node = 0, .node_head = NONE, .cross = 1, .dims = 1,
     .cat = {0xff0000, 0xff0000, 0xff0000, 0x00ffff, 0x00ff00, 0xff00ff, 0xffff00, 0xff00ff, 0xffff00, 0xff00ff, 0x00ffff, 0x00ff00, 0x00ff00, 0x808080, 0x808080, 0x808080, 0x606060, 0x606060, 0x606060, 0xff0000}, .wire = {0xff0000, 0xff7f00, 0xff7f00, 0xffffff, 0xffff00, 0x4a6cff, 0xff00ff, 0xff00ff, 0x00ff00},
     .ui = {0, 0x0a0a0a, 0xe8e8e8, 0x9a9a9a, 0x4a4a4a, 0xffff00, 0, 0x00ff00, 0xff3333}},
    {.bg = 0xffffff, .floor = 0xc0c0c0, .floor2 = 0xc0c0c0, .rug = 0x008080, .wall_l = 0xe4e4e4, .wall_b = 0xf6f6f6, .trim = 0x000080, .ink = 0, .edge = 0, .ramp = 0x808080, .grass = 0x008000, .runway = 0x404040, .paint = 0xffffff, .skin = 0xffcc99, .plane = 0xffffff, .plane_trim = 0xff0000, .node = 0xffffff, .node_head = 0x000080, .node_ink = 0xffffff, .solid = 1, .icons = 1,
     .cat = {0xffffff, 0xffffff, 0xffff00, 0xc0c0c0, 0x808080, 0, 0x00ffff, 0x0000ff, 0x00ff00, 0x808080, 0xc0c0c0, 0x808000, 0x404040, 0x808000, 0x800000, 0x800000, 0x800080, 0x808080, 0x808080, 0xff0000}, .wire = {0, 0xff0000, 0xff0000, 0x808080, 0x808000, 0x0000ff, 0xff0000, 0xff00ff, 0x008000},
     .ui = {0xc0c0c0, 0xc0c0c0, 0, 0x404040, 0x808080, 0x000080, 0xffffff, 0x008000, 0xc00000}},
    {.bg = 0xf3edcf, .floor = 0xfbf8ea, .floor2 = 0xfbf8ea, .rug = 0xf7e6a4, .wall_l = 0xe6dfbd, .wall_b = 0xefe8c8, .trim = 0xa3195b, .ink = 0x1b2a4a, .edge = 0x5b5f63, .ramp = 0xd8d2b4, .grass = 0xcfdca6, .runway = 0xa3195b, .paint = 0xffffff, .skin = 0xe2b48f, .plane = 0xffffff, .plane_trim = 0x24509b, .node = 0xfbf8ea, .node_head = 0x24509b, .node_ink = 0xffffff, .solid = 1, .rose = 1,
     .cat = {0xffffff, 0xffffff, 0xf0c987, 0xcfe0f2, 0xd9d3ba, 0xa3195b, 0x9fc1e6, 0xdfa6c2, 0xcfdca6, 0xc9c2a4, 0x9fc1e6, 0xe3c08b, 0xc9a46a, 0xefe3bd, 0xe0cf9c, 0xe0cf9c, 0xcfdca6, 0xe6e0c8, 0xe6e0c8, 0xdfa6c2}, .wire = {0x5b5f63, 0xc9731c, 0xc9731c, 0x8b8f93, 0x24509b, 0x3a8fc7, 0xa3195b, 0x7b3fa0, 0x2f7a46},
     .ui = {0xf4efd9, 0xfbf8ea, 0x1b2a4a, 0x5b5f63, 0xb9b08a, 0xa3195b, 0xffffff, 0x1f6b3a, 0xa3195b}},
    {.bg = 0x123f86, .floor = NONE, .rug = NONE, .wall_l = NONE, .wall_b = NONE, .trim = 0xffffff, .ink = 0xffffff, .ramp = NONE, .grass = NONE, .runway = NONE, .paint = 0x9fbdf0, .skin = 0xffffff, .plane = NONE, .plane_trim = 0xffffff, .node = 0x123f86, .node_head = NONE, .dims = 1, .grid = 1,
     .cat = ONE(0xffffff), .wire = {0xffffff, 0xffd98a, 0xffd98a, 0xcfe0ff, 0xaef0ff, 0xaef0ff, 0xffc2d4, 0xffc2d4, 0xc9ffcf}, .ui = {0x123f86, 0x0e3470, 0xf2f7ff, 0xb7cdf0, 0x5c86c9, 0xffffff, 0x0e3470, 0xb9ffcf, 0xffc2b8}},
    {.bg = 0x020a04, .floor = NONE, .rug = NONE, .wall_l = NONE, .wall_b = NONE, .trim = 0x1f7a40, .ink = 0x6dff9c, .ramp = NONE, .grass = NONE, .runway = NONE, .paint = 0x1f7a40, .skin = 0x6dff9c, .plane = NONE, .plane_trim = 0x6dff9c, .node = 0x020a04, .node_head = NONE, .glow = 1,
     .cat = ONE(0x4be07c), .wire = {0x1f7a40, 0x2fae5b, 0x2fae5b, 0x1f7a40, 0x9dffbe, 0x9dffbe, 0x4be07c, 0x4be07c, 0x2fae5b}, .ui = {0x020a04, 0x031006, 0x6dff9c, 0x37a35c, 0x1c5c33, 0x6dff9c, 0x02180a, 0x6dff9c, 0xe7ff6d}},
};
_Static_assert(sizeof PAL / sizeof *PAL == NLOOK, "every look needs a palette");
#define L (&PAL[R.look])
Chrome chrome(void) { return L->ui; }
uint32_t wire_color(int k) { return L->wire[k]; }
static uint32_t cat_color(const char *c) { for (int i = 0; i < NCAT; i++) if (EQ(CAT[i], c)) return L->cat[i]; return 0x888888; }
static uint32_t shade(uint32_t c, double k) {
    int v[3] = {c >> 16 & 255, c >> 8 & 255, c & 255};
    for (int i = 0; i < 3; i++) { double x = k > 1 ? v[i] + (255 - v[i]) * (k - 1) : v[i] * k; v[i] = x > 255 ? 255 : (int)x; }
    return (uint32_t)(v[0] << 16 | v[1] << 8 | v[2]);
}

/* ---- rasterizer ------------------------------------------------------------------- */
static inline void blend(int x, int y, uint32_t c, float a) {
    if ((unsigned)x >= (unsigned)CLIP_W || (unsigned)y >= (unsigned)CLIP_H || a <= 0) return;
    uint32_t *p = FB + y * FW + x; if (a >= 0.996f) { *p = c; return; }
    unsigned k = (unsigned)(a * 256), rb = *p & 0xff00ff, g = *p & 0xff00;
    rb += ((c & 0xff00ff) - rb) * k >> 8; g += ((c & 0xff00) - g) * k >> 8; *p = (rb & 0xff00ff) | (g & 0xff00);
}
void fill(int x, int y, int w, int h, uint32_t c, float a) { for (int j = y < 0 ? 0 : y; j < y + h && j < CLIP_H; j++) for (int i = x < 0 ? 0 : x; i < x + w && i < CLIP_W; i++) blend(i, j, c, a); }
void frame_rect(int x, int y, int w, int h, uint32_t c) { fill(x, y, w, 1, c, 1); fill(x, y + h - 1, w, 1, c, 1); fill(x, y, 1, h, c, 1); fill(x + w - 1, y, 1, h, c, 1); }
static void poly_a(const Pt *p, int n, uint32_t c, float a) { /* even-odd scanline fill */
    if (c == NONE) return;
    double lo = 1e9, hi = -1e9; for (int i = 0; i < n; i++) { lo = fmin(lo, p[i].y); hi = fmax(hi, p[i].y); }
    int y0 = (int)fmax(0, ceil(lo - 0.5)), y1 = (int)fmin(CLIP_H - 1, floor(hi - 0.5));
    for (int y = y0; y <= y1; y++) {
        double xs[64], yy = y + 0.5; int k = 0;
        for (int i = 0, j = n - 1; i < n; j = i++) if ((p[i].y > yy) != (p[j].y > yy) && k < 64) xs[k++] = p[i].x + (yy - p[i].y) * (p[j].x - p[i].x) / (p[j].y - p[i].y);
        for (int i = 1; i < k; i++) { double v = xs[i]; int j = i; while (j > 0 && xs[j - 1] > v) { xs[j] = xs[j - 1]; j--; } xs[j] = v; }
        for (int i = 0; i + 1 < k; i += 2) { /* soft ends, so slanted edges do not crawl */
            double a0 = fmax(xs[i], -1), a1 = fmin(xs[i + 1], CLIP_W + 1); if (a1 <= a0) continue;
            int x0 = (int)floor(a0), x1 = (int)floor(a1);
            if (x0 == x1) { blend(x0, y, c, a * (float)(a1 - a0)); continue; }
            blend(x0, y, c, a * (float)(x0 + 1 - a0)); for (int x = x0 + 1; x < x1; x++) blend(x, y, c, a); blend(x1, y, c, a * (float)(a1 - x1));
        }
    }
}
static void line_a(Pt p, Pt q, uint32_t c, double w, float a, const int *dash, double *phase) {
    double dx = q.x - p.x, dy = q.y - p.y, len = hypot(dx, dy); if (len < 1e-6 || c == NONE) return;
    if (fmax(p.x, q.x) < -20 || fmax(p.y, q.y) < -20 || fmin(p.x, q.x) > CLIP_W + 20 || fmin(p.y, q.y) > CLIP_H + 20) { if (phase) *phase += len; return; }
    int steep = fabs(dy) > fabs(dx); double m0 = steep ? p.y : p.x, m1 = steep ? q.y : q.x, s0 = steep ? p.x : p.y, k = steep ? dx / dy : dy / dx, r = w / 2, per = sqrt(1 + k * k);
    if (m0 > m1) { double t = m0; m0 = m1; m1 = t; s0 = steep ? q.x : q.y; }
    int lim = steep ? CLIP_H : CLIP_W, i0 = (int)fmax(-1, floor(m0 - r * 0.5)), i1 = (int)fmin(lim, ceil(m1 + r * 0.5)), flip = steep ? p.y > q.y : p.x > q.x;
    int total = dash ? dash[0] + dash[1] : 1;
    for (int i = i0; i <= i1; i++) {
        if (dash) { double along = ((i - m0) * per); if (flip) along = len - along; double d = fmod(along + (phase ? *phase : 0) + total * 100000.0, total); if (d >= dash[0]) continue; }
        double s = s0 + (i + 0.5 - m0) * k; int j0 = (int)floor(s - r * per - 1), j1 = (int)ceil(s + r * per + 1);
        for (int j = j0; j <= j1; j++) { double cov = r + 0.5 - fabs(j + 0.5 - s) / per; if (cov > 0) { if (steep) blend(j, i, c, a * (float)fmin(1, cov)); else blend(i, j, c, a * (float)fmin(1, cov)); } }
    }
    if (phase) *phase += len;
}
static void path(const Pt *p, int n, int closed, uint32_t c, double w, float a, int on, int off, double shift) {
    int dash[2] = {on, off}; double phase = shift; for (int i = 0; i + 1 < n + closed; i++) line_a(p[i], p[(i + 1) % n], c, w, a, on ? dash : NULL, &phase);
}
static void line2(Pt a, Pt b, uint32_t c, double w) { line_a(a, b, c, w, 1, NULL, NULL); }
static void shape(const Pt *p, int n, uint32_t f, uint32_t s, double w) { poly_a(p, n, f, 1); if (s != NONE) path(p, n, 1, s, w, 1, 0, 0, 0); }
static void oval(double cx, double cy, double rx, double ry, uint32_t f, uint32_t s, double w, float a) { Pt p[28]; for (int i = 0; i < 28; i++) { p[i].x = cx + rx * cos(i * M_PI / 14); p[i].y = cy + ry * sin(i * M_PI / 14); } if (f != NONE) poly_a(p, 28, f, a); if (s != NONE) path(p, 28, 1, s, w, 1, 0, 0, 0); }
/* Paste a picture onto a parallelogram: corner o, width vector u, height vector v. */
static uint32_t pixel(const float *p) {
    if (L->glow) { float y = 0.3f * p[0] + 0.59f * p[1] + 0.11f * p[2]; return (uint32_t)(y * 90) << 16 | (uint32_t)(y * 255) << 8 | (uint32_t)(y * 130); }
    return (uint32_t)(p[0] * 255) << 16 | (uint32_t)(p[1] * 255) << 8 | (uint32_t)(p[2] * 255);
}
static void skew_pic(int g, Pt o, Pt u, Pt v, double round) {
    double det = u.x * v.y - u.y * v.x; if (fabs(det) < 1) return;
    double x0 = o.x + fmin(0, u.x) + fmin(0, v.x), x1 = o.x + fmax(0, u.x) + fmax(0, v.x), y0 = o.y + fmin(0, u.y) + fmin(0, v.y), y1 = o.y + fmax(0, u.y) + fmax(0, v.y);
    for (int y = (int)fmax(0, y0); y <= y1 && y < CLIP_H; y++) for (int x = (int)fmax(0, x0); x <= x1 && x < CLIP_W; x++) {
        double dx = x + 0.5 - o.x, dy = y + 0.5 - o.y, s = (dx * v.y - dy * v.x) / det, t = (u.x * dy - u.y * dx) / det; if (s < 0 || s >= 1 || t < 0 || t >= 1) continue;
        double a = fmax(0, fabs(s - 0.5) - 0.5 + round), b = fmax(0, fabs(t - 0.5) - 0.5 + round); if (a * a + b * b > round * round) continue;
        FB[y * FW + x] = pixel(PIC[g] + ((int)(t * VH) * VW + (int)(s * VW)) * 3);
    }
}
void picture(int g, int x, int y, int w, int h) { skew_pic(g, (Pt){x, y}, (Pt){w, 0}, (Pt){0, h}, 0); }
void text(double x, double y, uint32_t c, int big, const char *fmt, ...) {
    if (NTEXT >= COUNT(TEXT) || x < -400 || y < -20 || x > FW || y > FH) return;
    Text *t = &TEXT[NTEXT++]; va_list ap; va_start(ap, fmt); vsnprintf(t->s, sizeof t->s, fmt, ap); va_end(ap); t->x = (short)x; t->y = (short)y; t->color = c; t->big = (char)big;
}
static void centered(double x, double y, uint32_t c, const char *s) { double w = (double)strlen(s) * 6; if (x - w / 2 < 0 || x + w / 2 > CLIP_W || y - 7 < 0 || y > CLIP_H - 8) return; text(x - w / 2, y - 7, c, 0, "%s", s); }
static void tag(const char *s, double x, double y, int hot) {
    int w = (int)strlen(s) * 6 + 8; uint32_t g = hot ? L->trim : L->icons ? 0xffffe1 : L->bg, i = hot ? (L->icons || L->rose ? 0xffffff : L->solid ? 0x231200 : L->bg) : L->ink;
    if (x - w / 2 < 0 || x + w / 2 > CLIP_W || y < 9 || y > CLIP_H - 9) return;
    fill((int)x - w / 2, (int)y - 8, w, 16, g, 0.92f); if (L->icons || !L->solid) frame_rect((int)x - w / 2, (int)y - 8, w, 16, L->ink);
    text(x - w / 2.0 + 4, y - 7, i, 0, "%s", s);
}

/* ---- projection: inches in, pixels out ---------------------------------------------- */
static Pt P(double x, double y, double z) {
    if (R.view == V_PLAN) return (Pt){OX + x * SCALE, OY + y * SCALE};
    return (Pt){OX + (x - y) * 0.866 * SCALE, OY + ((x + y) * 0.5 - z) * SCALE};
}
void draw_layout(void) { for (int i = 0; i < NGEAR; i++) { NODE[i][0] = GEAR[i].sch[0] * 208; NODE[i][1] = GEAR[i].sch[1] * 118; } }
void draw_fit(void) {
    const Venue *v = &VENUES[R.venue]; double b[4] = {-v->d * 0.866 - (R.venue ? 90 : 10), -v->h - (R.venue ? 40 : 6), v->w * 0.866 + 10, (v->w + v->d) * 0.5 + 10};
    if (R.view == V_PLAN) { b[0] = -30; b[1] = -24; b[2] = v->w + 40; b[3] = v->d + 24; }
    if (R.view == V_WIRING) { b[0] = b[1] = 1e9; b[2] = b[3] = -1e9; for (int i = 0; i < NGEAR; i++) { b[0] = fmin(b[0], NODE[i][0] - 20); b[1] = fmin(b[1], NODE[i][1] - 34); b[2] = fmax(b[2], NODE[i][0] + 176); b[3] = fmax(b[3], NODE[i][1] + 100); } }
    SCALE = fmin(CLIP_W / (b[2] - b[0]), CLIP_H / (b[3] - b[1])) * 0.98; OX = (CLIP_W - (b[0] + b[2]) * SCALE) / 2; OY = (CLIP_H - (b[1] + b[3]) * SCALE) / 2;
}
void draw_zoom(double k, double cx, double cy) { double s = fmax(0.15, fmin(14, SCALE * k)); k = s / SCALE; OX = cx - (cx - OX) * k; OY = cy - (cy - OY) * k; SCALE = s; }

/* ---- things you can click --------------------------------------------------------------- */
static struct { int g, n; Pt p[6]; } HIT[NGEAR * 2]; static int NHIT;
int draw_pick(double x, double y) {
    for (int i = NHIT - 1; i >= 0; i--) { int in = 0; Pt *p = HIT[i].p; for (int a = 0, b = HIT[i].n - 1; a < HIT[i].n; b = a++) if ((p[a].y > y) != (p[b].y > y) && x < (p[b].x - p[a].x) * (y - p[a].y) / (p[b].y - p[a].y) + p[a].x) in = !in; if (in) return HIT[i].g; }
    return -1;
}

/* ---- boxes and their front panels ---------------------------------------------------------- */
typedef struct { double x, y, z, w, d, h; } Box;
static void box(Box b, uint32_t c, Pt hull[6]) {
    Pt t[4] = {P(b.x, b.y, b.z + b.h), P(b.x + b.w, b.y, b.z + b.h), P(b.x + b.w, b.y + b.d, b.z + b.h), P(b.x, b.y + b.d, b.z + b.h)}; uint32_t e = L->solid ? L->edge : c;
    if (R.view == V_PLAN) { shape(t, 4, L->solid ? shade(c, 1.12) : L->bg, e, 1); if (hull) { hull[0] = t[0]; hull[1] = t[1]; hull[2] = t[2]; hull[3] = t[2]; hull[4] = t[3]; hull[5] = t[3]; } return; }
    Pt a = P(b.x, b.y + b.d, b.z), m = P(b.x + b.w, b.y + b.d, b.z), r = P(b.x + b.w, b.y, b.z), s[4] = {t[3], t[2], m, a}, q[4] = {t[2], t[1], r, m};
    shape(t, 4, L->solid ? shade(c, 1.22) : L->bg, e, 1); shape(s, 4, L->solid ? shade(c, 0.95) : L->bg, e, 1); shape(q, 4, L->solid ? shade(c, 0.72) : L->bg, e, 1);
    if (hull) { hull[0] = t[0]; hull[1] = t[1]; hull[2] = r; hull[3] = m; hull[4] = a; hull[5] = t[3]; }
}
typedef struct { Pt o, u, v; double w, h; } Face; /* u and v are one inch across and down */
static Face face_of(Box b, int face) { double k = 0.866 * SCALE; if (face == 0) return (Face){P(b.x, b.y + b.d, b.z + b.h), {k, 0.5 * SCALE}, {0, SCALE}, b.w, b.h}; return (Face){P(b.x + b.w, b.y + b.d, b.z + b.h), {k, -0.5 * SCALE}, {0, SCALE}, b.d, b.h}; }
static Pt at(Face f, double x, double y) { return (Pt){f.o.x + f.u.x * x + f.v.x * y, f.o.y + f.u.y * x + f.v.y * y}; }
static void frect(Face f, double x, double y, double w, double h, uint32_t c) { Pt p[4] = {at(f, x, y), at(f, x + w, y), at(f, x + w, y + h), at(f, x, y + h)}; if (L->solid) poly_a(p, 4, c, 1); else path(p, 4, 1, L->ink == 0xffffff && L->cross ? 0x00ffff : L->ink, 1, 0.8f, 0, 0, 0); }
static void fcirc(Face f, double x, double y, double r, uint32_t c) { Pt p[24]; for (int i = 0; i < 24; i++) p[i] = at(f, x + r * cos(i * M_PI / 12), y + r * sin(i * M_PI / 12)); if (L->solid) shape(p, 24, c, L->edge, 1); else path(p, 24, 1, L->cat[C_SPK], 1, 1, 0, 0, 0); }
static void led(Face f, double x, double y, double w, double h, uint32_t c) { Pt p[4] = {at(f, x, y), at(f, x + w, y), at(f, x + w, y + h), at(f, x, y + h)}; poly_a(p, 4, c, 1); }
static void front(int i, Box b) {
    const Gear *g = &GEAR[i]; const char *id = g->id; Face f = face_of(b, g->face); double w = f.w, h = f.h; int on = powered(i);
    if (is(i, "tv")) {
        int flat = EQ(id, "plas"); double m = flat ? 2 : w * 0.075, sw = w - 2 * m, sh = flat ? h - 6 : h - m * 2.1; Pt o = at(f, m, m), u = {f.u.x * sw, f.u.y * sw}, v = {f.v.x * sh, f.v.y * sh}; skew_pic(i, o, u, v, flat ? 0.01 : 0.07);
        if (!L->solid) frect(f, m, m, sw, sh, 0);
        led(f, w - m - 1, h - m * 0.75, 0.8, 0.5, on ? 0x41e06a : 0x5a2020);
    } else if (is(i, "spk")) {
        int two = !strncmp(id, "rvx", 3) || !strncmp(id, "c2", 2); double hz = hear(i).n ? 0.15 * sin(T * 40) : 0;
        if (two) { double r = fmin(w * 0.4, h * 0.2); for (int k = 0; k < 2; k++) { double y = h * (k ? 0.76 : 0.24); fcirc(f, w / 2, y, r, 0x1d1b19); fcirc(f, w / 2, y, r * 0.45 + hz, 0xb9803e); } if (*id == 'r') frect(f, w * 0.25, h * 0.43, w * 0.5, h * 0.13, 0x0d0c0b); }
        else { fcirc(f, w / 2, h * 0.62, w * 0.36, 0x1d1b19); fcirc(f, w / 2, h * 0.62, w * 0.17 + hz, 0xcbbf9f); fcirc(f, w / 2, h * 0.2, w * 0.12, 0x1d1b19); }
    } else if (is(i, "sub")) { double r = fmin(w, h) * 0.38; fcirc(f, w / 2, h / 2, r, 0x0f0e0d); fcirc(f, w / 2, h / 2, r * 0.6 + (hear(i).n ? 0.3 * sin(T * 25) : 0), EQ(id, "rw12") ? 0xc77b3c : 0x4b4744); }
    else if (EQ(id, "avr")) { frect(f, 3.4, 1.6, w - 6.8, 1.4, on && L->solid ? 0x1b5a46 : 0x0c1a14); if (on) led(f, 5, 2.1, (w - 10) * R.vol / 98.0, 0.5, L->solid ? 0x58ffc0 : L->ink); fcirc(f, 1.9, 2.4, 1.1, 0x17181a); fcirc(f, w - 1.9, 2.4, 1.1, 0x17181a); for (int k = 0; k < 8; k++) frect(f, 3.5 + k * 1.3, 4.6, 0.9, 0.35, 0x8d9094); }
    else if (is(i, "deck") || EQ(id, "hcd")) { int run = EQ(id, "vcr") ? R.play_vcr : EQ(id, "tosh") ? R.play_tosh : R.play_hcd; frect(f, 1, h * 0.22, w * 0.48, h * 0.24, 0x0b0b0c); frect(f, w * 0.56, h * 0.2, w * 0.26, h * 0.4, 0x08120f); if (on && (run || fmod(T, 1) < 0.5)) led(f, w * 0.6, h * 0.33, w * 0.18, h * 0.14, L->solid ? 0x45e8ff : L->ink); for (int k = 0; k < 4; k++) frect(f, w * 0.56 + k * 1.3, h * 0.72, 0.9, h * 0.12, 0x9a9da1); }
    else if (is(i, "strip") && !EQ(id, "usb")) { for (int k = 0; k < 7; k++) frect(f, 0.8 + k * 1.7, 0.5, 1, 1, 0x3a3630); if (on) led(f, w - 1.4, 0.5, 0.9, 1, 0xff5a2a); }
    else if (is(i, "wall")) { frect(f, 0.8, 0.7, 1.4, 1.4, 0x6f685a); frect(f, 0.8, 2.9, 1.4, 1.4, 0x6f685a); }
    else if (is(i, "cam")) fcirc(f, w / 2, h / 2, fmin(w, h) * 0.38, 0x0c1420);
    else if (on) led(f, w * 0.8, h * 0.3, w * 0.06, h * 0.2, L->solid ? 0xffcf4a : L->ink);
}
static Box gear_box(int i) { const Gear *g = &GEAR[i]; const float *s = VENUES[R.venue].shift; double x = g->at[0], y = g->at[1], z = g->at[2]; if (EQ(g->id, "c1l") && fault_on("magnet")) { x = 81; y = 28; z = 29; } return (Box){x + s[0], y + s[1], z, g->w, g->d, g->h}; }
static void draw_gear(int i, Box b) {
    const Gear *g = &GEAR[i]; Pt hull[6];
    if (is(i, "cam") && R.view != V_PLAN) { Pt a = P(b.x + b.w / 2, b.y + b.d / 2, b.z); static const int leg[3][2] = {{-11, 8}, {11, 8}, {0, -13}}; for (int k = 0; k < 3; k++) line2(a, P(b.x + b.w / 2 + leg[k][0], b.y + b.d / 2 + leg[k][1], 0), L->icons ? 0 : L->solid ? 0x33363a : L->cat[C_CAM], fmax(1.2, SCALE * 0.9)); }
    box(b, cat_color(g->cat), hull); HIT[NHIT].g = i; HIT[NHIT].n = 6; memcpy(HIT[NHIT].p, hull, sizeof hull); NHIT++;
    if (i == R.selected || i == HOVER) path(hull, 6, 1, L->cross ? 0xffffff : L->trim, 2.5, 1, 0, 0, 0);
    if (R.view == V_PLAN) { if (is(i, "tv")) line2(g->face == 1 ? P(b.x + b.w, b.y, 0) : P(b.x, b.y + b.d, 0), P(b.x + b.w, b.y + b.d, 0), L->wire[K_VIDEO], 3); return; }
    if (g->face < 2) front(i, b); else if (is(i, "cam") && powered(i)) { Pt q = P(b.x + b.w / 2, b.y + b.d, b.z + b.h); oval(q.x, q.y, fmax(1.5, SCALE * 0.6), fmax(1.5, SCALE * 0.6), 0xff3b2f, NONE, 0, 1); }
}

/* ---- people --------------------------------------------------------------------------------- */
typedef struct { double x, y, h, w, hop, sway; uint32_t shirt, pants, hat, hair, cap, boots, tress; } Figure;
static void part(Pt o, const double (*q)[2], int n, uint32_t c) { Pt p[24]; for (int i = 0; i < n; i++) p[i] = (Pt){o.x + q[i][0] * SCALE, o.y + q[i][1] * SCALE}; if (L->solid) shape(p, n, c, L->icons ? 0 : NONE, 1); else shape(p, n, L->bg, L->skin, 1); }
static void prect(Pt o, double x, double y, double w, double h, uint32_t c) { double q[4][2] = {{x, y}, {x + w, y}, {x + w, y + h}, {x, y + h}}; part(o, q, 4, c); }
static void poval(Pt o, double x, double y, double rx, double ry, uint32_t c) { double q[20][2]; for (int i = 0; i < 20; i++) { q[i][0] = x + rx * cos(i * M_PI / 10); q[i][1] = y + ry * sin(i * M_PI / 10); } part(o, q, 20, c); }
static void figure(Figure f) {
    Pt o = P(f.x, f.y, 0); double s = SCALE, w = f.w, h = f.h;
    if (R.view == V_PLAN) { double r = fmax(4, w * 0.55 * s); oval(o.x, o.y, r, r * 0.65, L->solid ? f.shirt : L->bg, L->solid ? L->edge : L->skin, 1, 1); r = fmax(2.5, 4 * s); oval(o.x, o.y, r, r, L->solid ? (f.hat ? f.hat : L->skin) : L->bg, L->solid ? L->edge : L->skin, 1, 1); return; }
    if (L->solid) oval(o.x, o.y, w * 0.7 * s, w * 0.33 * s, 0, NONE, 0, 0.22f);
    o.y -= f.hop * s; double leg = h * 0.45, sh = -h * 0.82, lw = fmax(4.5, w * 0.3), belly = w > 24 ? w * 0.56 : w * 0.43, mid = (sh - leg) / 2 + 3;
    prect(o, -w * 0.32, -leg - 1, lw, leg, f.pants); prect(o, w * 0.32 - lw, -leg - 1, lw, leg, f.pants);
    if (f.boots) { prect(o, -w * 0.34, -10, lw + 1, 10, f.boots); prect(o, w * 0.34 - lw - 1, -10, lw + 1, 10, f.boots); }
    for (int k = -1; k <= 1; k += 2) { Pt a = {o.x + k * w * 0.4 * s, o.y + (sh + 3) * s}, b = {o.x + k * (w * 0.62 + 1) * s, o.y + (sh + 13 + k * f.sway) * s}, c = {o.x + k * w * 0.55 * s, o.y + (sh + 22 + k * f.sway * 2.4) * s}; double t = L->solid ? fmax(3, w * 0.17) * s : 1; line2(a, b, L->solid ? f.shirt : L->skin, t); line2(b, c, L->solid ? f.shirt : L->skin, t); }
    double torso[8][2] = {{-w * 0.44, sh}, {w * 0.44, sh}, {(belly + w * 0.44) / 2, (sh + mid) / 2}, {belly, mid}, {w * 0.36, -leg + 2}, {-w * 0.36, -leg + 2}, {-belly, mid}, {-(belly + w * 0.44) / 2, (sh + mid) / 2}}; part(o, torso, 8, f.shirt);
    poval(o, 0, -h + 5.5, 4.4, 5.8, L->skin);
    if (f.tress) { prect(o, -5, -h + 3, 2, 11, f.tress); prect(o, 3, -h + 3, 2, 11, f.tress); }
    uint32_t top = f.hair ? f.hair : f.cap; if (top) { double q[11][2]; for (int i = 0; i < 11; i++) { q[i][0] = -4.8 * cos(i * M_PI / 10); q[i][1] = -h + 3.4 - 4 * sin(i * M_PI / 10); } part(o, q, 11, top); if (f.cap) prect(o, 3, -h + 2.4, 6, 1.2, f.cap); }
    if (f.hat) { poval(o, 0, -h + 2.2, 10, 2.1, f.hat); double q[6][2] = {{-4.8, -h + 2}, {-3.8, -h - 4}, {-1.4, -h - 4.6}, {1.4, -h - 4.6}, {3.8, -h - 4}, {4.8, -h + 2}}; part(o, q, 6, f.hat); }
}
static void draw_person(int i) {
    const Body *b = &R.body[i]; int moving = hypot(b->tx - b->x, b->ty - b->y) > 2;
    Figure f = {b->x, b->y, PEOPLE[i].h, PEOPLE[i].w, moving ? fabs(sin(T * 9)) * 1.5 : 0, moving ? sin(T * 9) * 3 : sin(T * 1.5) * 0.4, PEOPLE[i].color, 0x2c3d63, 0, 0x4a2f1b, 0, 0, 0};
    if (i == 1) { f.hair = 0xf2f2f2; f.pants = 0x6b6b60; } if (i == 2) { f.hair = 0; f.cap = 0x24292e; f.pants = 0x3f4a3a; } figure(f);
}
static Pt dancer(int i) { const float *s = VENUES[R.venue].shift; int n = R.cowgirls; double a = i * 6.283 / n + T * 0.25; return (Pt){142 + s[0] + cos(a) * (n > 1 ? 44 : 0), 129 + sin(a) * (n > 1 ? 20 : 0)}; }
static void draw_cowgirl(int i) {
    static const uint32_t shirt[] = {0xe4587c, 0xf4c04e, 0x49b9a8, 0xf4efe2, 0xe0762f, 0x7a9ee0}, hat[] = {0x9a6330, 0xf0e3c2, 0x5b3a20, 0xc8322b}, boots[] = {0x7a3f1d, 0xc8322b, 0xe9dcc0}, tress[] = {0x8a4b20, 0xe0b04a, 0x2b1a10};
    Pt p = dancer(i); double t = T * 5 + i * 1.7; figure((Figure){p.x, p.y, 65, 14, fabs(sin(t)) * 4, sin(t) * 5, shirt[i % 6], 0x345a92, hat[i % 4], 0, 0, boots[i % 3], tress[i % 3]});
}
static void drone(int i) {
    const float *s = VENUES[R.venue].shift; double a = T * (0.5 + i * 0.07) + i * 2.1, x = 140 + s[0] + cos(a) * (70 + i * 6), y = 100 + sin(a * 1.3) * 60, z = 78 + 7 * sin(a * 2 + i), k = SCALE * 5; Pt p = P(x, y, z), g = P(x, y, 0); uint32_t c = L->solid ? 0x22262b : L->ink, blade = L->solid ? 0xf0f0f0 : L->ink;
    if (L->solid) oval(g.x, g.y, k * 1.3, k * 0.6, 0, NONE, 0, 0.2f);
    for (int n = 0; n < 4; n++) { double dx = n & 1 ? 1 : -1, r = T * 31 + dx; Pt q = {p.x + dx * k, p.y + (n & 2 ? 0.5 : -0.5) * k}; line2(p, q, c, fmax(1.5, k * 0.16)); oval(q.x, q.y - 2, k * 0.62, k * 0.24, NONE, blade, 1, 1); line2((Pt){q.x - cos(r) * k * 0.6, q.y - 2 - sin(r) * k * 0.22}, (Pt){q.x + cos(r) * k * 0.6, q.y - 2 + sin(r) * k * 0.22}, blade, 1.5); }
    fill((int)(p.x - k * 0.35), (int)(p.y - k * 0.22), (int)(k * 0.7), (int)(k * 0.44), c, 1); fill((int)p.x - 1, (int)p.y - 1, 3, 3, fmod(T * 2, 1) < 0.5 ? 0xff3b2f : 0x41e06a, 1);
}

/* ---- the airport ------------------------------------------------------------------------------ */
static void quad(double a, double b, double x, double y, uint32_t f, uint32_t s) { Pt p[4] = {P(a, b, 0), P(x, b, 0), P(x, y, 0), P(a, y, 0)}; shape(p, 4, f, s, 1); }
static void plane(double x, double y) { /* a high-wing four-seater, nose toward the hangar. 27 ft long, 36 ft span. */
#define Q(a, b, c) P(x + (a), y + (b), c)
#define SH(k) (L->plane == NONE ? L->bg : shade(L->plane, k))
#define POLY(f, ...) do { Pt q_[] = {__VA_ARGS__}; shape(q_, COUNT(q_), f, st, 1); } while (0)
    uint32_t st = L->solid ? L->edge : L->ink, glass = L->solid ? 0x7fb2c9 : L->bg, trim = L->solid ? L->plane_trim : L->bg;
    if (L->solid) { Pt a[4] = {Q(20, -200, 0), Q(80, -200, 0), Q(80, 200, 0), Q(20, 200, 0)}, b[4] = {Q(-160, -14, 0), Q(140, -18, 0), Q(140, 18, 0), Q(-160, 14, 0)}; poly_a(a, 4, 0, 0.25f); poly_a(b, 4, 0, 0.25f); }
    static const int wheel[3][2] = {{30, -44}, {30, 44}, {120, 0}}; for (int i = 0; i < 3; i++) { double a = wheel[i][0], b = wheel[i][1]; line2(Q(a, b * 0.4, 38), Q(a, b, 9), L->solid ? 0x8b8f93 : L->ink, fmax(1.5, 3 * SCALE)); Pt c = Q(a, b, 8); oval(c.x, c.y, 8 * SCALE, 8 * SCALE, L->solid ? 0x1c1d1f : L->bg, st, 1, 1); }
    POLY(SH(1), Q(-172, -64, 50), Q(-138, -64, 50), Q(-138, 64, 50), Q(-172, 64, 50));
    POLY(SH(0.86), Q(-160, 0, 55), Q(-60, 20, 32), Q(60, 21, 28), Q(140, 17, 34), Q(148, 10, 62), Q(74, 21, 66), Q(58, 21, 84), Q(-20, 18, 82), Q(-160, 3, 62));
    POLY(SH(0.95), Q(140, 17, 34), Q(140, -17, 34), Q(148, -10, 62), Q(148, 10, 62)); POLY(SH(1.1), Q(148, 10, 62), Q(148, -10, 62), Q(74, -21, 66), Q(74, 21, 66));
    POLY(glass, Q(74, 21, 66), Q(74, -21, 66), Q(58, -21, 84), Q(58, 21, 84)); POLY(glass, Q(50, 21, 66), Q(12, 20, 66), Q(12, 20, 79), Q(50, 21, 79));
    if (L->solid) { Pt s[4] = {Q(146, 14, 46), Q(-150, 6, 56), Q(-150, 6, 60), Q(146, 14, 52)}; poly_a(s, 4, L->plane_trim, 1); }
    line2(Q(30, 22, 36), Q(34, 92, 86), st, fmax(1.5, 2.5 * SCALE));
    POLY(SH(1.1), Q(10, -216, 89), Q(68, -216, 89), Q(72, 0, 86), Q(68, 216, 89), Q(10, 216, 89), Q(4, 0, 86));
    for (int b = -1; b <= 1; b += 2) POLY(trim, Q(12, b * 216, 89), Q(67, b * 216, 89), Q(67, b * 192, 89), Q(12, b * 192, 89));
    POLY(trim, Q(-176, 0, 60), Q(-132, 0, 60), Q(-160, 0, 107), Q(-180, 0, 107));
    double r = T * 0.4; line2(Q(151, cos(r) * -37, 50 + sin(r) * -37), Q(151, cos(r) * 37, 50 + sin(r) * 37), L->solid ? 0x2a2c2f : L->ink, fmax(2, 4 * SCALE));
}
static void airfield(void) { /* the ramp and a slice of runway 13/31 outside the open doors */
    uint32_t st = L->solid ? L->edge : L->trim, pf = L->solid ? L->paint : NONE, ps = L->solid ? NONE : L->paint;
    quad(-900, -160, 0, 560, L->grass, L->solid ? NONE : st); quad(-420, -60, 0, 440, L->ramp, st); quad(-780, -160, -560, 560, L->runway, st);
    for (int y = -130; y < 520; y += 90) quad(-674, y, -666, y + 46, pf, ps);
    for (int x = -760; x < -580; x += 26) quad(x, 500, x + 13, 545, pf, ps);
    Pt n = P(-670, 470, 0); centered(n.x, n.y, L->solid ? L->paint : L->ink, "13"); line2(P(-420, 190, 0), P(-20, 190, 0), L->solid ? 0xf4c04e : L->trim, fmax(1, 3 * SCALE));
    if (R.view == V_ROOM) { Pt a = P(-470, 20, 0), b = P(-470, 20, 110); double k = SCALE, f = sin(T * 2) * 4 * k; line2(a, b, L->solid ? 0x8b8f93 : L->ink, 2); Pt s[4] = {{b.x, b.y - 9 * k}, {b.x + 46 * k, b.y - 2 * k + f}, {b.x + 46 * k, b.y + 5 * k + f}, {b.x, b.y + 9 * k}}; shape(s, 4, L->solid ? 0xf0762a : NONE, L->solid ? NONE : L->ink, 1); }
    plane(-196, 190);
}

/* ---- room and plan -------------------------------------------------------------------------------- */
typedef struct { Box b; int type, id; double l, r, u, v; int seen; } Item; /* type: 0 furniture, 1 gear, 2 person, 3 cowgirl */
static Item IT[700]; static int NIT, ORDER[700], NORD;
static void add(Box b, int type, int id) { if (NIT < COUNT(IT)) IT[NIT++] = (Item){.b = b, .type = type, .id = id}; }
static void add_furniture(const Furniture *f, const float *s) {
    int c = 0; for (int i = 0; i < NCAT; i++) if (EQ(CAT[i], f->kind)) c = i;
    double x = f->box[0] + s[0], y = f->box[1] + s[1], z = f->box[2], w = f->box[3], d = f->box[4], h = f->box[5];
#define PUT(...) add((Box){__VA_ARGS__}, 0, c)
    if (R.view == V_PLAN) PUT(x, y, z, w, d, fmin(h, 20));
    else if (c == C_TABLE) { PUT(x + 1, y + 1, 0, 2, 2, h - 1.5); PUT(x + w - 3, y + 1, 0, 2, 2, h - 1.5); PUT(x + 1, y + d - 3, 0, 2, 2, h - 1.5); PUT(x + w - 3, y + d - 3, 0, 2, 2, h - 1.5); PUT(x, y, h - 1.5, w, d, 1.5); }
    else if (c == C_SHELF) { for (int k = 3; k < 40; k += 12) PUT(x, y, k, w, d, 1); PUT(x, y, 0, 1.2, 1.2, 3); PUT(x + w - 1.2, y, 0, 1.2, 1.2, 3); }
    else if (c == C_SOFA) { PUT(x, y, 0, w, d - 9, 17); PUT(x, y + d - 9, 0, w, 9, h); }
    else if (c == C_CHAIR) { PUT(x, y, 16, w, d - 2, 1.5); PUT(x, y + d - 2, 0, w, 2, h); PUT(x, y, 0, 1.5, 1.5, 16); PUT(x + w - 1.5, y, 0, 1.5, 1.5, 16); }
    else if (c == C_POST) { PUT(x + w / 2 - 1.5, y + d / 2 - 1.5, 0, 3, 3, h - 1.5); if (fmin(w, d) > 10) PUT(x, y, h - 1.5, w, d, 1.5); }
    else PUT(x, y, z, w, d, h);
}
static int before(const Box *a, const Box *b) { return a->x + a->w <= b->x + 0.01 || a->y + a->d <= b->y + 0.01 || a->z + a->h <= b->z + 0.01; }
static void visit(int i) { /* anything wholly behind, left of or under goes first */
    Item *B = &IT[i]; if (B->seen) return; B->seen = 1;
    for (int j = 0; j < NIT; j++) { Item *A = &IT[j]; if (!A->seen && A->l < B->r && B->l < A->r && A->u < B->v && B->u < A->v && before(&A->b, &B->b) && !before(&B->b, &A->b)) visit(j); }
    ORDER[NORD++] = i;
}
static int by_depth(const void *a, const void *b) { const Box *p = &((const Item *)a)->b, *q = &((const Item *)b)->b; double d = R.view == V_PLAN ? p->z + p->h - q->z - q->h : p->x + p->y + p->z - q->x - q->y - q->z; return d < 0 ? -1 : d > 0; }
static void center(int i, double c[3]) { Box b = gear_box(i); c[0] = b.x + b.w / 2; c[1] = b.y + b.d / 2; c[2] = b.z + b.h / 2; }
static void cable(int i) { /* down to the floor, square across it, and up again */
    const Wire *w = &R.wire[i]; double a[3], b[3], k = 1 + w->kind * 1.6, j = (i * 7) % 9 - 4; center(w->a, a); center(w->b, b);
    double lo = fmin(a[1], b[1]), y = lo > 60 ? lo - 6 + j : 36 + k * 1.5 + j; int hot = w->a == R.selected || w->b == R.selected || w->a == HOVER || w->b == HOVER, n = 6;
    Pt p[6] = {P(a[0], a[1], a[2]), P(a[0] + j, a[1], 0), P(a[0] + j, y, 0), P(b[0] + j, y, 0), P(b[0] + j, b[1], 0), P(b[0], b[1], b[2])}; double t = w->kind == K_AC ? 2 : w->kind == K_SPK ? 2.2 : w->kind == K_VGA ? 2.4 : 1.5;
    path(p, n, 0, L->wire[w->kind], hot ? t + 1.4 : t, hot ? 1 : L->solid ? 0.45f : 0.6f, w->kind == K_SPDIF ? 6 : L->cross && w->kind == K_AC ? 10 : 0, w->kind == K_SPDIF ? 3 : 4, 0);
    if (hot && powered(w->a)) path(p, n, 0, L->solid && !L->icons ? 0xffffff : L->ink, 1.4, 1, 3, 13, -T * 40);
}
static void room(void) {
    const Venue *v = &VENUES[R.venue]; const float *s = v->shift; static const float zero[2]; uint32_t st = L->solid ? L->edge : L->trim; int plan = R.view == V_PLAN;
    if (R.venue == 1) airfield();
    Pt fl[4] = {P(0, 0, 0), P(v->w, 0, 0), P(v->w, v->d, 0), P(0, v->d, 0)}; shape(fl, 4, L->floor == NONE ? L->bg : R.venue ? L->floor2 : L->floor, st, 1.5);
    Pt rug[4] = {P(84 + s[0], 100, 0), P(200 + s[0], 100, 0), P(200 + s[0], 158, 0), P(84 + s[0], 158, 0)}; if (L->rug != NONE) shape(rug, 4, L->rug, L->edge, 1); else path(rug, 4, 1, st, 1, 1, 4, 4, 0);
    if (!plan) {
        Pt bw[4] = {P(0, 0, 0), P(v->w, 0, 0), P(v->w, 0, v->h), P(0, 0, v->h)}, lw[4] = {P(0, 0, 0), P(0, v->d, 0), P(0, v->d, v->h), P(0, 0, v->h)}; shape(bw, 4, L->wall_b, st, 1);
        if (R.venue == 0) shape(lw, 4, L->wall_l, st, 1); else path(lw, 4, 1, st, 3, 1, 0, 0, 0);
        if (L->solid) for (int x = 24; x < v->w; x += 24) line_a(P(x, 0, 0), P(x, 0, v->h), 0, 1, 0.1f, NULL, NULL);
        /* the wall sign, one letter at a time so it follows the wall; left out when zoomed too far out to read */
        const char *sign = R.venue ? "WILLIAMSBURG EXECUTIVE AIRPORT" : "ANALOG DEMO COUSINS"; int n = (int)strlen(sign); double step = v->w * 0.86 / n;
        if (step * SCALE * 0.866 >= 8) for (int i = 0; i < n; i++) { Pt q = P(v->w * 0.07 + (i + 0.5) * step, 0, v->h * 0.8); if (sign[i] != ' ' && q.x > 5 && q.x < CLIP_W - 5) text(q.x - 4, q.y - 8, L->trim, 1, "%c", sign[i]); }
    }
    NIT = NORD = 0;
    for (const Furniture *f = FURN0; f->id; f++) add_furniture(f, s);
    for (const Furniture *f = v->furniture; f->id; f++) add_furniture(f, zero);
    for (int i = 0; i < NGEAR; i++) add(gear_box(i), 1, i);
    for (int i = 0; i < NPEOPLE; i++) add((Box){R.body[i].x - PEOPLE[i].w / 2, R.body[i].y - 6, 0, PEOPLE[i].w, 12, PEOPLE[i].h}, 2, i);
    for (int i = 0; i < R.cowgirls; i++) { Pt p = dancer(i); add((Box){p.x - 7, p.y - 6, 0, 14, 12, 66}, 3, i); }
    for (int i = 0; i < NIT; i++) { Item *t = &IT[i]; Box *b = &t->b; t->l = (b->x - b->y - b->d) * 0.866; t->r = (b->x + b->w - b->y) * 0.866; t->u = (b->x + b->y) / 2 - b->z - b->h; t->v = (b->x + b->w + b->y + b->d) / 2 - b->z; }
    qsort(IT, (size_t)NIT, sizeof *IT, by_depth);
    if (plan) for (int i = 0; i < NIT; i++) ORDER[NORD++] = i; else for (int i = 0; i < NIT; i++) visit(i);
    for (int i = 0; i < NORD; i++) { Item *t = &IT[ORDER[i]]; if (t->type == 0) box(t->b, L->cat[t->id], NULL); else if (t->type == 1) draw_gear(t->id, t->b); else if (t->type == 2) draw_person(t->id); else draw_cowgirl(t->id); }
    for (int i = 0; i < NGEAR; i++) if (is(i, "cam") && powered(i)) { /* where each camera is looking */
        double a[3]; center(i, a); Pt e = P(142 + s[0], 126, 34); int aim = R.cam[i].aim, hot = i == R.selected || i == HOVER; if (aim >= 0) { Box q = gear_box(aim); e = GEAR[aim].face == 1 ? P(q.x + q.w, q.y + q.d / 2, q.z + q.h / 2) : P(q.x + q.w / 2, q.y + q.d, q.z + q.h / 2); }
        Pt l[2] = {P(a[0], a[1], a[2]), e}; path(l, 2, 0, L->wire[K_VIDEO], hot ? 2.5 : 1.2, hot ? 1 : 0.5f, 2, 5, 0);
    }
    for (int i = 0; i < R.nwire; i++) if (R.wire[i].on && R.layer[R.wire[i].kind]) cable(i);
    for (int i = 0; i < R.drones; i++) drone(i);
    if (R.labels) {
        Pt used[64]; int nu = 0;
#define LABEL(str, X, Y, hot) do { double lx = (X), ly = (Y); int tries = 0; for (int k = 0; k < nu; k++) if (fabs(used[k].x - lx) < 26 + strlen(str) * 3.2 && fabs(used[k].y - ly) < 17) { ly -= 17; k = -1; if (++tries > 3) break; } if (tries <= 3 && nu < 64) { used[nu++] = (Pt){lx, ly}; tag(str, lx, ly, hot); } } while (0)
        for (int pass = 0; pass < 2; pass++) for (int i = 0; i < NGEAR; i++) { int sel = i == R.selected; if (sel != !pass || (!sel && ((SCALE < 3.2 && !is(i, "tv") && !is(i, "cam")) || (SCALE < 1.1 && !is(i, "tv"))))) continue; Box b = gear_box(i); Pt q = P(b.x + b.w / 2, b.y + b.d / 2, b.z + b.h); LABEL(sel ? GEAR[i].name : GEAR[i].id, q.x, q.y - 12, sel); }
        if (SCALE > 1) for (int i = 0; i < NPEOPLE; i++) { Pt q = P(R.body[i].x, R.body[i].y, 0); LABEL(PEOPLE[i].name, q.x, q.y + 12, 0); }
    }
    if (L->dims) { uint32_t c = L->cross ? 0x00ff00 : L->ink; Pt a = P(0, v->d + 12, 0), b = P(v->w, v->d + 12, 0), e = P(v->w + 12, 0, 0), d = P(v->w + 12, v->d, 0); char t[24]; line2(a, b, c, 1); line2(e, d, c, 1); snprintf(t, sizeof t, "%d'-%d\"", (int)v->w / 12, (int)v->w % 12); centered((a.x + b.x) / 2, (a.y + b.y) / 2 + 12, c, t); snprintf(t, sizeof t, "%d'-%d\"", (int)v->d / 12, (int)v->d % 12); centered((e.x + d.x) / 2 + 24, (e.y + d.y) / 2 + 10, c, t); }
    for (int i = 0; i < NPEOPLE; i++) if (R.body[i].say_t > 0) { Pt q = P(R.body[i].x, R.body[i].y, plan ? 0 : PEOPLE[i].h + 14); tag(R.body[i].say, q.x, q.y - 14, 1); }
    if (HOVER >= 0 && HOVER != R.selected) { Box b = gear_box(HOVER); Pt q = P(b.x + b.w / 2, b.y + b.d / 2, b.z + b.h); char t[120]; snprintf(t, sizeof t, "%s, %s", GEAR[HOVER].name, GEAR[HOVER].model); tag(t, q.x, q.y - 26, 1); }
}

/* ---- wiring diagram ------------------------------------------------------------------------------------ */
static void irect(double x, double y, double s, double a, double b, double w, double h, uint32_t c) { Pt p[4] = {{x + a * s, y + b * s}, {x + (a + w) * s, y + b * s}, {x + (a + w) * s, y + (b + h) * s}, {x + a * s, y + (b + h) * s}}; shape(p, 4, c, 0, fmax(1, 1.5 * s)); }
static void icon(int g, double x, double y, double s) { /* 46 x 46, sixteen colors, black outlines */
#define IR(...) irect(x, y, s, __VA_ARGS__)
#define IO(a, b, r, c) oval(x + (a) * s, y + (b) * s, (r) * s, (r) * s, c, 0, fmax(1, 1.5 * s), 1)
    int on = powered(g); const Gear *G = &GEAR[g];
    if (is(g, "tv")) { IR(3, 3, 40, 34, 0xc0c0c0); picture(g, (int)(x + 7 * s), (int)(y + 7 * s), (int)(32 * s), (int)(24 * s)); IR(15, 38, 16, 6, 0x808080); }
    else if (is(g, "cam")) { IR(4, 12, 28, 18, 0xc0c0c0); IR(32, 16, 9, 10, 0x000080); IR(9, 6, 12, 6, 0x808080); line2((Pt){x + 18 * s, y + 30 * s}, (Pt){x + 8 * s, y + 45 * s}, 0, 2); line2((Pt){x + 18 * s, y + 30 * s}, (Pt){x + 28 * s, y + 45 * s}, 0, 2); if (on) IO(9, 17, 2, 0xff0000); }
    else if (is(g, "spk")) { IR(11, 2, 24, 42, 0x808000); IO(23, 13, 6, 0x404040); IO(23, 31, 9, 0x404040); IO(23, 31, 3, 0xc0c0c0); }
    else if (is(g, "sub")) { IR(4, 4, 38, 38, 0x404040); IO(23, 23, 14, 0x808080); IO(23, 23, 5, 0xffff00); }
    else if (is(g, "mixer")) { IR(2, 6, 42, 36, 0x0000ff); for (int k = 0; k < 4; k++) { line2((Pt){x + (9 + k * 9) * s, y + 11 * s}, (Pt){x + (9 + k * 9) * s, y + 37 * s}, 0xffffff, 2); IR(5 + k * 9, 33 - R.fader[k + 1] * 2.2, 8, 5, 0xc0c0c0); } }
    else if (is(g, "switch")) { IR(1, 12, 44, 22, 0x00ffff); for (int k = 0; k < 12; k++) { int hit = 0; for (int o = 0; o < 4; o++) hit |= R.sel[o] == k + 1; IR(4 + k % 6 * 7, k < 6 ? 16 : 24, 5, 5, hit ? 0xff0000 : 0xffffff); } }
    else if (is(g, "amp")) { IR(1, 10, 44, 26, 0x808080); IR(12, 14, 22, 7, 0); IO(8, 27, 4, 0xc0c0c0); IO(38, 27, 4, 0xc0c0c0); if (on) IR(14, 16, 12, 3, 0x00ff00); }
    else if (is(g, "deck")) { IR(1, 14, 44, 18, 0x808080); IR(5, 18, 20, 5, 0); IR(30, 18, 11, 5, on ? 0x00ffff : 0); }
    else if (is(g, "xfmr")) { IR(6, 8, 34, 30, 0xffff00); for (int k = 0; k < 3; k++) { IO(17, 15 + k * 8, 4, 0xff0000); IO(29, 15 + k * 8, 4, 0xff0000); } }
    else if (is(g, "mic")) { IO(23, 13, 9, 0x808080); IR(19, 21, 8, 22, 0); }
    else if (*G->circuit) { IR(9, 2, 28, 42, 0xffffff); for (int k = 8; k < 30; k += 18) { IR(16, k, 3, 8, 0); IR(27, k, 3, 8, 0); } }
    else if (is(g, "strip")) { IR(1, 16, 44, 14, 0xffffff); for (int k = 0; k < 4; k++) IR(5 + k * 9, 19, 6, 7, 0x404040); IR(41, 20, 3, 6, on ? 0xff0000 : 0x808080); }
    else { IR(6, 12, 34, 22, 0x00ff00); line2((Pt){x + 12 * s, y + 23 * s}, (Pt){x + 32 * s, y + 23 * s}, 0, 2); line2((Pt){x + 26 * s, y + 18 * s}, (Pt){x + 33 * s, y + 23 * s}, 0, 2); line2((Pt){x + 26 * s, y + 28 * s}, (Pt){x + 33 * s, y + 23 * s}, 0, 2); }
}
static int ports(int g, int side, const char *list[24]) { int n = 0; for (int i = 0; i < R.nwire; i++) { Wire *w = &R.wire[i]; if ((side ? w->a : w->b) != g) continue; const char *p = side ? w->pa : w->pb; int k = 0; while (k < n && strcmp(list[k], p)) k++; if (k == n && n < 24) list[n++] = p; } return n; }
static int has_pic(int g) { return is(g, "tv") || is(g, "cam"); }
static Pt anchor(int g, int side, const char *port) {
    if (L->icons) return (Pt){OX + (NODE[g][0] + (side ? 106 : 50)) * SCALE, OY + (NODE[g][1] + 28) * SCALE};
    const char *l[24]; int n = ports(g, side, l), k = 0; while (k < n && strcmp(l[k], port)) k++;
    return (Pt){OX + (NODE[g][0] + (side ? 156 : 0)) * SCALE, OY + (NODE[g][1] + (has_pic(g) ? 78 : 24) + 7 + k * 14) * SCALE};
}
static void wiring(void) {
    double s = SCALE;
    for (int i = 0; i < R.nwire; i++) {
        Wire *w = &R.wire[i]; if (!w->on || !R.layer[w->kind]) continue;
        Pt a = anchor(w->a, 1, w->pa), b = anchor(w->b, 0, w->pb), p[26]; int hot = w->a == R.selected || w->b == R.selected || w->a == HOVER || w->b == HOVER, power = w->kind <= K_USB, fwd = b.x > a.x + 20 * s, n = 0; double lane = ((i * 5) % 11 - 5) * 3.2 * s;
        if (L->icons || !L->solid) {
            double m = fwd ? (power ? a.x + 26 * s : b.x - 26 * s) + lane : a.x + 26 * s + lane; p[n++] = a; p[n++] = (Pt){m, a.y};
            if (fwd) p[n++] = (Pt){m, b.y}; else { double y = (a.y + b.y) / 2, m2 = b.x - 22 * s + lane; p[n++] = (Pt){m, y}; p[n++] = (Pt){m2, y}; p[n++] = (Pt){m2, b.y}; } p[n++] = b;
        } else { double d = fmax(50 * s, fabs(b.x - a.x) * 0.45); for (int k = 0; k <= 24; k++) { double t = k / 24.0, q = 1 - t; p[n++] = (Pt){q * q * q * a.x + 3 * q * q * t * (a.x + d) + 3 * q * t * t * (b.x - d) + t * t * t * b.x, q * q * q * a.y + 3 * q * q * t * a.y + 3 * q * t * t * b.y + t * t * t * b.y}; } }
        path(p, n, 0, L->wire[w->kind], (hot ? 3.4 : 1.8) * fmax(0.7, fmin(1.4, s)), hot ? 1 : power ? 0.4f : 0.85f, w->kind == K_SPDIF ? 6 : 0, 3, 0);
        if (hot && powered(w->a)) path(p, n, 0, L->icons || L->rose ? 0 : 0xffffff, 1.5, 1, 3, 13, -T * 45);
    }
    for (int i = 0; i < NGEAR; i++) {
        double x = OX + NODE[i][0] * s, y = OY + NODE[i][1] * s; const char *l[24], *r[24]; int nl = ports(i, 0, l), nr = ports(i, 1, r), top = has_pic(i) && !L->icons ? 78 : 24, rows = nl > nr ? nl : nr, on = powered(i), hot = i == R.selected || i == HOVER; if (!rows) rows = 1;
        double W = 156 * s, H = (L->icons ? 78 : top + rows * 14 + 4) * s; HIT[NHIT].g = i; HIT[NHIT].n = 4; Pt q[4] = {{x, y}, {x + W, y}, {x + W, y + H}, {x, y + H}}; memcpy(HIT[NHIT].p, q, sizeof q); NHIT++;
        char name[40]; snprintf(name, sizeof name, "%s", GEAR[i].name);
        if (L->icons) { icon(i, x + (78 - 28) * s, y, 1.22 * s); int tw = (int)strlen(name) * 6 + 6; double cy = y + 58 * s + 7; fill((int)(x + W / 2) - tw / 2, (int)cy - 7, tw, 15, hot ? 0x000080 : 0xffffff, 1); centered(x + W / 2, cy, hot ? 0xffffff : 0, name); continue; }
        uint32_t c = L->solid ? L->ink : cat_color(GEAR[i].cat); int fit = (int)(W / 6) - 1; if (fit < 0) fit = 0; if ((int)strlen(name) > fit) name[fit < 39 ? fit : 39] = 0;
        fill((int)x, (int)y, (int)W, (int)H, L->node, 1); if (L->node_head != NONE) fill((int)x, (int)y, (int)W, (int)fmax(14, 19 * s), on ? L->node_head : 0x8b8a80, 1); else line2((Pt){x, y + fmax(14, 19 * s)}, (Pt){x + W, y + fmax(14, 19 * s)}, c, 1);
        path(q, 4, 1, hot ? (L->solid ? L->trim : 0xffffff) : L->solid ? L->node_head : c, hot ? 3 : 1, 1, 0, 0, 0); centered(x + W / 2, y + fmax(14, 19 * s) / 2 + 1, L->node_head != NONE ? L->node_ink : on ? c : L->trim, name);
        if (top == 78) picture(i, (int)(x + 42 * s), (int)(y + 21 * s), (int)(72 * s), (int)(54 * s));
        if (s > 0.8) { for (int k = 0; k < nl; k++) text(x + 5, y + (top + k * 14) * s + 1, L->ink, 0, "%s", l[k]); for (int k = 0; k < nr; k++) text(x + W - 5 - (double)strlen(r[k]) * 6, y + (top + k * 14) * s + 1, L->ink, 0, "%s", r[k]); }
    }
}

/* ---- frame ------------------------------------------------------------------------------------------------ */
void draw_scene(double dt) {
    static int key = -1, kw, kh; T += dt; NHIT = 0;
    if (key != R.view * 4 + R.venue || kw != CLIP_W || kh != CLIP_H) { key = R.view * 4 + R.venue; kw = CLIP_W; kh = CLIP_H; draw_fit(); }
    fill(0, 0, CLIP_W, CLIP_H, L->bg, 1);
    if (L->grid) { for (int x = (int)fmod(OX, 24); x < CLIP_W; x += 24) fill(x, 0, 1, CLIP_H, 0x1d4f9d, 1); for (int y = (int)fmod(OY, 24); y < CLIP_H; y += 24) fill(0, y, CLIP_W, 1, 0x1d4f9d, 1); }
    if (R.view == V_WIRING) wiring(); else room();
    if (R.rofl > 0) {
        int f = (int)(T * 12) % 2; const char *art[7] = {f ? " ROFL:ROFL:LOL:" : "         LOL:ROFL:ROFL", "         ______^____", f ? " L     __/        [] \\" : " O     __/        [] \\", "LOL===__              \\", f ? " L      \\______________]" : " O      \\______________]", "            I     I", "         --------------/"};
        double x = CLIP_W + 80 - (12 - R.rofl) / 12 * (CLIP_W + 420); for (int i = 0; i < 7; i++) if (x > -300 && x < CLIP_W - 180) text(x, 60 + i * 16 + sin(T * 3) * 8, L->ink, 1, "%s", art[i]);
    }
    if (R.quad > 0) fill(0, 0, CLIP_W, CLIP_H, 0x465aff, 0.16f);
    if (L->cross) {
        if (MX >= 0 && MX < CLIP_W) { fill(MX, 0, 1, CLIP_H, 0xffffff, 0.8f); fill(0, MY, CLIP_W, 1, 0xffffff, 0.8f); frame_rect(MX - 5, MY - 5, 11, 11, 0xffffff); }
        int y = CLIP_H - 40; fill(26, y - 38, 1, 38, 0xffffff, 1); fill(26, y, 38, 1, 0xffffff, 1); text(23, y - 54, 0xffffff, 0, "Y"); text(68, y - 7, 0xffffff, 0, "X"); text(30, y - 16, 0xffffff, 0, "W"); text(14, 8, 0xffffff, 0, "LAYER 0   ORTHO  SNAP   MODEL");
        for (int i = 0, n = 0; i < NKINDS; i++) if (R.layer[i]) { fill(14, 30 + n * 16, 10, 10, L->wire[i], 1); text(30, 28 + n * 16, L->wire[i], 0, "E-%s", KIND_LABEL[i]); n++; }
    }
    if (L->icons) {
        fill(0, 0, CLIP_W, 22, 0x000080, 1); fill(1, 1, 20, 20, 0xc0c0c0, 1); fill(5, 9, 12, 4, 0, 1); for (int k = 0; k < 2; k++) { fill(CLIP_W - 42 + k * 21, 1, 20, 20, 0xc0c0c0, 1); Pt p[3] = {{CLIP_W - 37 + k * 21, k ? 14 : 8}, {CLIP_W - 27 + k * 21, k ? 14 : 8}, {CLIP_W - 32 + k * 21, k ? 8 : 14}}; poly_a(p, 3, 0, 1); }
        centered(CLIP_W / 2.0, 11, 0xffffff, R.view == V_WIRING ? "Program Manager - [Demo Cousins]" : R.venue ? "ROOM.EXE - AIRPORT" : "ROOM.EXE - HOUSE"); fill(0, 0, 3, CLIP_H, 0x808080, 1); fill(CLIP_W - 3, 0, 3, CLIP_H, 0x808080, 1); fill(0, CLIP_H - 3, CLIP_W, 3, 0x808080, 1);
    }
    if (L->rose) { double x = CLIP_W - 74, y = 78; uint32_t c = 0x24509b; oval(x, y, 54, 54, NONE, c, 1.2, 1); for (int k = 0; k < 72; k++) { double a = k * M_PI / 36, n = k % 6 ? 4 : 9; line2((Pt){x + sin(a) * 54, y - cos(a) * 54}, (Pt){x + sin(a) * (54 - n), y - cos(a) * (54 - n)}, c, 1); } static const char *h[] = {"0", "9", "18", "27"}; for (int k = 0; k < 4; k++) centered(x + sin(k * M_PI / 2) * 36, y - cos(k * M_PI / 2) * 36, c, h[k]); centered(x, y - 6, 0xa3195b, "KJGG"); centered(x, y + 9, 0xa3195b, "49 L 32"); }
    if (L->glow) for (int y = 0; y < CLIP_H; y += 3) fill(0, y, CLIP_W, 1, 0, 0.22f);
}
