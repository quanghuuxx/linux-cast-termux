// Giải mã file .h265 bằng phần cứng, ghi khung hình thứ N ra PPM: dec file N out.ppm
#include <media/NdkMediaCodec.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define CL(x) ((x)<0?0:(x)>255?255:(x))
int main(int c,char**v){FILE*f=fopen(v[1],"rb");static uint8_t b[1<<25];size_t n=fread(b,1,sizeof b,f);int want=atoi(v[2]);int WW=c>4?atoi(v[4]):1920,HH=c>5?atoi(v[5]):1080;
 void*l=dlopen("libbinder_ndk.so",RTLD_NOW);void(*sp)(void)=dlsym(l,"ABinderProcess_startThreadPool");if(sp)sp();
 AMediaCodec*m=AMediaCodec_createCodecByName(getenv("HW")?"c2.qti.hevc.decoder":"c2.android.hevc.decoder");AMediaFormat*t=AMediaFormat_new();AMediaFormat_setString(t,"mime","video/hevc");AMediaFormat_setInt32(t,"width",WW);AMediaFormat_setInt32(t,"height",HH);AMediaFormat_setInt32(t,"color-format",21);
 printf("cfg %d start %d\n",AMediaCodec_configure(m,t,0,0,0),AMediaCodec_start(m));
 size_t p=0;int fed=0,got=0,eos=0;int idle=0;
 while(idle<100){ if(!eos){ssize_t i=AMediaCodec_dequeueInputBuffer(m,5000);if(i>=0){size_t cap;uint8_t*q=AMediaCodec_getInputBuffer(m,i,&cap);size_t s=p,e=p;int vcl=0;
   while(e<n){size_t h=e+4;int ty=(b[h]>>1)&63;if(vcl&&(ty>=32||(b[h+2]&0x80)))break;if(ty<32)vcl=1;e=h;while(e+4<=n&&!(b[e]==0&&b[e+1]==0&&b[e+2]==0&&b[e+3]==1))e++;if(e+4>n)e=n;}
   memcpy(q,b+s,e-s);p=e;eos=p>=n;AMediaCodec_queueInputBuffer(m,i,0,e-s,fed++*16666,eos?AMEDIACODEC_BUFFER_FLAG_END_OF_STREAM:0);}}
  AMediaCodecBufferInfo o;ssize_t k=AMediaCodec_dequeueOutputBuffer(m,&o,5000);if(k<0){idle++;continue;}idle=0;
  if(got==want&&o.size){AMediaFormat*of=AMediaCodec_getOutputFormat(m);int st=1920,sh=1080,cf=0;AMediaFormat_getInt32(of,"stride",&st);AMediaFormat_getInt32(of,"slice-height",&sh);AMediaFormat_getInt32(of,"color-format",&cf);printf("stride %d slice %d color %d\n",st,sh,cf);
   size_t z;uint8_t*y=AMediaCodec_getOutputBuffer(m,k,&z)+o.offset;FILE*w=fopen(v[3],"wb");fprintf(w,"P6\n%d %d\n255\n",WW,HH);
   for(int r=0;r<HH;r++)for(int x=0;x<WW;x++){int Y=(y[r*st+x]-16)*298,U=y[st*sh+r/2*st+(x&~1)]-128,V=y[st*sh+r/2*st+(x|1)]-128;uint8_t o3[3]={CL((Y+459*V)>>8),CL((Y-55*U-136*V)>>8),CL((Y+541*U)>>8)};fwrite(o3,1,3,w);}fclose(w);}
  if(o.size)got++;int e=o.flags&4;AMediaCodec_releaseOutputBuffer(m,k,0);if(e)break;}
 printf("fed %d decoded %d\n",fed,got);return 0;}
