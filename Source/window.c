#include "Maps/tiles.h"
#include "Maps/borders.h"
#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include "platform.h"
#endif
#include "storage.h"
#define STYLE 0x02cf0000u
#include "Interface/main_menu.h"
static HINSTANCE instance;
static BOOL full,maximized,transition;
static RECT normal;
static int clamp(int v,int low,int high){return v>high?high:v<low?low:v;}
static int width(RECT r){return r.right-r.left;}
static int height(RECT r){return r.bottom-r.top;}
static void fit(RECT *r){
    MONITORINFO m={sizeof(m)};
    GetMonitorInfoW(MonitorFromRect(r,2),&m);
    RECT a=m.rcWork;
    int w=clamp(width(*r),APP_MIN_W,width(a)),h=clamp(height(*r),APP_MIN_H,height(a));
    r->left=clamp(r->left,a.left,a.right-w);
    r->top=clamp(r->top,a.top,a.bottom-h);
    r->right=r->left+w; r->bottom=r->top+h;
}
static void restore(void){
    int x=clamp(readSetting(L"X",80),-100000,100000);
    int y=clamp(readSetting(L"Y",60),-100000,100000);
    normal.left=x;normal.top=y;
    normal.right=x+clamp(readSetting(L"Width",APP_DEFAULT_W),APP_MIN_W,32000);
    normal.bottom=y+clamp(readSetting(L"Height",APP_DEFAULT_H),APP_MIN_H,32000);
    fit(&normal);
    maximized=readSetting(L"Maximized",0)!=0;
}
static void remember(HWND h){
    if(transition||full||IsIconic(h))return;
    maximized=IsZoomed(h);
    if(!maximized) GetWindowRect(h,&normal);
}
static void save(HWND h){
    remember(h);
    if(!saveSetting(L"X",normal.left)||!saveSetting(L"Y",normal.top)||
       !saveSetting(L"Width",width(normal))||!saveSetting(L"Height",height(normal))||
       !saveSetting(L"Maximized",maximized)||!saveSetting(L"Fullscreen",full))
        warning(h,L"Window settings could not be saved. Check that Config is writable.");
}
static void fullscreen(HWND h){
    remember(h);transition=1;
    MONITORINFO m={sizeof(m)};
    GetMonitorInfoW(MonitorFromWindow(h,2),&m);
    full=!full;
    if(full && maximized)ShowWindow(h,9);
    if(!full)fit(&normal);
    RECT r=full?m.rcMonitor:normal;
    SetWindowLongPtrW(h,-16,full?0x92000000u:STYLE|0x10000000u);
    SetWindowPos(h,NULL,r.left,r.top,width(r),height(r),0x24);
    if(!full&&maximized)ShowWindow(h,3);
    transition=0;
}
static void layout(HWND h){
    RECT r; GetClientRect(h,&r);
    int w=width(r),v=height(r);
    if(!w||!v)return;
    int limit=w*100/400<v*100/400?w*100/400:v*100/400;
    menu_layout(w,v,clamp((int)GetDpiForWindow(h)*100/96,35,clamp(limit,35,350)));
    InvalidateRect(h,NULL,0);
}
static HDC backDC;
static HANDLE backBmp,backOld;
static int backW,backH;
static void free_back(void){
    if(backDC&&backOld)SelectObject(backDC,backOld);
    if(backBmp)DeleteObject(backBmp);
    if(backDC)DeleteDC(backDC);
    backDC=backBmp=backOld=NULL;
}
static LRESULT CALLBACK window(HWND h,UINT msg,WPARAM w,LPARAM l){
    if(msg==0x113&&w==772){if(terrain_tick(h)){invalidate_terrain();InvalidateRect(h,NULL,0);}return 0;}
    if(((msg>=0x200&&msg<=0x208)||msg==0x215||msg==0x1f||msg==0x113||msg==0x2a3||msg==0x20a)&&menu_mouse(msg,w,l))return 0;
    switch(msg){
    case 1:return menu_init(h,instance,worlds)?0:-1;
    case 36:{
        MINMAXINFO *mm=(MINMAXINFO*)l;
        mm->ptMinTrackSize.x=APP_MIN_W;mm->ptMinTrackSize.y=APP_MIN_H;return 0;}
    case 0x232:remember(h);return 0;
    case 5:layout(h);return 0;
    case 0x2e0:{
        RECT r=*(RECT*)l;
        if(!transition&&!full)SetWindowPos(h,NULL,r.left,r.top,width(r),height(r),0x14);
        layout(h);return 0;}
    case 0x7e:
        if(full){
            MONITORINFO m={sizeof(m)};GetMonitorInfoW(MonitorFromWindow(h,2),&m);
            RECT r=m.rcMonitor;SetWindowPos(h,NULL,r.left,r.top,width(r),height(r),0x14);
        }else if(!IsZoomed(h)&&!IsIconic(h)){
            RECT r;GetWindowRect(h,&r);fit(&r);SetWindowPos(h,NULL,r.left,r.top,width(r),height(r),0x14);
        }return 0;
    case 20:return 1;
    case 15:{
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r;GetClientRect(h,&r);
        if(!backDC||backW!=width(r)||backH!=height(r)){
            free_back();backW=width(r);backH=height(r);
            backDC=CreateCompatibleDC(dc);backBmp=CreateCompatibleBitmap(dc,backW,backH);
            if(backDC&&backBmp)backOld=SelectObject(backDC,backBmp);else free_back();
        }
        if(backDC){
            menu_paint(backDC,r);
            BitBlt(dc,0,0,backW,backH,backDC,0,0,0xcc0020);
        }else menu_paint(dc,r);
        EndPaint(h,&ps);return 0;}
    case 43:menu_button((DRAWITEMSTRUCT*)l);return 1;
    case 273:menu_command(w);return 0;
    case 16:if(!menu_can_close())return 0;save(h);DestroyWindow(h);return 0;
    case 2:free_back();menu_cleanup();PostQuitMessage(0);return 0;
    }
    return DefWindowProcW(h,msg,w,l);
}
static int run(void){
    SetProcessDpiAwarenessContext((HANDLE)-4);
    if(!prepare()){
        MessageBoxW(NULL,L"Extract the entire folder to a writable location with a shorter path, then reopen " APP_NAME L".",APP_NAME,16);return 1;
    }
    restore();instance=GetModuleHandleW(NULL);
    WNDCLASSW wc={0};wc.lpfnWndProc=window;wc.hInstance=instance;wc.lpszClassName=APP_CLASS;
    wc.hCursor=LoadCursorW(NULL,(LPCWSTR)32512);wc.hIcon=LoadIconW(NULL,(LPCWSTR)32512);
    if(!RegisterClassW(&wc))return 1;
    HWND h=CreateWindowExW(0,wc.lpszClassName,APP_TITLE,STYLE,normal.left,normal.top,width(normal),height(normal),NULL,NULL,instance,NULL);
    if(!h){warning(NULL,L"Cannot create the application window.");return 1;}
    ShowWindow(h,maximized?3:1);layout(h);
    if(readSetting(L"Fullscreen",0))fullscreen(h);
    MSG m;
    while(GetMessageW(&m,NULL,0,0)>0){
        if(m.message==256&&(m.wParam==122||(m.wParam==27&&full))){
            if(!(m.lParam&0x40000000)&&(m.wParam==122||full))fullscreen(h);
            continue;
        }
        if(menu_key(&m))continue;
        if(m.message==256&&m.wParam==9&&IsDialogMessageW(h,&m))continue;
        TranslateMessage(&m);DispatchMessageW(&m);
    }
    return 0;
}
#ifdef _WIN32
int WINAPI WinMain(HINSTANCE a,HINSTANCE b,LPSTR c,int d){return run();}
#else
void start(void){ExitProcess(run());}
#endif
