#include "map.h"
#ifdef _WIN32
#include <commdlg.h>
#else
typedef struct {
    DWORD lStructSize; HWND hwndOwner; HANDLE instance; LPCWSTR lpstrFilter;
    void *custom; DWORD maxCustom,index; wchar_t *lpstrFile;DWORD nMaxFile;
    void *title;DWORD titleMax;LPCWSTR init,lpstrTitle;DWORD Flags;
    unsigned short offset,ext; void *def,*data,*hook,*templateName,*reserved;
    DWORD reserved2,flagsEx;
} OPENFILENAMEW;
#endif
// GDI+ flat API. All supported builds target Windows x64.
typedef struct {UINT version; void *callback; BOOL noThread,noExternal;} Startup;
int GdiplusStartup(WPARAM*,Startup*,void*);
void GdiplusShutdown(WPARAM);
int GdipLoadImageFromFile(LPCWSTR,void**);
int GdipDisposeImage(void*);
int GdipGetImageWidth(void*,UINT*);
int GdipGetImageHeight(void*,UINT*);
int GdipGetImageRawFormat(void*,void*);
int GdipCreateFromHDC(HDC,void**);
int GdipDeleteGraphics(void*);
int GdipSetInterpolationMode(void*,int);
int GdipDrawImageRectI(void*,void*,int,int,int,int);

static WPARAM token;
static void *picture;
static UINT mw,mh;
static wchar_t current[260],staging[260];

static void release_image(void){
    if(picture)GdipDisposeImage(picture);
    picture=NULL;
}
void map_close(void){
    release_image();
    if(token)GdiplusShutdown(token);
    token=0;
}
static void *read_png(LPCWSTR path,UINT *w,UINT *h){
    void *image=NULL;
    DWORD format[4];
    if(!token || GdipLoadImageFromFile(path,&image))return NULL;
    if(GdipGetImageRawFormat(image,format)||format[0]!=0xb96b3caf ||
       GdipGetImageWidth(image,w)||GdipGetImageHeight(image,h)||!*w||!*h){
        GdipDisposeImage(image);return NULL;
    }
    return image;
}
void map_open(LPCWSTR folder){
    map_close();
    Startup input={1,NULL,0,0};
    if(GdiplusStartup(&token,&input,NULL))token=0;
    lstrcpyW(current,folder);lstrcatW(current,L"\\Maps\\Roadmap.png");
    lstrcpyW(staging,folder);lstrcatW(staging,L"\\Maps\\.import.tmp");
    picture=read_png(current,&mw,&mh);
}
int map_present(void){return picture!=NULL;}
void map_choose(HWND owner){
    wchar_t source[260]={0};
    OPENFILENAMEW picker={0};
    picker.lStructSize=sizeof(picker);picker.hwndOwner=owner;
    picker.lpstrFile=source;picker.nMaxFile=260;
    picker.lpstrTitle=L"Choose world map";
    picker.lpstrFilter=L"PNG image (*.png)\0*.png\0";
    picker.Flags=0x1808; // Existing file and path, preserve process directory.
    if(!GetOpenFileNameW(&picker))return;
    if(!lstrcmpiW(current,source))return;
    if(GetFileAttributesW(current)!=0xffffffff &&
       MessageBoxW(owner,L"Replace the saved Maps\\Roadmap.png in this world?",APP_NAME,0x124)!=6)return;
    if(!CopyFileW(source,staging,1)){
        MessageBoxW(owner,L"Cannot copy the PNG. Check space, write access and any leftover Maps\\.import.tmp file.",APP_NAME,48);
        return;
    }
    UINT w,h;
    void *check=read_png(staging,&w,&h);
    if(!check){
        DeleteFileW(staging);
        MessageBoxW(owner,L"Choose a readable PNG image.",APP_NAME,48);return;
    }
    GdipDisposeImage(check);
    release_image();
    if(!MoveFileExW(staging,current,9)){
        DeleteFileW(staging);
        MessageBoxW(owner,L"Could not replace the map. The previous file was kept.",APP_NAME,48);
    }
    picture=read_png(current,&mw,&mh);
    if(!picture)MessageBoxW(owner,L"Could not reopen the saved map.",APP_NAME,48);
}
void map_draw(HDC dc,RECT area){
    int w=area.right-area.left,h=area.bottom-area.top;
    if(!picture||w<=0||h<=0)return;
    int x=area.left,y=area.top;
    if((long long)mw*h>(long long)mh*w){
        int fit=(int)((long long)mh*w/mw);
        y+=(h-fit)/2;h=fit;
    }else{
        int fit=(int)((long long)mw*h/mh);
        x+=(w-fit)/2;w=fit;
    }
    void *graphics=NULL;
    if(!GdipCreateFromHDC(dc,&graphics)){
        GdipSetInterpolationMode(graphics,6);
        GdipDrawImageRectI(graphics,picture,x,y,w,h);
        GdipDeleteGraphics(graphics);
    }
}
