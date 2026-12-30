/* Map a PE32 image as data. Never transfer control or load host DLLs. */
#include <stdio.h>
extern int open(const char*,int,...),close(int);
extern long read(int,void*,long);
extern void *malloc(unsigned long);
typedef unsigned char B;
typedef unsigned int U;
static U d(B *p){return *(U*)p;}
static U w(B *p){return *(unsigned short*)p;}
static int list(B *im,U size,U dir,U len,U base,int delayed){
 U step=delayed?32:20;
 if(!dir||!len)return 0;
 if(dir>size||len>size-dir)return -1;
 int count=0;
 for(U off=0;off+step<=len;off+=step){
  B *e=im+dir+off;U rva=d(e+(delayed?4:12));
  if(!rva)break;
  if(delayed&&!(d(e)&1)){if(rva<base)return -1;rva-=base;}
  if(rva>=size)return -1;
  U i=0;
  while(i<100&&i<size-rva&&im[rva+i])i++;
  if(i==100||i==size-rva)return -1;
  printf("  %s%s\n",im+rva,delayed?" (delay)":"");count++;
 }
 return count;
}
static int inspect(char *file){
 int fd=open(file,0);if(fd<0)return 1;
 B *raw=malloc(32<<20);if(!raw)return 1;
 long n=read(fd,raw,32<<20);close(fd);
 if(n<256||w(raw)!=0x5a4d)return 1;
 U pos=d(raw+60);if(pos>n-248)return 1;
 B *pe=raw+pos,*opt=pe+24;
 if(d(pe)!=0x4550||w(pe+4)!=0x14c||w(opt)!=0x10b||w(pe+20)<224)return 1;
 U sections=w(pe+6),size=d(opt+56),headers=d(opt+60),base=d(opt+28);
 if(size>64*1024*1024||headers>size||headers>n||!size||sections>96)return 1;
 B *sh=opt+w(pe+20);
 if(sh+sections*40>raw+n)return 1;
 B *im=malloc(size);if(!im)return 1;
 for(U i=0;i<size;i++)im[i]=i<headers?raw[i]:0;
 for(U j=0;j<sections;j++,sh+=40){
  U len=d(sh+16),src=d(sh+20),dst=d(sh+12);
  if(dst>size||len>size-dst||src>n||len>n-src)return 1;
  for(U i=0;i<len;i++)im[dst+i]=raw[src+i];
 }
 printf("%s  PE32 x86  %u sections  %u KiB mapped as data\n",file,sections,size/1024);
 printf("Base 0x%x  Entry RVA 0x%x\n",base,d(opt+16));
 int a=list(im,size,d(opt+104),d(opt+108),base,0);
 int b=list(im,size,d(opt+200),d(opt+204),base,1);
 if(a<0||b<0)return 1;
 printf("%d imports (DLL records). Inspection only. Run dx9 for the graphics test.\n",a+b);
 return 0;
}
int main(int argc,char **argv){
 if(inspect(argc>1?argv[1]:"dx.exe")){puts("Invalid or unsupported PE32 file");return 1;}
 return 0;
}
