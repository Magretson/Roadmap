#include <stdlib.h>
#include "../Maps/borders.c"
#include "../Maps/overlay.c"
#include "../Interface/atlas.c"
#include "disk.h"
#include "../Interface/hover.c"
static int decision=1,prompts,placeholder;
static DWORD fakeClock;
static POINT cursor;
DWORD GetTickCount(void){return fakeClock;}
BOOL GetCursorPos(POINT *p){*p=cursor;return 1;}
BOOL IsWindowEnabled(HWND h){return 1;}
WPARAM SetTimer(HWND h,WPARAM id,UINT ms,void *f){return id;}
BOOL KillTimer(HWND h,WPARAM id){return 1;}
Entry items[MAX_ITEMS+1];int item_count;
int item_relative(int i,wchar_t *s){return 0;}
void workspace_hide(void){}
void menu_placeholder(void){placeholder++;}
int prompt(HWND h,LPCWSTR title,LPCWSTR msg,LPCWSTR a,LPCWSTR b,LPCWSTR c){prompts++;return decision;}
static void stroke(int a,int b,int c,int d,int close){
    atlas_mouse(0x201,1,a+(b<<16));
    for(int i=a+1;i<c;i++)atlas_mouse(0x200,1,i+(b<<16));
    atlas_mouse(0x200,1,c+(b<<16));
    atlas_mouse(0x200,1,c+(d<<16));
    atlas_mouse(0x200,1,a+(d<<16));
    if(close)atlas_mouse(0x200,1,a+(b<<16));
    atlas_mouse(0x202,0,a+((close?b:d)<<16));
}
static int warnings;
static wchar_t fields[2][610];
int wsprintfW(wchar_t *out,LPCWSTR fmt,...){lstrcpyW(out,L"New");return 3;}
int notice(HWND h,LPCWSTR m,LPCWSTR title,UINT flags){if(flags==48)warnings++;return 6;}
BOOL ShowWindow(HWND h,int show){return 1;}
BOOL MoveWindow(HWND h,int x,int y,int w,int v,BOOL paint){return 1;}
BOOL SetWindowTextW(HWND h,LPCWSTR s){
    if(h==ctl[NAME_EDIT]||h==ctl[NOTES_EDIT])lstrcpyW(fields[h==ctl[NOTES_EDIT]],s);
    return 1;
}
int GetWindowTextW(HWND h,wchar_t *s,int n){lstrcpyW(s,fields[h==ctl[NOTES_EDIT]]);return lstrlenW(s);}
BOOL TrackMouseEvent(void *p){return 1;}
BOOL ScreenToClient(HWND h,POINT *p){return 1;}
LRESULT SendMessageW(HWND h,UINT m,WPARAM w,LPARAM l){return 0;}
BOOL DeleteObject(HGDIOBJ obj){return 1;}
HFONT CreateFontW(int a,int b,int c,int d,int e,DWORD f,DWORD g,DWORD h,DWORD i,DWORD j,DWORD k,DWORD l,DWORD m,LPCWSTR n){return (HFONT)1;}
int map_present(void){return 1;}
void map_choose(HWND h){}
void map_layout(RECT r){view_layout(r,1000,700);}
static LPARAM xy(int x,int y){return x+(y<<16);}
static void click(int x,int y){
    assert(atlas_mouse(0x201,0,xy(x,y)));
    assert(atlas_mouse(0x202,0,xy(x,y)));
}
static DWORD pixels[800][1000];
static void render(int hot){
    memset(pixels,0,sizeof(pixels));
    for(int i=0;i<region_count;i++)for(int j=0;j<regions[i].count;j++)
        screenPts[i][j]=on_screen(regions[i].pt[j]);
    raster(&pixels[0][0],1000,800,0,0,hot,-1,10);
}
int main(void){
    for(int i=ATLAS_FIRST;i<=LAST_COLOUR;i++)ctl[i]=(HWND)(LONG_PTR)i;
    assert(!mkdir("Atlas",0700)&&!mkdir("Atlas/Maps",0700));
    ownerMap=(HWND)1;atlas_open(L"Atlas");assert(accessible&&!borders);
    atlas_layout(1000,800,100,0);
    atlas_menu();layout();atlas_command(BORDER_MODE);atlas_command(ADD_SHAPE);
    stroke(100,200,500,500,0);
    assert(region_count==1&&!regions[0].closed);
    render(-1);assert(!pixels[300][300]);
    atlas_command(FINISH);assert(warnings==1&&panel==DETAIL);
    atlas_command(SAVE_DETAILS);
    assert(borders_load(L"Atlas")&&regions[0].count==4&&!regions[0].closed);
    Frame before=view;
    click(500,250);assert(choice==0);
    fakeClock+=75;atlas_mouse(0x113,TOOLS_TIMER,0);
    assert(right_cover()>0&&right_cover()<panelWidth&&!memcmp(&view,&before,sizeof(view)));
    fakeClock+=100;atlas_mouse(0x113,TOOLS_TIMER,0);
    assert(right_cover()==panelWidth&&!memcmp(&view,&before,sizeof(view)));
    atlas_mouse(0x201,0,xy(880,300));atlas_mouse(0x202,0,xy(880,300));
    assert(panel==DETAIL&&choice==0&&!held);
    atlas_command(EDIT_SHAPE);
    fakeClock+=200;atlas_mouse(0x113,TOOLS_TIMER,0);
    assert(!right_cover()&&!memcmp(&view,&before,sizeof(view)));
    fakeClock=0;
    atlas_mouse(0x201,1,xy(100,500));atlas_mouse(0x200,1,xy(100,200));atlas_mouse(0x202,0,xy(100,200));
    assert(regions[0].closed&&panel==DETAIL);
    lstrcpyW(fields[0],L"Ås");lstrcpyW(fields[1],L"First claim");
    atlas_command(SAVE_DETAILS);
    atlas_command(ADD_SHAPE);stroke(300,300,600,600,1);
    assert(panel==DETAIL&&region_count==2);atlas_command(SAVE_DETAILS);
    render(-1);
    assert(pixels[250][150]&&!pixels[180][150]);
    assert(pixels[360][360]!=pixels[360][370]);
    assert(pixels[360][360]==pixels[370][350]);
    assert(pixels[360][360]==pixels[360][380]);
    DWORD old=pixels[250][150];render(0);assert(pixels[250][150]!=old);
    click(360,360);assert(disputed&&choice==1);atlas_command(NEXT_CLAIM);assert(choice==0);
    atlas_command(EDIT_SHAPE);
    click(300,200);assert(regions[0].count==5);
    atlas_mouse(0x201,0,xy(300,200));atlas_mouse(0x200,1,xy(300,150));atlas_mouse(0x202,0,xy(300,150));
    assert(on_screen(regions[0].pt[1]).y==150);
    atlas_mouse(0x204,0,xy(300,150));assert(regions[0].count==4);
    atlas_command(FINISH);atlas_command(SAVE_DETAILS);
    assert(borders_load(L"Atlas")&&region_count==2);
    assert(regions[0].name[0]==197&&regions[0].summary[0]=='F');
    POINT p=on_map(390,385);
    int x=view.x,y=view.y;view_pan(15,15);assert(view.x==x&&view.y==y);
    for(int j=0;j<5;j++)view_zoom(390,385,1);
    POINT q=on_screen(p);assert(abs(q.x-390)<4&&abs(q.y-385)<4);
    view_pan(20,-22);POINT now=on_screen(p);
    assert(abs(now.x-q.x-20)<=1&&abs(now.y-q.y+22)<=1);
    assert(border_hit(0,now.x,now.y)&&border_hit(1,now.x,now.y));
    render(-1);assert(pixels[now.y][now.x]!=pixels[now.y][now.x+10]);
    view_reset();assert(view.x==x&&view.y==y);
    cursor.x=200;cursor.y=280;
    hover_update(ownerMap,0,200,280);fakeClock=1400;hover_poll(ownerMap,area,100);assert(hover_id()<0);
    fakeClock=1600;hover_poll(ownerMap,area,100);assert(hover_id()==0);
    cursor.x=cardBox.left+15;cursor.y=cardBox.top+15;
    fakeClock=2300;hover_poll(ownerMap,area,100);assert(hover_id()==0);
    atlas_mouse(0x201,1,xy(cursor.x,cursor.y));assert(placeholder==1);
    atlas_layout(1000,800,100,0);
    cursor.x=200;cursor.y=280;hover_update(ownerMap,0,200,280);fakeClock=4000;hover_poll(ownerMap,area,100);
    cursor.x=910;cursor.y=680;hover_poll(ownerMap,area,100);
    fakeClock=4200;hover_poll(ownerMap,area,100);assert(hover_id()==0);
    fakeClock=4450;hover_poll(ownerMap,area,100);assert(hover_id()<0);
    click(520,420);atlas_command(REDRAW_BTN);stroke(200,200,700,600,0);
    assert(regions[1].closed&&on_screen(regions[1].pt[0]).x==300);
    stroke(200,200,700,600,1);assert(regions[1].closed&&regions[1].pt[0].x<230000&&panel==DETAIL);
    assert(!mkdir("Atlas/Documents",0700));
    FILE *doc=fopen("Atlas/Documents/Notes.txt","w");fputs("safe",doc);fclose(doc);
    lstrcpyW(regions[1].link,L"Notes.txt");assert(borders_save());
    assert(borders_load(L"Atlas")&&regions[1].link[0]=='N');
    atlas_command(ERASE_SHAPE);assert(access("Atlas/Documents/Notes.txt",F_OK)==0);
    assert(borders_load(L"Atlas")&&region_count==1);
    assert(!mkdir("B",0700)&&!mkdir("B/Maps",0700));
    assert(borders_load(L"B")&&region_count==0);
    assert(borders_load(L"Atlas")&&region_count==1);
    atlas_command(ADD_SHAPE);
    for(int keep=1;keep>=0;keep--){
        decision=!keep;prompts=0;
        atlas_mouse(0x201,1,xy(300,300));
        atlas_mouse(0x200,1,xy(300,150));
        atlas_mouse(0x200,1,xy(650,150));
        atlas_mouse(0x200,1,xy(650,600));
        atlas_mouse(0x200,1,xy(180,600));
        atlas_mouse(0x200,1,xy(180,220));
        atlas_mouse(0x202,0,xy(420,220));
        assert(prompts==1&&regions[choice].closed);
        assert(borders_load(L"Atlas")&&!!regions[choice].walls==keep);
        atlas_command(SAVE_DETAILS);atlas_command(ADD_SHAPE);
    }
    FILE *f=fopen("Atlas/Maps/Borders.rdb","wb");
    DWORD oldTag=0x31424452,n=1;
    fwrite(&oldTag,4,1,f);fwrite(&n,4,1,f);
    fwrite(regions,HEAD+regions[0].count*sizeof(POINT),1,f);fclose(f);
    assert(borders_load(L"Atlas")&&region_count==1&&!regions[0].walls);
    f=fopen("Atlas/Maps/Borders.rdb","wb");assert(f);fputs("bad",f);fclose(f);
    assert(!borders_load(L"Atlas")&&!borders_save());
    return 0;
}
