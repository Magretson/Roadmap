#include "../Projects/delete.c"
#include "disk.h"
BOOL RemoveDirectoryW(LPCWSTR path){return !rmdir(native(path));}
int main(void){
    assert(!mkdir("Worlds",0700));assert(!mkdir("Worlds/Test",0700));
    assert(!mkdir("Worlds/Other",0700));assert(!mkdir("Worlds/Test/Maps",0700));
    FILE *f=fopen("Worlds/Test/Maps/Keep.png","w");fputs("example",f);fclose(f);
    assert(!delete_world(L"Worlds",L"Test",L"test"));
    assert(!delete_world(L"Worlds",L"Test",L"Test "));
    assert(!delete_world(L"Worlds",L"Test",L"Tes"));
    assert(!delete_world(L"Worlds",L"Test",L""));
    assert(!delete_world(L"Worlds",L"..",L".."));
    assert(!access("Worlds/Test/Maps/Keep.png",F_OK));
    assert(delete_world(L"Worlds",L"Test",L"Test"));
    assert(access("Worlds/Test",F_OK)!=0&&!access("Worlds/Other",F_OK));
    return 0;
}
