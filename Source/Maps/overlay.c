#include "map.h"
#include "tiles.h"
#include "borders.h"
// Colours here are RGB. Convert to Windows COLORREF only for GDI pens.
DWORD border_colour(int i){
    static const DWORD colours[PALETTE]={
        0xee6951,0x349ee5,0x25b884,0xeab434,0xa776ec,
        0x38cdd4,0xe568a3,0x91c34a,0xed9044,0x7688de
    };
    return colours[i%PALETTE];
}
static DWORD lighten(DWORD c){
    return c+(((0xffffff-c)>>2)&0x3f3f3f);
}
static DWORD mix(DWORD bg,DWORD fg,int opacity){
    DWORD a=opacity,b=256-a;
    return ((((bg&0xff00ff)*b+(fg&0xff00ff)*a)>>8)&0xff00ff)|
           ((((bg&0xff00)*b+(fg&0xff00)*a)>>8)&0xff00);
}
typedef struct {int id,top,bottom,x,dx,dy,cross;} Edge;
static Edge edges[LIMIT_BORDERS*LIMIT_POINTS];
static int active[LIMIT_BORDERS*LIMIT_POINTS];
static int starts[32768],chain[LIMIT_BORDERS*LIMIT_POINTS];
static int claims[LIMIT_BORDERS],indexOf[LIMIT_BORDERS];
static POINT screenPts[LIMIT_BORDERS][LIMIT_POINTS];
static int imin(int a,int b){return a<b?a:b;}
static int imax(int a,int b){return a>b?a:b;}

