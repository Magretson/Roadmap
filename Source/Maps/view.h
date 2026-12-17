#pragma once
#include "../native.h"
#define GRID 1000000
typedef struct {RECT area; int x,y,w,h;} Frame;
extern Frame view;
void view_reset(void);
void view_layout(RECT area,UINT iw,UINT ih);
void view_zoom(int x,int y,int direction);
void view_pan(int dx,int dy);
POINT on_screen(POINT p);
POINT on_map(int x,int y);
int inside_map(int x,int y);
int zoom_percent(void);
