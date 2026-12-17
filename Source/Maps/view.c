#include "view.h"
Frame view;
static int percent=100;
static int cx=GRID/2,cy=GRID/2;
static UINT imageW,imageH;
static int bound(int x,int low,int high){return x<low?low:x>high?high:x;}
static int mul(int x,int a,int b){
    return (int)(((long long)x*a+(x<0?-b/2:b/2))/b);
}
static int origin(int a,int b,int span,int *focus){
    if(span<=b-a){*focus=GRID/2;return (a+b-span)/2;}
    int centre=(a+b)/2;
    int pos=bound(centre-mul(*focus,span,GRID),b-span,a);
    *focus=mul(centre-pos,GRID,span);
    return pos;
}
void view_layout(RECT r,UINT w,UINT h){
    int aw=r.right-r.left,ah=r.bottom-r.top;
    imageW=w;imageH=h;view.area=r;
    if(!w||!h||aw<1||ah<1){view.w=view.h=0;return;}
    if((long long)w*ah>(long long)h*aw)ah=mul(aw,h,w);
    else aw=mul(ah,w,h);
    view.w=bound(mul(aw,percent,100),1,GRID);
    view.h=bound(mul(ah,percent,100),1,GRID);
    view.x=origin(r.left,r.right,view.w,&cx);
    view.y=origin(r.top,r.bottom,view.h,&cy);
}
int zoom_percent(void){return percent;}
void view_reset(void){percent=100;cx=cy=GRID/2;view_layout(view.area,imageW,imageH);}
POINT on_map(int x,int y){
    POINT p={0,0};
    if(view.w&&view.h){
        p.x=mul(bound(x-view.x,0,view.w),GRID,view.w);
        p.y=mul(bound(y-view.y,0,view.h),GRID,view.h);
    }
    return p;
}
POINT on_screen(POINT p){
    POINT q={view.x+mul(p.x,view.w,GRID),view.y+mul(p.y,view.h,GRID)};
    return q;
}
int inside_map(int x,int y){
    RECT a=view.area;
    return x>=a.left&&y>=a.top&&x<a.right&&y<a.bottom&&
           x>=view.x&&x<view.x+view.w&&y>=view.y&&y<view.y+view.h;
}
void view_zoom(int x,int y,int direction){
    if(!view.w||!view.h)return;
    POINT p=on_map(x,y);
    RECT r=view.area;
    int target=bound(direction>0?(percent*5+2)/4:(percent*4+2)/5,100,3200);
    if(target==percent)return;
    percent=target;view_layout(r,imageW,imageH);
    cx=bound(p.x+mul((r.left+r.right)/2-x,GRID,view.w),0,GRID);
    cy=bound(p.y+mul((r.top+r.bottom)/2-y,GRID,view.h),0,GRID);
    view_layout(r,imageW,imageH);
}
void view_pan(int dx,int dy){
    if(percent==100||!view.w||!view.h)return;
    cx=bound(cx-mul(dx,GRID,view.w),0,GRID);
    cy=bound(cy-mul(dy,GRID,view.h),0,GRID);
    view_layout(view.area,imageW,imageH);
}
