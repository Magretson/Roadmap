#include "../Interface/prompt.h"
#include "map.h"
#include "view.h"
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
#include "tiles.h"
#include "borders.h"
typedef struct {int x,y,w,h;} LockRect;
typedef struct {UINT width,height;int stride,format;void *pixels;WPARAM reserved;} Locked;
int GdipBitmapLockBits(void*,LockRect*,UINT,int,Locked*);
int GdipBitmapUnlockBits(void*,Locked*);
static UINT mw,mh;
static HWND owner;
static int present;
static wchar_t current[260],staging[260],pack[260],pending[260];
static struct {
    Progress progress;
    LPCWSTR image,copyFrom;
    int copied;
    int ok;
    void *bitmap;
    SourceTag tag;
    LPCWSTR error;
} task;

// Flatten transparent PNG pixels against the application's map background.
// The unmodified PNG stays in Maps for rebuilds and export.
static DWORD opaque(DWORD c){
    DWORD alpha=c>>24;
    if(alpha==255)return c&0xffffff;
    const DWORD base=((INK&255)<<16)|(INK&0xff00)|(INK>>16);
    DWORD out=0;
    for(int shift=0;shift<24;shift+=8){
        DWORD v=((c>>shift)&255)*alpha+((base>>shift)&255)*(255-alpha);
        out|=((v+127)/255)<<shift;
    }
    return out;
}
static int read_tile(int x,int y,int w,int h,DWORD *out){
    LockRect r={x,y,w,h};Locked data={0};
    if(GdipBitmapLockBits(task.bitmap,&r,1,0x26200a,&data))return 0;
    for(int j=0;j<h;j++){
        DWORD *src=(DWORD*)((unsigned char*)data.pixels+(long long)j*data.stride);
        for(int i=0;i<w;i++)out[j*SIDE+i]=opaque(src[i]);
    }
    return !GdipBitmapUnlockBits(task.bitmap,&data);
}
static DWORD WINAPI prepare_png(void *unused){
    (void)unused;
    WPARAM token=0;
    Startup input={1,NULL,0,0};
    DWORD format[4];UINT w=0,h=0;
    if(task.copyFrom){
        task.error=L"Cannot copy the PNG. Check drive space, access and any leftover Maps\\.import.tmp file.";
        if(!CopyFileW(task.copyFrom,task.image,1))return 0;
        task.copied=1;
    }
    task.error=L"Cannot read this image. Choose a valid PNG.";
    if(task.progress.cancel||!source_tag(task.image,&task.tag))return 0;
    if(GdiplusStartup(&token,&input,NULL))return 0;
    void *bmp=NULL;
    if(!GdipLoadImageFromFile(task.image,&bmp)){
        task.bitmap=bmp;
        if(!GdipGetImageRawFormat(bmp,format)&&format[0]==0xb96b3caf&&
           !GdipGetImageWidth(bmp,&w)&&!GdipGetImageHeight(bmp,&h)&&w&&h){
            task.error=L"Image exceeds this build's limit of 65,536 pixels per side.";
            if(w<=MAX_SIDE&&h<=MAX_SIDE){
                task.error=L"Could not prepare tiles. Check available memory, drive space, file size limits and write access.";
                task.ok=build_pack(pending,task.tag,w,h,read_tile,&task.progress);
            }
        }
        GdipDisposeImage(bmp);task.bitmap=NULL;
    }
    GdiplusShutdown(token);return 0;
}
static int prepare_file(LPCWSTR path,LPCWSTR copyFrom){
    task.image=path;task.copyFrom=copyFrom;
    task.copied=task.ok=task.progress.percent=task.progress.cancel=0;
    DeleteFileW(pending);
    HANDLE thread=CreateThread(NULL,0,prepare_png,NULL,0,NULL);
    if(!thread){notice(owner,L"Could not start map preparation.",APP_NAME,48);return 0;}
    if(!wait_import(owner,thread,&task.progress.percent,&task.progress.cancel))task.progress.cancel=1;
    WaitForSingleObject(thread,0xffffffff);CloseHandle(thread);
    if((!task.ok||task.progress.cancel)&&task.copied)DeleteFileW(staging);
    if(task.progress.cancel){if(task.ok)DeleteFileW(pending);return 0;}
    if(!task.ok)notice(owner,task.error,APP_NAME,48);
    return task.ok;
}
void map_close(void){
    int damaged=present&&terrain_failed();
    terrain_close();release_layer();
    if(damaged)DeleteFileW(pack);
    present=0;mw=mh=0;view_layout(view.area,0,0);view_reset();
}
static int reopen(void){
    SourceTag tag;
    present=source_tag(current,&tag)&&terrain_open(pack,tag,owner,&mw,&mh);
    invalidate_terrain();
    return present;
}
static void publish(void){
    if(!MoveFileExW(pending,pack,9)||!reopen()){
        notice(owner,L"PNG saved. The tile cache could not be opened. Check drive access and reopen the world to rebuild.",APP_NAME,48);
    }
}
void map_open(HWND window,LPCWSTR folder){
    map_close();owner=window;
    lstrcpyW(current,folder);lstrcatW(current,L"\\Maps\\Roadmap.png");
    lstrcpyW(staging,folder);lstrcatW(staging,L"\\Maps\\.import.tmp");
    lstrcpyW(pack,folder);lstrcatW(pack,L"\\Maps\\Terrain.rmt");
    lstrcpyW(pending,folder);lstrcatW(pending,L"\\Maps\\Terrain.rmt.tmp");
    if(GetFileAttributesW(current)!=0xffffffff&&!reopen()&&prepare_file(current,NULL))publish();
}
int map_present(void){return present;}
void map_choose(HWND window){
    wchar_t source[260]={0};
    OPENFILENAMEW picker={0};owner=window;
    picker.lStructSize=sizeof(picker);picker.hwndOwner=owner;
    picker.lpstrFile=source;picker.nMaxFile=260;
    picker.lpstrTitle=L"Choose world map";
    picker.lpstrFilter=L"PNG image (*.png)\0*.png\0";
    picker.Flags=0x1808;
    if(!GetOpenFileNameW(&picker))return;
    int same=!lstrcmpiW(current,source);
    if(!same&&GetFileAttributesW(current)!=0xffffffff&&
       notice(owner,L"Replace Maps\\Roadmap.png? Borders will keep their relative positions on the new image.",APP_NAME,0x124)!=6)return;
    if(!prepare_file(same?current:staging,same?NULL:source))return;
    if(!same&&!MoveFileExW(staging,current,9)){
        DeleteFileW(staging);DeleteFileW(pending);
        notice(owner,L"Could not replace the PNG. Previous map kept.",APP_NAME,48);return;
    }
    map_close();publish();
}
void map_layout(RECT area){view_layout(area,present?mw:0,present?mh:0);}
