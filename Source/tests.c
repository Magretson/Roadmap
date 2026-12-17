// Run with GCC on Linux. Only platform calls used in these tests are simulated.
#include "window.c"
#include <assert.h>
static LPCWSTR exe;
static int folders;
static RECT desktop;
static int equal(LPCWSTR a,LPCWSTR b){while(*a&&*a==*b){a++;b++;}return *a==*b;}
wchar_t *lstrcpyW(wchar_t *p,LPCWSTR s){wchar_t *q=p;while((*q++=*s++)){}return p;}
wchar_t *lstrcatW(wchar_t *p,LPCWSTR s){wchar_t *q=p;while(*q)q++;lstrcpyW(q,s);return p;}
DWORD GetModuleFileNameW(HANDLE h,wchar_t *p,DWORD n){lstrcpyW(p,exe);DWORD i=0;while(p[i])i++;return i;}
BOOL CreateDirectoryW(LPCWSTR p,void *x){folders++;return 1;}
DWORD GetFileAttributesW(LPCWSTR p){return 16;}
HANDLE MonitorFromRect(RECT *r,DWORD n){return (HANDLE)1;}
BOOL GetMonitorInfoW(HANDLE h,MONITORINFO *m){m->rcWork=desktop;return 1;}
int main(void){
    exe=L"E:\\My Folder\\" APP_NAME L".exe";assert(prepare()&&folders==5);
    assert(equal(worlds,L"E:\\My Folder\\Worlds"));
    exe=L"F:\\Ås\\Test\\" APP_NAME L".exe";assert(prepare()&&folders==10);
    assert(equal(settings,L"F:\\Ås\\Test\\Config\\Window.ini"));
    assert(equal(logfile,L"F:\\Ås\\Test\\Logs\\Errors.log"));
    exe=L"file.exe";assert(!prepare());
    desktop=(RECT){0,0,1024,728};
    RECT r={3000,-500,4900,800};fit(&r);
    assert(!r.left&&!r.top&&r.right==1024&&r.bottom==728);
    desktop=(RECT){-1920,0,0,1040};r=(RECT){200,900,850,1400};fit(&r);
    assert(r.left==-650&&r.right==0&&r.top==540&&r.bottom==1040);
    r=(RECT){-900,120,-899,125};fit(&r);
    assert(width(r)==480&&height(r)==340);
    return 0;
}