// Each crossing toggles a claimant. Stripe the resulting span once,
// so a second fill never washes out the colour underneath.
static void raster(DWORD *pixels,int width,int height,int ox,int oy,int hot,int chosen,int stripe){
    int total=0,used=0;
    if(height>32768)return;
    for(int y=0;y<height;y++)starts[y]=-1;
    for(int i=0;i<region_count;i++){
        Border *r=&regions[i];indexOf[i]=-1;
        if(!r->closed)continue;
        for(int j=0;j<r->count;j++){
            POINT a=screenPts[i][j],b=screenPts[i][(j+1)%r->count];
            if(a.y>b.y){POINT t=a;a=b;b=t;}
            if(b.y==a.y||b.y<=oy||a.y>=oy+height)continue;
            Edge *e=&edges[total];
            e->id=i;e->top=a.y-oy;e->bottom=b.y-oy;
            e->x=a.x-ox;e->dx=b.x-a.x;e->dy=b.y-a.y;
            int first=imax(e->top,0);
            chain[total]=starts[first];starts[first]=total++;
        }
    }
    for(int y=0;y<height;y++){
        int n=0;
        for(int i=0;i<used;i++)if(edges[active[i]].bottom>y)active[n++]=active[i];
        for(int j=starts[y];j!=-1;j=chain[j])active[n++]=j;
        used=n;
        for(int i=0;i<n;i++){
            int id=active[i],k=i;
            Edge *e=&edges[id];
            e->cross=e->x+(int)(((long long)(2*(y-e->top)+1)*e->dx)/(2*e->dy));
            while(k>0&&edges[active[k-1]].cross>e->cross){active[k]=active[k-1];k--;}
            active[k]=id;
        }
        int left=0,m=0;
        DWORD *line=pixels+y*width;
        for(int j=0;j<n;j++){
            Edge *e=&edges[active[j]];
            int right=imin(width,imax(0,e->cross)),id=e->id;
            if(m){
                while(left<right){
                    int phase=left+ox-view.x+y+oy-view.y;
                    int who=claims[m==1?0:(phase/stripe)%m];
                    DWORD c=border_colour(regions[who].colour);
                    if(m>1&&who!=claims[0]&&regions[who].colour==regions[claims[0]].colour)
                        c=lighten(lighten(c));
                    int glow=who==hot||who==chosen;
                    if(glow)c=lighten(c);
                    int end=m==1?right:imin(right,left+stripe-phase%stripe);
                    int alpha=(m>1?155:106)+(glow?24:0);
                    for(;left<end;left++)line[left]=mix(line[left],c,alpha);
                }
            }
            left=right;
            int pos=indexOf[id];
            if(pos<0){
                pos=m++;
                while(pos>0&&claims[pos-1]>id){
                    claims[pos]=claims[pos-1];indexOf[claims[pos]]=pos;pos--;
                }
                claims[pos]=id;indexOf[id]=pos;
            }else{
                m--;indexOf[id]=-1;
                for(;pos<m;pos++){claims[pos]=claims[pos+1];indexOf[claims[pos]]=pos;}
            }
        }
        while(m)indexOf[claims[--m]]=-1;
    }
}
#ifndef _WIN32
typedef struct {DWORD biSize;int biWidth,biHeight;unsigned short biPlanes,biBitCount;DWORD rest[6];} BITMAPINFOHEADER;
typedef struct {BITMAPINFOHEADER bmiHeader;DWORD colours;} BITMAPINFO;
#endif
static void marker(HDC dc,POINT a,int size,DWORD colour){
    RECT r={a.x-size,a.y-size,a.x+size+1,a.y+size+1};
    HBRUSH b=CreateSolidBrush(INK);FillRect(dc,&r,b);DeleteObject(b);
    r.left++;r.top++;r.right--;r.bottom--;
    b=CreateSolidBrush(colour);FillRect(dc,&r,b);DeleteObject(b);
}
static HDC layer;
static HANDLE bitmap,prev;
static void *bits;
static int capW,capH,valid,groundValid,filled;
static DWORD *ground;
void invalidate_terrain(void){groundValid=valid=0;}
static Frame last;
static int lastHot,lastChosen,lastScale,lastMode;
void invalidate_layer(void){valid=0;}
void release_layer(void){
    if(layer&&prev)SelectObject(layer,prev);
    if(bitmap)DeleteObject(bitmap);
    if(layer)DeleteDC(layer);
    if(ground)VirtualFree(ground,0,0x8000);
    ground=NULL;groundValid=filled=0;
    layer=bitmap=prev=bits=NULL;capW=capH=valid=0;
}
static int buffer_for(HDC dc,int w,int h){
    if(layer&&capW==w&&capH==h)return 1;
    release_layer();
    BITMAPINFO info={0};
    info.bmiHeader.biSize=40;info.bmiHeader.biWidth=w;info.bmiHeader.biHeight=-h;
    info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
    layer=CreateCompatibleDC(dc);
    bitmap=CreateDIBSection(dc,&info,0,&bits,NULL,0);
    if(w>32768||h>32768){release_layer();return 0;}
    ground=VirtualAlloc(NULL,(WPARAM)w*h*4,0x3000,4);
    if(!layer||!bitmap||!bits||!ground){release_layer();return 0;}
    prev=SelectObject(layer,bitmap);capW=w;capH=h;return 1;
}
void draw_borders(HDC dc,int hot,int chosen,int edit,int scale){
    if(!view.w||!view.h)return;
    int x=imax(view.x,view.area.left),y=imax(view.y,view.area.top);
    int w=imin(view.x+view.w,view.area.right)-x,h=imin(view.y+view.h,view.area.bottom)-y;
    if(w<1||h<1)return;
    int mode=edit>=0;
    if(buffer_for(dc,w,h)){
        int moved=!groundValid||last.x!=view.x||last.y!=view.y||last.w!=view.w||last.h!=view.h||
           last.area.left!=view.area.left||last.area.top!=view.area.top;
        if(moved||!valid||hot!=lastHot||chosen!=lastChosen||scale!=lastScale||mode!=lastMode){
            int fill=mode&&region_count;
            GdiFlush();
            if(moved){
                terrain_render(fill?ground:bits,x,y,w,h);
                groundValid=1;
            }else if(fill!=filled&&!filled){
                for(int i=0;i<w*h;i++)ground[i]=((DWORD*)bits)[i];
            }
            if(fill||(!moved&&filled))for(int i=0;i<w*h;i++)((DWORD*)bits)[i]=ground[i];
            if(fill){
                if(moved||!valid||!filled)for(int i=0;i<region_count;i++)for(int j=0;j<regions[i].count;j++)
                    screenPts[i][j]=on_screen(regions[i].pt[j]);
                raster(bits,w,h,x,y,hot,chosen,imax(5,scale*9/100));
            }
            filled=fill;
            last=view;lastHot=hot;lastChosen=chosen;lastScale=scale;lastMode=mode;valid=1;
        }
        BitBlt(dc,x,y,w,h,layer,0,0,0xcc0020);
    }else{
        return;
    }
    if(!mode||!region_count)return;
    int saved=SaveDC(dc);
    IntersectClipRect(dc,view.area.left,view.area.top,view.area.right,view.area.bottom);
    for(int n=0;n<=region_count;n++){
        int i=n==region_count?chosen:n;
        if(i<0||(i==chosen&&n!=region_count))continue;
        Border *b=&regions[i];if(!b->count)continue;
        int glow=i==hot||i==chosen;
        DWORD c=border_colour(b->colour);
        if(glow)c=lighten(c);
        c=(c>>16)|(c&0xff00)|((c&255)<<16);
        HGDIOBJ pen=CreatePen(0,imax(2,(glow?4:3)*scale/100),c),old=SelectObject(dc,pen);
        POINT *p=screenPts[i];
        if(b->count>1)Polyline(dc,p,b->count);
        if(b->closed){
            MoveToEx(dc,p[b->count-1].x,p[b->count-1].y,NULL);
            LineTo(dc,p[0].x,p[0].y);
        }
        int lift=1;
        for(int k=0;k<b->walls;k++){
            if(b->wall[k].x<0){lift=1;continue;}
            POINT q=on_screen(b->wall[k]);
            if(lift)MoveToEx(dc,q.x,q.y,NULL);else LineTo(dc,q.x,q.y);
            lift=0;
        }
        SelectObject(dc,old);DeleteObject(pen);
        if(i==chosen&&edit==1){
            for(int j=b->count-1;j>=0;j--)
                marker(dc,p[j],imax(3,scale*(j==0?7:4)/100),j==0?GOLD:LIGHT);
        }else if(!b->closed){marker(dc,p[0],imax(3,scale*5/100),GOLD);}
    }
    RestoreDC(dc,saved);
}
