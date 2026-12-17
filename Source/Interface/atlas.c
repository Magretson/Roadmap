#include "../Interface/prompt.h"
#include "atlas.h"
#include "slide.h"
#include "hover.h"
#include "workspace.h"
#include "../Projects/tree.h"
#include "../Maps/borders.h"
#include "../Maps/map.h"
#include "../Maps/tiles.h"

enum Action { REPLACE_MAP=ATLAS_FIRST,CANVAS_MODE,BORDER_MODE,RESET_VIEW,START_DRAW,
              CLOSE_TOOLS,ADD_SHAPE,FINISH,UNDO_POINT,NAME_EDIT,NOTES_EDIT,
              SAVE_DETAILS,EDIT_SHAPE,ERASE_SHAPE,NEXT_CLAIM,REDRAW_BTN,LINK_BOX,COLOUR,
              LAST_COLOUR=COLOUR+PALETTE-1 };
enum Panel { NONE,TOOLS,DETAIL };
enum Tool { BROWSE,TRACE,RESHAPE };
static enum Panel panel;
static enum Tool tool;
static HWND ownerMap,ctl[LAST_COLOUR+1];
static HFONT fontMap;
static Slide toolsSlide;
static int leftCover,firstLayout;
void atlas_occlusion(int left){leftCover=left;}
static int widthMap,heightMap,scaleMap,sidebarMap,panelWidth;
static int borders,accessible,choice=-1,hotMap=-1,dirty,swatch;
static int held,dragPoint=-1,lastX,lastY,downX,downY,moved,tracking;
static POINT original;
static Border pencil;
static int stroking,redrawing;
static void discard_pencil(void){stroking=0;pencil.count=0;}
static void link_list(Border *b){
    HWND box=ctl[LINK_BOX];
    SendMessageW(box,0x14b,0,0);
    SendMessageW(box,0x143,0,(LPARAM)L"No document linked");
    int selected=0;
    for(int i=1;i<=item_count;i++){
        wchar_t path[260];
        if(items[i].folder||!item_relative(i,path))continue;
        int pos=(int)SendMessageW(box,0x143,0,(LPARAM)path);
        if(pos>0&&!lstrcmpiW(path,b->link))selected=pos;
    }
    if(!selected&&b->link[0])selected=(int)SendMessageW(box,0x143,0,(LPARAM)b->link);
    SendMessageW(box,0x14e,selected,0);
}
static int claims_here[LIMIT_BORDERS];
static RECT area;
static int u(int x){return x*scaleMap/100;}
static void repaint(void){InvalidateRect(ownerMap,NULL,0);}
static void warn(LPCWSTR s){notice(ownerMap,s,APP_NAME,48);}
static void cancel_hold(void){
    if(held){
        discard_pencil();invalidate_layer();
        if(dragPoint>=0&&choice>=0)regions[choice].pt[dragPoint]=original;
        held=0;dragPoint=-1;ReleaseCapture();repaint();
    }
}
static int commit(void){
    if(!dirty)return 1;
    if(borders_save()){dirty=0;return 1;}
    warn(L"Borders could not be saved. Check free space, write access and Maps\\Borders.tmp. Your changes are still in memory.");
    return 0;
}
static void changed(void){invalidate_layer();dirty=1;commit();repaint();}
static int save_details(void){
    if(panel==DETAIL&&choice>=0){
        Border *b=&regions[choice];
        GetWindowTextW(ctl[NAME_EDIT],b->name,81);
        GetWindowTextW(ctl[NOTES_EDIT],b->summary,601);
        if(!b->name[0])lstrcpyW(b->name,L"Untitled territory");
        int pos=(int)SendMessageW(ctl[LINK_BOX],0x147,0,0);
        if(pos==0)b->link[0]=0;
        if(pos>0)SendMessageW(ctl[LINK_BOX],0x148,pos,(LPARAM)b->link);
        b->colour=swatch;invalidate_layer();dirty=1;
    }
    return commit();
}
static void layout(void){atlas_layout(widthMap,heightMap,scaleMap,sidebarMap);}
static void open_outline(void){
    warn(L"This border is not enclosed. Its outline stays on the map without a fill. Select it and choose Resume to continue drawing.");
}
static int finish_tool(void){
    hover_clear();cancel_hold();redrawing=0;
    if(tool!=BROWSE&&choice>=0&&!regions[choice].closed)open_outline();
    if(!save_details())return 0;
    tool=BROWSE;panel=NONE;choice=hotMap=-1;
    return 1;
}
int atlas_leave(void){
    if(!finish_tool())return 0;
    atlas_hide();return 1;
}
static void details(int id){
    Border *b=&regions[id];choice=id;panel=DETAIL;tool=BROWSE;hotMap=-1;
    swatch=b->colour;link_list(b);
    SetWindowTextW(ctl[NAME_EDIT],b->name);SetWindowTextW(ctl[NOTES_EDIT],b->summary);
    layout();SetFocus(ownerMap);
}
static LPCWSTR labelMap(int id){
    switch(id){
    case REPLACE_MAP:return L"Change map";
    case CANVAS_MODE:return L"Canvas";
    case BORDER_MODE:return L"Borders";
    case RESET_VIEW:return L"Fit map";
    case START_DRAW:case ADD_SHAPE:return L"+ Draw border";
    case CLOSE_TOOLS:return L"Close";
    case FINISH:return tool==TRACE?(widthMap<u(505)?L"Stop":L"Stop drawing"):L"Done";
    case UNDO_POINT:return L"Undo";
    case REDRAW_BTN:return L"Redraw";
    case SAVE_DETAILS:return L"Save";
    case EDIT_SHAPE:return choice>=0&&!regions[choice].closed?L"Resume":L"Edit border";
    case ERASE_SHAPE:return L"Delete";
    case NEXT_CLAIM:return L"Next claim";
    default:return L"";
    }
}
int atlas_init(HWND h,HINSTANCE app){
    ownerMap=h;
    for(int id=ATLAS_FIRST;id<=LAST_COLOUR;id++){
        int edit=id==NAME_EDIT||id==NOTES_EDIT;
        DWORD style=edit?(id==NAME_EDIT?0x40810080:0x40a11044):0x4001000b;
        if(id==LINK_BOX)style=0x40210203;
        ctl[id]=CreateWindowExW(0,id==LINK_BOX?L"COMBOBOX":edit?L"EDIT":L"BUTTON",labelMap(id),style,0,0,1,1,h,(HMENU)(LONG_PTR)id,app,NULL);
        if(!ctl[id])return 0;
    }
    SendMessageW(ctl[NAME_EDIT],0xc5,80,0);
    SendMessageW(ctl[NOTES_EDIT],0xc5,600,0);
    return 1;
}
void atlas_open(LPCWSTR worldPath){
    firstLayout=1;
    invalidate_layer();redrawing=0;discard_pencil();hover_clear();
    tool=BROWSE;panel=NONE;choice=hotMap=dragPoint=-1;held=dirty=borders=0;
    accessible=borders_load(worldPath);
    if(!accessible)warn(L"The border file is unavailable or damaged. You can still use Canvas. Roadmap will not overwrite the file.");
}
void atlas_hide(void){
    slide_stop(&toolsSlide,ownerMap,TOOLS_TIMER);leftCover=0;
    hover_clear();
    cancel_hold();
    for(int i=ATLAS_FIRST;i<=LAST_COLOUR;i++)ShowWindow(ctl[i],0);
}
void atlas_destroy(void){slide_stop(&toolsSlide,ownerMap,TOOLS_TIMER);hover_clear();release_layer();if(fontMap){DeleteObject(fontMap);fontMap=NULL;}}
void atlas_menu(void){
    int close=panel==TOOLS;
    if(!finish_tool())return;
    panel=close?NONE:TOOLS;
}
static void put(int id,int x,int y,int w,int h,int show){
    if(show){
        MoveWindow(ctl[id],x,y,w,h,1);
        if(id!=NAME_EDIT&&id!=NOTES_EDIT&&id!=LINK_BOX)SetWindowTextW(ctl[id],labelMap(id));
    }
    ShowWindow(ctl[id],show?5:0);
}
int atlas_tool_width(void){
    if(!borders||sidebarMap||panel!=NONE)return 0;
    return u(tool==TRACE?222:128);
}
static int disputed;
static enum Panel slidingPanel;
static void position_tools(void){
    int x=widthMap-toolsSlide.width+u(12),h=heightMap;
    int wide=panelWidth-u(24),half=(wide-u(6))/2;
    int show=toolsSlide.width>0&&slidingPanel==TOOLS;
    put(REPLACE_MAP,x,u(102),wide,u(35),show);
    put(CANVAS_MODE,x,u(181),half,u(36),show);
    put(BORDER_MODE,x+wide-half,u(181),half,u(36),show);
    put(RESET_VIEW,x,u(229),wide,u(35),show);
    put(START_DRAW,x,u(276),wide,u(35),show&&borders);
    put(CLOSE_TOOLS,x,h-u(49),wide,u(34),show);
    int detail=panel==DETAIL;
    put(NAME_EDIT,x,u(89),wide,u(27),detail);
    put(NOTES_EDIT,x,u(142),wide,u(62),detail);
    put(LINK_BOX,x,u(209),wide,u(145),detail);
    put(REDRAW_BTN,x,u(364),wide,u(30),detail);
    int cell=wide/PALETTE;
    for(int i=0;i<PALETTE;i++)put(COLOUR+i,x+i*cell,u(257),cell-2,u(22),detail);
    put(SAVE_DETAILS,x,u(288),half,u(32),detail);
    put(EDIT_SHAPE,x+wide-half,u(288),half,u(32),detail);
    put(ERASE_SHAPE,x,u(329),half,u(32),detail);
    put(NEXT_CLAIM,x+wide-half,u(329),half,u(32),detail&&disputed);
}
static int right_cover(void){return toolsSlide.width;}
void atlas_layout(int w,int h,int scale,int sidebar){
    hover_clear();hotMap=-1;leftCover=sidebar;widthMap=w;heightMap=h;sidebarMap=sidebar;
    int resize=scale!=scaleMap;scaleMap=scale;
    if(!fontMap||resize){
        HFONT f=CreateFontW(-u(15),0,0,0,400,0,0,0,1,0,0,5,0,APP_UI_FONT);
        SendMessageW(ctl[NAME_EDIT],0x30,(WPARAM)f,1);
        SendMessageW(ctl[NOTES_EDIT],0x30,(WPARAM)f,1);
        SendMessageW(ctl[LINK_BOX],0x30,(WPARAM)f,1);
        if(fontMap)DeleteObject(fontMap);
        fontMap=f;
    }
    panelWidth=w/2<u(286)?w/2:u(286);
    if(panel!=NONE)slidingPanel=panel;
    slide_to(&toolsSlide,ownerMap,TOOLS_TIMER,panel!=NONE?panelWidth:0);
    int active=borders&&panel==NONE&&!sidebar;
    int end=w-u(224);
    put(ADD_SHAPE,end-u(120),u(9),u(117),u(36),active&&tool==BROWSE);
    int compact=w<u(505);
    put(FINISH,end-u(compact?72:111),u(9),u(compact?69:108),u(36),active&&tool!=BROWSE);
    put(UNDO_POINT,end-u(compact?121:214),u(9),u(compact?45:98),u(36),active&&tool==TRACE&&!redrawing);
    position_tools();
    // Side panels never change the map projection.
    area.left=u(9);area.right=w-u(9);
    area.top=u(63);area.bottom=h-u(borders?44:9);
    if(firstLayout||!view.w||area.left!=view.area.left||area.top!=view.area.top||
       area.right!=view.area.right||area.bottom!=view.area.bottom){map_layout(area);firstLayout=0;}
    repaint();
}
static void rectMap(HDC dc,int x,int y,int w,int h,DWORD c){
    RECT r={x,y,x+w,y+h};HBRUSH brush=CreateSolidBrush(c);
    FillRect(dc,&r,brush);DeleteObject(brush);
}
static void printMap(HDC dc,LPCWSTR s,int x,int cy,int right,int sz,DWORD c,int centre){
    HFONT f=CreateFontW(-u(sz),0,0,0,500,0,0,0,1,0,0,5,0,APP_UI_FONT);
    HANDLE old=SelectObject(dc,f);RECT r={x,cy-u(sz),right,cy+u(sz)};
    SetBkMode(dc,1);SetTextColor(dc,c);DrawTextW(dc,s,-1,&r,0x8824|centre);
    SelectObject(dc,old);DeleteObject(f);
}
void atlas_button(DRAWITEMSTRUCT *d){
    int id=d->CtlID,w=d->rcItem.right,h=d->rcItem.bottom;
    int active=(id==CANVAS_MODE&&!borders)||(id==BORDER_MODE&&borders)||id==SAVE_DETAILS||id==FINISH||id==ADD_SHAPE;
    HDC dc=d->hDC;
    if(id>=COLOUR){
        DWORD c=border_colour(id-COLOUR);
        c=(c>>16)|(c&0xff00)|((c&255)<<16);
        rectMap(dc,0,0,w,h,id-COLOUR==swatch?LIGHT:INK);
        rectMap(dc,2,2,w-4,h-4,c);
    }else{
        rectMap(dc,0,0,w,h,(d->itemState&1)?MUTED:active?GOLD:0x453c2c);
        printMap(dc,labelMap(id),0,h/2,w,14,active?INK:id==ERASE_SHAPE?0x958bfa:LIGHT,1);
    }
    if(d->itemState&16)DrawFocusRect(dc,&d->rcItem);
}
static int showStats;
void atlas_paint(HDC dc){
    if(!map_present())return;
    LARGE_INTEGER start,finish,freq;
    if(showStats)QueryPerformanceCounter(&start);
    draw_borders(dc,hotMap,choice,!borders?-1:tool==RESHAPE,scaleMap);
    if(stroking&&pencil.count>0){
        int saved=SaveDC(dc);
        IntersectClipRect(dc,area.left,area.top,area.right,area.bottom);
        DWORD c=border_colour(pencil.colour);
        c=(c>>16)|(c&0xff00)|((c&255)<<16);
        HANDLE pen=CreatePen(0,u(3)+1,c),old=SelectObject(dc,pen);
        static POINT line[LIMIT_POINTS];
        for(int j=0;j<pencil.count;j++)line[j]=on_screen(pencil.pt[j]);
        POINT a=line[0];
        if(pencil.count>1)Polyline(dc,line,pencil.count);
        SelectObject(dc,old);DeleteObject(pen);
        rectMap(dc,a.x-4,a.y-4,9,9,GOLD);
        RestoreDC(dc,saved);
    }
    int w=widthMap,h=heightMap;
    if(borders){
        LPCWSTR hint=L"Borders   /   Click a territory to inspect it";
        if(tool==TRACE)hint=L"Hold left to draw   /   Loop back to close   /   Middle drag to pan";
        else if(tool==RESHAPE)hint=L"Drag points   /   Click an edge to add   /   Right-click to remove";
        else if(hotMap>=0)hint=regions[hotMap].name;
        if(dirty)hint=L"Changes not saved";
        printMap(dc,hint,area.left,h-u(22),area.right,13,dirty?0x958bfa:MUTED,1);
    }
    if(terrain_failed())printMap(dc,L"Tile read failed. Reopen the world to rebuild.",area.left,area.top+u(20),area.right,16,GOLD,1);
    hover_paint(dc,scaleMap);
    if(showStats){
        int level,cached,ready,total;
        GdiFlush();QueryPerformanceCounter(&finish);QueryPerformanceFrequency(&freq);
        int tenths=(int)((finish.QuadPart-start.QuadPart)*10000/freq.QuadPart);
        terrain_info(&level,&cached,&ready,&total);
        wchar_t line[144];
        int y=area.bottom-u(32);
        rectMap(dc,area.left,y,area.right-area.left,u(32),INK);
        wsprintfW(line,L"%d%%    L%d    Tiles %d/%d    Cache %d MiB    Map %d.%d ms",
            zoom_percent(),level,ready,total,cached,tenths/10,tenths%10);
        printMap(dc,line,area.left+u(8),y+u(16),area.right,14,GOLD,0);
    }
    int cover=right_cover(),x=w-cover+u(12);
    if(cover)rectMap(dc,w-cover,u(54),cover,h-u(54),0x332f22);
    if(cover&&slidingPanel==TOOLS){
        wchar_t heading[60];wsprintfW(heading,L"Map    /    %d%%",zoom_percent());
        printMap(dc,heading,x,u(79),w,18,GOLD,0);
        printMap(dc,L"MAP MODE",x,u(161),w,12,MUTED,0);
    }else if(cover&&panel==DETAIL){
        printMap(dc,regions[choice].closed?L"Territory name":L"Open border  /  Name",x,u(71),w,14,GOLD,0);
        printMap(dc,L"Summary",x,u(129),w,14,MUTED,0);
        printMap(dc,L"Border colour",x,u(244),w,13,MUTED,0);
    }
}
static void start_trace(void){
    if(region_count>=LIMIT_BORDERS){warn(L"This world already has 256 borders.");return;}
    panel=NONE;tool=TRACE;choice=hotMap=-1;disputed=0;
}
void atlas_command(int id){
    if(id>=REPLACE_MAP&&id<=CLOSE_TOOLS&&panel!=TOOLS)return;
    if(id>=COLOUR&&id<=LAST_COLOUR){
        swatch=id-COLOUR;
        for(int i=COLOUR;i<=LAST_COLOUR;i++)InvalidateRect(ctl[i],NULL,0);
        return;
    }
    switch(id){
        case REPLACE_MAP:invalidate_layer();map_choose(ownerMap);panel=NONE;break;
        case CANVAS_MODE:borders=0;panel=NONE;break;
        case BORDER_MODE:
            if(!accessible){warn(L"Cannot open the border file for this world.");return;}
            borders=1;panel=NONE;break;
        case RESET_VIEW:view_reset();panel=NONE;break;
        case ADD_SHAPE:case START_DRAW:start_trace();break;
        case CLOSE_TOOLS:panel=NONE;break;
        case UNDO_POINT:
            if(redrawing)return;
            if(choice>=0){
                Border *b=&regions[choice];
                if(b->count>1){b->count--;changed();}
                else if(borders_remove(choice)){choice=-1;dirty=0;}
                else warn(L"Could not remove the last point.");
            }
            break;
        case FINISH:
            if(redrawing){redrawing=0;details(choice);return;}
            if(tool==TRACE&&choice>=0)open_outline();
            if(!commit())return;
            if(choice>=0){disputed=0;details(choice);return;}
            tool=BROWSE;break;
        case REDRAW_BTN:
            if(choice<0||!save_details())return;
            redrawing=1;tool=TRACE;panel=NONE;break;
        case EDIT_SHAPE:
            if(choice<0||!save_details())return;
            tool=regions[choice].closed?RESHAPE:TRACE;panel=NONE;break;
        case SAVE_DETAILS:
            if(!save_details())return;
            panel=NONE;choice=-1;break;
        case ERASE_SHAPE:
            if(choice<0||!prompt(ownerMap,L"Delete border",L"Remove the outline, notes and shortcut? Any linked document stays in Documents.",L"Delete",L"Return",NULL))return;
            if(!borders_remove(choice)){warn(L"Cannot save this deletion. No border was removed.");return;}
            panel=NONE;choice=hotMap=-1;dirty=0;break;
        case NEXT_CLAIM:{
            if(!save_details())return;
            int next=choice;
            for(int step=1;step<region_count;step++){
                int idx=(choice+region_count-step)%region_count;
                if(claims_here[idx]){next=idx;break;}
            }
            details(next);return;
        }
        default:return;
    }
    hotMap=-1;invalidate_layer();layout();SetFocus(ownerMap);
}
static int radius(void){return u(9)<6?6:u(9);}
static void remove_vertex(Border *b,int i){
    if(i<0)return;
    if((b->closed&&b->count<=3)||b->count<=1){warn(L"Keep at least three points for a closed border and one for a draft.");return;}
    POINT old=b->pt[i];
    for(int j=i;j<b->count-1;j++)b->pt[j]=b->pt[j+1];
    b->count--;
    if(b->closed&&!valid_shape(b)){
        for(int j=b->count;j>i;j--)b->pt[j]=b->pt[j-1];
        b->pt[i]=old;b->count++;warn(L"Removing that point would cross the border.");return;
    }
    changed();
}
static void map_click(int x,int y){
    if(!borders||panel==TOOLS)return;
    POINT p=on_map(x,y);
    if(tool==BROWSE){
        int id=pick_border(x,y,-1);
        if(panel==DETAIL&&!save_details())return;
        if(id<0){choice=-1;panel=NONE;layout();return;}
        disputed=0;
        for(int j=0;j<region_count;j++){
            claims_here[j]=border_hit(j,x,y);
            if(j!=id&&claims_here[j])disputed=1;
        }
        details(id);return;
    }
    if(tool!=RESHAPE||choice<0)return;
    Border *b=&regions[choice];
    int hit=vertex(b,x,y,radius());
    if(hit>=0)return;
    if(b->count>=LIMIT_POINTS){warn(L"Each border supports up to 1024 points.");return;}
    int pos=b->count;
    if(tool==RESHAPE){
        int line=segment(b,x,y,radius());
        if(line<0)return;
        pos=line+1;
    }
    for(int k=b->count;k>pos;k--)b->pt[k]=b->pt[k-1];
    b->pt[pos]=p;b->count++;
    if(b->closed&&!valid_shape(b)){
        for(int k=pos;k<b->count-1;k++)b->pt[k]=b->pt[k+1];
        b->count--;warn(L"That point would cross this border.");return;
    }
    changed();
}
int atlas_key(MSG *m){
    if(m->message!=256)return 0;
    if(m->wParam==0x72&&map_present()){
        if(!(m->lParam&0x40000000)){showStats=!showStats;repaint();}
        return 1;
    }
    if(held&&m->wParam!=27)return 1;
    if(GetFocus()==ctl[LINK_BOX]&&m->wParam==13)return -1;
    if(m->wParam==27){
        if(held){cancel_hold();return 1;}
        if(tool!=BROWSE||panel!=NONE){
            if(finish_tool()){layout();SetFocus(ownerMap);}
            return 1;
        }
    }
    if(m->wParam==8&&tool==TRACE){atlas_command(UNDO_POINT);return 1;}
    if(m->wParam==13){
        HWND focus=GetFocus();
        if(focus==ctl[NOTES_EDIT])return -1;
        if(focus==ctl[NAME_EDIT]){SetFocus(ctl[NOTES_EDIT]);return 1;}
        for(int i=ATLAS_FIRST;i<=LAST_COLOUR;i++)if(focus==ctl[i]){
            if(!(m->lParam&0x40000000))atlas_command(i);
            return 1;
        }
        if(tool!=BROWSE){atlas_command(FINISH);return 1;}
    }
    return 0;
}
static void sample(int x,int y,int last){
    POINT p=on_map(x,y);
    if(pencil.count){
        POINT prev=pencil.pt[pencil.count-1],q=on_screen(prev);
        if(p.x==prev.x&&p.y==prev.y)return;
        if(!last&&(q.x-x)*(q.x-x)+(q.y-y)*(q.y-y)<4)return;
    }
    if(pencil.count>=LIMIT_POINTS){
        simplify_pencil(&pencil);
        if(pencil.count>=LIMIT_POINTS){
            for(int j=1;j<LIMIT_POINTS/2;j++)pencil.pt[j]=pencil.pt[2*j];
            pencil.count=LIMIT_POINTS/2;
        }
    }
    pencil.pt[pencil.count++]=p;
}
static void start_pencil(int x,int y){
    stroking=1;pencil.count=pencil.walls=pencil.closed=0;
    pencil.colour=choice>=0?regions[choice].colour:region_count%PALETTE;
    if(choice>=0&&!redrawing){
        Border *b=&regions[choice];
        POINT first=on_screen(b->pt[0]),end=on_screen(b->pt[b->count-1]);
        int flip=(x-first.x)*(x-first.x)+(y-first.y)*(y-first.y)<
                 (x-end.x)*(x-end.x)+(y-end.y)*(y-end.y);
        for(int i=0;i<b->count;i++)pencil.pt[pencil.count++]=b->pt[flip?b->count-1-i:i];
    }
    sample(x,y,1);
}
static void finish_pencil(int x,int y){
    stroking=0;
    if(!moved)return;
    sample(x,y,1);simplify_pencil(&pencil);
    if(pencil.count<2)return;
    int type=close_pencil(&pencil,u(13));
    if(!type&&redrawing){
        warn(L"The new outline is open. The original border is still saved. Draw a closed loop to replace it.");
        return;
    }
    if(type==2&&prompt(ownerMap,L"Interior wall",L"Part of the stroke is trapped inside the new border. Keep that interior wall or delete it? The outer border stays.",L"Delete wall",L"Keep wall",NULL))pencil.walls=0;
    if(choice<0)choice=borders_add();
    if(choice<0){warn(L"Cannot add a border.");return;}
    Border *b=&regions[choice];
    b->count=pencil.count;b->closed=pencil.closed;b->walls=pencil.walls;
    for(int i=0;i<b->count;i++)b->pt[i]=pencil.pt[i];
    for(int i=0;i<b->walls;i++)b->wall[i]=pencil.wall[i];
    redrawing=0;changed();
    if(type){disputed=0;details(choice);}
}
void relink_documents(LPCWSTR oldPath,LPCWSTR newPath){
    int n=lstrlenW(oldPath),any=0;
    for(int i=0;i<region_count;i++){
        wchar_t *s=regions[i].link;
        if(lstrlenW(s)<n||(s[n]&&s[n]!='\\'))continue;
        wchar_t path[260];int j=0;
        while(j<n&&oldPath[j]==s[j])j++;
        if(j!=n||lstrlenW(newPath)+lstrlenW(s+n)>=260)continue;
        lstrcpyW(path,newPath);lstrcatW(path,s+n);lstrcpyW(s,path);any=1;
    }
    if(any)changed();
}
int atlas_mouse(UINT msg,WPARAM w,LPARAM l){
    if(msg==0x113&&w==TOOLS_TIMER){
        if(toolsSlide.moving){
            slide_tick(&toolsSlide,ownerMap,TOOLS_TIMER);
            position_tools();repaint();
        }
        return 1;
    }
    if(!map_present())return 0;
    RECT exposed=area;
    if(exposed.left<leftCover)exposed.left=leftCover;
    if(exposed.right>widthMap-right_cover())exposed.right=widthMap-right_cover();
    if(msg==0x113){
        if(w==771)hover_poll(ownerMap,exposed,scaleMap);
        return 1;
    }
    if(msg==0x215||msg==0x1f){cancel_hold();return 0;}
    int x=(short)l,y=(short)(l>>16);
    if(msg==0x20a){
        POINT mouse={x,y};ScreenToClient(ownerMap,&mouse);
        x=mouse.x;y=mouse.y;
        if(x<exposed.left||x>=exposed.right||y<area.top||y>=area.bottom)return 0;
        if(!held){hover_clear();view_zoom(x,y,(short)(w>>16));hotMap=-1;repaint();}
        return 1;
    }
    if(msg==0x2a3){
        tracking=0;
        if(hotMap>=0){hotMap=-1;repaint();}
        return 0;
    }
    if((leftCover&&x<leftCover)||(right_cover()&&x>=widthMap-right_cover())){
        if(msg==0x200){
            hover_clear();
            if(hotMap>=0){hotMap=-1;repaint();}
            if(held){lastX=x;lastY=y;moved=1;return 1;}
        }
        if(held&&(msg==0x202||msg==0x208)){cancel_hold();return 1;}
        return 0;
    }
    if(msg==0x200){
        if(held){
            if(x-downX>2||downX-x>2||y-downY>2||downY-y>2)moved=1;
            if(moved){
                if(stroking)sample(x,y,0);
                else if(dragPoint>=0){regions[choice].pt[dragPoint]=on_map(x,y);invalidate_layer();}
                else if(zoom_percent()>100)view_pan(x-lastX,y-lastY);
                else return 1;
                lastX=x;lastY=y;repaint();
            }
            return 1;
        }
        if(borders&&tool==BROWSE){
            if(!tracking){
                struct {DWORD size,flags;HWND window;DWORD time;} track={sizeof(track),2,ownerMap,0};
                tracking=TrackMouseEvent((void*)&track);
            }
            int id=hover_over(x,y)?hover_id():pick_border(x,y,-1);
            if(panel==NONE)hover_update(ownerMap,id,x,y);
            if(id!=hotMap){hotMap=id;repaint();}
        }
        return 0;
    }
    if(held&&(msg==0x202||msg==0x208)){
        int index=dragPoint,button=held;
        held=0;dragPoint=-1;ReleaseCapture();
        if(stroking)finish_pencil(x,y);
        else if(index>=0&&moved){
            Border *b=&regions[choice];
            if(b->closed&&!valid_shape(b)){
                b->pt[index]=original;invalidate_layer();warn(L"That would cross the outline. The previous point was restored.");
            }else changed();
        }else if(!moved&&button==1&&inside_map(x,y))map_click(x,y);
        repaint();return 1;
    }
    if(held)return 0;
    if(msg==0x201&&hover_over(x,y)){
        if(atlas_leave()){workspace_hide();menu_placeholder();}
        return 1;
    }
    if(!inside_map(x,y))return 0;
    if(msg==0x204&&tool==RESHAPE&&choice>=0){
        Border *b=&regions[choice];remove_vertex(b,vertex(b,x,y,radius()));return 1;
    }
    if(msg!=0x201&&msg!=0x207)return 0;
    hover_clear();held=msg==0x201?1:2;downX=lastX=x;downY=lastY=y;dragPoint=-1;moved=0;
    if(held==1&&tool==TRACE)start_pencil(x,y);
    if(held==1&&tool==RESHAPE&&choice>=0){
        Border *b=&regions[choice];dragPoint=vertex(b,x,y,radius());
        if(dragPoint>=0)original=b->pt[dragPoint];
    }
    SetFocus(ownerMap);SetCapture(ownerMap);return 1;
}
int atlas_panel_open(void){return panel!=NONE;}
