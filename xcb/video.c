/* A camera pointed at a screen reads that screen's last frame, so feedback is
 * not faked: it is just the loop. */
#include "video.h"
#include <math.h>
#include <string.h>

float PIC[NGEAR][VN];
static float agc[NGEAR];
static double T;
static unsigned noise = 7;
static float rnd1(void) { noise = noise * 1664525u + 1013904223u; return (float)noise / 4294967296.0f; }
static float clamp1(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
/* Bright parts crush and fold back a little, the way a hot CCD does. */
static float knee(float x) { return x > 0.86f ? 0.86f - (x - 0.86f) * 0.7f : x; }

static void blob(float *o, float cx, float cy, float rx, float ry, float r, float g, float b) {
    int x0 = (int)fmaxf(0, floorf(cx - rx)), x1 = (int)fminf(VW - 1, ceilf(cx + rx)), y0 = (int)fmaxf(0, floorf(cy - ry)), y1 = (int)fminf(VH - 1, ceilf(cy + ry));
    for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) {
        float dx = (x - cx) / rx, dy = (y - cy) / ry; if (dx * dx + dy * dy >= 1) continue;
        float k = 1.1f - 0.35f * dx, *p = o + (y * VW + x) * 3; p[0] = r * k; p[1] = g * k; p[2] = b * k;
    }
}
static void party(float *o, char who) { /* the dance floor as this camera sees it */
    float t = (float)T, pan = (float)(who % 5 - 2) * 0.05f, r0 = 0.5f + 0.5f * sinf(t * 1.7f), g0 = 0.5f + 0.5f * sinf(t * 1.7f + 2), b0 = 0.5f + 0.5f * sinf(t * 1.7f + 4), *p = o;
    for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++, p += 3) {
        float v = (float)y / VH, u = (float)x / VW, s = fmaxf(0, 1 - hypotf(u - 0.5f - 0.35f * sinf(t * 0.8f), (v - 0.8f) * 2.2f) * 2.6f); int fl = v > 0.62f;
        p[0] = (fl ? 0.30f : 0.10f) + s * r0 * 0.7f; p[1] = (fl ? 0.15f : 0.20f) + s * g0 * 0.7f; p[2] = (fl ? 0.10f : 0.22f) + s * b0 * 0.7f;
    }
    static const float men[3][3] = {{0.2f, 0.45f, 0.75f}, {0.6f, 0.45f, 0.2f}, {0.85f, 0.25f, 0.15f}}, girls[4][3] = {{0.95f, 0.35f, 0.5f}, {0.95f, 0.8f, 0.3f}, {0.4f, 0.8f, 0.7f}, {0.9f, 0.9f, 0.9f}}, widths[3] = {6, 4, 9};
    int n = R.cowgirls + 3;
    for (int k = 0; k < n; k++) {
        int girl = k >= 3, slot = (k * 5 + 2) % n; float x = (0.5f + ((float)slot - (float)(n - 1) / 2) / (float)(n > 5 ? n : 5) * 0.95f + pan) * VW + sinf(t * 2 + (float)k) * 2;
        float hop = girl ? fabsf(sinf(t * 5 + (float)k * 1.3f)) * 4 : fabsf(sinf(t * 2.5f + (float)k)) * 1.5f, w = girl ? 4.5f : widths[k], foot = VH * 0.92f - hop, arm = girl ? sinf(t * 5 + (float)k) * 6 : 2;
        const float *c = girl ? girls[k % 4] : men[k];
        blob(o, x - 2.2f, foot - 8, 2, 10, 0.12f, 0.16f, 0.35f); blob(o, x + 2.2f, foot - 8, 2, 10, 0.12f, 0.16f, 0.35f);
        blob(o, x, foot - 21, w, 10, c[0], c[1], c[2]);
        blob(o, x - w - 1, foot - 24 - arm, 1.6f, 6, c[0], c[1], c[2]); blob(o, x + w + 1, foot - 24 + arm, 1.6f, 6, c[0], c[1], c[2]);
        blob(o, x, foot - 37, 3.6f, 4.6f, 0.85f, 0.62f, 0.48f);
        if (girl) { blob(o, x, foot - 40, 8, 1.6f, 0.62f, 0.40f, 0.18f); blob(o, x, foot - 42, 3.8f, 3, 0.62f, 0.40f, 0.18f); }
        else if (k == 1) blob(o, x, foot - 40.5f, 3.4f, 2, 0.9f, 0.9f, 0.9f);
    }
}
static void tape(float *o) { /* color bars and a ball, with a tracking error rolling through */
    float t = (float)T, bx = 0.5f + 0.36f * sinf(t * 1.1f), by = 0.72f - 0.5f * fabsf(sinf(t * 2.3f));
    if (!R.play_vcr) { memset(o, 0, sizeof(float) * VN); return; }
    for (int y = 0; y < VH; y++) {
        float v = (float)y / VH; int track = fabsf(fmodf(v + t * 0.09f, 1) - 0.5f) < 0.025f, off = track ? (int)(rnd1() * 24) : 0;
        for (int x = 0; x < VW; x++, o += 3) {
            int k = 7 - ((x + off) % VW) * 7 / VW; float l = v < 0.8f ? 0.72f : 0.2f, r = k & 2 ? l : 0.04f, g = k & 4 ? l : 0.04f, b = k & 1 ? l : 0.04f, d = hypotf(((float)x / VW - bx) * 1.333f, v - by);
            if (d < 0.11f) { float h = 1 - d * 5; r = h + 0.2f; g = 0.45f * h; b = 0.1f; }
            if (track) { float z = rnd1() * 0.6f; r = r * 0.4f + z; g = g * 0.4f + z; b = b * 0.4f + z; }
            o[0] = r; o[1] = g; o[2] = b;
        }
    }
}
static float tri(float x, float n) { float m = fmodf(x, 2 * n); return m < n ? m : 2 * n - m; }
static void disc(float *o, int playing, int which) {
    float t = (float)T, lx = 0.14f + tri(t * 0.11f, 0.72f), ly = 0.12f + tri(t * 0.083f, 0.76f), ca = cosf(t * 0.4f), sa = sinf(t * 0.4f), z = 5 + 3 * sinf(t * 0.7f); int hue = (int)(t * 0.153f) + which;
    for (int y = 0; y < VH; y++) for (int x = 0; x < VW; x++, o += 3) {
        float u = (float)x / VW, v = (float)y / VH, r = 0, g = 0, b = 0;
        if (!playing) { /* the bouncing logo everybody waits for */
            float e = (u - lx) * (u - lx) / 0.0144f + (v - ly) * (v - ly) / 0.0064f;
            if (e < 1 && !(e > 0.35f && e < 0.55f)) { r = hue % 3 == 0 ? 1 : 0.2f; g = hue % 3 == 1 ? 1 : 0.35f; b = hue % 3 == 2 ? 1 : 0.3f; } else b = 0.05f;
        } else if (which) { /* rotozoomer */
            float a = (u - 0.5f) * 1.333f, c = v - 0.5f; int k = ((int)((a * ca - c * sa) * z + 50) + (int)((a * sa + c * ca) * z + 50)) & 1; r = k ? 0.95f : 0.1f; g = k ? 0.75f : 0.15f; b = k ? 0.2f : 0.45f;
        } else { /* plasma, on a plasma */
            float p = sinf(u * 9 + t) + sinf(v * 7 - t * 1.3f) + sinf((u + v) * 6 + t * 0.7f) + sinf(hypotf(u - 0.5f, v - 0.5f) * 16 - t * 2);
            r = 0.5f + 0.5f * sinf(p * 1.6f); g = 0.5f + 0.5f * sinf(p * 1.6f + 2.1f); b = 0.5f + 0.5f * sinf(p * 1.6f + 4.2f);
        }
        o[0] = r; o[1] = g; o[2] = b;
    }
}
static void shoot(int id) { /* one camera frame */
    Cam *c = &R.cam[id]; float *out = PIC[id], t = (float)T;
    if (c->aim == PARTY) party(out, GEAR[id].id[0]);
    else {
        const float *src = PIC[c->aim]; float a = (float)(c->rot * M_PI / 180), ca = cosf(a) / (float)c->zoom, sa = sinf(a) / (float)c->zoom, gain = (float)c->gain * agc[id] * (R.quad > 0 ? 4 : 1), sum = 0, *o = out;
        /* One lamp reflects off the glass and seeds the loop; one hand waves in front of it. */
        float lx = 0.33f * sinf(t * 0.53f), ly = 0.28f * cosf(t * 0.71f), mx = 0.2f * cosf(t * 0.37f), my = 0.2f * sinf(t * 0.91f), hr = 0.5f + 0.5f * sinf(t * 0.9f), hb = 0.5f + 0.5f * cosf(t * 0.6f);
        float lamp[3] = {0.1f + hr * 1.2f, 1.1f - hr * 0.8f, 0.1f + hb * 1.2f};
        for (int y = 0; y < VH; y++) { float v = ((float)y + 0.5f) / VH - 0.5f; for (int x = 0; x < VW; x++, o += 3) {
            float u = (((float)x + 0.5f) / VW - 0.5f) * 1.333f, su = (u * ca - v * sa) / 1.333f, sv = u * sa + v * ca, au = fabsf(su), av = fabsf(sv);
            if (au < 0.5f && av < 0.5f) {
                float fx = (su + 0.5f) * VW - 0.5f, fy = (sv + 0.5f) * VH - 0.5f; int x0 = fx < 0 ? 0 : (int)fx, y0 = fy < 0 ? 0 : (int)fy, x1 = x0 + 1 < VW ? x0 + 1 : x0, y1 = y0 + 1 < VH ? y0 + 1 : y0;
                float wx = fmaxf(0, fx - (float)x0), wy = fmaxf(0, fy - (float)y0), w[4] = {(1 - wx) * (1 - wy), wx * (1 - wy), (1 - wx) * wy, wx * wy}; const float *p = src + (y0 * VW + x0) * 3, *q = src + (y0 * VW + x1) * 3, *m = src + (y1 * VW + x0) * 3, *n = src + (y1 * VW + x1) * 3;
                float d = (su - lx) * (su - lx) + (sv - ly) * (sv - ly), glow = d < 0.012f ? (0.012f - d) * 45 : 0, e = (su - mx) * (su - mx) + (sv - my) * (sv - my), dark = e < 0.02f ? 1 - (0.02f - e) * 30 : 1;
                for (int i = 0; i < 3; i++) o[i] = knee((p[i] * w[0] + q[i] * w[1] + m[i] * w[2] + n[i] * w[3] - 0.014f) * gain) * dark + glow * lamp[i];
            } else if (au < 0.56f && av < 0.57f) o[0] = o[1] = o[2] = 0.05f;
            else { float w = 0.10f + 0.06f * (0.5f - v); o[0] = w * 1.2f; o[1] = w; o[2] = w * 0.8f; }
            sum += o[0] + o[1] + o[2];
        } }
        /* Automatic gain, like the real ones: hold the average picture level. */
        agc[id] = fmaxf(0.6f, fminf(1.5f, agc[id] * (1 + (0.36f - sum / VN) * 0.06f)));
    }
    float h = (float)(c->hue * M_PI / 180), ch = cosf(h), sh = sinf(h);
    for (float *o = out; o < out + VN; o += 3) {
        float r = o[0], g = o[1], b = o[2], y = 0.3f * r + 0.59f * g + 0.11f * b, z = (rnd1() - 0.5f) * 0.025f;
        if (!GEAR[id].color) { o[0] = o[1] = o[2] = clamp1(y * 1.06f - 0.02f + z); continue; }
        float cr = (r - y) * 1.3f, cb = (b - y) * 1.3f, X = cr * ch - cb * sh, Y = cr * sh + cb * ch;
        o[0] = clamp1(y + X + z); o[1] = clamp1(y - 0.51f * X - 0.19f * Y + z); o[2] = clamp1(y + Y + z);
    }
    if (id == gear_id("pelco") && fault_on("sync")) { /* no line lock: the picture rolls */
        static float copy[VN]; int k = (int)(T * 40) % VH; memcpy(copy, out, sizeof copy);
        for (int y = 0; y < VH; y++) memcpy(out + y * VW * 3, copy + (y + k) % VH * VW * 3, sizeof(float) * VW * 3);
        for (int i = (VH - k) % VH * VW * 3, e = i + VW * 15; i < e && i < VN; i++) out[i] = 0.02f;
    }
}
static void show(int id) { /* one screen frame */
    Signal s = screen_signal(id); float *o = PIC[id], t = (float)T;
    if (s.off) { for (int i = 0; i < VN; i++) o[i] *= 0.6f; return; }
    const float *src = s.src < 0 ? NULL : PIC[s.src]; int trin = id == gear_id("trin"), dim = trin && fault_on("term"), hum = fault_on("hum"), mag = trin && fault_on("magnet"), burn = id == gear_id("plas") && fault_on("burn"), i = 0;
    for (int y = 0; y < VH; y++) {
        float bar = hum && fmodf((float)y / VH + t * 0.13f, 1) < 0.3f ? 0.45f : 1; int tear = s.bad ? (int)(20 * sinf((float)y * 0.4f + t * 9)) + y * 3 + (int)fmodf(t * 300, VW) + VW : 0;
        for (int x = 0; x < VW; x++, i += 3) {
            float c[3] = {0.02f, 0.04f, 0.42f};
            if (src) { int p = s.bad ? ((y + (int)(t * 70)) % VH * VW + (x + tear) % VW) * 3 : i; memcpy(c, src + p, sizeof c); if (s.bad) { float z = rnd1() * 0.5f; c[0] = c[0] * 0.6f + z; c[1] *= 0.4f; c[2] = c[2] * 0.6f + z; } }
            if (dim) { float e = x > 6 && src ? src[i - 18] : 0; c[0] = c[0] * 0.42f + e * 0.12f; c[1] *= 0.42f; c[2] *= 0.42f; }
            if (mag) { float d = hypotf((float)x - 12, (float)y - 70) / 60; if (d < 1) { c[1] *= d; c[0] += 0.3f * (1 - d); c[2] += 0.35f * (1 - d); } }
            if (burn && ((y > 60 && y < 66) || (y > 72 && y < 78)) && x > 30 && x < 98) for (int k = 0; k < 3; k++) c[k] += 0.14f;
            for (int k = 0; k < 3; k++) o[i + k] = o[i + k] * 0.22f + clamp1(c[k] * bar) * 0.78f;
        }
    }
}
void video_step(double dt) {
    if (T == 0) for (int i = 0; i < NGEAR; i++) agc[i] = 1;
    T += dt; tape(PIC[gear_id("vcr")]); disc(PIC[gear_id("tosh")], R.play_tosh, 0); disc(PIC[gear_id("hcd")], R.play_hcd, 1);
    for (int i = 0; i < NGEAR; i++) if (is(i, "cam") && powered(i)) shoot(i);
    for (int i = 0; i < NGEAR; i++) if (is(i, "tv")) show(i);
}
