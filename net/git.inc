/* Git smart HTTP v0. One shallow commit. No shells, working tree writes or hooks here. */
#include "zlib.h"

#define MAX_OBJECTS 16384
#define MAX_ENTRY (32*1024*1024)
#define MAX_POOL (96*1024*1024)
typedef struct {
    u8 id[20], *bytes;
    N offset, len;
    int type;
} GitObj;
static GitObj objects[MAX_OBJECTS];
static unsigned nobj;
static u8 pool[MAX_POOL], delta[MAX_ENTRY+1], inflate_heap[98304];
static N pool_used, heap_used;
static char repo[80],wanted[96],commit[41],endpoint[180],post[200];
static char *project,branch[80];
static void report(const char *);
#define SNAP_CAP (64u<<20)
static N snap_used=64;
static unsigned snap_files;
static GitObj *choice;
static char chosen[96];
static int best, ties, seen, walked;
static N listed;

static voidpf arena_alloc(voidpf unused, unsigned count,unsigned size){
    N bytes=(N)count*size;
    if(bytes>sizeof(inflate_heap)-heap_used)return NULL;
    void *p=inflate_heap+heap_used;
    heap_used+=(bytes+7)&~(N)7;
    memset(p,0,bytes);
    return p;
}
static void arena_free(voidpf unused,voidpf addr){}

