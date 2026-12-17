#pragma once
#include "../native.h"
#include "view.h"
#ifdef _WIN32
#include <compressapi.h>
#endif
#define SIDE 512
#define PIXELS (SIDE*SIDE)
#define TILE_BYTES (PIXELS*4u)
#define MAX_SIDE 65536
#define LEVELS 8
#define MAX_TILES 22000
typedef unsigned long long Wide;
typedef struct {Wide size,stamp;} SourceTag;
typedef struct {DWORD magic,w,h,count; SourceTag png;} PackHeader;
typedef struct {Wide offset; DWORD bytes,hash;} TileRef;
typedef struct {int w,h,nx,ny,first;} Level;
typedef struct {
    PackHeader header;
    Level level[LEVELS];
    int last;
    TileRef ref[MAX_TILES];
} Pyramid;
typedef struct {volatile int percent,cancel;} Progress;
typedef int (*ReadTile)(int x,int y,int w,int h,DWORD *out);
int source_tag(LPCWSTR path,SourceTag *out);
int build_pack(LPCWSTR path,SourceTag tag,int width,int height,ReadTile reader,Progress *progress);
int terrain_open(LPCWSTR path,SourceTag tag,HWND window,UINT *width,UINT *height);
void terrain_close(void);
void terrain_render(DWORD *pixels,int x,int y,int w,int h);
int terrain_tick(HWND window);
int terrain_failed(void);
void terrain_info(int *level,int *cached,int *ready,int *wanted);
