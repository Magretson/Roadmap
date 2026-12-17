#pragma once
#include "view.h"
#define LIMIT_BORDERS 256
#define LIMIT_POINTS 1024
#define PALETTE 10
typedef struct {
    int count,closed,colour;
    wchar_t name[81],summary[601];
    POINT pt[LIMIT_POINTS];
    int walls;
    POINT wall[LIMIT_POINTS+4];
    wchar_t link[260];
} Border;
extern Border regions[LIMIT_BORDERS];
extern int region_count;
int borders_load(LPCWSTR world);
int borders_save(void);
int borders_remove(int id);
int borders_add(void);
int valid_shape(Border *b);
int pick_border(int x,int y,int after);
int vertex(Border *b,int x,int y,int tolerance);
int segment(Border *b,int x,int y,int tolerance);
DWORD border_colour(int index);
void draw_borders(HDC dc,int hot,int chosen,int edit,int scale);
int border_hit(int id,int x,int y);
int close_pencil(Border *border,int snap);
void simplify_pencil(Border *border);
void invalidate_layer(void);
void release_layer(void);
void invalidate_terrain(void);
