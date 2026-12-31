/* Native UEFI client for Astra. No libc, host bridge or disk I/O. */
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include "lwip/init.h"
#include "lwip/ip.h"
#include "lwip/netif.h"
#include "lwip/dhcp.h"
#include "lwip/dns.h"
#include "lwip/etharp.h"
#include "lwip/tcp.h"
#include "lwip/timeouts.h"
#include "netif/ethernet.h"
#include "bearssl.h"
#include "anchors.h"

typedef unsigned char u8;
typedef uint32_t u32;
typedef size_t N;
/* x64 UEFI integer/pointer calling convention. The two services with
   numeric first parameters have distinct prototypes. */
typedef N (*Fn)(void *,...);
typedef N (*Stall)(N);
typedef N (*LocateHandles)(u32,void *,void *,N *,void ***);
typedef struct {
    u32 magic, status, size, detail;
    u8 *out;
    char url[256];
    u32 mode, reserved;
} Job;
typedef struct {u32 state, hwlen, hdr, mtu, nvsize, access, mask, filters, max, count;
                u8 multicast[16][32], mac[32];} Mode;
typedef struct {
    N revision;
    Fn start, stop, init, reset, down, filter, station, stats, mcast, nv, status, tx, rx;
    void *event;
    Mode *mode;
} Snp;
static Snp *nic;
static Job *job;
static Fn *bs, *rt;
static u32 loaded[]={0x5b1b31a1,0x11d29562,0xa0003f8e,0x3b7269c9};
static u32 snp[]={0xa19832b9,0x11d3ac25,0x90002d9a,0x4dc13f27};
static u32 rng_guid[]={0x3152bca5,0x433deade,0x1dc02e86,0x441f29dc};
static struct netif net;
static u32 now,deadline;
static int ended,ready,started,initialized;
static struct tcp_pcb *link;
static u8 rx[2048],tx[2048],stream[32768],body[(65u<<20)],seed[48];
static N head,tail;
static ip_addr_t address;
static br_ssl_client_context client;
static br_x509_minimal_context verifier;
static br_sslio_context io;
static u8 iobuf[BR_SSL_BUFSIZE_BIDI];

void *memcpy(void *d,const void *s,N n){u8 *p=d;const u8 *q=s;while(n--)*p++=*q++;return d;}
void *memmove(void *d,const void *s,N n){u8 *p=d;const u8 *q=s;if(p<=q)return memcpy(d,s,n);while(n){n--;p[n]=q[n];}return d;}
void *memset(void *d,int v,N n){u8 *p=d;while(n--)*p++=v;return d;}
int memcmp(const void *d,const void *s,N n){const u8 *p=d,*q=s;while(n--){if(*p!=*q)return *p-*q;p++;q++;}return 0;}
N strlen(const char *s){N n=0;while(s[n])n++;return n;}
int strncmp(const char *s,const char *t,N n){while(n--){if(*s!=*t)return (u8)*s-(u8)*t;if(!*s++)break;t++;}return 0;}
int strcmp(const char *s,const char *t){return strncmp(s,t,(N)-1);}
char *strchr(const char *s,int c){do{if(*s==c)return (char*)s;}while(*s++);return 0;}
char *strncpy(char *d,const char *s,N n){for(N i=0;i<n;i++)d[i]=*s?*s++:0;return d;}
int atoi(const char*s){int v=0;while(*s>='0'&&*s<='9')v=v*10+*s++-'0';return v;}

static br_hmac_drbg_context gen;
u32 random32(void){u32 x;br_hmac_drbg_generate(&gen,&x,4);return x;}
static int entropy(void){
    Fn *rng=0;
    if(!bs[320/8](rng_guid,NULL,&rng)&&!rng[1](rng,NULL,sizeof(seed),seed))return 1;
    u32 a=1,b,c,d;
    __asm__ volatile("cpuid":"+a"(a),"=b"(b),"=c"(c),"=d"(d));
    if(!(c&(1u<<30)))return 0;
    for(int i=0;i<48;i+=8){
        N x;u8 ok=0;
        for(int j=0;j<20&&!ok;j++)__asm__ volatile("rdrand %0; setc %1":"=&r"(x),"=qm"(ok)::"cc");
        if(!ok||!x||x==(N)-1)return 0;
        memcpy(seed+i,&x,8);
    }
    return 1;
}
static int settime(void){
    struct {uint16_t y;u8 m,d,h,min,s,p;u32 ns;int16_t zone;u8 dst,pad;} t;
    if(rt[3](&t,NULL)||t.y<2024||t.y>9999||!t.m||t.m>12||!t.d||t.d>31)return 0;
    static const int months[]={0,31,59,90,120,151,181,212,243,273,304,334};
    int days=months[t.m-1]+t.d-1;
    for(int y=0;y<=t.y;y++){
        int leap=(y%4==0&&(y%100!=0||y%400==0));
        if(y<t.y)days+=365+leap;else if(t.m>2)days+=leap;
    }
    int seconds=t.h*3600+t.min*60+t.s;
    if(t.zone>=-1440&&t.zone<=1440)seconds-=60*t.zone;
    if(seconds<0){seconds+=86400;days--;}
    br_x509_minimal_set_time(&verifier,days+seconds/86400,seconds%86400);
    return 1;
}

