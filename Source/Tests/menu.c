#include <assert.h>
#include "../Interface/main_menu.c"
static int visible[BACK+1],count,closed,errors,attempts;
static HWND focused;
static int indexOf(HWND h){return (int)(LONG_PTR)h;}
BOOL ShowWindow(HWND h,int mode){visible[indexOf(h)]=mode;return 1;}
BOOL MoveWindow(HWND h,int x,int y,int w,int d,BOOL paint){return 1;}
HWND SetFocus(HWND h){focused=h;return h;}
HWND GetFocus(void){return focused;}
BOOL InvalidateRect(HWND h,RECT *r,BOOL b){return 1;}
BOOL SetWindowTextW(HWND h,LPCWSTR s){return 1;}
int GetWindowTextW(HWND h,wchar_t *s,int n){s[0]='A';s[1]=0;return 1;}
BOOL PostMessageW(HWND h,UINT m,WPARAM w,LPARAM l){closed=m==16;return 1;}
int notice(HWND h,LPCWSTR a,LPCWSTR b,UINT u){errors++;return 1;}
LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){return 0;}
BOOL DeleteObject(HGDIOBJ obj){return 1;}
HFONT CreateFontW(int a,int b,int c,int d,int e,DWORD f,DWORD g,DWORD h,DWORD i,DWORD j,DWORD k,DWORD l,DWORD m,LPCWSTR n){return (HFONT)1;}
LPCWSTR create_world(LPCWSTR base,LPCWSTR name){attempts++;return attempts==1?L"Duplicate":NULL;}
int list_worlds(LPCWSTR base,int (*add)(LPCWSTR)){return count;}
int workspace_open(LPCWSTR a,LPCWSTR b){return 1;}
void workspace_layout(int w,int h,int z){}
void workspace_command(WPARAM cmd){}
int prompt(HWND a,LPCWSTR b,LPCWSTR c,LPCWSTR d,LPCWSTR e,LPCWSTR f){return 0;}
LPCWSTR confirmed_name(void){return L"";}
int delete_world(LPCWSTR a,LPCWSTR b,LPCWSTR c){assert(0);return 0;}
int main(void){
    for(int i=CREATE;i<=BACK;i++)controls[i]=(HWND)(LONG_PTR)i;
    show_page(HOME);
    assert(visible[CREATE]&&visible[LOAD]&&visible[OPTIONS]&&visible[QUIT]&&!visible[BACK]);
    menu_command(LOAD);assert(page==LOAD_PAGE&&!visible[WORLD_LIST]&&visible[BACK]);
    menu_command(BACK);menu_command(CREATE);
    assert(page==CREATE_PAGE&&visible[NAME_FIELD]&&visible[SUBMIT]&&visible[BACK]);
    menu_command(SUBMIT);assert(errors==1&&page==CREATE_PAGE);
    menu_command(SUBMIT);assert(page==IN_WORLD&&!visible[BACK]&&!visible[SUBMIT]);
    menu_placeholder();assert(page==PROGRESS);menu_command(BACK);assert(page==IN_WORLD);
    count=1;menu_home();menu_command(LOAD);assert(visible[WORLD_LIST]);
    menu_command(65536+WORLD_LIST);assert(page==LOAD_PAGE);menu_command(REMOVE_WORLD);assert(page==LOAD_PAGE);menu_command(OPEN_WORLD);assert(page==IN_WORLD&&attempts==2);
    menu_home();menu_command(OPTIONS);assert(page==PROGRESS&&visible[BACK]);
    menu_command(BACK);menu_command(QUIT);assert(closed);
    return 0;
}
