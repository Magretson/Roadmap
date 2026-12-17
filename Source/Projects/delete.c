#include "../native.h"
#include "../Interface/prompt.h"
#include "worlds.h"

// Only operate on the selected immediate child. Reject links and junctions
// throughout the tree, including the root. Check everything before removal.
static int ordinary_dir(LPCWSTR path){
    DWORD a=GetFileAttributesW(path);
    return a!=0xffffffff && (a&(16|1024))==16;
}
static int walk_world(wchar_t *path,int erase){
    int end=lstrlenW(path);
    if(end>245||!ordinary_dir(path))return 0;
    lstrcatW(path,L"\\*");
    WIN32_FIND_DATAW d;HANDLE h=FindFirstFileW(path,&d);
    path[end]=0;
    if(h==(HANDLE)-1)return GetLastError()==2&&(!erase||RemoveDirectoryW(path));
    int ok=1;
    do{
        LPCWSTR s=d.cFileName;
        if(*s=='.'&&(!s[1]||(s[1]=='.'&&!s[2])))continue;
        if((d.dwFileAttributes&1024)||end+lstrlenW(s)+2>=260){ok=0;break;}
        lstrcatW(path,L"\\");lstrcatW(path,s);
        if(d.dwFileAttributes&16)ok=walk_world(path,erase);
        else if(d.dwFileAttributes&1)ok=0;
        else if(erase)ok=DeleteFileW(path);
        path[end]=0;
        if(!ok)break;
    }while(FindNextFileW(h,&d));
    if(GetLastError()!=18)ok=0;
    FindClose(h);
    return ok&&(!erase||RemoveDirectoryW(path));
}
int delete_world(LPCWSTR base,LPCWSTR name,LPCWSTR typed){
    if(!exact_name(name,typed)||validate_item(name)||!ordinary_dir(base)||
       lstrlenW(base)+lstrlenW(name)>244)return 0;
    wchar_t path[260];lstrcpyW(path,base);lstrcatW(path,L"\\");lstrcatW(path,name);
    return walk_world(path,0)&&walk_world(path,1);
}
