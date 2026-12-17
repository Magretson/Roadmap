#include "tree.h"
#include "worlds.h"
Entry items[MAX_ITEMS+1];
int item_count;
static wchar_t docs[260],orderPath[260],tempPath[260];
static wchar_t order[MAX_ITEMS*260+1];
static int rankOf[MAX_ITEMS+1];

static int join(wchar_t *out,LPCWSTR parent,LPCWSTR leaf){
    if(lstrlenW(parent)+lstrlenW(leaf)+1>=248)return 0;
    lstrcpyW(out,parent);lstrcatW(out,L"\\");lstrcatW(out,leaf);return 1;
}
static int path_of(int id,wchar_t *out){
    if(!id){lstrcpyW(out,docs);return 1;}
    if(!path_of(items[id].parent,out))return 0;
    if(lstrlenW(out)+lstrlenW(items[id].name)+1>=248)return 0;
    lstrcatW(out,L"\\");lstrcatW(out,items[id].name);return 1;
}
static void insert(int id,int parent,int before){
    int *link=&items[parent].first;
    while(*link && *link!=before)link=&items[*link].next;
    items[id].next=*link;*link=id;items[id].parent=parent;
}
static int add_node(int parent,LPCWSTR leaf,int folder,int rank){
    int id=++item_count;
    Entry *e=&items[id];
    e->first=e->next=0;e->expanded=1;e->folder=folder;
    lstrcpyW(e->name,leaf);
    rankOf[id]=rank;
    int at=items[parent].first;
    while(at && rankOf[at]<=rank)at=items[at].next;
    insert(id,parent,at);return id;
}
static int rank_for(LPCWSTR relative){
    int i=0;
    while(order[i]){
        if(!lstrcmpiW(order+i,relative))return i;
        i+=lstrlenW(order+i)+1;
    }
    return MAX_ITEMS*260+1;
}
static int scan(int parent,LPCWSTR base){
    wchar_t path[260];WIN32_FIND_DATAW data;
    if(!join(path,base,L"*"))return 0;
    HANDLE f=FindFirstFileW(path,&data);
    if(f==(HANDLE)-1)return GetLastError()==2;
    int ok=1;
    do{
        LPCWSTR leaf=data.cFileName;
        if(data.dwFileAttributes&(2|4|1024))continue;
        if(leaf[0]=='.'&&(!leaf[1]||(leaf[1]=='.'&&!leaf[2])))continue;
        int folder=(data.dwFileAttributes&16)!=0,n=lstrlenW(leaf);
        if(!folder && (n<=4||lstrcmpiW(leaf+n-4,L".txt")))continue;
        if(item_count>=MAX_ITEMS||!join(path,base,leaf)){ok=0;continue;}
        int id=add_node(parent,leaf,folder,rank_for(path+lstrlenW(docs)+1));
        if(folder&&!scan(id,path))ok=0;
    }while(FindNextFileW(f,&data));
    if(GetLastError()!=18)ok=0;
    FindClose(f);return ok;
}
static int directory(LPCWSTR p){
    if(CreateDirectoryW(p,NULL))return 1;
    return (GetFileAttributesW(p)&(16|1024))==16;
}
int tree_open(LPCWSTR world){
    wchar_t maps[260];
    item_count=0;items[0].first=0;items[0].expanded=items[0].folder=1;
    lstrcpyW(items[0].name,L"Documents");
    if((GetFileAttributesW(world)&(16|1024))!=16 ||
       !join(docs,world,L"Documents")||!join(maps,world,L"Maps")||
       !join(orderPath,world,L"Roadmap.order")||!join(tempPath,world,L"Roadmap.order.tmp")||
       !directory(docs)||!directory(maps))return 0;
    order[0]=0;
    HANDLE f=CreateFileW(orderPath,0x80000000,1,NULL,3,128,NULL);
    if(f!=(HANDLE)-1){
        DWORD bytes=0;
        if(!ReadFile(f,order,sizeof(order)-2,&bytes,NULL))bytes=0;
        CloseHandle(f);
        order[bytes/2]=0;
        if(bytes>=2 && order[bytes/2-1]!=0)order[0]=0;
    }
    return scan(0,docs);
}
// The index stores only paths relative to Documents. The disk tree is authoritative.
static LPCWSTR persist(void){
    wchar_t path[260];int used=0;
    LPCWSTR error=L"Item saved, but sidebar order could not be saved. Check write access and Roadmap.order.tmp.";
    for(int parent=0;parent<=item_count;parent++){
        for(int id=items[parent].first;id;id=items[id].next){
            if(!path_of(id,path))return error;
            LPCWSTR leaf=path+lstrlenW(docs)+1;
            lstrcpyW(order+used,leaf);used+=lstrlenW(leaf)+1;
            rankOf[id]=used-1;
        }
    }
    order[used]=0;
    HANDLE f=CreateFileW(tempPath,0x40000000,0,NULL,1,128,NULL);
    if(f==(HANDLE)-1)return error;
    DWORD bytes=used*2,written=0;
    int ok=WriteFile(f,order,bytes,&written,NULL)&&written==bytes&&FlushFileBuffers(f);
    CloseHandle(f);
    if(ok&&MoveFileExW(tempPath,orderPath,9))return NULL;
    DeleteFileW(tempPath);return error;
}
LPCWSTR tree_add(int parent,LPCWSTR name,int folder,int *result){
    *result=0;
    if(item_count>=MAX_ITEMS)return L"This world has reached 4096 sidebar items.";
    if(parent<0||parent>item_count||!items[parent].folder)return L"Select a folder.";
    if(validate_item(name))return L"Use a valid Windows name of 1 to 100 characters.";
    wchar_t base[260],path[260],leaf[110];
    lstrcpyW(leaf,name);
    int n=lstrlenW(leaf);
    if(!folder && (n<=4||lstrcmpiW(leaf+n-4,L".txt")))lstrcatW(leaf,L".txt");
    if(!path_of(parent,base)||!join(path,base,leaf))return L"Choose a shorter name or a shallower folder.";
    int ok;
    if(folder)ok=CreateDirectoryW(path,NULL);
    else{
        HANDLE f=CreateFileW(path,0x40000000,0,NULL,1,128,NULL);
        ok=f!=(HANDLE)-1;
        if(ok)CloseHandle(f);
    }
    if(!ok)return L"Could not create this item. Check for duplicate names and write access.";
    *result=add_node(parent,leaf,folder,MAX_ITEMS*260+1);
    items[parent].expanded=1;
    return persist();
}
static int below(int id,int ancestor){
    while(id && id!=ancestor)id=items[id].parent;
    return id==ancestor;
}
LPCWSTR tree_move(int id,int parent,int before){
    if(id<1||id>item_count||parent<0||parent>item_count||!items[parent].folder||
       before<0||before>item_count||(before&&items[before].parent!=parent))
        return L"Choose a valid destination.";
    if(below(parent,id))return L"A folder cannot be moved inside itself.";
    Entry *e=&items[id];
    if(before==id||(parent==e->parent&&before==e->next))return NULL;
    if(parent!=e->parent){
        wchar_t old[260],base[260],dest[260],child[260];
        LPCWSTR tooLong=L"This move would make a path too long.";
        if(!path_of(id,old)||!path_of(parent,base)||!join(dest,base,e->name))return tooLong;
        for(int i=1;i<=item_count;i++)if(below(i,id)){
            if(!path_of(i,child)||lstrlenW(child)-lstrlenW(old)+lstrlenW(dest)>=248)return tooLong;
        }
        if(!MoveFileExW(old,dest,0))return L"Cannot move this item. Check the destination name and write access.";
    }
    int *link=&items[e->parent].first;
    while(*link!=id)link=&items[*link].next;
    *link=e->next;insert(id,parent,before);items[parent].expanded=1;
    return persist();
}
int item_relative(int id,wchar_t *out){
    wchar_t buf[260];
    if(id<=0||id>item_count||!path_of(id,buf))return 0;
    lstrcpyW(out,buf+lstrlenW(docs)+1);return 1;
}
