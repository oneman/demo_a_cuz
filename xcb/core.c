/* web/core.js, line for line, in C. tests/parity.sh holds the two together. */
#include "core.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

Rig R;
const char *KIND_LABEL[NKINDS] = {"120V", "12V AC", "24V AC", "5V USB", "video", "VGA", "audio", "S/PDIF", "speaker"};
const char *KIND_ID[NKINDS] = {"ac", "lv12", "lv24", "usb", "video", "vga", "audio", "spdif", "spk"};
const char *COWGIRLS[12] = {"Dusty", "Annie", "Belle", "June", "Jolene", "Calamity", "Rosie", "Sadie", "Cassidy", "Montana", "Cheyenne", "Dallas"};
static const char *AVR_IN[4][2] = {{"sat", "opt1"}, {"vcr", "a_vcr"}, {"dvd", "coax1"}, {"aux", "a_aux"}};
static const char *MODE_ID[4] = {"", "larry", "ryan", "carlton"};
#define EQ(a, b) (!strcmp(a, b))

/* ---- text ---------------------------------------------------------------- */
static void push(const char *s) {
    if (R.nline == MAXLINE) { for (int i = 0; i < 200; i++) free(R.line[i]); memmove(R.line, R.line + 200, (MAXLINE - 200) * sizeof *R.line); R.nline -= 200; }
    R.line[R.nline++] = strdup(s);
}
void say(const char *fmt, ...) { char b[1024]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); push(b); }
static void out(const char *fmt, ...) { if (R.quiet) return; char b[1024]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap); push(b); }
/* JavaScript's toFixed: exact halves round up, not to even. */
static const char *fix(double x, int d) {
    static char buf[8][32]; static int k; char *b = buf[k++ & 7]; double p = pow(10, d), a = fabs(x) * p;
    if (a - floor(a) == 0.5) a = floor(a) + 1, a /= p; else a = fabs(x);
    snprintf(b, 32, "%s%.*f", x < 0 ? "-" : "", d, a); return b;
}
static unsigned rnd(unsigned n) { R.seed = (R.seed * 1103515245u + 12345u) & 0x7fffffffu; return (R.seed >> 8) % n; }
static double num(const char *s, double lo, double hi, double def) {
    char *end; double n = strtod(s, &end); if (end == s || !isfinite(n)) return def;
    return n < lo ? lo : n > hi ? hi : n;
}

/* ---- lookups --------------------------------------------------------------- */
int is(int g, const char *cat) { return EQ(GEAR[g].cat, cat); }
int gear_id(const char *id) { for (int i = 0; i < NGEAR; i++) if (EQ(GEAR[i].id, id)) return i; return -1; }
int find_gear(const char *id) {
    if (!*id) return -1;
    int g = gear_id(id), hits = 0; if (g >= 0) return g;
    for (int i = 0; i < NGEAR; i++) if (!strncmp(GEAR[i].id, id, strlen(id))) { g = i; hits++; }
    return hits == 1 ? g : -1;
}
static int kind_id(const char *s) { for (int i = 0; i < NKINDS; i++) if (EQ(KIND_ID[i], s)) return i; return -1; }
static int mistake_id(const char *s) { for (int i = 0; i < NFAULT; i++) if (EQ(MISTAKES[i].id, s)) return i; return -1; }
int fault_on(const char *id) { return R.fault[mistake_id(id)]; }
static int digits(const char *s) { if (!*s) return 0; for (; *s; s++) if (!isdigit((unsigned char)*s)) return 0; return 1; }
static int in(const char *p, const char *list) { char k[16], l[256]; snprintf(k, sizeof k, " %s ", p); snprintf(l, sizeof l, " %s ", list); return strstr(l, k) != NULL; }
static int port_kind(const char *p) {
    if ((!strncmp(p, "in", 2) && digits(p + 2)) || (!strncmp(p, "out", 3) && p[3] >= 'A' && p[3] <= 'D' && !p[4]) || in(p, "vin vout mon dvr") || !strncmp(p, "v_", 2)) return K_VIDEO;
    if (EQ(p, "vga")) return K_VGA;
    if (!strncmp(p, "opt", 3) || !strncmp(p, "coax", 4)) return K_SPDIF;
    if (in(p, "fl fr sl sr bl br spk inl inr outl outr")) return K_SPK;
    if (in(p, "aout ain main rec line sub") || (!strncmp(p, "ch", 2) && isdigit((unsigned char)p[2]) && !p[3]) || !strncmp(p, "a_", 2)) return K_AUDIO;
    if (EQ(p, "24v") || (p[0] >= 'a' && p[0] <= 'h' && !p[1])) return K_LV24;
    if (EQ(p, "12v")) return K_LV12;
    if (EQ(p, "5v")) return K_USB;
    return K_AC;
}

/* ---- setup ----------------------------------------------------------------- */
static void set_venue(int v) {
    R.venue = v; R.job = R.fixjob = -1;
    for (int i = 0; i < NPEOPLE; i++) { Body *b = &R.body[i]; b->x = b->tx = PEOPLE[i].at[0] + VENUES[v].shift[0]; b->y = b->ty = PEOPLE[i].at[1] + VENUES[v].shift[1]; b->say_t = 0; *b->say = 0; }
}
static void factory(void) {
    R.nwire = COUNT(WIRES);
    for (int i = 0; i < R.nwire; i++) {
        Wire *w = &R.wire[i]; char a[32], b[32], *p;
        snprintf(a, sizeof a, "%s", WIRES[i].from); snprintf(b, sizeof b, "%s", WIRES[i].to);
        p = strchr(a, '.'); *p = 0; w->a = gear_id(a); snprintf(w->pa, sizeof w->pa, "%s", p + 1);
        p = strchr(b, '.'); *p = 0; w->b = gear_id(b); snprintf(w->pb, sizeof w->pb, "%s", p + 1);
        w->kind = WIRES[i].kind; w->on = 1;
    }
    for (int i = 0; i < NGEAR; i++) R.on[i] = 1;
    memset(R.trip, 0, sizeof R.trip);
    R.sel[0] = 1; R.sel[1] = 2; R.sel[2] = 4; R.sel[3] = 3;
    R.avr = "sat"; R.hcd_disc = 0; R.vol = 45; R.hvol = 25;
    memset(R.fader, 0, sizeof R.fader); R.fader[1] = 7;
    R.play_vcr = 1; R.play_tosh = R.play_hcd = 0;
}
static void reset(void) {
    set_venue(0); memset(R.fault, 0, sizeof R.fault); memset(R.grem, 0, sizeof R.grem); factory();
    for (int i = 0; i < NGEAR; i++) R.cam[i] = (Cam){PARTY, 1, 0, 1.06, GEAR[i].color ? 14 : 0};
    R.cowgirls = 3; R.drones = 2; rig_run("config cousins");
}
void rig_init(void) {
    memset(&R, 0, sizeof R); R.seed = 1998; R.labels = 1; R.crew = 1; R.selected = -1; R.mistakes = R.autofix = 1; R.oops_at = 9;
    for (int i = 0; i < NKINDS; i++) R.layer[i] = 1;
    reset();
}

