#pragma once
#include "../native.h"
void map_open(HWND window,LPCWSTR folder);
void map_close(void);
void map_choose(HWND owner);
int map_present(void);
void map_layout(RECT area);
