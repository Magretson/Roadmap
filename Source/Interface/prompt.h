#pragma once
#include "../native.h"
int prompt(HWND owner,LPCWSTR heading,LPCWSTR message,LPCWSTR action,LPCWSTR cancel,LPCWSTR required);
int notice(HWND h,LPCWSTR msg,LPCWSTR caption,UINT flags);
int exact_name(LPCWSTR a,LPCWSTR b);
LPCWSTR confirmed_name(void);
int wait_import(HWND owner,HANDLE thread,volatile int *percent,volatile int *cancel);
