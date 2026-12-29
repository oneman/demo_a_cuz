/* A small software rasterizer and the three views, drawn into FB. Words are
 * queued in TEXT and drawn by the X server on top. */
#ifndef DRAW_H
#define DRAW_H
#include "video.h"
#include <stdint.h>
typedef struct { short x, y; uint32_t color; char big, s[158]; } Text;
typedef struct { uint32_t bg, panel, ink, dim, line, hot, hotink, good, bad; } Chrome;
extern uint32_t *FB;
extern int FW, FH, CLIP_W, CLIP_H;        /* the scene is clipped to CLIP_W x CLIP_H */
extern Text TEXT[1200];
extern int NTEXT;
extern double SCALE, OX, OY;
extern float NODE[NGEAR][2];
extern int HOVER, MX, MY;
void fill(int x, int y, int w, int h, uint32_t c, float a);
void frame_rect(int x, int y, int w, int h, uint32_t c);
void text(double x, double y, uint32_t c, int big, const char *fmt, ...); /* top left */
void picture(int g, int x, int y, int w, int h);
void draw_scene(double dt);
void draw_fit(void);
void draw_zoom(double k, double cx, double cy);
void draw_layout(void);
int draw_pick(double x, double y);
Chrome chrome(void);
uint32_t wire_color(int kind);
#endif
