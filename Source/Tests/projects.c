// Simulated Win32 filesystem. Test paths never touch a user's worlds.
#include <assert.h>
#include "../Projects/worlds.c"
static wchar_t paths[6][260];
static int created,fail=-1,entry,mode,seen;
static DWORD error;
static int same(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
int lstrlenW(LPCWSTR s){int i=0;while(s[i])i++;return i;}
wchar_t *lstrcpyW(wchar_t *p,LPCWSTR s){wchar_t *q=p;while((*q++=*s++)){}return p;}
wchar_t *lstrcatW(wchar_t *p,LPCWSTR s){lstrcpyW(p+lstrlenW(p),s);return p;}
DWORD GetLastError(void){return error;}
BOOL CreateDirectoryW(LPCWSTR path,void *x){
    if(created==fail){error=5;return 0;}
    for(int i=0;i<created;i++)if(same(paths[i],path)){error=183;return 0;}
    assert(created<6);
    lstrcpyW(paths[created++],path);return 1;
}
BOOL RemoveDirectoryW(LPCWSTR path){
    assert(created>0&&same(paths[created-1],path));created--;return 1;
}
BOOL FindNextFileW(HANDLE f,WIN32_FIND_DATAW *d){
    LPCWSTR names[]={L".",L"..",L"note.txt",L"hidden",L"junction",L"Alpha",L"Ås"};
    DWORD attributes[]={16,16,32,18,1040,16,16};
    if(entry==7){error=18;return 0;}
    lstrcpyW(d->cFileName,names[entry]);d->dwFileAttributes=attributes[entry++];return 1;
}
HANDLE FindFirstFileW(LPCWSTR p,WIN32_FIND_DATAW *d){
    assert(same(p,L"Worlds\\*"));
    if(mode){error=mode;return (HANDLE)-1;}
    entry=0;FindNextFileW(NULL,d);return (HANDLE)1;
}
BOOL FindClose(HANDLE f){return 1;}
static int collect(LPCWSTR s){assert(same(s,seen?L"Ås":L"Alpha"));seen++;return 1;}
int main(void){
    LPCWSTR bad[]={L"",L" ",L"..",L"..\\Escape",L"A/B",L"E:Drive",L"aux.txt",L"CoM1",L"PRN",L"NUL",L"LPT2",L"Test.",L". ",L" Name",L"Bad?"};
    for(unsigned i=0;i<sizeof(bad)/sizeof(*bad);i++)assert(create_world(L"Worlds",bad[i])&&created==0);
    for(fail=0;fail<6;fail++){assert(create_world(L"Worlds",L"Lost"));assert(created==0);}
    fail=-1;
    assert(!create_world(L"Worlds",L"Ås Vale")&&created==6);
    LPCWSTR expected[]={L"Worlds\\Ås Vale",L"Worlds\\Ås Vale\\Maps",L"Worlds\\Ås Vale\\Images",L"Worlds\\Ås Vale\\Documents",L"Worlds\\Ås Vale\\Attachments",L"Worlds\\Ås Vale\\Backups"};
    assert(create_world(L"Worlds",L"Ås Vale")&&created==6);
    for(int i=0;i<6;i++)assert(same(paths[i],expected[i]));
    mode=2;assert(list_worlds(L"Worlds",collect)==0);
    mode=5;assert(list_worlds(L"Worlds",collect)==-1);
    mode=0;assert(list_worlds(L"Worlds",collect)==2&&seen==2);
    return 0;
}