/* ---- power ------------------------------------------------------------------ */
static Wire *feed(int g) { for (int i = 0; i < R.nwire; i++) if (R.wire[i].on && R.wire[i].b == g && R.wire[i].kind <= K_USB) return &R.wire[i]; return NULL; }
static int circuit_index(const char *id) { for (int i = 0; i < COUNT(CIRCUITS); i++) if (EQ(CIRCUITS[i].id, id)) return i; return -1; }
static int circuit_of(int g) {
    for (int n = 0; n < 8; n++) { if (*GEAR[g].circuit) return circuit_index(GEAR[g].circuit); Wire *w = feed(g); if (!w) return -1; g = w->a; }
    return -1;
}
int powered(int g) {
    if (!R.on[g]) return 0;
    if (is(g, "spk") || is(g, "mic")) return 1;
    for (int n = 0; n < 8; n++) { if (!R.on[g]) return 0; if (*GEAR[g].circuit) return !R.trip[circuit_index(GEAR[g].circuit)]; Wire *w = feed(g); if (!w) return 0; g = w->a; }
    return 0;
}
int load_watts(int c) {
    int w = c == 0 && fault_on("coffee") ? 1500 : 0;
    for (int i = 0; i < NGEAR; i++) if (GEAR[i].watts && powered(i) && circuit_of(i) == c) w += GEAR[i].watts;
    return w;
}
static void check_breakers(void) {
    for (int i = 0; i < COUNT(CIRCUITS); i++) if (!R.trip[i] && load_watts(i) > CIRCUITS[i].amps * 120) {
        say("*** CLUNK. Breaker %s tripped: %d W on a %d A circuit.", CIRCUITS[i].id, load_watts(i), CIRCUITS[i].amps); R.trip[i] = 1;
    }
}

/* ---- signals ----------------------------------------------------------------- */
static Wire *into(int g, const char *port, unsigned kinds) { for (int i = 0; i < R.nwire; i++) { Wire *w = &R.wire[i]; if (w->on && w->b == g && EQ(w->pb, port) && (kinds >> w->kind & 1)) return w; } return NULL; }
static Signal video_out(int g, const char *port, int depth);
static Signal video_in(int g, const char *port, int depth) {
    Wire *w = into(g, port, 1u << K_VIDEO | 1u << K_VGA);
    if (!w || depth > 12) return (Signal){.src = -1};
    Signal s = video_out(w->a, w->pa, depth + 1);
    memmove(s.path[1], s.path[0], sizeof s.path - sizeof s.path[0]); snprintf(s.path[0], 16, "%s.%s", GEAR[w->a].id, w->pa); if (s.n < 16) s.n++;
    if (EQ(port, "vga") && (w->kind != K_VGA || (fault_on("vga") && EQ(GEAR[g].id, "7dw")))) s.bad = 1;
    return s;
}
static Signal video_out(int g, const char *port, int depth) {
    const char *id = GEAR[g].id; char p[16]; Signal none = {.src = -1};
    if (!powered(g)) return none;
    if (is(g, "cam")) return (Signal){.src = g};
    if (EQ(id, "vcr")) { if (R.play_vcr) return (Signal){.src = g, .bad = fault_on("rca")}; return video_in(g, "vin", depth); }
    if (EQ(id, "tosh") || EQ(id, "hcd")) return (Signal){.src = g};
    if (is(g, "switch")) { int o = port[3] - 'A'; snprintf(p, sizeof p, "in%d", o >= 0 && o < 4 ? R.sel[o] : 0); return video_in(g, p, depth); }
    if (EQ(id, "avr")) { snprintf(p, sizeof p, "v_%s", R.avr); return video_in(g, p, depth); }
    if (is(g, "tv") || is(g, "conv")) return video_in(g, "vin", depth);
    return none;
}
Signal screen_signal(int g) {
    if (!powered(g)) return (Signal){.src = -1, .off = 1};
    return video_in(g, EQ(GEAR[g].id, "7dw") || EQ(GEAR[g].id, "q71") ? "vga" : "vin", 0);
}
static void heard(Heard *h, const char *name, int level) { if (h->n < 16) { h->name[h->n] = name; h->level[h->n++] = level; } }
static void audio_out(int g, const char *port, int level, int depth, Heard *h);
static void audio_in(int g, const char *port, int level, int depth, Heard *h) {
    Wire *w = into(g, port, 1u << K_AUDIO | 1u << K_SPDIF | 1u << K_SPK);
    if (w && depth < 12 && level > 0) audio_out(w->a, w->pa, level, depth + 1, h);
}
static void audio_out(int g, const char *port, int level, int depth, Heard *h) {
    const char *id = GEAR[g].id;
    if (EQ(id, "psw")) { audio_in(g, EQ(port, "outl") ? "inl" : "inr", level, depth, h); return; }
    if (!powered(g)) return;
    if (EQ(id, "vcr")) { if (R.play_vcr) heard(h, fault_on("rca") ? "60 Hz buzz" : "JVC tape", level); }
    else if (EQ(id, "tosh")) { if (R.play_tosh) heard(h, "Toshiba disc", level); }
    else if (EQ(id, "jvc")) heard(h, "camcorder mic", level);
    else if (EQ(id, "mic")) heard(h, "party mic", level);
    else if (EQ(id, "mixer")) { for (int c = 1; c <= 4; c++) { char p[16]; snprintf(p, sizeof p, "ch%d", c); audio_in(g, p, level * R.fader[c] / 10, depth, h); } }
    else if (EQ(id, "adc1") || EQ(id, "adc2")) audio_in(g, "ain", level, depth, h);
    else if (EQ(id, "avr")) { for (int i = 0; i < 4; i++) if (EQ(AVR_IN[i][0], R.avr)) audio_in(g, AVR_IN[i][1], level * R.vol / 98, depth, h); }
    else if (EQ(id, "hcd")) { int l = level * R.hvol / 50; if (R.hcd_disc) { if (R.play_hcd && l > 0) heard(h, "Sony disc", l); } else audio_in(g, "opt", l, depth, h); }
}
Heard hear(int g) {
    Heard h = {0}; if (!powered(g)) return h;
    audio_in(g, EQ(GEAR[g].id, "psw") ? "inl" : is(g, "sub") ? "line" : "spk", 100, 0, &h); return h;
}

