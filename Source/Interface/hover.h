#pragma once
#include "../native.h"
void hover_clear(void);
void hover_update(HWND h,int id,int x,int y);
void hover_poll(HWND h,RECT area,int scale);
void hover_paint(HDC dc,int scale);
int hover_over(int x,int y);
int hover_id(void);
