// Run in a disposable directory. Map the small Win32 file API subset to POSIX.
#include <assert.h>
#include <dirent.h>
#include <sys/stat.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include "../Projects/tree.c"
#include "../Interface/workspace.c"
static DWORD error;
static int openedDoc;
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
    FILE *file=fopen(native(p),d==1?"wbx":"rb");return file?file:(HANDLE)-1;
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
int MessageBoxW(HWND h,LPCWSTR m,LPCWSTR a,UINT u){assert(0);return 0;}
BOOL ShowWindow(HWND h,int mode){return 1;}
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
    side=280;zoom=100;opened=1;slots=15;refresh(0);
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