static int hx(int c){
    if(c>='0'&&c<='9')return c-'0';
    if(c>='a'&&c<='f')return c-'a'+10;
    return -1;
}
static int unhex(const u8 *p,u8 *dst){
    for(int i=0;i<20;i++){
        int h=hx(*p++),l=hx(*p++);
        if(h<0||l<0)return 0;
        dst[i]=h*16+l;
    }
    return 1;
}
static int pktlen(u8 *p,N left){
    if(left<4)return -1;
    int n=0;
    for(int i=0;i<4;i++){
        int v=hx(p[i]);if(v<0)return -1;
        n=n*16+v;
    }
    return n<=left&&(n==0||n>=4)?n:-1;
}
static void append(char *dst,const char *s){
    memcpy(dst+strlen(dst),s,strlen(s)+1);
}
static int simple(char c){
    return (c>='0'&&c<='9')||((c|32)>='a'&&(c|32)<='z')||c=='.'||c=='_'||c=='-';
}
static int git_args(void){
    char *p=job->url;
    if(!strncmp(p,"-b ",3)||!strncmp(p,"--branch ",9)){
        p+=p[1]=='b'?3:9;
        N k=0;
        while(*p&&*p!=' '){
            if(k>=sizeof(branch)-1||(!simple(*p)&&*p!='/'))return 0;
            branch[k++]=*p++;
        }
        if(!k||!*p)return 0;
        while(*p==' ')p++;
    }
    if(!strncmp(p,"https://github.com/",19))p+=19;
    N i=0;
    while(*p&&*p!=' '){
        if(i>=sizeof(repo)-1||(!simple(*p)&&*p!='/'))return 0;
        repo[i++]=*p++;
    }
    if(i>4&&!strcmp(repo+i-4,".git"))repo[i-=4]=0;
    char *slash=strchr(repo,'/');
    if(!slash||slash==repo||slash-repo>39||repo[0]=='.'||repo[0]=='-')return 0;
    project=slash+1;
    if(!*project||*project=='.'||*project=='-'||strlen(project)>31||strchr(project,'/'))return 0;
    while(*p==' ')p++;
    if(strlen(p)>=sizeof(wanted))return 0;
    for(i=0;*p;i++,p++){
        if(!simple(*p)&&*p!='/')return 0;
        wanted[i]=*p;
    }
    if(job->mode>=4&&*wanted)return 0;
    append(endpoint,"/");append(endpoint,repo);append(endpoint,".git/info/refs?service=git-upload-pack");
    return 1;
}
static int ref_head(u8 *in,N size){
    while(size){
        int n=pktlen(in,size);
        if(n<0)return 0;
        if(n>=50){
            int head=!memcmp(in+44," HEAD",5)&&in[49]==0;
            int ref=n>56&&!memcmp(in+44," refs/heads/",12);
            if(ref){
                int k=56;
                while(k<n&&in[k]&&in[k]!='\n')k++;
                N len=k-56;
                if(job->mode==4&&len&&len<256){
                    char name[256];
                    for(N i=0;i<len;i++){
                        u8 c=in[56+i];name[i]=c>=33&&c<=126?c:'?';
                    }
                    name[len]=0;report(name);
                }
                head=*branch&&len==strlen(branch)&&!memcmp(in+56,branch,len);
            }else if(*branch)head=0;
            if(head&&job->mode!=4){
                u8 id[20];
                if(!unhex(in+4,id))return 0;
                memcpy(commit,in+4,40);
                return 1;
            }
        }
        if(!n)n=4;
        size-=n;in+=n;
    }
    return job->mode==4&&listed;
}
static void upload_request(void){
    endpoint[0]=0;
    append(endpoint,"/");append(endpoint,repo);append(endpoint,".git/git-upload-pack");
    if(job->mode==5){
        append(post,"0056want ");append(post,commit);
        append(post," no-progress side-band-64k ofs-delta\n000ddeepen 1\n00000009done\n");
        return;
    }
    append(post,"005dwant ");append(post,commit);
    append(post," no-progress side-band-64k ofs-delta filter\n000ddeepen 1\n001cfilter blob:limit=65537\n00000009done\n");
}
static N unpack_sideband(u8 *p,N size){
    N i=0,out=0;
    while(i<size){
        int n=pktlen(p+i,size-i);
        if(n<0)return 0;
        if(!n){i+=4;continue;}
        if(n<=5)return 0;
        u8 channel=p[i+4];
        if(channel==1){
            memmove(p+out,p+i+5,n-5);out+=n-5;
        }else if(channel!=2&&!(n==8&&!memcmp(p+i+4,"NAK\n",4))&&
                 !(n==52&&!memcmp(p+i+4,"shallow ",8)))return 0;
        i+=n;
    }
    return out;
}
static u32 be32(const u8 *p){
    return ((u32)p[0]<<24)|((u32)p[1]<<16)|((u32)p[2]<<8)|p[3];
}
static GitObj *lookup(const u8 *id){
    for(unsigned i=0;i<nobj;i++)if(!memcmp(id,objects[i].id,20))return objects+i;
    return NULL;
}
static N varint(u8 **p,u8 *end){
    N v=0;
    for(int shift=0;shift<28&&*p<end;shift+=7){
        int b=*(*p)++;
        v|=(N)(b&127)<<shift;
        if(!(b&128))return v;
    }
    return (N)-1;
}
static int apply_delta(GitObj *obj,GitObj *base,N n){
    u8 *p=delta,*end=p+n;
    if(varint(&p,end)!=base->len)return 0;
    N len=varint(&p,end),used=0;
    if(len>MAX_ENTRY||len>MAX_POOL-pool_used)return 0;
    obj->len=len;obj->type=base->type;
    while(p<end){
        unsigned cmd=*p++;
        if(cmd&128){
            N offset=0,count=0;
            for(int i=0;i<7;i++)if(cmd&(1u<<i)){
                if(p>=end)return 0;
                if(i<4)offset|=(N)*p++<<(8*i);
                else count|=(N)*p++<<(8*(i-4));
            }
            if(!count)count=65536;
            if(offset>base->len||count>base->len-offset||count>len-used)return 0;
            memcpy(obj->bytes+used,base->bytes+offset,count);used+=count;
        }else{
            if(!cmd||cmd>end-p||cmd>len-used)return 0;
            memcpy(obj->bytes+used,p,cmd);used+=cmd;p+=cmd;
        }
    }
    return used==len;
}
static void object_id(GitObj *obj){
    static const char *names[]={"","commit ","tree ","blob ","tag "};
    char num[24];int i=23;num[i]=0;N n=obj->len;
    do{num[--i]='0'+n%10;n/=10;}while(n);
    br_sha1_context ctx;
    br_sha1_init(&ctx);
    br_sha1_update(&ctx,names[obj->type],strlen(names[obj->type]));
    br_sha1_update(&ctx,num+i,24-i);
    br_sha1_update(&ctx,obj->bytes,obj->len);
    br_sha1_out(&ctx,obj->id);
}
static int parse_pack(u8 *data,N size){
    if(size<32||memcmp(data,"PACK",4)||be32(data+4)!=2)return 0;
    u32 count=be32(data+8);
    if(!count||count>MAX_OBJECTS)return 0;
    u8 *p=data+12,*end=data+size-20,hash[20];
    br_sha1_context ctx;br_sha1_init(&ctx);br_sha1_update(&ctx,data,size-20);br_sha1_out(&ctx,hash);
    if(memcmp(hash,end,20))return 0;
    while(nobj<count){
        if(p>=end)return 0;
        GitObj *obj=&objects[nobj],*base=NULL;
        obj->offset=p-data;
        int b=*p++,shift=4;
        obj->type=(b>>4)&7;
        N n=b&15;
        while(b&128){
            if(p>=end||shift>=25)return 0;
            b=*p++;n|=(N)(b&127)<<shift;shift+=7;
        }
        if(n>MAX_ENTRY)return 0;
        if(obj->type==6){
            if(p>=end)return 0;
            b=*p++;N back=b&127;
            while(b&128){
                if(p>=end||back>obj->offset)return 0;
                b=*p++;back=((back+1)<<7)+(b&127);
            }
            if(!back||back>obj->offset)return 0;
            for(unsigned j=0;j<nobj;j++)if(objects[j].offset==obj->offset-back)base=objects+j;
            if(!base)return 0;
        }else if(obj->type==7){
            if(end-p<20||!(base=lookup(p)))return 0;
            p+=20;
        }else if(obj->type<1||obj->type>4)return 0;
        if(!base&&n>=MAX_POOL-pool_used)return 0;
        obj->bytes=pool+pool_used;
        z_stream z={0};heap_used=0;z.zalloc=arena_alloc;z.zfree=arena_free;
        z.next_in=p;z.avail_in=end-p;z.next_out=base?delta:obj->bytes;z.avail_out=n+1;
        if(inflateInit(&z)!=Z_OK)return 0;
        int r=inflate(&z,Z_FINISH);
        inflateEnd(&z);
        if(r!=Z_STREAM_END||z.total_out!=n||!z.total_in||z.total_in>end-p)return 0;
        p+=z.total_in;
        obj->len=n;
        if(base&&!apply_delta(obj,base,n))return 0;
        pool_used+=obj->len;object_id(obj);nobj++;
    }
    return p==end;
}