u32 sys_now(void){return now;}
static err_t transmit(struct netif *n,struct pbuf *p){
    if(p->tot_len>sizeof(tx))return ERR_IF;
    pbuf_copy_partial(p,tx,p->tot_len,0);
    N len=p->tot_len;
    if(len<60){memset(tx+len,0,60-len);len=60;}
    if(nic->tx(nic,(N)0,len,tx,NULL,NULL,NULL))return ERR_IF;
    for(int i=0;i<2000;i++){
        void *done=NULL;
        if(!nic->status(nic,NULL,&done)&&done==tx)return ERR_OK;
        ((Stall)bs[248/8])((N)10);
    }
    ended=1;return ERR_IF;
}
static err_t setup(struct netif *n){
    n->name[0]='e';n->name[1]='0';
    n->hwaddr_len=6;memcpy(n->hwaddr,nic->mode->mac,6);
    n->mtu=1500;n->flags=NETIF_FLAG_BROADCAST|NETIF_FLAG_ETHARP|NETIF_FLAG_LINK_UP;
    n->output=etharp_output;n->linkoutput=transmit;return ERR_OK;
}
static int pump(void){
    if(now>=deadline||ended)return 0;
    for(int i=0;i<16;i++){
        N len=sizeof(rx);
        if(nic->rx(nic,NULL,&len,rx,NULL,NULL,NULL))break;
        if(len<14||len>sizeof(rx))continue;
        struct pbuf *p=pbuf_alloc(PBUF_RAW,len,PBUF_POOL);
        if(!p)break;
        pbuf_take(p,rx,len);
        if(net.input(p,&net)!=ERR_OK)pbuf_free(p);
    }
    ((Stall)bs[248/8])((N)1000);
    now++;sys_check_timeouts();
    return 1;
}
static void resolved(const char *name,const ip_addr_t *ip,void *arg){
    if(ip)address=*ip;
    ready=ip?1:-1;
}
static err_t connected(void *arg,struct tcp_pcb *pcb,err_t e){ready=e?-1:1;return ERR_OK;}
static void failed(void *arg,err_t e){link=NULL;ended=1;}
static err_t receive(void *arg,struct tcp_pcb *pcb,struct pbuf *p,err_t e){
    if(!p){ended=1;return ERR_OK;}
    if(p->tot_len>sizeof(stream)-(tail-head))return ERR_MEM;
    if(tail+p->tot_len>sizeof(stream)){memmove(stream,stream+head,tail-head);tail-=head;head=0;}
    pbuf_copy_partial(p,stream+tail,p->tot_len,0);tail+=p->tot_len;
    pbuf_free(p);return ERR_OK;
}
static int read_tls(void *unused,unsigned char *dst,N len){
    while(head==tail)if(!pump())return -1;
    if(len>tail-head)len=tail-head;
    memcpy(dst,stream+head,len);head+=len;
    if(link)tcp_recved(link,len);
    return (int)len;
}
static int write_tls(void *unused,const unsigned char *src,N len){
    while(link&&!ended){
        N n=tcp_sndbuf(link);
        if(n>len)n=len;
        if(n&&tcp_write(link,src,n,TCP_WRITE_FLAG_COPY)==ERR_OK){
            tcp_output(link);return (int)n;
        }
        if(!pump())break;
    }
    return -1;
}

