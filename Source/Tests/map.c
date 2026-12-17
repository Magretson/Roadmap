// Exercise the import protocol, image placement and replacement failure paths.
#include <assert.h>
#include "../Maps/map.c"
_Static_assert(sizeof(OPENFILENAMEW)==152,"OPENFILENAMEW x64 layout");
static int saved,stage,source=1,failMove,errors,draws;
wchar_t *lstrcpyW(wchar_t *p,LPCWSTR s){wchar_t *q=p;while((*q++=*s++)){}return p;}
wchar_t *lstrcatW(wchar_t *p,LPCWSTR s){wchar_t *q=p;while(*q)q++;lstrcpyW(q,s);return p;}
int lstrcmpiW(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return *a!=*b;}
int GdiplusStartup(WPARAM *t,Startup *s,void *o){*t=1;return 0;}
void GdiplusShutdown(WPARAM t){}
int GdipLoadImageFromFile(LPCWSTR path,void **out){
    int n=lstrcmpiW(path,current)?stage:saved;
    *out=(void*)(LONG_PTR)n;return n?0:1;
}
int GdipGetImageRawFormat(void *p,void *g){*(DWORD*)g=p==(void*)1?0xb96b3caf:0;return 0;}
int GdipGetImageWidth(void *p,UINT *out){*out=800;return 0;}
int GdipGetImageHeight(void *p,UINT *out){*out=400;return 0;}
int GdipDisposeImage(void *p){return 0;}
int GdipCreateFromHDC(HDC h,void **p){*p=h;return 0;}
int GdipSetInterpolationMode(void *p,int mode){return 0;}
int GdipDeleteGraphics(void *p){return 0;}
int GdipDrawImageRectI(void *p,void *img,int x,int y,int w,int h){
    assert(x==200&&y==200&&w==600&&h==300);draws++;return 0;
}
BOOL GetOpenFileNameW(void *p){lstrcpyW(((OPENFILENAMEW*)p)->lpstrFile,L"original.png");return source!=0;}
DWORD GetFileAttributesW(LPCWSTR path){return saved?32:0xffffffff;}
BOOL CopyFileW(LPCWSTR a,LPCWSTR b,BOOL fail){assert(!stage);stage=source;return 1;}
BOOL DeleteFileW(LPCWSTR p){stage=0;return 1;}
BOOL MoveFileExW(LPCWSTR a,LPCWSTR b,DWORD flags){
    if(failMove)return 0;
    assert(!lstrcmpiW(b,L"Worlds\\A\\Maps\\Roadmap.png"));saved=stage;stage=0;return 1;
}
int MessageBoxW(HWND h,LPCWSTR m,LPCWSTR t,UINT flags){if(flags==48)errors++;return 6;}
int main(void){
    map_open(L"Worlds\\A");assert(!map_present());
    map_choose(NULL);assert(map_present()&&saved&&!errors);
    source=2;map_choose(NULL);assert(map_present()&&saved==1&&errors==1);
    source=1;failMove=1;map_choose(NULL);assert(map_present()&&saved==1&&errors==2);
    map_close();source=0;map_open(L"Worlds\\A");assert(map_present());
    RECT r={200,100,800,600};map_draw(NULL,r);assert(draws==1);
    map_close();return 0;
}
