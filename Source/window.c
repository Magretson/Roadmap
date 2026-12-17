#ifdef _WIN32
#include <windows.h>
#include <shellapi.h>
#else
#include "platform.h"
#endif
#include "storage.h"
#define STYLE 0x02cf0000u
static HWND browse,toggle;
static HINSTANCE instance;
static BOOL full,maximized,transition;
static RECT normal;
static int scale=100;
static int unit(int v){return v*scale/100;}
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
    SetWindowTextW(toggle,full?APP_EXIT_LABEL:APP_ENTER_LABEL);
    transition=0;
}
static void fill(HDC dc,RECT r,DWORD color){
    HBRUSH b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);
}
static void label(HDC dc,LPCWSTR text,int x,int y,int size,DWORD color,int serif){
    HFONT font=CreateFontW(-unit(size),0,0,0,serif?400:600,0,0,0,1,0,0,5,0,serif?APP_TITLE_FONT:APP_UI_FONT);
    HGDIOBJ old=SelectObject(dc,font);
    RECT r={0,y-unit(size),2*x,y+unit(size)};
    SetBkMode(dc,1);SetTextColor(dc,color);DrawTextW(dc,text,-1,&r,0x825);
    SelectObject(dc,old);DeleteObject(font);
}
static void scene(HDC dc,RECT r){
    int x=width(r)/2,y=height(r)/2;
    fill(dc,r,INK);
    // A rising sun and a pair of silhouetted mountain ridges.
    HGDIOBJ sun=CreateSolidBrush(GOLD),shadow=CreateSolidBrush(INK);
    HGDIOBJ pen=CreatePen(0,unit(2),GOLD), oldpen=SelectObject(dc,pen),old=SelectObject(dc,sun);
    int cy=y-unit(102),rad=unit(22);
    Ellipse(dc,x-rad,cy-rad,x+rad,cy+rad);
    SelectObject(dc,shadow);
    for(int j=0;j<2;j++){
        int cx=x+unit(j?19:-10),top=y-unit(j?94:105),base=y-unit(74);
        for(int k=top;k<=base;k++){
            int span=(k-top)*6/5;
            RECT row={cx-span,k,cx+span+1,k+1};FillRect(dc,&row,shadow);
        }
        int span=(base-top)*6/5;
        MoveToEx(dc,cx-span,base,NULL);LineTo(dc,cx,top);LineTo(dc,cx+span,base);
    }
    MoveToEx(dc,x-unit(66),y-unit(74),NULL);LineTo(dc,x+unit(66),y-unit(74));
    SelectObject(dc,old);SelectObject(dc,oldpen);DeleteObject(pen);DeleteObject(sun);DeleteObject(shadow);
    label(dc,APP_NAME,x,y-unit(35),44,LIGHT,1);
    label(dc,APP_BADGE,x,y+unit(5),12,MUTED,0);
}
static void layout(HWND h){
    RECT r; GetClientRect(h,&r);
    int w=width(r),v=height(r);
    if(!w||!v)return;
    scale=clamp((int)GetDpiForWindow(h)*100/96,50,clamp((w*100/380<v*100/300?w*100/380:v*100/300),35,350));
    int bw=unit(232);
    MoveWindow(browse,(w-bw)/2,v/2+unit(36),bw,unit(40),1);
    MoveWindow(toggle,(w-bw)/2,v/2+unit(86),bw,unit(40),1);
    InvalidateRect(h,NULL,0);
}
static LRESULT CALLBACK window(HWND h,UINT msg,WPARAM w,LPARAM l){
    switch(msg){
    case 1:
        browse=CreateWindowExW(0,L"BUTTON",APP_OPEN_LABEL,0x5001000b,0,0,1,1,h,(HMENU)101,instance,NULL);
        toggle=CreateWindowExW(0,L"BUTTON",APP_ENTER_LABEL,0x5001000b,0,0,1,1,h,(HMENU)102,instance,NULL);
        return browse&&toggle?0:-1;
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
        HDC mem=CreateCompatibleDC(dc);HANDLE bmp=CreateCompatibleBitmap(dc,width(r),height(r));
        if(mem&&bmp){
            HANDLE old=SelectObject(mem,bmp);scene(mem,r);
            BitBlt(dc,0,0,width(r),height(r),mem,0,0,0xcc0020);SelectObject(mem,old);
        }else scene(dc,r);
        if(bmp)DeleteObject(bmp);
        if(mem)DeleteDC(mem);
        EndPaint(h,&ps);return 0;}
    case 43:{
        DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)l;
        int primary=d->CtlID==101;
        RECT r=d->rcItem;
        fill(d->hDC,r,primary?(d->itemState&1?0x6aaac8:GOLD):(d->itemState&1?0x574d36:0x40392a));
        label(d->hDC,primary?APP_OPEN_LABEL:(full?APP_EXIT_LABEL:APP_ENTER_LABEL),
              width(r)/2,height(r)/2,15,primary?INK:LIGHT,0);
        if(d->itemState&16)DrawFocusRect(d->hDC,&r);
        return 1;}
    case 273:
        if(w==101){
            if((LONG_PTR)ShellExecuteW(h,L"open",worlds,NULL,NULL,1)<=32)
                warning(h,L"Windows could not open the Worlds folder.");
        }else if(w==102)fullscreen(h);
        return 0;
    case 16:save(h);DestroyWindow(h);return 0;
    case 2:PostQuitMessage(0);return 0;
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
        if(m.message==256&&(m.wParam==122||m.wParam==27)){
            if(!(m.lParam&0x40000000)&&(m.wParam==122||full))fullscreen(h);
            continue;
        }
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