static int prefix(const u8 *p,N n,const char *s){
    while(*s){
        if(!n--)return 0;
        u8 c=*p++;
        if(c>='A'&&c<='Z')c+=32;
        if(c!=*s++)return 0;
    }
    return 1;
}
static N line_end(N pos,N n){
    for(;pos+1<n;pos++)if(body[pos]==13&&body[pos+1]==10)return pos;
    return n;
}
/* Zero needs more input, one is complete, otherwise an error. */
static u8 payload[64u<<20];
static N limit;
static int response(N n,int eof){
    N pos=line_end(0,n), length=(N)-1;
    if(pos==n)return 0;
    if(pos<12||memcmp(body,"HTTP/1.",7)||body[8]!=' ')return 905;
    int status=0;
    for(int i=9;i<12;i++){
        if(body[i]<'0'||body[i]>'9')return 905;
        status=status*10+body[i]-'0';
    }
    if(status!=200)return status>=100&&status<=599?status:905;
    pos+=2;
    int chunked=0;
    for(;;){
        N end=line_end(pos,n);
        if(end==n)return 0;
        if(end==pos){pos+=2;break;}
        if(prefix(body+pos,end-pos,"content-length:")){
            if(length!=(N)-1)return 905;
            pos+=15;
            while(pos<end&&body[pos]==' ')pos++;
            if(pos==end)return 905;
            length=0;
            while(pos<end){
                int x=body[pos++]-'0';
                if(x<0||x>9)return 905;
                length=length*10+x;
                if(length>limit)return 413;
            }
        }else if(prefix(body+pos,end-pos,"transfer-encoding:")){
            pos+=18;
            while(pos<end&&body[pos]==' ')pos++;
            if(!prefix(body+pos,end-pos,"chunked")||end-pos!=7)return 905;
            chunked=1;
        }
        end+=2;pos=end;
    }
    if(chunked){
        if(length!=(N)-1)return 905;
        N used=0;
        for(;;){
            N end=line_end(pos,n);
            if(end==n)return 0;
            N count=0,start=pos;
            while(pos<end&&body[pos]!=';'){
                int c=body[pos++];
                if(c>='0'&&c<='9')c-='0';
                else if((c|32)>='a'&&(c|32)<='f')c=(c|32)-'a'+10;
                else return 905;
                count=count*16+c;
                if(count+used>limit)return 413;
            }
            if(pos==start)return 905;
            pos=end+2;
            if(count==0){
                if(n-pos<2)return 0;
                if(!used||body[pos]!=13||body[pos+1]!=10)return 905;
                job->size=used;return 1;
            }
            if(n-pos<count+2)return 0;
            memcpy(payload+used,body+pos,count);
            used+=count;pos+=count;
            if(body[pos++]!=13||body[pos++]!=10)return 905;
        }
    }
    if(length==(N)-1){
        if(!eof)return 0;
        length=n-pos;
    }
    if(!length)return 905;
    if(length>limit)return 413;
    if(n-pos<length)return 0;
    memcpy(payload,body+pos,length);
    job->size=length;return 1;
}
#include "git.inc"

