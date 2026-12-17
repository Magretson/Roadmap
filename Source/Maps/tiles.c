// Roadmap tile pack v1. Separate immutable directory and independently
// compressed blocks. Only the import thread writes files, always to staging.
#include "tiles.h"
#define SIGNATURE 0x31544d52u
#define XPRESS_ID 3
#define BAD_FILE ((HANDLE)-1)
static int lesser(int a,int b){return a<b?a:b;}
static void *allocate(WPARAM bytes){return VirtualAlloc(NULL,bytes,0x3000,4);}
static void discard(void *p){if(p)VirtualFree(p,0,0x8000);}
static HANDLE reading(LPCWSTR path){return CreateFileW(path,0x80000000,1,NULL,3,128,NULL);}
int source_tag(LPCWSTR path,SourceTag *tag){
    HANDLE f=reading(path);
    if(f==BAD_FILE)return 0;
    LARGE_INTEGER size,time;
    FILETIME ft;
    int ok=GetFileSizeEx(f,&size)&&GetFileTime(f,NULL,NULL,&ft);
    if(ok){
        tag->size=size.QuadPart;
        time.QuadPart=0;
        const unsigned char *a=(const unsigned char*)&ft;
        for(int i=0;i<8;i++)((unsigned char*)&time)[i]=a[i];
        tag->stamp=time.QuadPart;
    }
    CloseHandle(f);return ok;
}
static int seek_to(HANDLE f,Wide offset){
    LARGE_INTEGER at;at.QuadPart=offset;
    return SetFilePointerEx(f,at,NULL,0);
}
static int take(HANDLE f,void *buf,DWORD n){
    DWORD got;return ReadFile(f,buf,n,&got,NULL)&&got==n;
}
static int put_bytes(HANDLE f,const void *buf,DWORD n){
    DWORD sent;return WriteFile(f,buf,n,&sent,NULL)&&sent==n;
}
static int levels(Pyramid *p,UINT width,UINT height){
    if(!width||!height||width>MAX_SIDE||height>MAX_SIDE)return 0;
    int w=width,h=height,total=0;
    for(int i=0;i<LEVELS;i++){
        Level *l=&p->level[i];
        l->w=w;l->h=h;l->nx=(w+SIDE-1)/SIDE;l->ny=(h+SIDE-1)/SIDE;l->first=total;
        total+=l->nx*l->ny;
        if(l->nx==1&&l->ny==1){p->last=i;return total<=MAX_TILES?total:0;}
        w=(w+1)/2;h=(h+1)/2;
    }
    return 0;
}
static DWORD checksum(const DWORD *p){
    DWORD s=2166136261u;
    for(int i=0;i<PIXELS;i++)s=(s^p[i])*16777619u;
    return s;
}
typedef struct {HANDLE file; void *decoder; DWORD *scratch;} Reader;
static int decode(Reader *r,TileRef ref,DWORD *dest){
    if(!seek_to(r->file,ref.offset)||!ref.bytes||ref.bytes>TILE_BYTES)return 0;
    if(ref.bytes==TILE_BYTES){
        if(!take(r->file,dest,TILE_BYTES))return 0;
    }else{
        WPARAM n=0;
        if(!take(r->file,r->scratch,ref.bytes)||
           !Decompress(r->decoder,r->scratch,ref.bytes,dest,TILE_BYTES,&n)||n!=TILE_BYTES)return 0;
    }
    return checksum(dest)==ref.hash;
}
// Pad with the final pixel rather than black. This also handles odd dimensions.
static void extend(DWORD *p,int w,int h){
    for(int y=0;y<h;y++){
        DWORD *row=p+y*SIDE;
        for(int x=w;x<SIDE;x++)row[x]=row[w-1];
    }
    for(int i=h*SIDE;i<PIXELS;i++)p[i]=p[i-SIDE];
}
static DWORD average(DWORD a,DWORD b,DWORD c,DWORD d){
    const DWORD m=0xff00ff;
    DWORD rb=(a&m)+(b&m)+(c&m)+(d&m)+0x20002;
    DWORD g=(a&0xff00)+(b&0xff00)+(c&0xff00)+(d&0xff00)+0x200;
    return ((rb>>2)&m)|((g>>2)&0xff00);
}
static int reduce_tile(Reader *r,Pyramid *p,Level *child,int x,int y,DWORD *dst,DWORD *tmp){
    for(int j=0;j<2;j++)for(int i=0;i<2;i++){
        int u=2*x+i,v=2*y+j;
        if(u>=child->nx||v>=child->ny)continue;
        if(!decode(r,p->ref[child->first+v*child->nx+u],tmp))return 0;
        for(int b=0;b<SIDE/2;b++){
            DWORD *s=tmp+2*b*SIDE,*t=dst+(j*SIDE/2+b)*SIDE+i*SIDE/2;
            for(int a=0;a<SIDE/2;a++,s+=2)t[a]=average(s[0],s[1],s[SIDE],s[SIDE+1]);
        }
    }
    return 1;
}
static Pyramid building;
int build_pack(LPCWSTR path,SourceTag tag,int width,int height,ReadTile reader,Progress *progress){
    Pyramid *p=&building;
    int count=levels(p,width,height);
    if(!count)return 0;
    PackHeader header={SIGNATURE,width,height,count,tag};
    HANDLE f=CreateFileW(path,0xc0000000,0,NULL,1,128,NULL);
    if(f==BAD_FILE)return 0;
    DWORD *tile=allocate(TILE_BYTES),*tmp=allocate(TILE_BYTES);
    Reader r={f,NULL,allocate(TILE_BYTES)};
    void *encoder=NULL;
    int ok=tile&&tmp&&r.scratch&&CreateCompressor(XPRESS_ID,NULL,&encoder)&&
        CreateDecompressor(XPRESS_ID,NULL,&r.decoder);
    Wide next=sizeof(header)+count*sizeof(TileRef);
    for(int k=0;ok&&k<=p->last;k++){
        Level *l=&p->level[k];
        for(int n=0;ok&&n<l->nx*l->ny;n++){
            int id=l->first+n,x=n%l->nx,y=n/l->nx;
            int w=lesser(SIDE,l->w-x*SIDE),h=lesser(SIDE,l->h-y*SIDE);
            if(progress->cancel){ok=0;break;}
            ok=k?reduce_tile(&r,p,l-1,x,y,tile,tmp):reader(x*SIDE,y*SIDE,w,h,tile);
            if(!ok)break;
            extend(tile,w,h);
            WPARAM len=0;
            int packed=Compress(encoder,tile,TILE_BYTES,r.scratch,TILE_BYTES,&len)&&len&&len<TILE_BYTES;
            TileRef *ref=&p->ref[id];
            ref->bytes=packed?(DWORD)len:TILE_BYTES;
            ref->offset=next;ref->hash=checksum(tile);
            ok=seek_to(f,next)&&put_bytes(f,packed?r.scratch:tile,ref->bytes);
            next+=ref->bytes;
            progress->percent=(id+1)*99/count;
        }
    }
    if(ok)ok=!progress->cancel&&seek_to(f,0)&&put_bytes(f,&header,sizeof(header))&&
        put_bytes(f,p->ref,count*sizeof(TileRef))&&FlushFileBuffers(f);
    if(encoder)CloseCompressor(encoder);
    if(r.decoder)CloseDecompressor(r.decoder);
    discard(r.scratch);discard(tile);discard(tmp);CloseHandle(f);
    if(!ok)DeleteFileW(path);
    return ok;
}
static int directory(HANDLE file,Pyramid *p,SourceTag tag){
    PackHeader *h=&p->header;LARGE_INTEGER size;
    if(!GetFileSizeEx(file,&size)||!take(file,h,sizeof(*h))||h->magic!=SIGNATURE||
        h->png.size!=tag.size||h->png.stamp!=tag.stamp)return 0;
    int count=levels(p,h->w,h->h);
    if(!count||h->count!=(DWORD)count||!take(file,p->ref,count*sizeof(TileRef)))return 0;
    Wide offset=sizeof(*h)+count*sizeof(TileRef);
    for(int i=0;i<count;i++){
        TileRef ref=p->ref[i];
        if(ref.offset!=offset||!ref.bytes||ref.bytes>TILE_BYTES)return 0;
        offset+=ref.bytes;
    }
    return offset==(Wide)size.QuadPart;
}

