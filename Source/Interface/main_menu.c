#include "../Interface/prompt.h"
#ifdef _WIN32
#include <windows.h>
#else
#include "../platform.h"
#endif
#include "../application.h"
#include "../Projects/worlds.h"
#include "main_menu.h"
#include "workspace.h"
#include "atlas.h"

enum Page { HOME, CREATE_PAGE, LOAD_PAGE, PROGRESS, IN_WORLD };
enum Control { CREATE=101, LOAD, OPTIONS, QUIT, NAME_FIELD, SUBMIT, WORLD_LIST, OPEN_WORLD, REMOVE_WORLD, BACK };
static enum Page page;
static int resume;
static HWND owner, controls[BACK+1];
static LPCWSTR directory;
static int scale=100, total, clientW, clientH;
static HFONT textFont;
static int unit(int x){return x*scale/100;}
static int width(RECT r){return r.right-r.left;}
static int height(RECT r){return r.bottom-r.top;}
static LPCWSTR caption(int id){
    switch(id){
        case CREATE:return L"Create World";
        case OPEN_WORLD:return L"Open";
        case REMOVE_WORLD:return L"Delete world";
        case LOAD:return L"Load World";
        case OPTIONS:return L"Options";
        case QUIT:return L"Exit";
        case SUBMIT:return L"Create World";
        case BACK:return L"Return";
        default:return L"";
    }
}
static void fill(HDC dc,RECT r,DWORD color){
    HBRUSH b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);
}
static void label(HDC dc,LPCWSTR text,int x,int y,int size,DWORD color,int serif){
    HFONT font=CreateFontW(-unit(size),0,0,0,serif?400:600,0,0,0,1,0,0,5,0,serif?APP_TITLE_FONT:APP_UI_FONT);
    HGDIOBJ old=SelectObject(dc,font);
    RECT r={0,y-unit(size),2*x,y+unit(size)};
    SetBkMode(dc,1);SetTextColor(dc,color);DrawTextW(dc,text,-1,&r,0x825);
    SelectObject(dc,old);DeleteObject(font);
}
static void emblem(HDC dc,RECT r){
    int x=width(r)/2,y=height(r)/2-unit(54);

    // A rising sun and a pair of silhouetted mountain ridges.
    HGDIOBJ sun=CreateSolidBrush(GOLD),shadow=CreateSolidBrush(INK);
    HGDIOBJ pen=CreatePen(0,unit(2),GOLD), oldpen=SelectObject(dc,pen),old=SelectObject(dc,sun);
    int cy=y-unit(102),rad=unit(22);
    Ellipse(dc,x-rad,cy-rad,x+rad,cy+rad);
    SelectObject(dc,shadow);
    for(int j=0;j<2;j++){
        int cx=x+unit(j?19:-10),top=y-unit(j?94:105),base=y-unit(74);
        for(int k=top;k<=base;k++){
            int span=(k-top)*6/5;
            RECT row={cx-span,k,cx+span+1,k+1};FillRect(dc,&row,shadow);
        }
        int span=(base-top)*6/5;
        MoveToEx(dc,cx-span,base,NULL);LineTo(dc,cx,top);LineTo(dc,cx+span,base);
    }
    MoveToEx(dc,x-unit(66),y-unit(74),NULL);LineTo(dc,x+unit(66),y-unit(74));
    SelectObject(dc,old);SelectObject(dc,oldpen);DeleteObject(pen);DeleteObject(sun);DeleteObject(shadow);
    label(dc,APP_NAME,x,y-unit(35),44,LIGHT,1);
    label(dc,APP_BADGE,x,y+unit(5),12,MUTED,0);
}
static void place(int id,int offset,int w,int h){
    MoveWindow(controls[id],(clientW-unit(w))/2,clientH/2+unit(offset),unit(w),unit(h),1);
}

