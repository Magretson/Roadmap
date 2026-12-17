#include "borders.h"
Border regions[LIMIT_BORDERS];
int region_count;
static wchar_t dataPath[260],temp[260];
static int writable;
static DWORD signature=0x32424452;
static int read_exact(HANDLE f,void *data,DWORD bytes){
    DWORD got=0;
    return ReadFile(f,data,bytes,&got,NULL)&&got==bytes;
}
static int write_exact(HANDLE f,const void *data,DWORD bytes){
    DWORD got=0;
    return WriteFile(f,data,bytes,&got,NULL)&&got==bytes;
}
static int valid_record(Border *b){
    if(b->count<1||b->count>LIMIT_POINTS||b->colour<0||b->colour>=PALETTE||
       b->name[80]||b->summary[600]||(b->closed!=0&&b->closed!=1))return 0;
    for(int k=0;k<b->count;k++){
        POINT p=b->pt[k];
        if(p.x<0||p.x>GRID||p.y<0||p.y>GRID)return 0;
    }
    return !b->closed||b->count>=3;
}
#define HEAD (sizeof(Border)-sizeof(regions[0].pt)-sizeof(int)-sizeof(regions[0].wall)-sizeof(regions[0].link))
int borders_load(LPCWSTR world){
    region_count=0;writable=0;
    if(lstrlenW(world)>228)return 0;
    lstrcpyW(dataPath,world);lstrcatW(dataPath,L"\\Maps\\Borders.rdb");
    lstrcpyW(temp,world);lstrcatW(temp,L"\\Maps\\Borders.tmp");
    HANDLE f=CreateFileW(dataPath,0x80000000,1,NULL,3,128,NULL);
    if(f==(HANDLE)-1){writable=GetLastError()==2;return writable;}
    DWORD magic,n;
    int ok=read_exact(f,&magic,4)&&(magic==signature||magic==0x31424452)&&read_exact(f,&n,4)&&n<=LIMIT_BORDERS;
    for(UINT i=0;ok&&i<n;i++){
        Border *b=&regions[i];
        b->walls=0;for(int k=0;k<260;k++)b->link[k]=0;
        ok=read_exact(f,b,HEAD)&&b->count>0&&b->count<=LIMIT_POINTS&&
           read_exact(f,b->pt,b->count*sizeof(POINT))&&valid_record(b);
        if(ok&&magic==signature){
            if(!read_exact(f,b->link,sizeof(b->link))||b->link[259]){ok=0;break;}
            ok=read_exact(f,&b->walls,4)&&b->walls>=0&&b->walls<=LIMIT_POINTS+4;
            if(ok&&b->walls)ok=read_exact(f,b->wall,b->walls*sizeof(POINT));
            for(int k=0;ok&&k<b->walls;k++){
                POINT q=b->wall[k];
                ok=(q.x==-1&&q.y==-1)||(q.x>=0&&q.x<=GRID&&q.y>=0&&q.y<=GRID);
            }
        }
    }
    CloseHandle(f);
    if(ok)region_count=n;
    return writable=ok;
}
static int store(int skip){
    if(!writable)return 0;
    int count=region_count-(skip>=0);
    HANDLE f=CreateFileW(temp,0x40000000,0,NULL,1,128,NULL);
    if(f==(HANDLE)-1)return 0;
    int ok=write_exact(f,&signature,4)&&write_exact(f,&count,4);
    for(int i=0;ok&&i<region_count;i++)if(i!=skip){
        Border *b=&regions[i];
        ok=valid_record(b)&&write_exact(f,b,HEAD+b->count*sizeof(POINT))&&
           write_exact(f,b->link,sizeof(b->link))&&write_exact(f,&b->walls,4)&&(!b->walls||write_exact(f,b->wall,b->walls*sizeof(POINT)));
    }
    ok=ok&&FlushFileBuffers(f);
    CloseHandle(f);
    if(ok&&MoveFileExW(temp,dataPath,9))return 1;
    DeleteFileW(temp);return 0;
}
int borders_save(void){return store(-1);}
int borders_remove(int id){
    if(id<0||id>=region_count||!store(id))return 0;
    for(int i=id+1;i<region_count;i++){
        unsigned char *dst=(unsigned char*)&regions[i-1],*src=(unsigned char*)&regions[i];
        for(UINT k=0;k<sizeof(Border);k++)dst[k]=src[k];
    }
    region_count--;return 1;
}
int borders_add(void){
    if(!writable||region_count>=LIMIT_BORDERS)return -1;
    Border *b=&regions[region_count];
    for(UINT i=0;i<HEAD;i++)((unsigned char*)b)[i]=0;
    b->walls=0;for(int k=0;k<260;k++)b->link[k]=0;
    b->colour=region_count%PALETTE;
    wsprintfW(b->name,L"Territory %d",region_count+1);
    return region_count++;
}
static long long turn(POINT a,POINT b,POINT c){
    return (long long)(b.x-a.x)*(c.y-a.y)-(long long)(b.y-a.y)*(c.x-a.x);
}
static int along(POINT a,POINT b,POINT p){
    return (long long)(p.x-a.x)*(p.x-b.x)<=0&&(long long)(p.y-a.y)*(p.y-b.y)<=0;
}
static int intersect(POINT a,POINT b,POINT c,POINT d){
    long long u=turn(a,b,c),v=turn(a,b,d),s=turn(c,d,a),t=turn(c,d,b);
    return (!u&&along(a,b,c))||(!v&&along(a,b,d))||(!s&&along(c,d,a))||(!t&&along(c,d,b))||
        (u&&v&&s&&t&&(u<0)!=(v<0)&&(s<0)!=(t<0));
}
int valid_shape(Border *b){
    int n=b->count;
    if(n<3)return 0;
    long long area=0;
    for(int i=0;i<n;i++){
        POINT a=b->pt[i],p=b->pt[(i+1)%n];
        if(a.x==p.x&&a.y==p.y)return 0;
        area+=(long long)a.x*p.y-(long long)a.y*p.x;
        for(int j=i+2;j<n;j++){
            if(i==0&&j==n-1)continue;
            if(intersect(a,p,b->pt[j],b->pt[(j+1)%n]))return 0;
        }
    }
    return area!=0;
}
static long long sq(int x){return (long long)x*x;}
int vertex(Border *b,int x,int y,int tolerance){
    int found=-1;
    long long best=sq(tolerance);
    for(int i=0;i<b->count;i++){
        POINT a=on_screen(b->pt[i]);
        long long d=sq(a.x-x)+sq(a.y-y);
        if(d<=best){best=d;found=i;}
    }
    return found;
}
int segment(Border *b,int x,int y,int tolerance){
    for(int i=0;i<b->count-1+b->closed;i++){
        POINT a=on_screen(b->pt[i]),p=on_screen(b->pt[(i+1)%b->count]);
        int dx=p.x-a.x,dy=p.y-a.y;
        long long len=sq(dx)+sq(dy),dot=(long long)(x-a.x)*dx+(long long)(y-a.y)*dy;
        if(!len||dot<0||dot>len)continue;
        long long d=(long long)(x-a.x)*dy-(long long)(y-a.y)*dx;
        if(d>500000000||d< -500000000)continue;
        if(d*d<=sq(tolerance)*len)return i;
    }
    return -1;
}
static int contains(Border *b,int x,int y){
    if(vertex(b,x,y,5)>=0||segment(b,x,y,4)>=0)return 1;
    if(!b->closed)return 0;
    POINT p=on_map(x,y);int in=0;
    for(int i=0,j=b->count-1;i<b->count;j=i++){
        POINT a=b->pt[j],c=b->pt[i];
        if((a.y>p.y)!=(c.y>p.y)&&(turn(a,c,p)>0)==(c.y>a.y))in=!in;
    }
    return in;
}
int pick_border(int x,int y,int after){
    if(!inside_map(x,y))return -1;
    int start=after<0?region_count:after;
    for(int k=1;k<=region_count;k++){
        int i=(start-k+region_count)%region_count;
        if(contains(&regions[i],x,y))return i;
    }
    return -1;
}
int border_hit(int id,int x,int y){return contains(&regions[id],x,y);}

