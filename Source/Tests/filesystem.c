#include "../Projects/tree.c"
#include "../Interface/workspace.c"
#include "disk.h"
static int openedDoc;
int notice(HWND h,LPCWSTR m,LPCWSTR a,UINT u){assert(0);return 0;}
BOOL ShowWindow(HWND h,int mode){return 1;}
int atlas_mouse(UINT m,WPARAM w,LPARAM l){return 0;}
int atlas_panel_open(void){return 0;}
int atlas_leave(void){return 1;}
void atlas_hide(void){}
void menu_placeholder(void){openedDoc++;}
static LPARAM at(int r,int delta){return ((top()+row()*r+delta)<<16)+40;}
static void drop(int src,int dst,int delta){
    assert(workspace_mouse(0x201,0,at(src,14)));
    assert(workspace_mouse(0x200,1,at(dst,delta)));
    assert(workspace_mouse(0x202,0,at(dst,delta)));
}
int main(void){
    assert(!mkdir("world",0700));assert(tree_open(L"world"));
    int a,b,c,d,dup;
    assert(!tree_add(0,L"Kingdoms",1,&a));
    assert(!tree_add(a,L"North",1,&b));
    assert(!tree_add(b,L"Port",0,&c));
    assert(!tree_add(0,L"History",0,&d));
    assert(tree_add(0,L"History",0,&dup)&&!dup);
    assert(tree_add(0,L"..",1,&dup));
    assert(tree_move(a,b,0));
    FILE *f=fopen("world/Documents/Kingdoms/North/Port.txt","w");assert(f);fputs("saved",f);fclose(f);
    documents.width=side=280;zoom=100;opened=1;slots=15;refresh(0);
    assert(count==5&&depth[c]==3);
    drop(4,2,15);assert(items[d].parent==b);
    drop(4,3,1);assert(items[b].first==d);
    drop(2,0,15);assert(items[b].parent==0);
    assert(tree_open(L"world"));refresh(0);
    assert(count==5&&depth[visible[3]]==2);
    assert(!lstrcmpiW(items[visible[3]].name,L"History.txt"));
    f=fopen("world/Documents/North/Port.txt","r");assert(f);assert(getc(f)=='s');fclose(f);
    workspace_mouse(0x201,0,at(4,15));workspace_mouse(0x202,0,at(4,15));assert(openedDoc==1);
    assert(!mkdir("other",0700));assert(tree_open(L"other")&&!item_count);
    return 0;
}
void relink_documents(LPCWSTR a,LPCWSTR b){}
BOOL MoveWindow(HWND h,int x,int y,int w,int v,BOOL paint){return 1;}
void atlas_occlusion(int width){}
DWORD GetTickCount(void){return 0;}
BOOL ScreenToClient(HWND h,POINT *p){return 1;}
BOOL KillTimer(HWND h,WPARAM id){return 1;}