static int kind(const char *s){
    N n=strlen(s);
    if(n>2&&!strcmp(s+n-2,".c"))return 'c';
    if(n>3&&!strcmp(s+n-3,".sh"))return 's';
    if(n>4&&!strcmp(s+n-4,".lua"))return 'l';
    return 't';
}
static int ascii_file(GitObj *f){
    if(!f||f->type!=3||!f->len||f->len>65536)return 0;
    for(N k=0;k<f->len;k++){
        u8 c=f->bytes[k];
        if((c<32||c>126)&&c!=9&&c!=10&&c!=13)return 0;
    }
    return 1;
}
static void report(const char *text){
    N n=strlen(text);
    if(listed+n+2>=65536)return;
    memcpy(job->out+listed,text,n);listed+=n;
    job->out[listed++]='\n';job->out[listed]=0;
}
static int tree(GitObj *t,char *path,N pos,int depth){
    if(!t||t->type!=2||depth>12)return 0;
    u8 *p=t->bytes,*end=p+t->len;
    while(p<end){
        if(++walked>65536)return 0;
        unsigned mode=0;
        while(p<end&&*p!=' '){
            if(*p<'0'||*p>'7'||mode>0177777)return 0;
            mode=mode*8+*p++-'0';
        }
        if(p==end)return 0;
        u8 *s=++p;
        int valid=1;
        while(p<end&&*p){if(*p<32||*p>126||*p=='/')valid=0;p++;}
        if(end-p<21||s==p)return 0;
        N n=p-s;
        GitObj *f=lookup(p+1);p+=21;
        if(!valid||pos+n>=(job->mode==5?254:95)||(s[0]=='.'&&(n==1||(n==2&&s[1]=='.')))){if(job->mode==5)return 0;continue;}
        memcpy(path+pos,s,n);path[pos+n]=0;
        if(mode==040000){
            path[pos+n]='/';
            if(!tree(f,path,pos+n+1,depth+1))return 0;
            continue;
        }
        if(job->mode==5){
            if(mode==0160000)continue; /* submodule */
            if(!f||f->type!=3||snap_used+264+f->len+1>SNAP_CAP)return 0;
            u8 *record=job->out+snap_used;
            u32 len=f->len;
            memcpy(record,&len,4);memcpy(record+4,&mode,4);
            memcpy(record+8,path,pos+n+1);
            memcpy(record+264,f->bytes,len);record[264+len]=0;
            snap_used+=265+len;snap_files++;
            continue;
        }
        if((mode!=0100644&&mode!=0100755)||!ascii_file(f))continue;
        if(++seen<=30)report(path);
        if(job->mode==2)continue;
        int score=0;
        if(*wanted){
            if(strcmp(wanted,path))continue;
            score=4;
        }else if(kind(path)!='t'){
            score=1;
            if(!pos)score=2;
            if(!strcmp(path,"main.c")||!strcmp(path,"main.lua")||!strcmp(path,"main.sh"))score=3;
        }
        if(score>best){
            choice=f;memcpy(chosen,path,pos+n+1);best=score;ties=0;
        }else if(score==best&&score)ties=1;
    }
    return 1;
}
static int git_package(void){
    N n=unpack_sideband(payload,job->size);
    if(!n||!parse_pack(payload,n))return 932;
    u8 id[20];if(!unhex((u8*)commit,id))return 932;
    GitObj *tip=lookup(id);
    if(!tip||tip->type!=1||tip->len<46||memcmp(tip->bytes,"tree ",5)||
       !unhex(tip->bytes+5,id))return 932;
    char path[256];
    if(job->mode!=5)report(commit);
    if(!tree(lookup(id),path,0,0))return 932;
    if(job->mode==5){
        memcpy(job->out,&snap_files,4);memcpy(job->out+4,commit,41);
        job->size=snap_used;return 3;
    }
    if(!seen)report("No supported ASCII files up to 64 KiB.");
    if(seen>30)report("Showing first 30 supported paths.");
    if(job->mode==2||!choice||ties){
        if(job->mode!=2)report("Select one path: git clone OWNER/REPO PATH");
        job->size=listed;return 2;
    }
    u8 *pkg=job->out;
    memset(pkg,0,800);
    memcpy(pkg,"ASTRAP04",8);pkg[8]=kind(chosen);
    u32 len=choice->len;memcpy(pkg+12,&len,4);
    memcpy(pkg+16,project,strlen(project));memcpy(pkg+48,repo,strlen(repo));
    memcpy(pkg+144,chosen,strlen(chosen));memcpy(pkg+240,commit,40);
    memcpy(pkg+281,commit,7);pkg[288]=' ';
    for(N j=1;j<tip->len;j++)if(tip->bytes[j-1]=='\n'&&tip->bytes[j]=='\n'){
        for(N k=0;k<110&&j+1+k<tip->len;k++){
            u8 c=tip->bytes[j+1+k];
            if(c=='\n')break;
            pkg[289+k]=(c>=32&&c<=126)?c:'?';
        }
        break;
    }
    u32 hash=2166136261u;
    for(N i=0;i<len;i++)hash=(hash^choice->bytes[i])*16777619u;
    if(*branch){memcpy(pkg+640,"BR11",4);memcpy(pkg+644,branch,strlen(branch)+1);}
    memcpy(pkg+772,&hash,4);
    memcpy(pkg+800,choice->bytes,len);
    job->size=800+len;return 1;
}