static int exchange(char *host,char *path,int upload){
    char request[1024]={0};
    append(request,upload?"POST ":"GET ");
    append(request,path);
    append(request," HTTP/1.1\r\nHost: ");
    append(request,host);
    append(request,job->mode?"\r\nUser-Agent: git/2.44.0 (Astra Geek)":"\r\nUser-Agent: AstraGeek/1.12 (https://github.com/amirlldl/astra-geek)");
    append(request,"\r\nAccept-Encoding: identity\r\nConnection: close\r\n");
    if(upload){
        N bytes=strlen(post);
        if(bytes<100||bytes>199)return 933;
        char count[4]={'1','0'+bytes/10%10,'0'+bytes%10,0};
        append(request,"Content-Type: application/x-git-upload-pack-request\r\nAccept: application/x-git-upload-pack-result\r\nContent-Length: ");
        append(request,count);append(request,"\r\n");
    }
    append(request,"\r\n");
    if(upload)append(request,post);
    N len=strlen(request);
    head=tail=ready=ended=0;
    job->size=0;
    limit=job->mode?sizeof(payload):65536;
    br_ssl_client_init_full(&client,&verifier,anchors,sizeof(anchors)/sizeof(*anchors));
    if(!settime())return 911;
    br_ssl_engine_set_buffer(&client.eng,iobuf,sizeof(iobuf),1);
    u8 fresh[48];
    br_hmac_drbg_generate(&gen,fresh,sizeof(fresh));
    br_ssl_engine_inject_entropy(&client.eng,fresh,sizeof(fresh));
    if(!br_ssl_client_reset(&client,host,0))return 912;
    deadline=now+8000;
    err_t e=dns_gethostbyname(host,&address,resolved,NULL);
    if(e==ERR_INPROGRESS){
        while(!ready)if(!pump())return 915;
        if(ready<0)return 915;
    }else if(e!=ERR_OK)return 915;
    ready=0;deadline=now+12000;
    link=tcp_new();
    if(!link)return 916;
    tcp_err(link,failed);tcp_recv(link,receive);
    if(tcp_connect(link,&address,443,connected)!=ERR_OK)return 916;
    while(!ready)if(!pump())return 916;
    if(ready<0||!link)return 916;
    deadline=now+(job->mode?180000:25000);
    br_sslio_init(&io,&client.eng,read_tls,NULL,write_tls,NULL);
    if(br_sslio_write_all(&io,request,len)<0||br_sslio_flush(&io)<0)return 917;
    N have=0;
    while(have<sizeof(body)){
        int got=br_sslio_read(&io,body+have,sizeof(body)-have);
        if(got>0){
            have+=got;
            /* For long pack responses avoid reparsing every TLS record. */
            if(have>(1u<<20)&&have%524288u>=(N)got&&
               memcmp(body+have-5,"0\r\n\r\n",5))continue;
        }
        int result=response(have,got<=0&&!br_ssl_engine_last_error(&client.eng));
        if(result)return result;
        if(got<=0)return 918;
    }
    return 413;
}
static int request(void){
    if(job->mode&&!git_args())return 930;
    if(!entropy())return 910;
    br_hmac_drbg_init(&gen,&br_sha256_vtable,seed,sizeof(seed));
    lwip_init();
    if(!netif_add(&net,NULL,NULL,NULL,NULL,setup,ethernet_input))return 913;
    netif_set_default(&net);
    netif_set_up(&net);
    deadline=15000;
    if(dhcp_start(&net)!=ERR_OK)return 914;
    while(!dhcp_supplied_address(&net))if(!pump())return 914;
    if(job->mode){
        int result=exchange("github.com",endpoint,0);
        if(result!=1)return result;
        if(!ref_head(payload,job->size))return 931;
        if(job->mode==4){job->size=listed;return 2;}
        if(job->mode==3){
            report(commit);job->size=listed;return 2;
        }
        if(link){tcp_abort(link);link=NULL;}
        upload_request();
        result=exchange("github.com",endpoint,1);
        if(result!=1)return result;
        return git_package();
    }
    if(memcmp(job->url,"https://",8))return 901;
    char host[254]={0};
    char *start=job->url+8,*path=strchr(start,'/');
    N h=path?(N)(path-start):strlen(start);
    if(!h||h>=sizeof(host))return 901;
    for(N i=0;i<h;i++){
        int ch=start[i]|32;
        if(!(ch>='a'&&ch<='z')&&!(ch>='0'&&ch<='9')&&ch!='-'&&ch!='.')return 901;
    }
    memcpy(host,start,h);
    if(!path)path="/";
    for(char *p=path;*p;p++)if(*p<33||*p>126)return 901;
    int result=exchange(host,path,0);
    if(result==1)memcpy(job->out,payload,job->size);
    return result;
}
static int open_nic(void){
    if(nic->mode->state==0){
        if(nic->start(nic))return 0;
        started=1;
    }
    if(nic->mode->state==1){
        if(nic->init(nic,(N)0,(N)0))return 0;
        initialized=1;
    }
    if(nic->mode->state!=2||nic->mode->hwlen!=6||nic->mode->hdr!=14)return 0;
    u32 need=5&~nic->mode->filters;
    if(need&&nic->filter(nic,need,0,0,(N)0,NULL))return 0;
    return 1;
}
N efi_main(void *handle,void **table){
    bs=table[12];rt=table[11];
    void *self=NULL;
    if(bs[19](handle,loaded,&self)||!self)return 1;
    if(*(u32*)((u8*)self+48)!=sizeof(Job))return 2;
    job=*(Job**)((u8*)self+56);
    if(!job||job->magic!=0x3254454e||!job->out||job->url[255])return 3;
    job->status=920;
    N n=0;void **list=0;
    if(((LocateHandles)bs[39])(2,snp,NULL,&n,&list))return 0;
    for(N i=0;i<n;i++){
        if(bs[19](list[i],snp,&nic))continue;
        u32 filters=nic->mode->filters;
        started=initialized=0;
        if(open_nic()){
            job->status=request();
            job->detail=br_ssl_engine_last_error(&client.eng);
            if(link)tcp_abort(link);
            if(!initialized&&nic->mode->filters!=filters)
                nic->filter(nic,0,nic->mode->filters&~filters,0,(N)0,NULL);
            if(initialized)nic->down(nic);
            if(started)nic->stop(nic);
            break;
        }
        if(initialized)nic->down(nic);
        if(started)nic->stop(nic);
        job->status=921;
    }
    bs[9](list);
    return 0;
}
