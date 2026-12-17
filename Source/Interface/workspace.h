#pragma once
#include "../native.h"
int workspace_init(HWND h,HINSTANCE app);
int workspace_open(LPCWSTR base,LPCWSTR name);
void workspace_hide(void);
void workspace_close(void);
void workspace_layout(int w,int h,int scale);
void workspace_paint(HDC dc);
void workspace_button(DRAWITEMSTRUCT *item);
void workspace_command(WPARAM cmd);
int workspace_key(MSG *m);
int workspace_mouse(UINT msg,WPARAM w,LPARAM l);
void menu_home(void);
void menu_placeholder(void);