/* ---- describing things --------------------------------------------------------- */
void wire_text(const Wire *w, char *o, int n) { snprintf(o, n, "%s: %s.%s > %s.%s", KIND_LABEL[w->kind], GEAR[w->a].id, w->pa, GEAR[w->b].id, w->pb); }
void screen_text(int g, char *o, int n) {
    Signal s = screen_signal(g); const char *id = GEAR[g].id;
    if (s.off) { snprintf(o, n, "%s: no power", id); return; }
    if (s.src < 0) { snprintf(o, n, "%s: no signal", id); return; }
    int k = snprintf(o, n, "%s: %s%s  [", id, GEAR[s.src].id, s.bad ? " (scrambled)" : "");
    for (int i = 0; i < s.n && k < n; i++) k += snprintf(o + k, n - k, "%s%s", i ? " < " : "", s.path[i]);
    if (k < n) snprintf(o + k, n - k, "]");
}
void hear_text(int g, char *o, int n) {
    Heard h = hear(g); int k = snprintf(o, n, "%s: %s", GEAR[g].id, h.n ? "" : "silent");
    for (int i = 0; i < h.n && k < n; i++) k += snprintf(o + k, n - k, "%s%s %d%%", i ? " + " : "", h.name[i], h.level[i]);
}

/* ---- mistakes --------------------------------------------------------------------- */
static void oops(int i) {
    const char *id = MISTAKES[i].id; int pelco = gear_id("pelco"), emer = gear_id("emer");
    if (R.fault[i]) return;
    R.fault[i] = 1; R.oops_count++; say("*** Carlton %s.", MISTAKES[i].did);
    if (EQ(id, "tripod")) R.cam[pelco].rot += 27;
    if (EQ(id, "remote")) R.sel[1] = 9 + (int)rnd(4);
    if (EQ(id, "tape")) R.play_vcr = 0;
    if (EQ(id, "crash")) R.on[emer] = 0;
    if (EQ(id, "howl")) R.fader[4] = 9;
    check_breakers();
}
static void repair(int i) {
    const char *id = MISTAKES[i].id; if (!R.fault[i]) return;
    R.fault[i] = 0; say("+++ Fixed: %s. %s", MISTAKES[i].title, MISTAKES[i].fix);
    if (EQ(id, "coffee")) memset(R.trip, 0, sizeof R.trip);
    if (EQ(id, "tripod")) R.cam[gear_id("pelco")].rot -= 27;
    if (EQ(id, "remote")) R.sel[1] = 2;
    if (EQ(id, "tape")) R.play_vcr = 1;
    if (EQ(id, "crash")) R.on[gear_id("emer")] = 1;
    if (EQ(id, "howl")) R.fader[4] = 0;
}
static int nth_cam(int n) { for (int i = 0; i < NGEAR; i++) if (is(i, "cam") && n-- == 0) return i; return -1; }
static void gremlin(void) {
    static const char *sw[] = {"trin", "emer", "plas", "7dw", "q71", "mixer", "sw", "avr", "rw12", "vcr"};
    int k = (int)rnd(NGREM); const char *id = GREMLINS[k].id; char d[160]; R.grem[k]++; R.oops_count++;
    if (EQ(id, "cable")) { Wire *w = &R.wire[rnd((unsigned)R.nwire)]; w->on = 0; wire_text(w, d, sizeof d); }
    else if (EQ(id, "switch")) { int g = gear_id(sw[rnd(10)]); R.on[g] = 0; snprintf(d, sizeof d, "%s", GEAR[g].name); }
    else if (EQ(id, "aim")) { int g = nth_cam((int)rnd(5)); R.cam[g].rot = (int)rnd(180) - 90; snprintf(d, sizeof d, "%s is at %d degrees", GEAR[g].id, (int)R.cam[g].rot); }
    else if (EQ(id, "button")) { int b = (int)rnd(4); R.sel[b] = 1 + (int)rnd(12); snprintf(d, sizeof d, "output %c is on input %d", 'A' + b, R.sel[b]); }
    else { R.vol = 98; snprintf(d, sizeof d, "Denon at 98"); }
    say("*** Carlton %s: %s.", GREMLINS[k].did, d);
}
static int fix_all(void) {
    int n = 0, g = 0;
    for (int i = 0; i < NFAULT; i++) if (R.fault[i]) { repair(i); n++; }
    for (int i = 0; i < NGREM; i++) g += R.grem[i];
    if (g) { memset(R.grem, 0, sizeof R.grem); factory(); n += g; say("+++ Put back %d loose cables, switches and knobs.", g); }
    memset(R.trip, 0, sizeof R.trip); return n;
}

