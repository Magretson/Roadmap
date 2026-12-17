#pragma once
// Small x64 Windows API subset for the Linux cross-build.
typedef unsigned short wchar_t;
typedef unsigned long long WPARAM;
typedef long long LPARAM,LRESULT,LONG_PTR;
typedef unsigned DWORD,UINT;
typedef int BOOL;
typedef void *HWND,*HANDLE,*HDC,*HINSTANCE,*HGDIOBJ,*HBRUSH,*HFONT,*HMENU;
typedef const wchar_t *LPCWSTR;
typedef struct {int x,y;} POINT;
typedef struct {int left,top,right,bottom;} RECT;
typedef struct {HWND hwnd; UINT message; WPARAM wParam; LPARAM lParam; DWORD time; POINT pt; DWORD priv;} MSG;
typedef struct {UINT style; LRESULT (*proc)(HWND,UINT,WPARAM,LPARAM); int a,b; HINSTANCE hInstance; HANDLE hIcon,hCursor; HBRUSH bg; LPCWSTR menu,lpszClassName;} WNDCLASSW;
typedef struct {HDC hdc; BOOL erase; RECT rc; BOOL restore,inc; unsigned char reserved[32];} PAINTSTRUCT;
typedef struct {DWORD cbSize; RECT rcMonitor,rcWork; DWORD flags;} MONITORINFO;
typedef struct {POINT res,sz,pos,ptMinTrackSize,max;} MINMAXINFO;
typedef struct {UINT type,CtlID,item,action,itemState; HWND wnd; HDC hDC; RECT rcItem; WPARAM data;} DRAWITEMSTRUCT;
#define CALLBACK
#define lpfnWndProc proc
#ifndef NULL
#define NULL ((void*)0)
#endif
typedef struct {DWORD dwFileAttributes,extra[10]; wchar_t cFileName[260],alternate[14];} WIN32_FIND_DATAW;
// KERNEL32
BOOL ReadFile(HANDLE,void*,DWORD,DWORD*,void*);
BOOL FlushFileBuffers(HANDLE);
BOOL MoveFileExW(LPCWSTR,LPCWSTR,DWORD);
BOOL DeleteFileW(LPCWSTR);
BOOL CopyFileW(LPCWSTR,LPCWSTR,BOOL);
int lstrcmpiW(LPCWSTR,LPCWSTR);
DWORD GetLastError(void);
BOOL RemoveDirectoryW(LPCWSTR);
HANDLE FindFirstFileW(LPCWSTR,WIN32_FIND_DATAW*);
BOOL FindNextFileW(HANDLE,WIN32_FIND_DATAW*);
BOOL FindClose(HANDLE);
int lstrlenW(LPCWSTR);
DWORD GetModuleFileNameW(HANDLE,wchar_t*,DWORD);
HANDLE GetModuleHandleW(LPCWSTR);
BOOL CreateDirectoryW(LPCWSTR,void*);
DWORD GetFileAttributesW(LPCWSTR);
DWORD GetPrivateProfileIntW(LPCWSTR,LPCWSTR,int,LPCWSTR);
BOOL WritePrivateProfileStringW(LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR);
wchar_t *lstrcpyW(wchar_t*,LPCWSTR);
wchar_t *lstrcatW(wchar_t*,LPCWSTR);
HANDLE CreateFileW(LPCWSTR,DWORD,DWORD,void*,DWORD,DWORD,HANDLE);
BOOL WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
BOOL CloseHandle(HANDLE);
void ExitProcess(UINT);
// USER32
HWND SetCapture(HWND);
BOOL ReleaseCapture(void);
LRESULT SendMessageW(HWND,UINT,WPARAM,LPARAM);
HWND SetFocus(HWND);
HWND GetFocus(void);
int GetWindowTextW(HWND,wchar_t*,int);
BOOL PostMessageW(HWND,UINT,WPARAM,LPARAM);
int MessageBoxW(HWND,LPCWSTR,LPCWSTR,UINT);
BOOL SetProcessDpiAwarenessContext(HANDLE);
UINT GetDpiForWindow(HWND);
unsigned short RegisterClassW(WNDCLASSW*);
HWND CreateWindowExW(DWORD,LPCWSTR,LPCWSTR,DWORD,int,int,int,int,HWND,HMENU,HINSTANCE,void*);
HANDLE LoadCursorW(HINSTANCE,LPCWSTR);
HANDLE LoadIconW(HINSTANCE,LPCWSTR);
BOOL ShowWindow(HWND,int);
BOOL IsZoomed(HWND);
BOOL IsIconic(HWND);
BOOL GetWindowRect(HWND,RECT*);
BOOL GetClientRect(HWND,RECT*);
HANDLE MonitorFromRect(RECT*,DWORD);
HANDLE MonitorFromWindow(HWND,DWORD);
BOOL GetMonitorInfoW(HANDLE,MONITORINFO*);
LONG_PTR SetWindowLongPtrW(HWND,int,LONG_PTR);
BOOL SetWindowPos(HWND,HWND,int,int,int,int,UINT);
BOOL MoveWindow(HWND,int,int,int,int,BOOL);
BOOL SetWindowTextW(HWND,LPCWSTR);
LRESULT DefWindowProcW(HWND,UINT,WPARAM,LPARAM);
BOOL DestroyWindow(HWND);
void PostQuitMessage(int);
int GetMessageW(MSG*,HWND,UINT,UINT);
BOOL TranslateMessage(MSG*);
LRESULT DispatchMessageW(MSG*);
BOOL IsDialogMessageW(HWND,MSG*);
HDC BeginPaint(HWND,PAINTSTRUCT*);
BOOL EndPaint(HWND,PAINTSTRUCT*);
int FillRect(HDC,RECT*,HBRUSH);
int DrawTextW(HDC,LPCWSTR,int,RECT*,UINT);
BOOL InvalidateRect(HWND,RECT*,BOOL);
BOOL DrawFocusRect(HDC,RECT*);
int wsprintfW(wchar_t*,LPCWSTR,...);
// GDI32
HDC CreateCompatibleDC(HDC);
HANDLE CreateCompatibleBitmap(HDC,int,int);
BOOL DeleteDC(HDC);
HGDIOBJ SelectObject(HDC,HGDIOBJ);
BOOL DeleteObject(HGDIOBJ);
HBRUSH CreateSolidBrush(DWORD);
HANDLE CreatePen(int,int,DWORD);
BOOL MoveToEx(HDC,int,int,POINT*);
BOOL LineTo(HDC,int,int);
BOOL Ellipse(HDC,int,int,int,int);
DWORD SetTextColor(HDC,DWORD);
int SetBkMode(HDC,int);
HFONT CreateFontW(int,int,int,int,int,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,DWORD,LPCWSTR);
BOOL BitBlt(HDC,int,int,int,int,HDC,int,int,DWORD);
// SHELL32
HINSTANCE ShellExecuteW(HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,int);
// COMDLG32
BOOL GetOpenFileNameW(void*);
