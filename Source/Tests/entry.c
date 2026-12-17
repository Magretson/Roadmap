// Exercise the linked menu -> project -> workspace -> atlas path with a
// disposable world and mocked window controls, without a Windows desktop.
#include "../Interface/main_menu.c"
#include "../Projects/tree.h"
#include "../Maps/view.h"
#include "disk.h"
static int docX,mapX;
static int layouts, opens, hasMap;
static wchar_t found[260];
HWND CreateWindowExW(DWORD a,LPCWSTR b,LPCWSTR c,DWORD d,int e,int f,int g,int h,HWND i,HMENU id,HINSTANCE k,void*l){return id;}
BOOL ShowWindow(HWND h,int show){return 1;}
BOOL MoveWindow(HWND h,int x,int y,int w,int v,BOOL paint){if(h==(HWND)204)docX=x;if(h==(HWND)301)mapX=x;return 1;}
BOOL SetWindowTextW(HWND h,LPCWSTR s){return 1;}
int GetWindowTextW(HWND h,wchar_t *s,int n){lstrcpyW(s,L"North");return 5;}
BOOL PostMessageW(HWND h,UINT m,WPARAM w,LPARAM l){return 1;}
LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){
    if(m==0x180)lstrcpyW(found,(LPCWSTR)l);
    if(m==0x189)lstrcpyW((wchar_t*)l,found);
    return 0;
}
BOOL DeleteObject(HGDIOBJ obj){return 1;}
HFONT CreateFontW(int a,int b,int c,int d,int e,DWORD f,DWORD g,DWORD h,DWORD i,DWORD j,DWORD k,DWORD l,DWORD m,LPCWSTR n){return (HFONT)1;}
int prompt(HWND a,LPCWSTR b,LPCWSTR c,LPCWSTR d,LPCWSTR e,LPCWSTR f){assert(0);return 0;}
int notice(HWND a,LPCWSTR b,LPCWSTR c,UINT d){assert(0);return 0;}
int delete_world(LPCWSTR a,LPCWSTR b,LPCWSTR c){assert(0);return 0;}
LPCWSTR confirmed_name(void){return L"";}
BOOL RemoveDirectoryW(LPCWSTR path){return !rmdir(native(path));}
void hover_clear(void){}
void invalidate_layer(void){}
void release_layer(void){}
void map_open(HWND host,LPCWSTR root){assert(!lstrcmpiW(root,L"EntryTest\\North"));opens++;}
void map_close(void){}
void map_choose(HWND h){assert(0);}
int map_present(void){return hasMap;}
void map_layout(RECT area){
    assert(area.left>=0 && area.right>area.left && area.bottom>area.top);
    layouts++;
    view_layout(area,hasMap?1600:0,hasMap?900:0);
}
static DWORD clockMs;
static int timers[800];
static LPARAM pos(int x,int y){return x+(y<<16);}
static void tick(int dt){
    clockMs+=dt;
    for(int id=774;id<=775;id++)if(timers[id])menu_mouse(0x113,id,0);
}
static void same(Frame saved,int zoom){
    assert(!memcmp(&view,&saved,sizeof(view))&&zoom_percent()==zoom);
}
static void overlays(int w,int h,int scale){
    menu_layout(w,h,scale);
    view_reset();view_zoom(w/2,h/2,1);view_zoom(w/2,h/2,1);view_pan(-27,31);
    Frame saved=view;int zoom=zoom_percent(),before=layouts;
    menu_command(201);tick(50);int mid=docX;assert(timers[774]);same(saved,zoom);
    tick(120);assert(docX>mid&&!timers[774]);same(saved,zoom);
    menu_mouse(0x20a,120<<16,pos(42,210));same(saved,zoom);
    menu_mouse(0x201,1,pos(42,scale*160/100));
    menu_mouse(0x200,1,pos(w/2+60,300));
    menu_mouse(0x202,0,pos(w/2+60,300));same(saved,zoom);
    menu_command(201);tick(30);menu_command(201);tick(170);
    assert(!timers[774]);same(saved,zoom);
    menu_command(202);tick(45);mid=mapX;assert(timers[775]);
    tick(120);assert(mapX<mid&&!timers[775]&&!timers[774]);same(saved,zoom);
    menu_mouse(0x20a,120<<16,pos(w-50,210));
    menu_mouse(0x201,1,pos(w-40,210));menu_mouse(0x200,1,pos(w-110,270));
    menu_mouse(0x202,0,pos(w-110,270));same(saved,zoom);
    menu_mouse(0x20a,120<<16,pos(w/3,h/2));assert(zoom_percent()>zoom);
    saved=view;zoom=zoom_percent();menu_command(202);tick(160);same(saved,zoom);
    assert(!timers[775]&&before==layouts);
}
int main(void){
    assert(mkdir("EntryTest",0700)==0);
    assert(menu_init((HWND)1,(HINSTANCE)2,L"EntryTest"));
    menu_layout(1120,740,100);
    menu_command(CREATE);menu_command(SUBMIT);
    assert(page==IN_WORLD&&layouts==1&&opens==1&&view.w==0);
    FILE *doc=fopen("EntryTest/North/Documents/Notes.txt","wb");
    assert(doc);fputs("sample",doc);fclose(doc);
    for(int i=0;i<12;i++){
        menu_command(203);assert(page==HOME);
        hasMap=i%2;
        menu_command(LOAD);assert(page==LOAD_PAGE&&total==1);
        menu_command(i%2?OPEN_WORLD:((2<<16)|WORLD_LIST));
        assert(page==IN_WORLD&&item_count==1&&opens==i+2);
        assert((view.w>0)==hasMap);
        menu_layout(800+10*i,600+10*i,100);
    }
    assert(layouts==25);
    overlays(1120,740,100);overlays(640,480,100);overlays(1920,1080,150);
    menu_cleanup();return 0;
}
DWORD GetTickCount(void){return clockMs;}
WPARAM SetTimer(HWND h,WPARAM id,UINT ms,void *p){timers[id]=1;return id;}
BOOL KillTimer(HWND h,WPARAM id){timers[id]=0;return 1;}

BOOL ScreenToClient(HWND h,POINT *p){return 1;}
int hover_over(int x,int y){return 0;}
int hover_id(void){return -1;}
void hover_update(HWND h,int id,int x,int y){}
void hover_poll(HWND h,RECT r,int scale){}
BOOL TrackMouseEvent(void *p){return 1;}
int wsprintfW(wchar_t *s,LPCWSTR fmt,...){return 0;}