// The UI pins a rectangular set of immutable tiles until the next view.
// A single worker owns the file pointer. There is no disk I/O under the lock.
#define CAP 160
static Pyramid live;
static Reader stream;
static DWORD *overview;
static SRWLOCK guard;
static HANDLE wake,worker;
static HWND host;
static int stopping,published,failed,watching,activeLevel;
typedef struct {DWORD *data;int id;Wide age;} Slot;
static Slot slots[CAP];
static int requests[CAP],requested,visible,required[MAX_TILES],bad[MAX_TILES];
static DWORD *resident[MAX_TILES];
static Wide age;
static DWORD WINAPI fetch(void *arg){
    (void)arg;
    for(;;){
        AcquireSRWLockExclusive(&guard);
        if(stopping){ReleaseSRWLockExclusive(&guard);break;}
        int id=-1;
        for(int j=0;j<requested;j++){
            int key=requests[j];
            if(!resident[key]&&!bad[key]){id=key;break;}
        }
        int victim=-1;
        if(id>=0)for(int i=0;i<CAP;i++){
            if(!slots[i].data){victim=i;break;}
            if(!required[slots[i].id]&&(victim<0||slots[i].age<slots[victim].age))victim=i;
        }
        if(victim<0){
            ReleaseSRWLockExclusive(&guard);
            WaitForSingleObject(wake,0xffffffff);continue;
        }
        Slot *s=&slots[victim];
        if(s->data)resident[s->id]=NULL;
        DWORD *data=s->data;
        ReleaseSRWLockExclusive(&guard);
        if(!data)data=allocate(TILE_BYTES);
        int ok=data&&decode(&stream,live.ref[id],data);
        AcquireSRWLockExclusive(&guard);
        if(ok){
            s->data=resident[id]=data;s->id=id;s->age=++age;
        }else{
            discard(data);s->data=NULL;bad[id]=failed=1;
        }
        published=1;
        ReleaseSRWLockExclusive(&guard);
    }
    return 0;
}
void terrain_close(void){
    if(watching)KillTimer(host,772);
    watching=0;
    if(worker){
        AcquireSRWLockExclusive(&guard);stopping=1;ReleaseSRWLockExclusive(&guard);
        SetEvent(wake);WaitForSingleObject(worker,0xffffffff);CloseHandle(worker);worker=NULL;
    }
    if(wake){CloseHandle(wake);wake=NULL;}
    if(stream.file&&stream.file!=BAD_FILE)CloseHandle(stream.file);
    if(stream.decoder)CloseDecompressor(stream.decoder);
    discard(stream.scratch);discard(overview);
    stream.file=stream.decoder=NULL;stream.scratch=overview=NULL;
    for(int i=0;i<CAP;i++){discard(slots[i].data);slots[i].data=NULL;}
    for(int i=0;i<MAX_TILES;i++){required[i]=bad[i]=0;resident[i]=NULL;}
    stopping=published=failed=requested=visible=0;host=NULL;
}
int terrain_open(LPCWSTR path,SourceTag tag,HWND window,UINT *width,UINT *height){
    terrain_close();
    host=window;stream.file=reading(path);
    if(stream.file==BAD_FILE||!directory(stream.file,&live,tag))goto fail;
    overview=allocate(TILE_BYTES);stream.scratch=allocate(TILE_BYTES);
    if(!overview||!stream.scratch||!CreateDecompressor(XPRESS_ID,NULL,&stream.decoder)||
       !decode(&stream,live.ref[live.header.count-1],overview))goto fail;
    resident[live.header.count-1]=overview;
    wake=CreateEventW(NULL,0,0,NULL);
    if(!wake||!(worker=CreateThread(NULL,0,fetch,NULL,0,NULL)))goto fail;
    *width=live.header.w;*height=live.header.h;return 1;
fail:
    terrain_close();return 0;
}
int terrain_failed(void){
    AcquireSRWLockExclusive(&guard);int error=failed;ReleaseSRWLockExclusive(&guard);return error;
}
int terrain_tick(HWND window){
    if(!worker||window!=host)return 0;
    AcquireSRWLockExclusive(&guard);
    int changed=published,pending=0;published=0;
    for(int i=0;i<visible;i++)if(!resident[requests[i]]&&!bad[requests[i]])pending=1;
    ReleaseSRWLockExclusive(&guard);
    if(!pending&&watching){KillTimer(host,772);watching=0;}
    return changed;
}
typedef struct {int x,y,r,b;} Range;
static Range span(Level *l,int x,int y,int w,int h){
    Range a;
    a.x=(int)((long long)x*l->w/view.w)/SIDE;
    a.y=(int)((long long)y*l->h/view.h)/SIDE;
    a.r=(int)(((long long)(x+w)*l->w-1)/view.w)/SIDE;
    a.b=(int)(((long long)(y+h)*l->h-1)/view.h)/SIDE;
    return a;
}
static void want(int id){
    if(requested<CAP&&!required[id]){requests[requested++]=id;required[id]=1;}
}
static DWORD *snapshot[MAX_TILES];
static Level *pin(Level *l,Range a,int x,int y,int w,int h){
    AcquireSRWLockExclusive(&guard);
    for(int i=0;i<requested;i++)required[requests[i]]=0;
    requested=0;
    for(int j=a.y;j<=a.b;j++)for(int i=a.x;i<=a.r;i++)want(l->first+j*l->nx+i);
    visible=requested;
    int missing=0;
    for(int i=0;i<visible;i++){
        int id=requests[i];
        snapshot[id]=resident[id];
        if(!snapshot[id]&&!bad[id])missing=1;
    }
    // While zooming in, reuse the sharpest complete coarser view that is
    // already in memory. Never queue more work just to draw a fallback.
    Level *low=&live.level[live.last];
    if(missing)for(Level *p=l+1;p<low;p++){
        Range r=span(p,x,y,w,h);
        if((r.r-r.x+1)*(r.b-r.y+1)>CAP-requested)continue;
        int complete=1;
        for(int j=r.y;j<=r.b;j++)for(int i=r.x;i<=r.r;i++)
            if(!resident[p->first+j*p->nx+i])complete=0;
        if(!complete)continue;
        for(int j=r.y;j<=r.b;j++)for(int i=r.x;i<=r.r;i++){
            int key=p->first+j*p->nx+i;
            snapshot[key]=resident[key];want(key);
        }
        low=p;break;
    }
    for(int j=a.y>0?a.y-1:0;j<=a.b+1&&j<l->ny;j++)
        for(int i=a.x>0?a.x-1:0;i<=a.r+1&&i<l->nx;i++)want(l->first+j*l->nx+i);
    for(int i=0;i<CAP;i++)if(slots[i].data&&required[slots[i].id])slots[i].age=++age;
    ReleaseSRWLockExclusive(&guard);
    SetEvent(wake);
    if(missing&&!watching)watching=SetTimer(host,772,24,NULL)!=0;
    return low;
}
// Fixed point sampling across the whole viewport keeps the tile boundaries
// aligned with the original, normalised coordinate space at fractional zoom.
static int column[32768],fallback[32768];
static int sample_at(int x,int size,int extent){
    return (int)(((2LL*x+1)*size)/(2LL*extent));
}
void terrain_render(DWORD *pixels,int x,int y,int w,int h){
    if(!overview||w<1||w>32768||h<1)return;
    x-=view.x;y-=view.y;
    Level *overviewLevel=&live.level[live.last],*l=live.level;
    while(l<overviewLevel&&(long long)l->w*10>14LL*view.w&&(long long)l->h*10>14LL*view.h)l++;
    Range a=span(l,x,y,w,h);
    while(l<overviewLevel&&(a.r-a.x+1)*(a.b-a.y+1)>CAP){
        l++;a=span(l,x,y,w,h);
    }
    activeLevel=(int)(l-live.level);
    Level *coarse=pin(l,a,x,y,w,h);
    for(int i=0;i<w;i++){
        column[i]=sample_at(x+i,l->w,view.w);
        fallback[i]=sample_at(x+i,coarse->w,view.w);
    }
    for(int j=0;j<h;j++){
        int v=sample_at(y+j,l->h,view.h),base=l->first+(v/SIDE)*l->nx;
        DWORD *row=pixels+j*w;
        int fy=sample_at(y+j,coarse->h,view.h);
        int first=coarse->first+(fy/SIDE)*coarse->nx;
        for(int i=0;i<w;){
            int t=column[i]/SIDE;
            DWORD *src=snapshot[base+t];
            if(src){
                src+=(v%SIDE)*SIDE;
                do{row[i]=src[column[i]%SIDE];i++;}while(i<w&&column[i]/SIDE==t);
            }else{
                do{
                    int fx=fallback[i];
                    DWORD *low=coarse==overviewLevel?overview:snapshot[first+fx/SIDE];
                    row[i]=low[(fy%SIDE)*SIDE+fx%SIDE];i++;
                }while(i<w&&column[i]/SIDE==t);
            }
        }
    }
}

void terrain_info(int *level,int *cached,int *ready,int *wanted){
    *level=activeLevel;*cached=*ready=0;
    AcquireSRWLockExclusive(&guard);
    for(int i=0;i<CAP;i++)if(slots[i].data)(*cached)++;
    for(int i=0;i<visible;i++)if(resident[requests[i]])(*ready)++;
    *wanted=visible;
    ReleaseSRWLockExclusive(&guard);
}
