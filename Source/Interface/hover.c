#include "hover.h"
#include "../Maps/borders.h"

static HWND target;
static int shown=-1,pending=-1,ax,ay,leaving;
static DWORD since,depart;
static RECT cardBox;
int hover_id(void){return shown;}
int hover_over(int x,int y){
    return shown>=0&&x>=cardBox.left&&x<cardBox.right&&y>=cardBox.top&&y<cardBox.bottom;
}
void hover_clear(void){
    if(target){KillTimer(target,771);if(shown>=0)InvalidateRect(target,NULL,0);}
    target=NULL;shown=pending=-1;leaving=0;
}
void hover_update(HWND h,int id,int x,int y){
    if(hover_over(x,y)||id<0||id==shown){
        if(id==shown||hover_over(x,y))leaving=0;
        if(id<0)pending=-1;
        return;
    }
    if(id!=pending){since=GetTickCount();pending=id;}
    ax=x;ay=y;
    if(!target){target=h;SetTimer(h,771,70,NULL);}
}
void hover_poll(HWND h,RECT area,int scale){
    if(!target||!IsWindowEnabled(h))return;
    POINT p;GetCursorPos(&p);ScreenToClient(h,&p);
    if(p.x<area.left||p.x>=area.right){hover_clear();return;}
    DWORD now=GetTickCount();
    if(shown>=0){
        if(hover_over(p.x,p.y)||(inside_map(p.x,p.y)&&border_hit(shown,p.x,p.y))){
            leaving=0;return;
        }
        if(!leaving){leaving=1;depart=now;}
        if(now-depart<350)return;
        shown=-1;leaving=0;InvalidateRect(h,NULL,0);
    }
    if(pending<0||!inside_map(p.x,p.y)||!border_hit(pending,p.x,p.y)){hover_clear();return;}
    if(now-since<1500)return;
    int w=318*scale/100,hgt=208*scale/100;
    if(w>area.right-area.left)w=area.right-area.left;
    if(hgt>area.bottom-area.top)hgt=area.bottom-area.top;
    int x=ax-w/2,y=ay-hgt-6;
    if(y<area.top)y=ay+6;
    if(y+hgt>area.bottom)y=area.bottom-hgt;
    if(x<area.left)x=area.left;
    if(x+w>area.right)x=area.right-w;
    cardBox.left=x;cardBox.right=x+w;cardBox.top=y;cardBox.bottom=y+hgt;
    shown=pending;pending=-1;InvalidateRect(h,NULL,0);
}
static void card_text(HDC dc,LPCWSTR s,RECT r,int size,DWORD colour,UINT flags){
    HFONT f=CreateFontW(-size,0,0,0,500,0,0,0,1,0,0,5,0,APP_UI_FONT);
    HANDLE old=SelectObject(dc,f);SetBkMode(dc,1);SetTextColor(dc,colour);
    DrawTextW(dc,s,-1,&r,flags|0x8800);SelectObject(dc,old);DeleteObject(f);
}
void hover_paint(HDC dc,int scale){
    if(shown<0||shown>=region_count)return;
    Border *b=&regions[shown];RECT r=cardBox;
    HBRUSH bg=CreateSolidBrush(0x382e22);FillRect(dc,&r,bg);DeleteObject(bg);
    r.bottom=r.top+3;bg=CreateSolidBrush(GOLD);FillRect(dc,&r,bg);DeleteObject(bg);
    int pad=14*scale/100;r.left+=pad;r.right-=pad;r.top+=pad;r.bottom=r.top+2*pad;
    card_text(dc,b->name,r,19*scale/100,GOLD,0x24);
    r.top=r.bottom+pad/2;r.bottom=cardBox.bottom-3*pad;
    card_text(dc,b->summary[0]?b->summary:L"No summary yet",r,15*scale/100,LIGHT,0x10|0x2000);
    r.top=r.bottom+pad/2;r.bottom=cardBox.bottom-pad/2;
    card_text(dc,b->link[0]?b->link:L"Open document  \x2192",r,pad,MUTED,0x24);
}
