// Real pyramid, tile reads, view transforms and worker. POSIX substitutes
// for Windows services, zlib for XPRESS and synthetic BGRA for GDI+.
#include <pthread.h>
#include <stdlib.h>
#include <time.h>
#include "../Maps/map.c"
#include "../Maps/tiles.c"
#define CloseHandle closeFile
#define MoveFileExW moveFile
#include "disk.h"
#undef CloseHandle
#undef MoveFileExW
_Static_assert(sizeof(OPENFILENAMEW)==152,"OPENFILENAMEW x64");
_Static_assert(sizeof(Locked)==32,"BitmapData layout");
static pthread_t importer,loader;
static int signalToken,ready,imports,alerts,failMove,abortJob,noCompression;
static pthread_mutex_t mutex=PTHREAD_MUTEX_INITIALIZER,eventLock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t cond=PTHREAD_COND_INITIALIZER;
void AcquireSRWLockExclusive(SRWLOCK *s){pthread_mutex_lock(&mutex);}
void ReleaseSRWLockExclusive(SRWLOCK *s){pthread_mutex_unlock(&mutex);}
HANDLE CreateEventW(void *p,BOOL a,BOOL b,LPCWSTR c){ready=0;return &signalToken;}
BOOL SetEvent(HANDLE h){
    pthread_mutex_lock(&eventLock);ready=1;pthread_cond_signal(&cond);pthread_mutex_unlock(&eventLock);return 1;
}
static void *load_job(void *p){fetch(NULL);return NULL;}
static void *import_job(void *p){prepare_png(NULL);return NULL;}
HANDLE CreateThread(void *p,WPARAM n,DWORD (*f)(void*),void *a,DWORD b,DWORD *c){
    pthread_t *t=f==fetch?&loader:&importer;
    assert(!pthread_create(t,NULL,f==fetch?load_job:import_job,NULL));return t;
}
DWORD WaitForSingleObject(HANDLE h,DWORD delay){
    if(h==&signalToken){
        pthread_mutex_lock(&eventLock);while(!ready)pthread_cond_wait(&cond,&eventLock);
        ready=0;pthread_mutex_unlock(&eventLock);
    }else assert(!pthread_join(*(pthread_t*)h,NULL));
    return 0;
}
BOOL CloseHandle(HANDLE h){return h==&signalToken||h==&importer||h==&loader||closeFile(h);}
int wait_import(HWND h,HANDLE t,volatile int *percent,volatile int *cancel){return !abortJob;}
WPARAM SetTimer(HWND h,WPARAM id,UINT ms,void *p){return id;}
BOOL KillTimer(HWND h,WPARAM id){return 1;}
BOOL GetFileSizeEx(HANDLE h,LARGE_INTEGER *size){
    struct stat s;if(fstat(fileno(h),&s))return 0;size->QuadPart=s.st_size;return 1;
}
BOOL GetFileTime(HANDLE h,FILETIME *a,FILETIME *b,FILETIME *c){
    c->lo=23;c->hi=5;return 1;
}
BOOL SetFilePointerEx(HANDLE h,LARGE_INTEGER at,LARGE_INTEGER *old,DWORD method){return !fseeko(h,at.QuadPart,0);}
BOOL CopyFileW(LPCWSTR a,LPCWSTR b,BOOL c){
    FILE *f=fopen(native(b),"wbx");if(!f)return 0;fputs("PNG",f);fclose(f);return 1;
}
BOOL MoveFileExW(LPCWSTR a,LPCWSTR b,DWORD flags){return !failMove&&moveFile(a,b,flags);}
void *VirtualAlloc(void *p,WPARAM n,DWORD a,DWORD b){return calloc(1,n);}
BOOL VirtualFree(void *p,WPARAM n,DWORD a){free(p);return 1;}
BOOL CreateCompressor(DWORD x,void *p,void **c){*c=(void*)1;return 1;}
BOOL CreateDecompressor(DWORD x,void *p,void **c){*c=(void*)1;return 1;}
BOOL CloseCompressor(void *p){return 1;}
BOOL CloseDecompressor(void *p){return 1;}
extern int compress2(void*,unsigned long*,void*,unsigned long,int);
extern int uncompress(void*,unsigned long*,void*,unsigned long);
BOOL Compress(void *p,void *s,WPARAM n,void *d,WPARAM cap,WPARAM *out){
    unsigned long len=cap;if(noCompression||compress2(d,&len,s,n,1))return 0;*out=len;return 1;
}
BOOL Decompress(void *p,void *s,WPARAM n,void *d,WPARAM cap,WPARAM *out){
    unsigned long len=cap;if(uncompress(d,&len,s,n))return 0;*out=len;return 1;
}
void invalidate_terrain(void){}
void release_layer(void){}
int notice(HWND h,LPCWSTR m,LPCWSTR t,UINT flags){if(flags==48)alerts++;return 6;}
BOOL GetOpenFileNameW(void *p){lstrcpyW(((OPENFILENAMEW*)p)->lpstrFile,L"original.png");return 1;}
static int width=1537,height=1025,wrong;
static DWORD sourcePixels[PIXELS];
static DWORD pattern(int x,int y){return ((x&255)<<16)|((y&255)<<8)|((x/512)+4*(y/512));}
int GdiplusStartup(WPARAM *t,Startup *p,void *s){*t=1;return 0;}
void GdiplusShutdown(WPARAM t){}
int GdipLoadImageFromFile(LPCWSTR file,void **p){imports++;*p=(void*)1;return 0;}
int GdipGetImageRawFormat(void *p,void *f){*(DWORD*)f=wrong?0:0xb96b3caf;return 0;}
int GdipGetImageWidth(void *p,UINT *w){*w=width;return 0;}
int GdipGetImageHeight(void *p,UINT *h){*h=height;return 0;}
int GdipDisposeImage(void *p){return 0;}
int GdipBitmapLockBits(void *p,LockRect *r,UINT mode,int fmt,Locked *data){
    assert(r->x+r->w<=width&&r->y+r->h<=height);
    for(int y=0;y<r->h;y++)for(int x=0;x<r->w;x++)
        sourcePixels[y*SIDE+x]=0xff000000|pattern(r->x+x,r->y+y);
    data->pixels=sourcePixels;data->stride=4*SIDE;return 0;
}
int GdipBitmapUnlockBits(void *p,Locked *d){return 0;}
static DWORD canvas[1920*1080];
static void settle(int w,int h){
    terrain_render(canvas,0,0,w,h);
    for(int i=0;watching&&i<5000;i++){usleep(1000);terrain_tick(owner);}
    assert(!watching&&!terrain_failed());terrain_render(canvas,0,0,w,h);
}
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1000.+t.tv_nsec/1e6;}
int main(void){
    assert(levels(&building,65536,65536)==21845);
    assert(!levels(&building,65537,2));
    assert(!mkdir("Tiles",0700)&&!mkdir("Tiles/Maps",0700));
    HWND win=(HWND)1;
    map_open(win,L"Tiles");assert(!map_present());
    map_choose(win);assert(map_present()&&!alerts&&imports==1);
    assert(live.header.count==17&&live.last==2);
    map_layout((RECT){0,0,width,height});settle(width,height);
    for(int y=0;y<height;y++)for(int x=0;x<width;x++)assert(canvas[y*width+x]==pattern(x,y));
    assert(overview[0]==0x020200);
    assert(overview[256*SIDE+384]==pattern(1536,1024));
    map_close();map_open(win,L"Tiles");assert(map_present()&&imports==1);
    wrong=1;map_choose(win);assert(map_present()&&alerts==1);wrong=0;
    failMove=1;map_choose(win);assert(map_present()&&alerts==2);failMove=0;
    abortJob=1;map_choose(win);assert(map_present()&&alerts==2);abortJob=0;
    map_close();
    assert(!truncate("Tiles/Maps/Terrain.rmt",16));
    noCompression=1;map_open(win,L"Tiles");assert(map_present()&&live.ref[0].bytes==TILE_BYTES);
    map_close();noCompression=0;
    width=4096;height=2304;map_choose(win);assert(map_present());
    map_layout((RECT){0,0,1920,1080});settle(1920,1080);
    for(int i=0;i<6;i++)view_zoom(960,540,1);
    for(int i=0;i<200;i++){view_pan(i%2?200:-200,0);terrain_render(canvas,0,0,1920,1080);}
    settle(1920,1080);
    double t=now();
    for(int i=0;i<100;i++){view_pan(i%2?1:-1,0);terrain_render(canvas,0,0,1920,1080);}
    printf("CPU tile sampling only: %.2f ms per 1080p pan (100 frames)\n",(now()-t)/100);
    map_close();assert(!worker&&!overview&&!watching);
    if(getenv("LARGE_MAP_TEST")){
        width=16384;height=8192;int w=1920,h=960;
        map_choose(win);assert(map_present());
        assert(live.header.count==683);
        map_layout((RECT){0,0,w,h});settle(w,h);
        for(int i=0;i<10;i++)view_zoom(w/2,h/2,1);
        view_pan(100000,100000);
        for(int row=0;row<9;row++){
            for(int col=0;col<10;col++){
                settle(w,h);
                for(int y=0;y<h;y+=13)for(int x=0;x<w;x+=17){
                    int sx=sample_at(x-view.x,width,view.w),sy=sample_at(y-view.y,height,view.h);
                    assert(canvas[y*w+x]==pattern(sx,sy));
                }
                view_pan(row%2?1800:-1800,0);
            }
            view_pan(0,-920);
        }
        int k,cached,readyCount,total;
        terrain_info(&k,&cached,&readyCount,&total);
        printf("16K map: %d cached tiles at level %d, %d/%d visible ready.\n",cached,k,readyCount,total);
        assert(k==0&&cached==CAP&&readyCount==total);
        map_close();
        map_open(win,L"Tiles");assert(map_present());
        map_close();
    }
    return 0;
}