void menu_layout(int w,int h,int factor){
    clientW=w;clientH=h;
    if(!controls[BACK])return;
    if(page==IN_WORLD){workspace_layout(w,h,factor);return;}
    if(!textFont || factor!=scale){
        scale=factor;
        HFONT next=CreateFontW(-unit(17),0,0,0,400,0,0,0,1,0,0,5,0,APP_UI_FONT);
        SendMessageW(controls[NAME_FIELD],0x30,(WPARAM)next,1);
        SendMessageW(controls[WORLD_LIST],0x30,(WPARAM)next,1);
        if(textFont)DeleteObject(textFont);
        textFont=next;
    }
    for(int i=CREATE;i<=QUIT;i++)place(i,-26+(i-CREATE)*50,254,41);
    place(NAME_FIELD,-47,320,33);
    place(SUBMIT,9,320,42);
    place(WORLD_LIST,-107,332,171);
    MoveWindow(controls[OPEN_WORLD],w/2-unit(166),h/2+unit(74),unit(160),unit(39),1);
    MoveWindow(controls[REMOVE_WORLD],w/2+unit(6),h/2+unit(74),unit(160),unit(39),1);
    place(BACK,page==PROGRESS?18:page==CREATE_PAGE?62:126,page==PROGRESS?218:page==CREATE_PAGE?320:332,41);
    InvalidateRect(owner,NULL,0);
}
static int append_world(LPCWSTR name){
    return SendMessageW(controls[WORLD_LIST],0x180,0,(LPARAM)name)>=0;
}
static void show_page(enum Page next){
    page=next;
    for(int i=CREATE;i<=BACK;i++)ShowWindow(controls[i],0);
    menu_layout(clientW,clientH,scale);
    if(page==IN_WORLD){SetFocus(owner);return;}
    int focus=BACK;
    if(page==HOME){
        for(int i=CREATE;i<=QUIT;i++)ShowWindow(controls[i],5);
        focus=CREATE;
    }else{
        if(page==CREATE_PAGE){
            SetWindowTextW(controls[NAME_FIELD],L"");
            ShowWindow(controls[NAME_FIELD],5);
            ShowWindow(controls[SUBMIT],5);
            focus=NAME_FIELD;
        }else if(page==LOAD_PAGE){
            SendMessageW(controls[WORLD_LIST],0x184,0,0);
            total=list_worlds(directory,append_world);
            if(total>0){
                ShowWindow(controls[WORLD_LIST],5);
                ShowWindow(controls[OPEN_WORLD],5);
                ShowWindow(controls[REMOVE_WORLD],5);
                focus=WORLD_LIST;
            }
        }
        ShowWindow(controls[BACK],5);
    }
    SetFocus(controls[focus]);
    InvalidateRect(owner,NULL,0);
}
int menu_init(HWND h,HINSTANCE app,LPCWSTR base){
    owner=h;directory=base;
    for(int i=CREATE;i<=BACK;i++){
        LPCWSTR kind=L"BUTTON";
        DWORD style=0x4001000b;
        if(i==NAME_FIELD){kind=L"EDIT";style=0x40810080;}
        if(i==WORLD_LIST){kind=L"LISTBOX";style=0x40a10103;}
        controls[i]=CreateWindowExW(0,kind,caption(i),style,0,0,1,1,h,(HMENU)(LONG_PTR)i,app,NULL);
        if(!controls[i])return 0;
    }
    SendMessageW(controls[NAME_FIELD],0xc5,WORLD_NAME_LIMIT+1,0);
    if(!workspace_init(h,app))return 0;
    show_page(HOME);
    return 1;
}
void menu_cleanup(void){
    if(textFont)DeleteObject(textFont);
    workspace_close();
}
void menu_home(void){resume=0;show_page(HOME);}
void menu_placeholder(void){resume=1;show_page(PROGRESS);}
static void enter(LPCWSTR name){
    if(workspace_open(directory,name))show_page(IN_WORLD);
    else notice(owner,L"Cannot open this world. Check folder access, path lengths and the 4096-item limit.",APP_NAME,48);
}
static void load_selected(int erase){
    LRESULT at=SendMessageW(controls[WORLD_LIST],0x188,0,0);
    if(at<0){notice(owner,L"Select a world first.",APP_NAME,48);return;}
    wchar_t name[260]={0};
    if(SendMessageW(controls[WORLD_LIST],0x189,at,(LPARAM)name)<0)return;
    if(!erase){enter(name);return;}
    if(prompt(owner,L"Delete world",L"This permanently deletes the entire folder, including backups. There is no undo. Type the exact name below.",L"Delete",L"Return",name)){
        if(!delete_world(directory,name,confirmed_name()))
            notice(owner,L"Deletion did not finish. Check the folder for remaining files, read-only items, links or long paths.",APP_NAME,48);
        show_page(LOAD_PAGE);
    }else SetFocus(controls[WORLD_LIST]);
}
int menu_mouse(UINT msg,WPARAM w,LPARAM l){
    return page==IN_WORLD && workspace_mouse(msg,w,l);
}
void menu_command(WPARAM command){
    if(page==IN_WORLD){workspace_command(command);return;}
    int id=command&65535,notification=(int)(command>>16);
    if(id==WORLD_LIST && page==LOAD_PAGE && notification==2){
        load_selected(0);
        return;
    }
    if(notification)return;
    if(page==LOAD_PAGE&&(id==OPEN_WORLD||id==REMOVE_WORLD)){load_selected(id==REMOVE_WORLD);return;}
    if(id==BACK){show_page(resume?IN_WORLD:HOME);resume=0;return;}
    if(page==HOME){
        if(id==CREATE)show_page(CREATE_PAGE);
        if(id==LOAD)show_page(LOAD_PAGE);
        if(id==OPTIONS)show_page(PROGRESS);
        if(id==QUIT)PostMessageW(owner,16,0,0);
    }else if(page==CREATE_PAGE && id==SUBMIT){
        wchar_t name[WORLD_NAME_LIMIT+2];
        GetWindowTextW(controls[NAME_FIELD],name,WORLD_NAME_LIMIT+2);
        LPCWSTR error=create_world(directory,name);
        if(error){
            notice(owner,error,APP_NAME,48);
            SetFocus(controls[NAME_FIELD]);
        }else enter(name);
    }
}
int menu_key(MSG *msg){
    if(page==IN_WORLD)return workspace_key(msg);
    if(msg->message!=256)return 0;
    if(msg->wParam==27 && page!=HOME){menu_command(BACK);return 1;}
    // Let keyboard users browse with arrows and confirm with Enter.
    if(page==LOAD_PAGE && GetFocus()==controls[WORLD_LIST] &&
       (msg->wParam==38 || msg->wParam==40 || msg->wParam==36 || msg->wParam==35)){
        int pos=(int)SendMessageW(controls[WORLD_LIST],0x188,0,0);
        if(msg->wParam==36)pos=0;
        else if(msg->wParam==35)pos=total-1;
        else pos+=msg->wParam==38?-1:1;
        if(pos<0)pos=0;
        if(pos>=total)pos=total-1;
        SendMessageW(controls[WORLD_LIST],0x186,pos,0);
        return 1;
    }
    if(msg->wParam!=13)return 0;
    if(msg->lParam&0x40000000)return 1;
    HWND focus=GetFocus();
    for(int i=CREATE;i<=BACK;i++)if(controls[i]==focus){
        if(i==WORLD_LIST){
            load_selected(0);
        }else menu_command(i==NAME_FIELD?SUBMIT:i);
        return 1;
    }
    return 0;
}
void menu_paint(HDC dc,RECT r){
    if(page==IN_WORLD){workspace_paint(dc);return;}
    int x=width(r)/2,y=height(r)/2;
    fill(dc,r,INK);
    if(page==HOME)emblem(dc,r);
    else if(page==CREATE_PAGE){
        label(dc,caption(CREATE),x,y-unit(119),34,LIGHT,1);
        label(dc,L"World name",x,y-unit(69),16,GOLD,0);
    }else if(page==LOAD_PAGE){
        label(dc,caption(LOAD),x,y-unit(148),34,LIGHT,1);
        if(total<=0)label(dc,total<0?L"Could not read the Worlds folder.":L"No world created.",x,y,17,LIGHT,0);
    }else{
        RECT card={x-unit(177),y-unit(89),x+unit(177),y+unit(89)};
        fill(dc,card,0x393326);
        card.bottom=card.top+unit(3);fill(dc,card,GOLD);
        label(dc,L"Work in progress",x,y-unit(27),28,LIGHT,1);
    }
}
void menu_button(DRAWITEMSTRUCT *d){
    if(d->CtlID>=201){workspace_button(d);return;}
    int id=d->CtlID,primary=id==OPEN_WORLD||id==CREATE||id==SUBMIT||(page==PROGRESS&&id==BACK);
    RECT r=d->rcItem;
    fill(d->hDC,r,primary?(d->itemState&1?0x6aaac8:GOLD):(d->itemState&1?0x574d36:0x40392a));
    label(d->hDC,caption(id),width(r)/2,height(r)/2,16,primary?INK:id==REMOVE_WORLD?0x998bf7:LIGHT,0);
    if(d->itemState&16)DrawFocusRect(d->hDC,&r);
}

int menu_can_close(void){return page!=IN_WORLD||atlas_leave();}
