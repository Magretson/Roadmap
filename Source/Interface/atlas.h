#pragma once
#include "../native.h"
#define ATLAS_FIRST 301
int atlas_init(HWND h,HINSTANCE app);
void atlas_open(LPCWSTR world);
void atlas_hide(void);
void atlas_destroy(void);
int atlas_leave(void);
void atlas_menu(void);
void atlas_layout(int w,int h,int scale,int sidebar);
void atlas_paint(HDC dc);
void atlas_button(DRAWITEMSTRUCT *item);
void atlas_command(int id);
int atlas_mouse(UINT msg,WPARAM w,LPARAM l);
int atlas_key(MSG *m);
int atlas_tool_width(void);
int atlas_panel_open(void);
void relink_documents(LPCWSTR oldPath,LPCWSTR newPath);
void atlas_occlusion(int left);