// Iterative screen-space simplification keeps sharp turns without flooding
// the editor with one handle per mouse packet.
void simplify_pencil(Border *b){
    static int ranges[2*LIMIT_POINTS],keep[LIMIT_POINTS];
    int n=b->count,top=0;
    if(n<3)return;
    for(int i=0;i<n;i++)keep[i]=0;
    keep[0]=keep[n-1]=1;ranges[top++]=0;ranges[top++]=n-1;
    while(top){
        int j=ranges[--top],i=ranges[--top],split=-1;
        POINT a=on_screen(b->pt[i]),z=on_screen(b->pt[j]);
        int dx=z.x-a.x,dy=z.y-a.y;
        long long len=sq(dx)+sq(dy),best=0;
        for(int k=i+1;k<j;k++){
            POINT p=on_screen(b->pt[k]);
            long long dot=(long long)(p.x-a.x)*dx+(long long)(p.y-a.y)*dy;
            long long dist;
            if(dot<=0)dist=sq(p.x-a.x)+sq(p.y-a.y);
            else if(dot>=len)dist=sq(p.x-z.x)+sq(p.y-z.y);
            else{
                long long cross=turn(a,z,p);
                dist=(cross>2000000000||cross< -2000000000)?4000000:cross*cross/len;
            }
            if(dist>best){best=dist;split=k;}
        }
        if(best>=3&&split>0){
            keep[split]=1;ranges[top++]=i;ranges[top++]=split;
            ranges[top++]=split;ranges[top++]=j;
        }
    }
    int out=0;
    for(int i=0;i<n;i++)if(keep[i])b->pt[out++]=b->pt[i];
    b->count=out;
}
static int inside_loop(Border *b,POINT p){
    int in=0;
    for(int i=0,j=b->count-1;i<b->count;j=i++){
        POINT a=b->pt[j],c=b->pt[i];
        if((a.y>p.y)!=(c.y>p.y)&&(turn(a,c,p)>0)==(c.y>a.y))in=!in;
    }
    return in;
}
static int same_point(POINT a,POINT b){return a.x==b.x&&a.y==b.y;}
static void keep_tail(Border *b,POINT *path,int start,int limit,int step,POINT joint){
    int drawing=0;
    for(int i=start;i!=limit;i+=step){
        POINT p=path[i];
        if(same_point(p,joint))continue;
        if(!inside_loop(b,p))break;
        if(!drawing){
            if(b->walls){POINT gap={-1,-1};b->wall[b->walls++]=gap;}
            b->wall[b->walls++]=joint;drawing=1;
        }
        b->wall[b->walls++]=p;
    }
}
// Report 0 for an open draft, 1 for a closed loop, 2 for a trapped tail.
// A loop is cut at the actual crossing. Keep the longest simple loop first.
int close_pencil(Border *b,int snap){
    static Border loop;
    int n=b->count;
    if(n<3)return 0;
    POINT start=on_screen(b->pt[0]),end=on_screen(b->pt[n-1]);
    if(sq(start.x-end.x)+sq(start.y-end.y)<=sq(snap)){
        if(same_point(b->pt[0],b->pt[n-1]))b->count--;
        if(valid_shape(b)){b->closed=1;return 1;}
        b->count=n;
    }
    for(int gap=n-2;gap>=2;gap--)for(int i=0;i+gap<n-1;i++){
        int j=i+gap;
        POINT a=b->pt[i],z=b->pt[i+1],c=b->pt[j],d=b->pt[j+1];
        if(!intersect(a,z,c,d))continue;
        long long den=turn(c,d,a)-turn(c,d,z),num=turn(c,d,a);
        if(!den)continue;
        POINT joint={a.x+(int)((z.x-a.x)*num/den),a.y+(int)((z.y-a.y)*num/den)};
        loop.count=1;loop.pt[0]=joint;loop.walls=0;
        for(int k=i+1;k<=j;k++)if(!same_point(joint,b->pt[k]))loop.pt[loop.count++]=b->pt[k];
        if(!valid_shape(&loop))continue;
        keep_tail(&loop,b->pt,i,-1,-1,joint);
        keep_tail(&loop,b->pt,j+1,n,1,joint);
        b->count=loop.count;b->closed=1;b->walls=loop.walls;
        for(int k=0;k<b->count;k++)b->pt[k]=loop.pt[k];
        for(int k=0;k<b->walls;k++)b->wall[k]=loop.wall[k];
        return b->walls?2:1;
    }
    return 0;
}
