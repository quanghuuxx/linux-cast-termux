// So khung cuối của video (giải mã phần mềm) với ảnh gốc, theo ô 16x16: cdiff file.h265 ref.ppm [diff.ppm]
#include <media/NdkMediaCodec.h>
#include <dlfcn.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define W 1920
#define H 1080
static uint8_t b[1<<27],ref[W*H*3],L[W*H*3/2];
int main(int c,char**v){FILE*f=fopen(v[1],"rb");size_t n=fread(b,1,sizeof b,f);fclose(f);f=fopen(v[2],"rb");fseek(f,17,0);fread(ref,1,sizeof ref,f);fclose(f);
 void(*sp)(void)=dlsym(dlopen("libbinder_ndk.so",RTLD_NOW),"ABinderProcess_startThreadPool");if(sp)sp();
 AMediaCodec*m=AMediaCodec_createCodecByName("c2.android.hevc.decoder");AMediaFormat*t=AMediaFormat_new();AMediaFormat_setString(t,"mime","video/hevc");AMediaFormat_setInt32(t,"width",W);AMediaFormat_setInt32(t,"height",H);AMediaFormat_setInt32(t,"color-format",21);AMediaCodec_configure(m,t,0,0,0);AMediaCodec_start(m);
 size_t p=0;int eos=0,idle=0,fed=0,got=0,level=-1,keys=0;
 while(idle<100){if(!eos){ssize_t i=AMediaCodec_dequeueInputBuffer(m,5000);if(i>=0){size_t cap;uint8_t*q=AMediaCodec_getInputBuffer(m,i,&cap);size_t s=p,e=p;int vcl=0;
   while(e<n){size_t h=e+4;int ty=(b[h]>>1)&63;if(vcl&&(ty>=32||(b[h+2]&0x80)))break;if(ty<32){if(!vcl&&ty>=16)keys++;vcl=1;}if(ty==33&&level<0){uint8_t r[24];int k=0,z=0;for(size_t j=h;k<24;j++){if(z>=2&&b[j]==3){z=0;continue;}z=b[j]?0:z+1;r[k++]=b[j];}level=r[2+1+11];}
    e=h;while(e+4<=n&&!(b[e]==0&&b[e+1]==0&&b[e+2]==0&&b[e+3]==1))e++;if(e+4>n)e=n;}
   memcpy(q,b+s,e-s);p=e;eos=p>=n;AMediaCodec_queueInputBuffer(m,i,0,e-s,fed++*16666,eos?4:0);}}
  AMediaCodecBufferInfo o;ssize_t k=AMediaCodec_dequeueOutputBuffer(m,&o,5000);if(k<0){idle++;continue;}idle=0;
  if(o.size){size_t z;uint8_t*y=AMediaCodec_getOutputBuffer(m,k,&z)+o.offset;if(eos||got%50==0)memcpy(L,y,sizeof L);got++;}int e=o.flags&4;AMediaCodec_releaseOutputBuffer(m,k,0);if(e)break;}
 double sy=0,sc=0,my=0,mc=0;int bad=0,bad8=0;static uint8_t mark[68][120];
 for(int Y=0;Y<67;Y++)for(int X=0;X<120;X++){double dy=0,du=0,dv=0;for(int j=0;j<16;j+=2)for(int i=0;i<16;i+=2){int yy=Y*16+j,xx=X*16+i;double r=0,g=0,bb=0;for(int a=0;a<2;a++)for(int d=0;d<2;d++){uint8_t*q=ref+((yy+a)*W+xx+d)*3;r+=q[0];g+=q[1];bb+=q[2];dy+=L[(yy+a)*W+xx+d]-(16+(65.738*q[0]+129.057*q[1]+25.064*q[2])/256);}
   r/=4;g/=4;bb/=4;uint8_t*u=L+W*H+yy/2*W+xx;du+=u[0]-(128+(-37.945*r-74.494*g+112.439*bb)/256);dv+=u[1]-(128+(112.439*r-94.154*g-18.285*bb)/256);}
  dy=fabs(dy/256);double dc=fmax(fabs(du/64),fabs(dv/64));sy+=dy;sc+=dc;if(dy>my)my=dy;if(dc>mc)mc=dc;if(dc>3)bad++;if(dc>8)bad8++;mark[Y][X]=dc>3?2:0;}
 printf("level %d frames %d keys %d %.2f Mbps | Y avg %.2f max %.1f | C avg %.2f max %.1f blocks>3: %d >8: %d\n",level,got,keys,n*8./got*60/1e6,sy/8040,my,sc/8040,mc,bad,bad8);
 if(c>3){f=fopen(v[3],"wb");fprintf(f,"P6\n%d %d\n255\n",W,H);for(int y=0;y<H;y++)for(int x=0;x<W;x++){double Y=(L[y*W+x]-16)*1.164,U=L[W*H+y/2*W+(x&~1)]-128,V=L[W*H+y/2*W+(x|1)]-128;double q[3]={Y+1.596*V,Y-.392*U-.813*V,Y+2.017*U};for(int k=0;k<3;k++)fputc(q[k]<0?0:q[k]>255?255:q[k],f);}fclose(f);}
 return 0;}
