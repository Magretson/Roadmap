#include <stdio.h>
#include <assert.h>
#include "../Maps/overlay.c"
#include <stdlib.h>
Border regions[LIMIT_BORDERS];int region_count;
static int renders,allocs,transfers;
static DWORD canvas[800*600];
HANDLE CreateDIBSection(HDC dc,const void *i,UINT m,void **p,HANDLE h,DWORD n){allocs++;*p=canvas;return (HANDLE)2;}
HDC CreateCompatibleDC(HDC d){return (HDC)1;}
BOOL DeleteDC(HDC d){return 1;}
BOOL DeleteObject(HANDLE d){return 1;}
HANDLE SelectObject(HDC a,HANDLE b){return (HANDLE)1;}
HBRUSH CreateSolidBrush(DWORD c){return (HANDLE)1;}
int FillRect(HDC a,RECT *b,HBRUSH c){return 1;}
BOOL BitBlt(HDC a,int x,int y,int w,int h,HDC src,int u,int v,DWORD mode){transfers++;return 1;}
int SaveDC(HDC a){return 1;}
BOOL RestoreDC(HDC a,int b){return 1;}
BOOL GdiFlush(void){return 1;}
int IntersectClipRect(HDC a,int b,int c,int d,int e){return 1;}
HANDLE CreatePen(int a,int b,DWORD c){return (HANDLE)1;}
BOOL MoveToEx(HDC a,int b,int c,POINT *p){return 1;}
BOOL Polyline(HDC h,const POINT *p,int n){return 1;}
BOOL LineTo(HDC a,int b,int c){return 1;}
void *VirtualAlloc(void *p,WPARAM n,DWORD a,DWORD b){return calloc(1,n);}
BOOL VirtualFree(void *p,WPARAM n,DWORD a){free(p);return 1;}
void terrain_render(DWORD *p,int x,int y,int w,int h){
    renders++;
    for(int i=0;i<w*h;i++)p[i]=0x123456;
}
int main(void){
    RECT r={0,0,800,600};
    view_layout(r,8000,6000);region_count=1;
    for(int i=0;i<100;i++)draw_borders(NULL,-1,-1,0,100);
    assert(renders==1&&allocs==1&&transfers==100);
    view_zoom(400,300,1);
    for(int i=0;i<12;i++){
        view_pan(5,7);draw_borders(NULL,-1,-1,0,100);
    }
    assert(renders==13&&allocs==1);
    while(zoom_percent()<3200)view_zoom(400,300,1);
    draw_borders(NULL,-1,-1,0,100);assert(renders==14&&allocs==1);
    invalidate_layer();draw_borders(NULL,-1,-1,0,100);assert(renders==14);
    for(int i=0;i<100;i++)draw_borders(NULL,i%2-1,-1,0,100);
    assert(renders==14);
    draw_borders(NULL,-1,-1,-1,100);assert(canvas[0]==0x123456);
    invalidate_terrain();draw_borders(NULL,-1,-1,0,100);assert(renders==15);
    release_layer();return 0;
}
