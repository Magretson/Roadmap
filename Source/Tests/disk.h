// Run in a disposable directory. Map the small Win32 file API subset to POSIX.
#include <assert.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
static DWORD error;

static char *native(LPCWSTR path){
    static char names[8][512];static unsigned i;
    char *s=names[++i%8];int n=0;
    while(*path){s[n++]=*path=='\\'?'/':(char)*path;path++;}
    s[n]=0;return s;
}
wchar_t *lstrcpyW(wchar_t *out,LPCWSTR s){wchar_t *p=out;while((*p++=*s++)){}return out;}
int lstrlenW(LPCWSTR s){int i=0;while(s[i])i++;return i;}
wchar_t *lstrcatW(wchar_t *p,LPCWSTR s){lstrcpyW(p+lstrlenW(p),s);return p;}
int lstrcmpiW(LPCWSTR a,LPCWSTR b){return strcasecmp(native(a),native(b));}
DWORD GetLastError(void){return error;}
BOOL CreateDirectoryW(LPCWSTR p,void *unused){return mkdir(native(p),0700)==0;}
DWORD GetFileAttributesW(LPCWSTR p){struct stat s;return stat(native(p),&s)?0xffffffff:S_ISDIR(s.st_mode)?16:32;}
typedef struct {DIR *d;char base[512];} Search;
static Search cursors[32];
static int level;
BOOL FindNextFileW(HANDLE h,WIN32_FIND_DATAW *r){
    Search *s=h;struct dirent *e=readdir(s->d);
    if(!e){error=18;return 0;}
    int i=0;do{r->cFileName[i]=e->d_name[i];}while(e->d_name[i++]);
    char buf[1024];snprintf(buf,sizeof(buf),"%s/%s",s->base,e->d_name);
    struct stat info;assert(!stat(buf,&info));r->dwFileAttributes=S_ISDIR(info.st_mode)?16:32;
    return 1;
}
HANDLE FindFirstFileW(LPCWSTR p,WIN32_FIND_DATAW *r){
    Search *s=&cursors[level++];strcpy(s->base,native(p));s->base[strlen(s->base)-2]=0;
    s->d=opendir(s->base);assert(s->d);assert(FindNextFileW(s,r));return s;
}
BOOL FindClose(HANDLE h){level--;return closedir(((Search*)h)->d)==0;}
HANDLE CreateFileW(LPCWSTR p,DWORD a,DWORD b,void *c,DWORD d,DWORD f,HANDLE g){
    FILE *file=fopen(native(p),d==1?"wb+x":"rb");if(!file)error=errno==ENOENT?2:5;return file?file:(HANDLE)-1;
}
BOOL CloseHandle(HANDLE h){return !fclose(h);}
BOOL FlushFileBuffers(HANDLE h){return !fflush(h);}
BOOL ReadFile(HANDLE h,void *buf,DWORD n,DWORD *read,void *x){*read=fread(buf,1,n,h);return 1;}
BOOL WriteFile(HANDLE h,const void *buf,DWORD n,DWORD *written,void *x){*written=fwrite(buf,1,n,h);return 1;}
BOOL MoveFileExW(LPCWSTR a,LPCWSTR b,DWORD flags){
    if(!flags&&!access(native(b),F_OK))return 0;
    return !rename(native(a),native(b));
}
BOOL DeleteFileW(LPCWSTR p){return !unlink(native(p));}
HWND SetFocus(HWND h){return h;}
HWND SetCapture(HWND h){return h;}
BOOL ReleaseCapture(void){return 1;}
BOOL InvalidateRect(HWND h,RECT *r,BOOL b){return 1;}
