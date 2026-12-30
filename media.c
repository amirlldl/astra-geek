#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
extern int open(const char*,int,...),close(int);
extern long syscall(long,...),lseek(int,long,int);
typedef unsigned char Byte;
typedef unsigned int Word;
#define MAXFILE (64*1024*1024)
#ifndef MODE
#define MODE 0
#endif
#if MODE!=1
#define STBI_NO_STDIO
#define STBI_NO_SIMD
#define STBI_NO_HDR
#define STBI_NO_LINEAR
#define STBI_ONLY_JPEG
#define STBI_ONLY_PNG
#define STBI_ONLY_BMP
#define STBI_MAX_DIMENSIONS 8192
#define STBI_ASSERT(x) ((void)0)
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif
#if MODE==1
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_SIMD
#define MINIMP3_ONLY_MP3
#include "minimp3.h"
#endif
static int tag(Byte*p,const char*s){return !memcmp(p,s,4);}
static Word u16(Byte*p){return p[0]+256u*p[1];}
static Word u32(Byte*p){return u16(p)+(u16(p+2)<<16);}
static int stop(void){
 long k=syscall(604L);
 if(k==32) k=syscall(601L);
 return k==27||k=='q'||k=='Q';
}
static int load(char*name,Byte**out){
 int fd=open(name,0);
 if(fd>=0){
  long size=lseek(fd,0,2);
  if(size<1||size>MAXFILE||lseek(fd,0,0)<0){close(fd);return -1;}
  *out=malloc(size);
  int got=*out?read(fd,*out,size):-1;
  close(fd);return got==size?got:-1;
 }
 char shortname[16]={0};
 if(strlen(name)>15)return -1;
 memcpy(shortname,name,strlen(name));
 *out=malloc(MAXFILE);
 if(!*out)return -1;
 return syscall(608L,shortname,*out,(long)MAXFILE);
}
#if MODE!=1
static Word frame[800*450];
static int render(Byte*p,int n){
 int w,h,c;
 if(!stbi_info_from_memory(p,n,&w,&h,&c)||w<1||h<1||w>8192||h>8192||w*h>16000000)return 0;
 Byte *rgb=stbi_load_from_memory(p,n,&w,&h,&c,4);
 if(!rgb)return 0;
 int a=800,b=450;
 if(w*450>h*800)b=h*800/w;else a=w*450/h;
 if(!a)a=1;
 if(!b)b=1;
 memset(frame,0,sizeof(frame));
 for(int y=0;y<b;y++){
  Byte*row=rgb+4*w*(y*h/b);
  Word*dst=frame+800*(y+(450-b)/2)+(800-a)/2;
  for(int x=0;x<a;x++){
   Byte*q=row+4*(x*w/a);
   int bg=255-q[3]; dst[x]=((bg+q[0]*q[3]/255)<<16)|((bg+q[1]*q[3]/255)<<8)|(bg+q[2]*q[3]/255);
  }
 }
 stbi_image_free(rgb);
 return syscall(600L,frame)==0;
}
static int frames,delay=66667,pcmTrack,muted;
static int soundchunk(Byte*data,int n){
 if(n%4)return -1;
 while(n){
  int count=n>32768?32768:n;
  if(syscall(607L,data,(long)(count/4))!=count/4){muted=1;return 0;}
  if(stop())return 1;
  data+=count;n-=count;
 }
 return 0;
}
static int chunks(Byte*p,int n,int level,int movi){
 if(level>6)return -1;int audioStream=0;
 while(n>=8){
  Word z=u32(p+4);
  if(z>n-8)return -1;
  Byte*d=p+8;
  if(tag(p,"LIST")&&z>=4){
   int r=chunks(d+4,z-4,level+1,movi||tag(d,"movi"));
   if(r)return r;
  }else if(!movi&&tag(p,"strh")&&z>=4){
   audioStream=tag(d,"auds");
  }else if(!movi&&audioStream&&tag(p,"strf")&&z>=16){
   if(u16(d)==1&&u16(d+2)==2&&u32(d+4)==48000&&u16(d+14)==16)pcmTrack=1;
  }else if(movi&&tag(p,"01wb")&&pcmTrack&&!muted){
   int r=soundchunk(d,z);if(r)return r;
  }else if(!movi&&tag(p,"avih")&&z>=4){
   Word us=u32(d);
   if(us>=10000&&us<=1000000)delay=us;
  }else if(movi&&p[2]=='d'&&(p[3]=='c'||p[3]=='b')&&z){
   if(stop())return 1;
   if(!render(d,z))return -1;
   frames++;
   if(!pcmTrack||muted)usleep(delay);
  }
  int skip=8+z+(z&1);
  if(skip>n)break;
  n-=skip;p+=skip;
 }
 return 0;
}
#endif
#if MODE==1
static short pcm[16384];
static int used,phase;
static int flushpcm(void){
 if(!used)return 0;
 if(syscall(607L,pcm,(long)used)!=used){puts("No supported AC97 output. Use VirtualBox with ICH AC97.");return -1;}
 used=0;return stop();
}
static int mix(short*p,int n,int hz,int channels){
 if(hz<8000||hz>96000||(channels!=1&&channels!=2))return -1;
 for(int i=0;i<n;i++,p+=channels){
  phase+=48000;
  while(phase>=hz){
   phase-=hz;
   pcm[used*2]=p[0];pcm[used*2+1]=p[channels-1];
   if(++used==8192){int r=flushpcm();if(r)return r;}
  }
 }
 return 0;
}
static int audio(Byte*p,int n){
 if(n>=12&&tag(p,"RIFF")&&tag(p+8,"WAVE")){
  int ch=0,hz=0;
  n-=12;p+=12;
  while(n>=8){
   Word z=u32(p+4);
   if(z>n-8)break;
   if(tag(p,"fmt ")&&z>=16&&u16(p+8)==1&&u16(p+22)==16){
    ch=u16(p+10);hz=u32(p+12);
   }
   if(tag(p,"data")&&ch&&z>=ch*2){
    int r=mix((short*)(p+8),z/(2*ch),hz,ch);
    return r?r:flushpcm();
   }
   int skip=8+z+(z&1);if(skip>n)break;
   n-=skip;p+=skip;
  }
  return -1;
 }
 static mp3dec_t decoder;
 static short samples[MINIMP3_MAX_SAMPLES_PER_FRAME];
 mp3dec_init(&decoder);
 int played=0;
 while(n>0){
  mp3dec_frame_info_t f={0};
  int count=mp3dec_decode_frame(&decoder,p,n,samples,&f);
  if(f.frame_bytes<=0||f.frame_bytes>n)break;
  if(count>0){
   int r=mix(samples,count,f.hz,f.channels);if(r)return r;
   played=1;
  }
  p+=f.frame_bytes;n-=f.frame_bytes;
 }
 return played?flushpcm():-1;
}
#endif
int main(int argc,char**argv){
 char*name=argc>1?argv[1]:(MODE==1?"test.wav":MODE==2?"test.avi":"test.jpg");
 Byte*p=0;
 int n=load(name,&p);
 if(n<1){puts("Cannot read. Check ASTRA4.DAT, root filename (15 ASCII chars), contiguous file <=64 MiB.");free(p);return 1;}
 printf("Astra media | %s | %d bytes\n",name,n);
 int result=0;
#if MODE==1
 puts("MP3 / WAV PCM16 | Space pauses, Q exits");
 result=audio(p,n);
 if(result<0)puts("Playback failed. Check output and format.");
#elif MODE==2
 puts("AVI / MJPEG | optional PCM stereo 48 kHz | Esc exits");
 if(n<12||!tag(p,"RIFF")||!tag(p+8,"AVI ")||u32(p+4)<4||u32(p+4)>n-8)result=-1;
 else result=chunks(p+12,u32(p+4)-4,0,0);
 syscall(600L,0L);
 if(result<0||(!result&&!frames))puts("Expected AVI with MJPEG video.");
 else printf("Displayed %d frames | %s\n",frames,pcmTrack&&!muted?"PCM":"silent");
#else
 puts("JPEG / PNG / BMP | any key returns");
 if(render(p,n)){syscall(601L);syscall(600L,0L);}
 else {puts("Invalid or oversized image.");result=-1;}
#endif
 free(p);return result<0;
}