/* ---- people ----------------------------------------------------------------------- */
static void speak(int p, const char *s) { snprintf(R.body[p].say, sizeof R.body[p].say, "%s", s); R.body[p].say_t = 5; }
static void quip(int p) { int n = 0; while (PEOPLE[p].says[n]) n++; speak(p, PEOPLE[p].says[rnd((unsigned)n)]); }
static int walk(Body *b, double dt, double speed) {
    double dx = b->tx - b->x, dy = b->ty - b->y, d = hypot(dx, dy); if (d < 1) return 1;
    double s = fmin(1, speed * dt / d); b->x += dx * s; b->y += dy * s; return 0;
}
void rig_tick(double dt) {
    enum { RYAN, LARRY, CARLTON }; const float *sh = VENUES[R.venue].shift; int wild = R.mode == M_CARLTON;
    R.time += dt;
    for (int i = 0; i < NPEOPLE; i++) if (R.body[i].say_t > 0) R.body[i].say_t -= dt;
    R.rofl = fmax(0, R.rofl - dt); R.quad = fmax(0, R.quad - dt);
    if (fmod(R.time, 23) < dt) quip(LARRY);
    if (R.mode == M_RYAN && R.jam_at > 0 && R.time > R.jam_at) rig_run("jam");
    if (R.mistakes) {
        if (R.job < 0 && R.time > R.oops_at) {
            int list[NFAULT], n = 0; for (int i = 0; i < NFAULT; i++) if (!R.fault[i]) list[n++] = i;
            if (wild && (!n || rnd(3) == 0)) { gremlin(); R.oops_at = R.time + 3; }
            else if (n) { R.job = list[rnd((unsigned)n)]; R.body[CARLTON].tx = MISTAKES[R.job].at[0] + sh[0]; R.body[CARLTON].ty = MISTAKES[R.job].at[1] + sh[1]; }
        }
        if (R.job >= 0 && walk(&R.body[CARLTON], dt, wild ? 130 : 45)) { oops(R.job); R.job = -1; quip(CARLTON); R.oops_at = R.time + (wild ? 3 : 18); }
    }
    if (R.autofix && !wild) {
        int f = -1; for (int i = 0; i < NFAULT && f < 0; i++) if (R.fault[i]) f = i;
        Body *b = &R.body[RYAN];
        if (R.fixjob < 0 && f >= 0) { if (R.fix_at == 0) R.fix_at = R.time + 9; else if (R.time > R.fix_at) { R.fixjob = f; b->tx = MISTAKES[f].at[0] + sh[0] + 14; b->ty = MISTAKES[f].at[1] + sh[1] + 10; } }
        if (R.fixjob >= 0) { if (walk(b, dt, 60)) { repair(R.fixjob); R.fixjob = -1; R.fix_at = 0; quip(RYAN); b->tx = PEOPLE[RYAN].at[0] + sh[0]; b->ty = PEOPLE[RYAN].at[1] + sh[1]; } }
        else walk(b, dt, 60);
    }
}

/* ---- checklist ---------------------------------------------------------------------- */
static int verify(const char *rule) { /* 1 good, 0 not yet, -1 nothing to measure */
    char verb[16] = "", a[16] = "", b[16] = ""; if (!*rule) return -1;
    sscanf(rule, "%15s %15s %15s", verb, a, b);
    if (EQ(verb, "wired")) { for (int i = 0; i < R.nwire; i++) { Wire *w = &R.wire[i]; if (!w->on && EQ(KIND_ID[w->kind], a) && (!*b || EQ(GEAR[w->a].id, b) || EQ(GEAR[w->b].id, b))) return 0; } return 1; }
    if (EQ(verb, "off")) { for (int i = 0; i < 5; i++) if (R.fader[i]) return 0; return R.vol == 0; }
    if (EQ(verb, "power")) return powered(gear_id(a));
    if (EQ(verb, "load")) { for (int i = 0; i < COUNT(CIRCUITS); i++) { int w = load_watts(i); if (R.trip[i] || w <= 0 || w > CIRCUITS[i].amps * 120) return 0; } return 1; }
    if (EQ(verb, "signal")) { for (int i = 0; i < NGEAR; i++) if (is(i, "tv") && (EQ(a, "all") || EQ(a, GEAR[i].id))) { Signal s = screen_signal(i); if (s.src < 0 || s.bad) return 0; } return 1; }
    if (EQ(verb, "hear")) { for (int i = 0; i < NGEAR; i++) if ((is(i, "spk") || is(i, "sub")) && (EQ(a, "all") || EQ(a, GEAR[i].id)) && !hear(i).n) return 0; return 1; }
    if (EQ(verb, "clean")) {
        for (int i = 0; i < NFAULT; i++) if (R.fault[i]) return 0;
        for (int i = 0; i < COUNT(CIRCUITS); i++) if (R.trip[i]) return 0;
        for (int i = 0; i < R.nwire; i++) if (!R.wire[i].on) return 0;
        return 1;
    }
    return 0;
}
int step_state(int i) { if (!R.done[i]) return 0; return verify(STEPS[i].verify) == 0 && strncmp(STEPS[i].verify, "off", 3) ? 2 : 1; }
int step_minutes(int i) { return STEPS[i].split ? (STEPS[i].min + R.crew - 1) / R.crew : STEPS[i].min; }
int next_step(void) { for (int i = 0; i < NSTEP; i++) if (!R.done[i]) return i; return -1; }
int minutes_left(void) { int t = 0; for (int i = 0; i < NSTEP; i++) if (!R.done[i]) t += step_minutes(i); return t; }
int minutes_total(void) { int t = 0; for (int i = 0; i < NSTEP; i++) t += step_minutes(i); return t; }

