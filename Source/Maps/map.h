#pragma once
#include "../native.h"
void map_open(LPCWSTR folder);
void map_close(void);
void map_choose(HWND owner);
void map_draw(HDC dc,RECT area);
int map_present(void);
