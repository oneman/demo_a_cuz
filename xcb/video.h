/* Cameras and screens as 128 x 96 framebuffers. Same loop as web/video.js. */
#ifndef VIDEO_H
#define VIDEO_H
#include "core.h"
#define VW 128
#define VH 96
#define VN (VW * VH * 3)
extern float PIC[NGEAR][VN]; /* a camera's picture, a screen's face, or a deck's output */
void video_step(double dt);
#endif