/* ---- check --------------------------------------------------------------------------- */
static int nbad, nwarn, ninfo;
static void finding(const char *level, const char *fmt, ...) {
    char b[600]; va_list ap; va_start(ap, fmt); vsnprintf(b, sizeof b, fmt, ap); va_end(ap);
    if (EQ(level, "BAD")) nbad++; else if (EQ(level, "WARN")) nwarn++; else ninfo++;
    if (R.mode == M_RYAN) { if (EQ(level, "BAD")) out("BAD  %s", b); } else out("%-4s %s", level, b);
}
static void check(void) {
    char t[200]; nbad = nwarn = ninfo = 0;
    for (int i = 0; i < COUNT(CIRCUITS); i++) {
        int w = load_watts(i), a = CIRCUITS[i].amps;
        if (R.trip[i]) finding("BAD", "Breaker %s is tripped.", CIRCUITS[i].id);
        else if (w > a * 96) finding("WARN", "Circuit %s could reach %d W. Over %d W is too much to run for hours on a %d A breaker, though music averages far less.", CIRCUITS[i].id, w, a * 96, a);
    }
    for (int i = 0; i < NFAULT; i++) if (R.fault[i]) finding("BAD", "%s. %s", MISTAKES[i].title, MISTAKES[i].fix);
    for (int i = 0; i < R.nwire; i++) {
        Wire *w = &R.wire[i]; if (!w->on) continue; const Gear *b = &GEAR[w->b];
        if (w->kind != port_kind(w->pb) && !(w->kind == K_AC && EQ(w->pb, "dc"))) { wire_text(w, t, sizeof t); finding("BAD", "%s is the wrong kind of jack.", t); }
        if (w->kind == K_LV24 && EQ(b->volts, "11dc")) finding("BAD", "%s needs 11 V DC. 24 V A/C will kill it.", b->name);
        if (w->kind == K_LV24 && EQ(b->volts, "24ac?")) finding("WARN", "%s: read the label before trusting it on 24 V A/C.", b->name);
    }
    for (int i = 0; i < R.nwire; i++) {
        Wire *w = &R.wire[i]; if (!w->on || w->kind != K_VIDEO) continue;
        for (int j = 0; j < i; j++) { Wire *v = &R.wire[j]; if (v->on && v->kind == K_VIDEO && v->a == w->a && EQ(v->pa, w->pa)) { finding("WARN", "%s.%s feeds two inputs. Use a distribution amp.", GEAR[w->a].id, w->pa); break; } }
    }
    int hot = 0, k = 0; char list[64] = "";
    for (int c = 1; c <= 4; c++) { Heard h = {0}; char p[16]; snprintf(p, sizeof p, "ch%d", c); audio_in(gear_id("mixer"), p, R.fader[c] * 10, 0, &h); if (h.n) k += snprintf(list + k, sizeof list - (size_t)k, "%s%d", hot++ ? " and " : "", c); }
    if (hot > 1) finding("WARN", "Mixer channels %s are both up. You can only hear one thing at a time.", list);
    for (int i = 0; i < NGEAR; i++) {
        if (is(i, "tv")) { Signal s = screen_signal(i); if (s.off) finding("INFO", "%s has no power.", GEAR[i].name); else if (s.src < 0) finding("INFO", "%s has no picture.", GEAR[i].name); }
        if (GEAR[i].ohms == 0 && into(i, "spk", 1u << K_SPK)) finding("INFO", "%s: impedance unknown. Meter it first.", GEAR[i].name);
        if (EQ(GEAR[i].src, "add")) finding("INFO", "%s still has to be bought.", GEAR[i].name);
    }
    if (R.mode == M_RYAN) out(nbad ? "Eh. Fix that one." : "Looks rad. Ship it.");
    else out("%d bad, %d warnings, %d notes", nbad, nwarn, ninfo);
}

/* ---- console ----------------------------------------------------------------------------- */
static void script(const char *const *run) { R.quiet++; for (; *run; run++) rig_run(*run); R.quiet--; }
static void list(const char *what) {
    char t[400];
    if (!*what || EQ(what, "gear")) { for (int i = 0; i < NGEAR; i++) out("%-8s%s %-26s %s", GEAR[i].id, powered(i) ? " " : "-", GEAR[i].model, GEAR[i].name); }
    else if (EQ(what, "wires")) { for (int i = 0; i < R.nwire; i++) { wire_text(&R.wire[i], t, sizeof t); out("%3d %s %s", i + 1, R.wire[i].on ? " " : "-", t); } }
    else if (EQ(what, "cams") || EQ(what, "cameras")) { for (int i = 0; i < NGEAR; i++) if (is(i, "cam")) out("%-8s aim %-6s zoom %s rot %s", GEAR[i].id, R.cam[i].aim == PARTY ? "party" : GEAR[R.cam[i].aim].id, fix(R.cam[i].zoom, 2), fix(R.cam[i].rot, 0)); }
    else if (EQ(what, "screens")) { for (int i = 0; i < NGEAR; i++) if (is(i, "tv")) { screen_text(i, t, sizeof t); out("%s", t); } }
    else if (EQ(what, "speakers")) rig_run("hear");
    else if (EQ(what, "people")) { for (int i = 0; i < NPEOPLE; i++) out("%-8s %d, %s", PEOPLE[i].name, PEOPLE[i].age, PEOPLE[i].build); for (int i = 0; i < R.cowgirls; i++) out("%-8s cowgirl", COWGIRLS[i]); }
    else if (EQ(what, "mistakes")) { for (int i = 0; i < NFAULT; i++) out("%-9s%s %s", MISTAKES[i].id, R.fault[i] ? "*" : " ", MISTAKES[i].title); }
    else if (EQ(what, "configs")) { for (int i = 0; i < COUNT(CONFIGS); i++) out("%-9s %s", CONFIGS[i].id, CONFIGS[i].about); }
    else if (EQ(what, "looks")) { for (int i = 0; i < NLOOK; i++) out("%-10s %s", LOOKS[i].id, LOOKS[i].about); }
    else if (EQ(what, "venues")) { for (int i = 0; i < COUNT(VENUES); i++) out("%-8s %s", VENUES[i].id, VENUES[i].name); }
    else if (EQ(what, "ideas") || EQ(what, "parts")) { for (int i = 0; i < COUNT(IDEAS); i++) out("%s: %s", IDEAS[i].part, IDEAS[i].why); }
    else out("list gear|wires|cams|screens|speakers|people|mistakes|configs|looks|venues|ideas");
}
static int onoff(const char *s, int was) { return EQ(s, "on") ? 1 : EQ(s, "off") ? 0 : !was; }
static void lower(char *d, const char *s, int n) { int i = 0; for (; s[i] && i < n - 1; i++) d[i] = (char)tolower((unsigned char)s[i]); d[i] = 0; }
void rig_exec(const char *line) { say("]%s", line); rig_run(line); }

