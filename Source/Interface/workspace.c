#include "../Interface/prompt.h"
#include "workspace.h"
#include "atlas.h"
#include "slide.h"
static Slide documents;
#include "../Maps/map.h"
#include "../Projects/tree.h"

enum Buttons { DRAWER=201, PICK, HOME_BUTTON, NEW_FOLDER, NEW_DOC, NAME_BOX, CONFIRM, CANCEL_BUTTON };
static HWND host,button[CANCEL_BUTTON+1];
static wchar_t world[260];
static HFONT field;
static int sw,sh,zoom,side,opened,creating,selected,offset,slots;
static int visible[MAX_ITEMS+1],depth[MAX_ITEMS+1],count;
static int pressed=-1,startX,startY,dragging,hover=-1,edge;
static int u(int n){return n*zoom/100;}
static int top(void){return u(116);}
static int row(void){return u(31);}
static int parent_id(void){return items[selected].folder?selected:items[selected].parent;}
static void redraw(void){InvalidateRect(host,NULL,0);}
static void box(HDC dc,int x,int y,int w,int h,DWORD color){
    RECT r={x,y,x+w,y+h};
    HBRUSH brush=CreateSolidBrush(color);FillRect(dc,&r,brush);DeleteObject(brush);
}
static void text(HDC dc,LPCWSTR s,int left,int y,int right,int size,DWORD ink,int centre){
    HFONT f=CreateFontW(-u(size),0,0,0,500,0,0,0,1,0,0,5,0,APP_UI_FONT);
    HGDIOBJ old=SelectObject(dc,f);
    RECT r={left,y-u(size),right,y+u(size)};
    SetBkMode(dc,1);SetTextColor(dc,ink);DrawTextW(dc,s,-1,&r,0x8824|centre);
    SelectObject(dc,old);DeleteObject(f);
}
static LPCWSTR title(int id){
    switch(id){
        case DRAWER:return L"Documents";
        case PICK:return map_present()?L"Map  \x25be":L"Choose PNG map";
        case HOME_BUTTON:return L"Main menu";
        case NEW_FOLDER:return L"+ Folder";
        case NEW_DOC:return L"+ Document";
        case CONFIRM:return L"Create";
        case CANCEL_BUTTON:return L"Cancel";
        default:return L"";
    }
}
int workspace_init(HWND h,HINSTANCE app){
    host=h;
    for(int i=DRAWER;i<=CANCEL_BUTTON;i++){
        button[i]=CreateWindowExW(0,i==NAME_BOX?L"EDIT":L"BUTTON",title(i),
            i==NAME_BOX?0x40810080:0x4001000b,0,0,1,1,h,(HMENU)(LONG_PTR)i,app,NULL);
        if(!button[i])return 0;
    }
    SendMessageW(button[NAME_BOX],0xc5,101,0);
    return atlas_init(h,app);
}
static void flatten(int id,int level){
    visible[count++]=id;depth[id]=level;
    if(items[id].expanded)for(int j=items[id].first;j;j=items[j].next)flatten(j,level+1);
}
static void refresh(int reveal){
    count=0;flatten(0,0);
    if(reveal)for(int j=0;j<count;j++)if(visible[j]==selected){
        if(j<offset)offset=j;
        if(j>=offset+slots)offset=j-slots+1;
    }
    if(offset>count-slots)offset=count-slots;
    if(offset<0)offset=0;
    redraw();
}
int workspace_open(LPCWSTR base,LPCWSTR name){
    wchar_t path[260];
    if(!*name||lstrlenW(base)+lstrlenW(name)+1>228)return 0;
    lstrcpyW(path,base);lstrcatW(path,L"\\");lstrcatW(path,name);
    if(!tree_open(path))return 0;
    lstrcpyW(world,name);map_open(host,path);atlas_open(path);
    opened=creating=selected=offset=dragging=0;pressed=hover=-1;
    return 1;
}
void workspace_hide(void){
    slide_stop(&documents,host,DOC_TIMER);
    atlas_hide();
    for(int i=DRAWER;i<=CANCEL_BUTTON;i++)ShowWindow(button[i],0);
    if(pressed>=0){pressed=-1;dragging=0;ReleaseCapture();}
}
void workspace_close(void){
    atlas_destroy();map_close();
    if(field){DeleteObject(field);field=NULL;}
}
static void place(int id,int x,int y,int width,int height,int show){
    if(show)MoveWindow(button[id],x,y,width,height,1);
    ShowWindow(button[id],show?5:0);
}
static void position_documents(void){
    int dx=documents.width-side;
    place(NEW_FOLDER,dx+u(10),u(68),side*43/100-u(13),u(34),documents.width>0&&!creating);
    place(NEW_DOC,dx+side*43/100+u(3),u(68),side-side*43/100-u(13),u(34),documents.width>0&&!creating);
    atlas_occlusion(documents.width);
}
void workspace_layout(int w,int h,int scale){
    if(w<=0||h<=0)return;
    sw=w;sh=h;zoom=scale;
    side=u(292)<w*46/100?u(292):w*46/100;
    slots=(h-top()-u(48))/row();if(slots<1)slots=1;
    int margin=opened?side:0,mid=(w+margin)/2,pw=u(178);
    if(pw>w-margin-u(12))pw=w-margin-u(12);
    place(DRAWER,u(10),u(9),u(40),u(36),!creating);
    place(HOME_BUTTON,w-u(119),u(9),u(109),u(36),!creating);
    SetWindowTextW(button[PICK],title(PICK));
    if(map_present())place(PICK,w-u(219),u(9),u(92),u(36),!creating);
    else place(PICK,mid-pw/2,(h+u(54))/2-u(21),pw,u(42),!creating);
    if(creating)slide_stop(&documents,host,DOC_TIMER);
    else slide_to(&documents,host,DOC_TIMER,opened?side:0);
    position_documents();
    place(NAME_BOX,w/2-u(148),h/2-u(11),u(296),u(32),creating);
    place(CONFIRM,w/2-u(148),h/2+u(38),u(143),u(36),creating);
    place(CANCEL_BUTTON,w/2+u(5),h/2+u(38),u(143),u(36),creating);
    if(creating){
        HFONT next=CreateFontW(-u(17),0,0,0,400,0,0,0,1,0,0,5,0,APP_UI_FONT);
        SendMessageW(button[NAME_BOX],0x30,(WPARAM)next,1);
        if(field)DeleteObject(field);
        field=next;
    }
    if(creating)atlas_hide();else {atlas_layout(w,h,scale,opened?side:0);atlas_occlusion(documents.width);}
    refresh(0);
}
void workspace_button(DRAWITEMSTRUCT *item){
    if(item->CtlID>=ATLAS_FIRST){atlas_button(item);return;}
    int id=item->CtlID,w=item->rcItem.right,h=item->rcItem.bottom;
    HDC dc=item->hDC;
    int accent=id==CONFIRM||(id==PICK&&!map_present());
    box(dc,0,0,w,h,accent?GOLD:((item->itemState&1)?0x655942:0x453c2c));
    if(id==DRAWER){
        for(int j=-1;j<=1;j++)box(dc,w/2-u(10),h/2+j*u(6)-1,u(20),u(2)+1,GOLD);
    }else text(dc,title(id),0,h/2,w,14,accent?INK:LIGHT,1);
    if(item->itemState&16)DrawFocusRect(dc,&item->rcItem);
}
static void paint_row(HDC dc,int index,int y){
    int id=visible[index],pad=u(11+15*depth[id]),h=row();
    if(pad>side-u(90))pad=side-u(90);
    if(id==selected)box(dc,u(5),y,side-u(11),h,0x504530);
    if(dragging&&hover==index){
        if(edge)box(dc,u(5),y+(edge<0?0:h-2),side-u(10),2,GOLD);
        else box(dc,u(5),y,side-u(11),h,0x6a5a3c);
    }
    wchar_t name[260];lstrcpyW(name,items[id].name);
    if(!items[id].folder)name[lstrlenW(name)-4]=0;
    int cy=y+h/2;
    if(items[id].folder){
        text(dc,items[id].expanded?L"\x25be":L"\x25b8",pad,cy,pad+u(16),15,GOLD,1);
    }else{
        box(dc,pad+u(4),cy-u(6),u(9),u(12),MUTED);
        box(dc,pad+u(5),cy-u(5),u(7),u(10),INK);
    }
    text(dc,name,pad+u(21),cy,side-u(10),15,items[id].folder?GOLD:LIGHT,0);
}
void workspace_paint(HDC dc){
    box(dc,0,0,sw,sh,INK);
    if(creating){
        int x=sw/2,y=sh/2;
        box(dc,x-u(170),y-u(100),u(340),u(200),0x393326);
        text(dc,creating==NEW_DOC?L"New document":L"New folder",0,y-u(70),sw,22,LIGHT,1);
        text(dc,items[parent_id()].name,x-u(145),y-u(37),x+u(145),14,GOLD,1);
        return;
    }
    box(dc,0,0,sw,u(54),0x393326);
    int end=sw-u(map_present()?228:128)-atlas_tool_width();
    if(end>u(89))text(dc,world,u(65),u(27),end,18,LIGHT,0);
    atlas_paint(dc);
    if(documents.width>0){
        int saved=SaveDC(dc);
        IntersectClipRect(dc,0,u(54),documents.width,sh);
        SetViewportOrgEx(dc,documents.width-side,0,NULL);
        box(dc,0,u(54),side,sh-u(54),0x332f22);
        for(int j=0;j<slots&&j+offset<count;j++)paint_row(dc,j+offset,top()+j*row());
        if(count>slots){
            int h=slots*row();
            box(dc,side-4,top()+h*offset/count,3,h*slots/count+1,GOLD);
        }
        text(dc,dragging?L"Drop on a folder or between rows":L"Drag to move  /  Click to open",u(7),sh-u(23),side-u(7),12,MUTED,1);
        RestoreDC(dc,saved);
    }
}
static void notify(LPCWSTR error){
    if(error)notice(host,error,APP_NAME,48);
}
void workspace_command(WPARAM command){
    if(command>>16)return;
    int id=command&65535;
    if(id>=ATLAS_FIRST){atlas_command(id);return;}
    if(creating){
        if(id==CONFIRM){
            wchar_t name[103];int added=0;
            GetWindowTextW(button[NAME_BOX],name,103);
            LPCWSTR error=tree_add(parent_id(),name,creating==NEW_FOLDER,&added);
            notify(error);
            if(!added){SetFocus(button[NAME_BOX]);return;}
            selected=added;
        }else if(id!=CANCEL_BUTTON)return;
        creating=0;
    }else if(id==HOME_BUTTON){if(!atlas_leave())return;workspace_hide();map_close();menu_home();return;}
    else if(id==DRAWER){if(!atlas_leave())return;opened=!opened;}
    else if(id==PICK){opened=0;if(map_present())atlas_menu();else map_choose(host);}
    else if(opened&&(id==NEW_FOLDER||id==NEW_DOC)){
        creating=id;SetWindowTextW(button[NAME_BOX],L"");
    }else return;
    workspace_layout(sw,sh,zoom);refresh(1);
    SetFocus(creating?button[NAME_BOX]:host);
}
int workspace_key(MSG *m){
    if(m->message!=256)return 0;
    if(!creating){int handled=atlas_key(m);if(handled)return handled>0;}
    if(m->wParam==27){
        if(pressed>=0){pressed=-1;dragging=0;ReleaseCapture();redraw();}
        else if(creating)workspace_command(CANCEL_BUTTON);
        else if(opened)workspace_command(DRAWER);
        return 1;
    }
    if(m->wParam!=13)return 0;
    if(!(m->lParam&0x40000000)){
        HWND f=GetFocus();
        for(int i=DRAWER;i<=CANCEL_BUTTON;i++)if(f==button[i])workspace_command(i==NAME_BOX?CONFIRM:i);
    }
    return 1;
}
static int hit(int x,int y){
    if(x<0||x>=documents.width||y<top()||y>=top()+slots*row())return -1;
    int index=offset+(y-top())/row();
    return index<count?index:-1;
}
static void target(int x,int y){
    hover=hit(x,y);edge=0;
    if(hover<0)return;
    int id=visible[hover],fraction=(y-top())%row()*100/row();
    if(id==0)return;
    if(fraction<24)edge=-1;
    else if(fraction>=76)edge=1;
    else if(!items[id].folder)edge=fraction<50?-1:1;
}
int workspace_mouse(UINT msg,WPARAM w,LPARAM l){
    if(creating)return 0;
    if(msg==0x113&&w==DOC_TIMER){
        if(documents.moving){
            slide_tick(&documents,host,DOC_TIMER);
            position_documents();redraw();
        }
        return 1;
    }
    if(pressed<0&&atlas_mouse(msg,w,l)){
        if(opened&&atlas_panel_open()){
            opened=0;workspace_layout(sw,sh,zoom);
        }
        return 1;
    }
    if(!opened)return 0;
    int x=(short)l,y=(short)(l>>16);
    if(msg==0x20a){
        POINT p={x,y};ScreenToClient(host,&p);
        if(p.x<0||p.x>=documents.width||p.y<u(54)||p.y>=sh)return 0;
        offset-=(short)(w>>16)>0?3:-3;refresh(0);hover=-1;return 1;
    }
    if(msg==0x201){
        int at=hit(x,y);
        if(at<0)return 0;
        pressed=visible[at];startX=x;startY=y;dragging=0;
        SetFocus(host);SetCapture(host);return 1;
    }
    if(pressed<0)return 0;
    if(msg==0x215||msg==0x1f){
        pressed=-1;dragging=0;ReleaseCapture();redraw();return 1;
    }
    if(msg==0x200){
        if(pressed && (x-startX>4||startX-x>4||y-startY>4||startY-y>4))dragging=1;
        if(dragging){target(x,y);redraw();}
        return 1;
    }
    if(msg!=0x202)return 0;
    int id=pressed,move=dragging;
    pressed=-1;dragging=0;ReleaseCapture();target(x,y);
    if(hover>=0){
        int dest=visible[hover];
        if(move&&dest!=id){
            int parent=edge?items[dest].parent:dest;
            int before=edge<0?dest:edge>0?items[dest].next:0;
            wchar_t oldPath[260],newPath[260];
            int known=item_relative(id,oldPath);
            notify(tree_move(id,parent,before));
            if(known&&item_relative(id,newPath)&&lstrcmpiW(oldPath,newPath))
                relink_documents(oldPath,newPath);
            selected=id;
        }else if(!move && dest==id){
            selected=id;
            if(!items[id].folder){if(!atlas_leave())return 1;workspace_hide();menu_placeholder();return 1;}
            if(id)items[id].expanded=!items[id].expanded;
        }
    }
    refresh(1);return 1;
}
