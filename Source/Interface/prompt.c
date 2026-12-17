#include "prompt.h"
static HANDLE job;
static volatile int *jobPercent,*jobCancel;
static wchar_t statusText[160];
static HWND card,acceptBtn,cancelBtn,inputBox;
static int pw,ph,scaleP,result,running;
static LPCWSTR headingP,bodyP,actionP,cancelP,requiredP;
static HFONT normalP,headP;
static int pxP(int x){return x*scaleP/100;}
int exact_name(LPCWSTR a,LPCWSTR b){
    if(!a||!b||!*b)return 0;
    while(*a&&*a==*b){a++;b++;}
    return *a==0&&*b==0;
}
static wchar_t value[264],confirmation[264];
LPCWSTR confirmed_name(void){return confirmation;}
static int allowed(void){
    if(!requiredP)return 1;
    value[0]=0;GetWindowTextW(inputBox,value,264);
    return exact_name(value,requiredP);
}
static void panelFill(HDC dc,RECT r,DWORD c){
    HBRUSH b=CreateSolidBrush(c);FillRect(dc,&r,b);DeleteObject(b);
}
static void drawLabel(HDC dc,LPCWSTR s,RECT r,HFONT f,DWORD colour,UINT style){
    HANDLE old=SelectObject(dc,f);SetBkMode(dc,1);SetTextColor(dc,colour);
    DrawTextW(dc,s,-1,&r,style|0x800);SelectObject(dc,old);
}
static void cancel_work(void){
    *jobCancel=1;
    EnableWindow(acceptBtn,0);
    lstrcpyW(statusText,L"Stopping after the current tile...");
    InvalidateRect(card,NULL,0);
}
static LRESULT CALLBACK card_proc(HWND h,UINT m,WPARAM w,LPARAM l){
    if(job){
        if(m==0x113){
            if(!WaitForSingleObject(job,0)){result=1;running=0;}
            else if(!*jobCancel){
                wsprintfW(statusText,L"Preparing map tiles    %d%%\nThe original PNG stays in your world.",*jobPercent);
                InvalidateRect(h,NULL,0);
            }
            return 0;
        }
        if(m==16||(m==273&&(w&65535)==1)){cancel_work();return 0;}
    }
    if(m==16){running=0;return 0;}
    if(m==273){
        if((w&65535)==3 && (w>>16)==0x300){
            EnableWindow(acceptBtn,allowed());InvalidateRect(acceptBtn,NULL,0);
        }else if(w==1&&allowed()){result=1;running=0;}
        else if(w==2)running=0;
        return 0;
    }
    if(m==43){
        DRAWITEMSTRUCT *d=(DRAWITEMSTRUCT*)l;
        int off=d->itemState&4,primary=d->CtlID==1;
        panelFill(d->hDC,d->rcItem,off?0x474641:(d->itemState&1)?MUTED:primary?(requiredP?0x8994f6:GOLD):0x554831);
        drawLabel(d->hDC,primary?actionP:cancelP,d->rcItem,normalP,off?0x969690:primary?INK:LIGHT,0x25);
        if(d->itemState&16)DrawFocusRect(d->hDC,&d->rcItem);
        return 1;
    }
    if(m==15){
        PAINTSTRUCT ps;HDC dc=BeginPaint(h,&ps);RECT r={0,0,pw,ph};
        panelFill(dc,r,0x373024);r.bottom=pxP(3);panelFill(dc,r,GOLD);
        r.left=pxP(25);r.right=pw-r.left;r.top=pxP(17);r.bottom=pxP(57);
        drawLabel(dc,headingP,r,headP,GOLD,0x24);
        r.top=pxP(64);r.bottom=ph-pxP(requiredP?112:68);
        drawLabel(dc,bodyP,r,normalP,LIGHT,0x10);
        if(requiredP){
            r.top=pxP(118);r.bottom=ph-pxP(123);
            drawLabel(dc,requiredP,r,normalP,GOLD,0x10|0x2000);
        }
        EndPaint(h,&ps);return 0;
    }
    return DefWindowProcW(h,m,w,l);
}
int prompt(HWND owner,LPCWSTR heading,LPCWSTR message,LPCWSTR action,LPCWSTR cancel,LPCWSTR required){
    static int registered;
    if(!owner||running)return 0;
    HINSTANCE instance=GetModuleHandleW(NULL);
    if(!registered){
        WNDCLASSW wc={0};wc.hInstance=instance;wc.lpfnWndProc=card_proc;
        wc.lpszClassName=APP_CLASS L"Prompt";wc.hCursor=LoadCursorW(NULL,(LPCWSTR)32512);
        registered=RegisterClassW(&wc);if(!registered)return 0;
    }
    RECT windowRect;GetWindowRect(owner,&windowRect);
    int width=windowRect.right-windowRect.left,height=windowRect.bottom-windowRect.top;
    headingP=heading;bodyP=message;actionP=action;cancelP=cancel;requiredP=required;
    int idealH=required?310:221;
    scaleP=GetDpiForWindow(owner)*100/96;
    if(pxP(476)>width)scaleP=width*100/476;
    if(pxP(idealH+44)>height)scaleP=height*100/(idealH+44);
    pw=pxP(444);ph=pxP(idealH);
    card=CreateWindowExW(0x80,APP_CLASS L"Prompt",heading,0x82000000u,
        windowRect.left+(width-pw)/2,windowRect.top+(height-ph)/2,pw,ph,owner,NULL,instance,NULL);
    if(!card)return 0;
    normalP=CreateFontW(-pxP(16),0,0,0,500,0,0,0,1,0,0,5,0,APP_UI_FONT);
    headP=CreateFontW(-pxP(24),0,0,0,500,0,0,0,1,0,0,5,0,APP_TITLE_FONT);
    int margin=pxP(25),bw=(pw-2*margin-pxP(12))/2,y=ph-pxP(60);
    inputBox=NULL;cancelBtn=NULL;
    acceptBtn=CreateWindowExW(0,L"BUTTON",action,0x5001000b,pw-margin-bw,y,bw,pxP(37),card,(HMENU)1,instance,NULL);
    if(cancel)cancelBtn=CreateWindowExW(0,L"BUTTON",cancel,0x5001000b,margin,y,bw,pxP(37),card,(HMENU)2,instance,NULL);
    if(required){
        inputBox=CreateWindowExW(0,L"EDIT",L"",0x50810080,margin,ph-pxP(111),pw-2*margin,pxP(32),card,(HMENU)3,instance,NULL);
        SendMessageW(inputBox,0x30,(WPARAM)normalP,1);
        SendMessageW(inputBox,0xc5,261,0);EnableWindow(acceptBtn,0);
    }
    result=0;confirmation[0]=0;
    if(acceptBtn&&(!required||inputBox)&&(!cancel||cancelBtn)){
        running=1;EnableWindow(owner,0);ShowWindow(card,5);
        SetFocus(required?inputBox:cancel?cancelBtn:acceptBtn);
        MSG msg;
        if(job&&!SetTimer(card,773,100,NULL)){*jobCancel=1;running=0;}
        while(running){
            int status=GetMessageW(&msg,NULL,0,0);
            if(status<=0){if(!status)PostQuitMessage((int)msg.wParam);break;}
            if(job&&msg.message==256&&(msg.wParam==27||msg.wParam==13)){
                cancel_work();continue;
            }
            if(msg.message==256&&msg.wParam==27){running=0;break;}
            if(msg.message==256&&msg.wParam==13){
                if(GetFocus()==acceptBtn&&allowed()){result=1;running=0;}
                else if(GetFocus()==cancelBtn)running=0;
                continue;
            }
            if(msg.message==256&&msg.wParam==9&&IsDialogMessageW(card,&msg))continue;
            TranslateMessage(&msg);DispatchMessageW(&msg);
        }
        if(result&&required)lstrcpyW(confirmation,value);
        running=0;EnableWindow(owner,1);
    }
    DestroyWindow(card);SetForegroundWindow(owner);SetFocus(owner);
    DeleteObject(normalP);DeleteObject(headP);
    return result;
}
int notice(HWND h,LPCWSTR msg,LPCWSTR title,UINT flags){
    if(!h)return MessageBoxW(h,msg,title,flags);
    if(flags==0x124)return prompt(h,title,msg,L"Confirm",L"Return",NULL)?6:7;
    prompt(h,title,msg,L"Close",NULL,NULL);return 1;
}

int wait_import(HWND owner,HANDLE thread,volatile int *percent,volatile int *cancel){
    if(running)return 0;
    job=thread;jobPercent=percent;jobCancel=cancel;
    lstrcpyW(statusText,L"Opening PNG and preparing map tiles...");
    int ok=prompt(owner,L"Preparing map",statusText,L"Cancel",NULL,NULL);
    job=NULL;
    return ok;
}