void rig_run(const char *line) {
    char buf[256], *tok[32] = {0}, cmd[64] = "", lo[64] = "", lob[64] = "", t[600]; int n = 0;
    snprintf(buf, sizeof buf, "%s", line);
    for (char *p = strtok(buf, " \t\r\n"); p && n < 32; p = strtok(NULL, " \t\r\n")) tok[n++] = p;
    if (!n) return;
    const char *a = n > 1 ? tok[1] : "", *b = n > 2 ? tok[2] : "";
    lower(cmd, tok[0], sizeof cmd); lower(lo, a, sizeof lo); lower(lob, b, sizeof lob);
    int g = find_gear(lo); const Gear *G = g >= 0 ? &GEAR[g] : NULL;
#define C(s) EQ(cmd, s)
#define NOGEAR out("No gear called \"%s\". Try: list gear", a)
    if (C("help")) {
        out("LOOK AROUND  list [gear|wires|cams|screens|speakers|people|mistakes|configs|looks|venues|ideas]   info ID   trace SCREEN   hear   power   check");
        out("VIDEO        route A-D 1-12   aim CAM SCREEN|party   zoom CAM 1.1   rot CAM 30   gain CAM 1.1   hue CAM 20");
        out("AUDIO        fader 1-4 0-10   vol 0-98   hvol 0-50   avr sat|vcr|dvd|aux   hcd disc|opt   play|stop vcr|tosh|hcd   sound");
        out("PATCHING     plug KIND|all [ID]   unplug KIND|ID|all   patch FROM.JACK TO.JACK   on|off ID|all   reset");
        out("PEOPLE       cowgirls N   drones N   say WHO WORDS   mistakes on|off   oops [NAME]   fix [NAME]   autofix on|off");
        out("MODES        mode larry|ryan|carlton   checklist   next   skip   crew N   jam");
        out("SCREEN       look NAME   view room|plan|wiring   venue house|airport   config NAME   layer KIND on|off   labels   clear   quit");
    } else if (C("list")) list(lo);
    else if (C("info")) {
        if (!G) { NOGEAR; return; }
        out("%s  (%s%s%s)", G->name, G->maker, *G->maker ? " " : "", G->model);
        out("  %g x %g x %g in, %d W, %s", G->w, G->d, G->h, G->watts, powered(g) ? "powered" : "not powered");
        out("  Controls: %s", G->controls); out("  %s", G->note);
        for (int i = 0; i < R.nwire; i++) if (R.wire[i].a == g || R.wire[i].b == g) { wire_text(&R.wire[i], t, sizeof t); out("  %s%s", R.wire[i].on ? "" : "(unplugged) ", t); }
        R.selected = g;
    } else if (C("select")) R.selected = g;
    else if (C("trace")) { if (!G || !is(g, "tv")) { out("Trace which screen? trin, emer, plas, 7dw or q71"); return; } screen_text(g, t, sizeof t); out("%s", t); }
    else if (C("hear")) { for (int i = 0; i < NGEAR; i++) if (is(i, "spk") || is(i, "sub")) { hear_text(i, t, sizeof t); out("%s", t); } }
    else if (C("power")) { for (int i = 0; i < COUNT(CIRCUITS); i++) { int w = load_watts(i); out("Circuit %s (%s): %d W, %s A of %d A%s", CIRCUITS[i].id, CIRCUITS[i].what, w, fix(w / 120.0, 1), CIRCUITS[i].amps, R.trip[i] ? "  TRIPPED" : ""); } }
    else if (C("check")) check();
    else if (C("route")) {
        int o = toupper((unsigned char)*a) - 'A', k = (int)num(b, 1, 12, 0);
        if (strlen(a) != 1 || o < 0 || o > 3 || !k) { out("route A-D 1-12"); return; }
        R.sel[o] = k; snprintf(t, sizeof t, "in%d", k); Wire *w = into(gear_id("sw"), t, 1u << K_VIDEO);
        out("Output %c is on input %d: %s", 'A' + o, k, w ? GEAR[w->a].name : "nothing plugged in");
    } else if (C("aim") || C("zoom") || C("rot") || C("gain") || C("hue")) {
        if (!G || !is(g, "cam")) { int k = 0; *t = 0; for (int i = 0; i < NGEAR; i++) if (is(i, "cam")) k += snprintf(t + k, sizeof t - (size_t)k, "%s%s", k ? ", " : "", GEAR[i].id); out("Which camera? %s", t); return; }
        Cam *c = &R.cam[g]; int wide = R.mode == M_RYAN;
        if (C("aim")) {
            int s = find_gear(lob); if (!EQ(b, "party") && (s < 0 || !is(s, "tv"))) { out("Aim at a screen or at party"); return; }
            c->aim = EQ(b, "party") ? PARTY : s; out("%s is looking at %s", G->name, c->aim == PARTY ? "party" : GEAR[s].id); return;
        }
        if (C("zoom")) c->zoom = num(b, 0.3, wide ? 8 : 4, c->zoom);
        if (C("rot")) c->rot = num(b, -360, 360, c->rot);
        if (C("gain")) c->gain = num(b, 0, wide ? 3 : 1.6, c->gain);
        if (C("hue")) c->hue = num(b, -180, 180, c->hue);
        out("%s: zoom %s, rot %s, gain %s, hue %s", G->name, fix(c->zoom, 2), fix(c->rot, 0), fix(c->gain, 2), fix(c->hue, 0));
    } else if (C("fader")) { int k = (int)num(a, 1, 4, 0); if (!k) { out("fader 1-4 0-10"); return; } R.fader[k] = (int)num(b, 0, 10, 0); out("Fader %d at %d", k, R.fader[k]); }
    else if (C("vol")) { R.vol = (int)num(a, 0, 98, R.vol); out("Denon volume %d", R.vol); }
    else if (C("hvol")) { R.hvol = (int)num(a, 0, 50, R.hvol); out("Sony volume %d", R.hvol); }
    else if (C("avr")) { for (int i = 0; i < 4; i++) if (EQ(AVR_IN[i][0], lo)) { R.avr = AVR_IN[i][0]; out("Denon input: %s", lo); return; } out("avr sat|vcr|dvd|aux"); }
    else if (C("hcd")) { if (!EQ(lo, "disc") && !EQ(lo, "opt")) { out("hcd disc|opt"); return; } R.hcd_disc = EQ(lo, "disc"); out("Sony function: %s", lo); }
    else if (C("play") || C("stop")) {
        int *p = EQ(lo, "vcr") ? &R.play_vcr : EQ(lo, "tosh") ? &R.play_tosh : EQ(lo, "hcd") ? &R.play_hcd : NULL;
        if (!p) { out("%s vcr|tosh|hcd", cmd); return; } *p = C("play"); out("%s: %s", G->name, cmd);
    } else if (C("on") || C("off")) {
        int v = C("on");
        if (EQ(lo, "all")) { for (int i = 0; i < NGEAR; i++) if (!is(i, "wall") && !is(i, "spk")) R.on[i] = v; out("Every switch %s", cmd); return; }
        if (EQ(lo, "speakers")) { for (int i = 0; i < NGEAR; i++) if (is(i, "spk")) R.on[i] = v; out("Speakers %s", cmd); return; }
        if (!G) { NOGEAR; return; }
        R.on[g] = v; check_breakers(); out("%s %s", G->name, cmd);
    } else if (C("plug") || C("unplug")) {
        int v = C("plug"), k = 0, kind = kind_id(lo), only = find_gear(lob);
        if (!*a || (!EQ(lo, "all") && kind < 0 && !G)) { int q = 0; for (int i = 0; i < NKINDS; i++) q += snprintf(t + q, sizeof t - (size_t)q, "%s%s", i ? " " : "", KIND_ID[i]); out("%s KIND|ID|all   kinds: %s", cmd, t); return; }
        for (int i = 0; i < R.nwire; i++) { Wire *w = &R.wire[i]; if ((EQ(lo, "all") || w->kind == kind || (kind < 0 && (w->a == g || w->b == g))) && (!*b || w->a == only || w->b == only) && w->on != v) { w->on = v; k++; } }
        check_breakers(); out("%d cable%s %s", k, k == 1 ? "" : "s", v ? "plugged in" : "pulled");
    } else if (C("patch")) {
        char ga[64], gb[64]; snprintf(ga, sizeof ga, "%s", a); snprintf(gb, sizeof gb, "%s", b); char *pa = strchr(ga, '.'), *pb = strchr(gb, '.');
        if (pa) *pa++ = 0;
        if (pb) *pb++ = 0;
        lower(ga, ga, sizeof ga); lower(gb, gb, sizeof gb); int A = find_gear(ga), B = find_gear(gb);
        if (A < 0 || B < 0 || !pa || !*pa || !pb || !*pb || strlen(pa) > 7 || strlen(pb) > 7) { out("patch FROM.JACK TO.JACK   for example: patch pelco.vout plas.vin"); return; }
        int ka = port_kind(pa), kb = port_kind(pb);
        for (int i = 0; i < R.nwire; i++) if (R.wire[i].on && R.wire[i].b == B && EQ(R.wire[i].pb, pb)) { R.wire[i].on = 0; wire_text(&R.wire[i], t, sizeof t); out("Pulled %s", t); }
        if (R.nwire > 180) { out("Out of cable."); return; }
        Wire *w = &R.wire[R.nwire++]; w->kind = ka; w->a = A; w->b = B; w->on = 1; snprintf(w->pa, 8, "%s", pa); snprintf(w->pb, 8, "%s", pb);
        wire_text(w, t, sizeof t); out("Patched %s", t);
        if (ka != kb && R.mode != M_RYAN) out("WARNING: that is %s into a %s jack.", KIND_LABEL[ka], KIND_LABEL[kb]);
    } else if (C("mistakes")) { R.mistakes = onoff(lo, R.mistakes); R.job = -1; if (!R.mistakes) fix_all(); R.oops_at = R.time + 6; out("Mistakes %s", R.mistakes ? "on. Watch Carlton." : "off. Carlton is getting snacks."); }
    else if (C("autofix")) { R.autofix = onoff(lo, R.autofix); R.fixjob = -1; R.fix_at = 0; out("Ryan %s", R.autofix ? "fixes things" : "leaves it broken"); }
    else if (C("oops")) { int i = mistake_id(lo); if (*a && i < 0) { out("No such mistake. Try: list mistakes"); return; } if (i < 0) i = (int)rnd(NFAULT); oops(i); }
    else if (C("fix")) { int i = mistake_id(lo); if (i >= 0) { repair(i); return; } int k = fix_all(); if (k) out("%d fixed.", k); else out("Nothing is broken."); }
    else if (C("cowgirls")) {
        R.cowgirls = (int)num(a, 0, 12, fmin(12, R.cowgirls + 1)); if (!R.cowgirls) { out("The dance floor is empty."); return; }
        int k = 0; for (int i = 0; i < R.cowgirls; i++) k += snprintf(t + k, sizeof t - (size_t)k, "%s%s", i ? ", " : "", COWGIRLS[i]);
        out("%d cowgirl%s on the floor: %s", R.cowgirls, R.cowgirls == 1 ? "" : "s", t);
    } else if (C("drones") || C("drone")) { R.drones = (int)num(a, 0, 8, fmin(8, R.drones + 1)); out("%d quadrotors up", R.drones); if (R.venue == 1 && R.drones) out("Larry: indoors only, doors shut. This is an airport."); }
    else if (C("rofl")) {
        R.rofl = 12; if (R.drones < 4) R.drones = 4;
        static const char *art[] = {"  ROFL:ROFL:LOL:ROFL:ROFL", "          ____^____", " L     __/      [] \\", "LOL===__            \\", " L      \\____________]", "           I     I", "         ------------/"};
        for (int i = 0; i < 7; i++) out("%s", art[i]);
    } else if (C("quad")) { R.quad = 30; out("QUAD DAMAGE. Camera gain x4 for 30 seconds."); }
    else if (C("god")) out("Carlton already thinks he is.");
    else if (C("noclip")) out("Do not walk through the plasma.");
    else if (C("say")) {
        for (int i = 0; i < NPEOPLE; i++) if (EQ(PEOPLE[i].id, lo)) { int k = 0; *t = 0; for (int j = 2; j < n; j++) k += snprintf(t + k, sizeof t - (size_t)k, "%s%s", j > 2 ? " " : "", tok[j]); speak(i, t); out("%s: %s", PEOPLE[i].name, t); return; }
        out("say ryan|larry|carlton WORDS");
    } else if (C("config")) {
        for (int i = 0; i < COUNT(CONFIGS); i++) if (EQ(CONFIGS[i].id, lo)) { script(CONFIGS[i].run); out("%s: %s", CONFIGS[i].id, CONFIGS[i].about); return; }
        int k = 0; for (int i = 0; i < COUNT(CONFIGS); i++) k += snprintf(t + k, sizeof t - (size_t)k, "%s%s", i ? "|" : "", CONFIGS[i].id); out("config %s", t);
    } else if (C("mode")) {
        static const char *off[] = {"fix all", "factory", "config cousins", "autofix on", "mistakes on", 0};
        if (EQ(lo, "off") || EQ(lo, "party")) { R.mode = M_PARTY; R.jam_at = 0; script(off); out("Party mode. Carlton breaks it, Ryan fixes it."); return; }
        for (int i = 0; i < COUNT(MODES); i++) if (EQ(MODES[i].id, lo)) {
            for (int m = 1; m < 4; m++) if (EQ(MODE_ID[m], lo)) R.mode = m;
            R.jam_at = 0; R.oops_count = 0; script(MODES[i].run); out("%c%s mode: %s", toupper((unsigned char)*lo), lo + 1, MODES[i].about); return;
        }
        out("mode larry|ryan|carlton|off");
    } else if (C("cold")) {
        for (int i = 0; i < R.nwire; i++) R.wire[i].on = 0;
        for (int i = 0; i < NGEAR; i++) R.on[i] = is(i, "wall") || is(i, "spk");
        R.play_vcr = R.play_tosh = R.play_hcd = R.vol = R.hvol = 0; memset(R.fader, 0, sizeof R.fader); memset(R.done, 0, sizeof R.done); out("Cold and dark. Everything is unplugged.");
    } else if (C("factory")) { factory(); out("Every cable back where the wiring list says."); }
    else if (C("reset")) { R.mode = M_PARTY; R.jam_at = 0; R.mistakes = R.autofix = 1; reset(); out("Back to the start."); }
    else if (C("jam")) {
        static const char *tv[] = {"trin", "emer", "plas", "q71"};
        for (int i = 0; i < 4; i++) R.sel[i] = 1 + (int)rnd(5);
        for (int i = 0; i < NGEAR; i++) if (is(i, "cam")) { Cam *c = &R.cam[i]; c->aim = gear_id(tv[rnd(4)]); c->rot = (int)rnd(120) - 60; c->zoom = 0.9 + rnd(35) / 100.0; c->hue = GEAR[i].color ? (int)rnd(50) - 25 : 0; }
        if (R.mode == M_RYAN) R.jam_at = R.time + 15;
        out("Jam: A%d B%d C%d D%d", R.sel[0], R.sel[1], R.sel[2], R.sel[3]);
    } else if (C("crew")) { R.crew = (int)num(a, 1, 6, R.crew); int m = minutes_total(); out("Crew of %d: %d h %02d min start to finish", R.crew, m / 60, m % 60); }
    else if (C("checklist")) {
        for (int i = 0; i < NSTEP; i++) out("%2d [%c] %2d min  %s", i + 1, " x!"[step_state(i)], step_minutes(i), STEPS[i].what);
        int l = minutes_left(), m = minutes_total(); out("%d h %02d min left of %d h %02d min, crew of %d", l / 60, l % 60, m / 60, m % 60, R.crew);
    } else if (C("next") || C("skip")) {
        int i = next_step(); if (i < 0) { out("Checklist complete. Doors can open."); return; }
        if (C("next")) script(STEPS[i].run);
        R.done[i] = 1; int v = verify(STEPS[i].verify);
        out("%d. %s %s", i + 1, STEPS[i].what, C("skip") ? "SKIPPED" : v == 1 ? "CHECKED" : v == 0 ? "NOT RIGHT YET" : "DONE BY HAND"); out("   %s", STEPS[i].why);
    } else if (C("look")) {
        for (int i = 0; i < NLOOK; i++) if (EQ(LOOKS[i].id, lo)) { R.look = i; out("Look: %s", lo); return; }
        int k = 0; for (int i = 0; i < NLOOK; i++) k += snprintf(t + k, sizeof t - (size_t)k, "%s%s", i ? "|" : "", LOOKS[i].id); out("look %s", t);
    } else if (C("view")) { int v = EQ(lo, "room") ? V_ROOM : EQ(lo, "plan") ? V_PLAN : EQ(lo, "wiring") ? V_WIRING : -1; if (v < 0) { out("view room|plan|wiring"); return; } R.view = v; out("View: %s", lo); }
    else if (C("venue")) { for (int i = 0; i < COUNT(VENUES); i++) if (EQ(VENUES[i].id, lo)) { set_venue(i); out("%s. %s", VENUES[i].name, VENUES[i].about); return; } out("venue house|airport"); }
    else if (C("layer")) {
        int kind = kind_id(lo), k = 0;
        if (EQ(lo, "all")) { for (int i = 0; i < NKINDS; i++) R.layer[i] = onoff(b, 0); } else if (kind >= 0) R.layer[kind] = onoff(b, R.layer[kind]);
        else { for (int i = 0; i < NKINDS; i++) k += snprintf(t + k, sizeof t - (size_t)k, "%s%s", i ? "|" : "", KIND_ID[i]); out("layer %s|all on|off", t); return; }
        *t = 0; for (int i = 0; i < NKINDS; i++) if (R.layer[i]) k += snprintf(t + k, sizeof t - (size_t)k, "%s%s", k ? " " : "", KIND_ID[i]); out("Layers: %s", *t ? t : "none");
    } else if (C("labels")) { R.labels = onoff(lo, R.labels); out("Labels %s", R.labels ? "on" : "off"); }
    else if (C("sound")) { R.sound = onoff(lo, R.sound); out("Sound %s", R.sound ? "on" : "off"); }
    else if (C("clear")) { for (int i = 0; i < R.nline; i++) free(R.line[i]); R.nline = 0; }
    else if (C("quit") || C("exit")) { R.quit = 1; out("Amps off first."); }
    else out("Unknown command \"%s\". Try: help", cmd);
}
