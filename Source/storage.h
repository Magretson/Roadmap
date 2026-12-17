#include "Interface/prompt.h"
#include "application.h"
// All paths are rebuilt from the executable location on each launch.
static wchar_t root[512], worlds[512], settings[512], logfile[512];
static void path(wchar_t *out,LPCWSTR leaf){
    lstrcpyW(out,root); lstrcatW(out,leaf);
}
static void warning(HWND h,LPCWSTR message){
    HANDLE f=CreateFileW(logfile,4,3,NULL,4,128,NULL);
    if(f!=(HANDLE)-1){
        DWORD n=0,written;
        while(message[n]) n++;
        WriteFile(f,message,n*2,&written,NULL);
        WriteFile(f,L"\r\n",4,&written,NULL);
        CloseHandle(f);
    }
    notice(h,message,APP_NAME,48);
}
static BOOL folder(LPCWSTR name){
    wchar_t buf[512];
    path(buf,name);
    if(CreateDirectoryW(buf,NULL)) return 1;
    DWORD attr=GetFileAttributesW(buf);
    return attr!=0xffffffff && (attr&16);
}
static BOOL prepare(void){
    DWORD len=GetModuleFileNameW(NULL,root,512);
    if(!len || len>=512) return 0;
    while(len && root[len-1]!=L'\\') len--;
    if(!len || len>220) return 0;
    root[len]=0;
    path(worlds,APP_WORLDS); path(settings,APP_SETTINGS); path(logfile,APP_LOGFILE);
    if(!folder(APP_LOGS) || !folder(APP_WORLDS) || !folder(APP_CONFIG) || !folder(L"Program") || !folder(L"Resources")) return 0;
    return 1;
}
static int readSetting(LPCWSTR key,int fallback){
    return (int)GetPrivateProfileIntW(APP_SECTION,key,fallback,settings);
}
static BOOL saveSetting(LPCWSTR key,int value){
    wchar_t buf[32];
    wsprintfW(buf,L"%d",value);
    return WritePrivateProfileStringW(APP_SECTION,key,buf,settings);
}
