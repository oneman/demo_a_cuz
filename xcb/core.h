/* The rig: power, signals, mistakes, people, console. Same rules as web/core.js. */
#ifndef CORE_H
#define CORE_H
#include "rig.h"
#define NGEAR COUNT(GEAR)
#define NFAULT COUNT(MISTAKES)
#define NGREM COUNT(GREMLINS)
#define NSTEP COUNT(STEPS)
#define NPEOPLE COUNT(PEOPLE)
#define NLOOK COUNT(LOOKS)
#define MAXWIRE 200
#define MAXLINE 600
#define PARTY (-1)
enum { V_ROOM, V_PLAN, V_WIRING };
enum { M_PARTY, M_LARRY, M_RYAN, M_CARLTON };
typedef struct { int kind, a, b, on; char pa[8], pb[8]; } Wire;
typedef struct { int aim; double zoom, rot, gain, hue; } Cam;      /* aim: gear index or PARTY */
typedef struct { int src, bad, off, n; char path[16][16]; } Signal;
typedef struct { int n, level[16]; const char *name[16]; } Heard;
typedef struct { double x, y, tx, ty, say_t; char say[120]; } Body;
typedef struct {
    Wire wire[MAXWIRE]; int nwire, on[NGEAR], trip[4];
    int sel[4], vol, hvol, fader[5], hcd_disc; const char *avr;
    int play_vcr, play_tosh, play_hcd;
    Cam cam[NGEAR];
    int fault[NFAULT], grem[NGREM], oops_count, mistakes, autofix;
    int look, view, venue, mode, labels, sound, layer[NKINDS], selected, crew, done[NSTEP];
    int cowgirls, drones, quit;
    double time, quad, rofl, oops_at, fix_at, jam_at; int job, fixjob;
    Body body[NPEOPLE];
    char *line[MAXLINE]; int nline, quiet; unsigned seed;
} Rig;
extern Rig R;
extern const char *KIND_LABEL[NKINDS], *KIND_ID[NKINDS], *COWGIRLS[12];
void rig_init(void);
void rig_exec(const char *line);                     /* echo, then run */
void rig_run(const char *line);
void rig_tick(double dt);
void say(const char *fmt, ...);
int gear_id(const char *id);                         /* exact id, or -1 */
int find_gear(const char *id);                       /* exact or unique prefix */
int is(int g, const char *cat);
int powered(int g);
int fault_on(const char *id);
int load_watts(int circuit);
Signal screen_signal(int g);
Heard hear(int g);
void screen_text(int g, char *out, int n);
void hear_text(int g, char *out, int n);
void wire_text(const Wire *w, char *out, int n);
int step_state(int i), step_minutes(int i), next_step(void), minutes_left(void), minutes_total(void);
#endif
