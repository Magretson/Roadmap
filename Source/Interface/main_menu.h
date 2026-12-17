#pragma once
int menu_init(HWND owner,HINSTANCE app,LPCWSTR directory);
void menu_layout(int width,int height,int scale);
void menu_paint(HDC dc,RECT area);
void menu_button(DRAWITEMSTRUCT *item);
void menu_command(WPARAM command);
int menu_key(MSG *message);
void menu_cleanup(void);

int menu_mouse(UINT msg,WPARAM w,LPARAM l);
int menu_can_close(void);
