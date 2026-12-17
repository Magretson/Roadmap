#ifdef _WIN32
#include <windows.h>
#else
#include "../platform.h"
#endif
#include "worlds.h"

LPCWSTR validate_item(LPCWSTR name){
    int n=lstrlenW(name);
    if(!n) return L"Enter a world name.";
    if(n>WORLD_NAME_LIMIT) return L"Use up to 100 characters.";
    if(*name==' ' || name[n-1]==' ' || name[n-1]=='.')
        return L"Remove leading or trailing spaces and any final period.";
    for(int i=0;i<n;i++){
        if(name[i]<32) return L"Control characters cannot be used.";
        for(LPCWSTR p=L"<>:\"/\\|?*";*p;p++)
            if(name[i]==*p) return L"Remove these characters from the name:  < > : \" / \\ | ? *";
    }
    // Windows reserves device names even with extensions.
    wchar_t stem[10]={0};
    int k=0;
    while(name[k] && name[k]!='.') k++;
    while(k && name[k-1]==' ') k--;
    if(k>8) return NULL;
    for(int i=0;i<k;i++){
        wchar_t c=name[i];
        stem[i]=(c>='a' && c<='z')?c-32:c;
    }
    LPCWSTR reserved=L"Windows reserves this name. Choose another one.";
    wchar_t d=stem[3];
    if(k==4 && ((d>='0' && d<='9') || d==178 || d==179 || d==185) &&
        ((stem[0]=='C'&&stem[1]=='O'&&stem[2]=='M') ||
         (stem[0]=='L'&&stem[1]=='P'&&stem[2]=='T'))) return reserved;
    for(LPCWSTR p=L"CON|AUX|NUL|PRN|CONIN$|CONOUT$|";*p;){
        int i=0;
        while(*p!='|'){if(i>=0 && stem[i]==*p)i++;else i=-1;p++;}
        if(i==k)return reserved;
        p++;
    }
    return NULL;
}

static LPCWSTR child(int index){
    switch(index){
        case 0:return L"\\Maps";
        case 1:return L"\\Images";
        case 2:return L"\\Documents";
        case 3:return L"\\Attachments";
        default:return L"\\Backups";
    }
}
LPCWSTR create_world(LPCWSTR base,LPCWSTR name){
    LPCWSTR error=validate_item(name);
    if(error) return error;
    int end=lstrlenW(base)+1+lstrlenW(name);
    if(end+12>=248)return L"Path too long. Shorten the name or move Roadmap closer to the drive root.";
    wchar_t path[260];
    lstrcpyW(path,base);lstrcatW(path,L"\\");lstrcatW(path,name);
    if(!CreateDirectoryW(path,NULL)){
        DWORD code=GetLastError();
        return code==183 || code==80 ? L"That name already exists. Choose a different name." :
            L"Cannot create the world. Check the drive and write permissions.";
    }
    for(int i=0;i<5;i++){
        lstrcpyW(path+end,child(i));
        if(CreateDirectoryW(path,NULL))continue;
        // Only remove empty directories created by this attempt.
        while(i>0){
            lstrcpyW(path+end,child(--i));
            RemoveDirectoryW(path);
        }
        path[end]=0;
        if(!RemoveDirectoryW(path))return L"Creation failed. Check Worlds for a partially created folder.";
        return L"Could not create all folders. Check space and write permissions.";
    }
    return NULL;
}

int list_worlds(LPCWSTR base,int (*add)(LPCWSTR)){
    wchar_t pattern[260];
    if(lstrlenW(base)>256)return -1;
    lstrcpyW(pattern,base);lstrcatW(pattern,L"\\*");
    WIN32_FIND_DATAW record;
    HANDLE search=FindFirstFileW(pattern,&record);
    if(search==(HANDLE)-1)return GetLastError()==2?0:-1;
    int count=0;
    do{
        LPCWSTR s=record.cFileName;
        if((record.dwFileAttributes & (16|2|4|1024))!=16)continue;
        if(s[0]=='.'&&(!s[1]||(s[1]=='.'&&!s[2])))continue;
        if(!add(s)){FindClose(search);return -1;}
        count++;
    }while(FindNextFileW(search,&record));
    DWORD code=GetLastError();
    FindClose(search);
    return code==18?count:-1;
}
