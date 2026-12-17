#pragma once
#include "../native.h"

// Animate only the overlay. Reverse from the current position on rapid clicks.
typedef struct {int width,from,to; DWORD start; int moving;} Slide;
enum {DOC_TIMER=774,TOOLS_TIMER=775,SLIDE_MS=150};
static void slide_stop(Slide *s,HWND h,int id){
    if(s->moving)KillTimer(h,id);
    *s=(Slide){0};
}
static void slide_to(Slide *s,HWND h,int id,int target){
    if(target==s->to)return;
    s->from=s->width;s->to=target;s->start=GetTickCount();
    if(s->from==target||!SetTimer(h,id,15,NULL)){
        if(s->moving)KillTimer(h,id);
        s->moving=0;s->width=target;
    }else s->moving=1;
}
static void slide_tick(Slide *s,HWND h,int id){
    if(!s->moving)return;
    DWORD elapsed=GetTickCount()-s->start;
    if(elapsed>=SLIDE_MS){
        s->width=s->to;s->moving=0;KillTimer(h,id);return;
    }
    int left=SLIDE_MS-(int)elapsed;
    s->width=s->to+(s->from-s->to)*left*left/(SLIDE_MS*SLIDE_MS);
}
