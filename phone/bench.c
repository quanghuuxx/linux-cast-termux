// Bước 1: đo thời gian lấy hình từ máy chủ X và nén H.264/H.265 bằng phần cứng.
#define _GNU_SOURCE
#include <xcb/xcb.h>
#include <xcb/shm.h>
#include <xcb/randr.h>
#include <media/NdkMediaCodec.h>
#include <media/NdkMediaFormat.h>
#include <android/native_window.h>
#include <arm_neon.h>
#include <dlfcn.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/syscall.h>
#include <time.h>
#include <unistd.h>

static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static int cmp(const void*a,const void*b){double x=*(double*)a,y=*(double*)b;return x<y?-1:x>y;}
static void stat_(const char*n,double*v,int c){if(!c){printf("  %-26s no data\n",n);return;}qsort(v,c,8,cmp);double s=0;for(int i=0;i<c;i++)s+=v[i];
  printf("  %-26s avg %6.2f  p50 %6.2f  p95 %6.2f  max %6.2f ms (n=%d)\n",n,s/c,v[c/2],v[c*95/100],v[c-1],c);}
static void swizzle(uint8_t*d,int ds,const uint8_t*s,int ss,int w,int h){ // BGRX -> RGBX
  for(int y=0;y<h;y++){const uint8_t*a=s+(size_t)y*ss;uint8_t*b=d+(size_t)y*ds;int x=0;
    for(;x+16<=w;x+=16){uint8x16x4_t p=vld4q_u8(a+x*4);uint8x16_t t=p.val[0];p.val[0]=p.val[2];p.val[2]=t;vst4q_u8(b+x*4,p);}
    for(;x<w;x++){b[x*4]=a[x*4+2];b[x*4+1]=a[x*4+1];b[x*4+2]=a[x*4];b[x*4+3]=255;}}}

static void capture(void){
  int sn;xcb_connection_t*c=xcb_connect(NULL,&sn);
  if(xcb_connection_has_error(c)){puts("capture: cannot connect to X");return;}
  xcb_screen_t*s=xcb_setup_roots_iterator(xcb_get_setup(c)).data;int w=s->width_in_pixels,h=s->height_in_pixels;
  printf("X screen %dx%d depth %d\n",w,h,s->root_depth);
  xcb_randr_get_screen_resources_reply_t*r=xcb_randr_get_screen_resources_reply(c,xcb_randr_get_screen_resources(c,s->root),NULL);
  if(r){printf("randr: %d outputs, %d modes\n",r->num_outputs,r->num_modes);free(r);}else puts("randr: none");
  xcb_shm_query_version_reply_t*v=xcb_shm_query_version_reply(c,xcb_shm_query_version(c),NULL);
  if(v)printf("MIT-SHM %d.%d\n",v->major_version,v->minor_version);else puts("MIT-SHM: none");
  size_t n=(size_t)w*h*4;double t[120];
  xcb_gcontext_t gc=xcb_generate_id(c);xcb_create_gc(c,gc,s->root,0,NULL);
  if(v){int fd=syscall(__NR_memfd_create,"cap",0);ftruncate(fd,n);uint8_t*m=mmap(0,n,PROT_READ|PROT_WRITE,MAP_SHARED,fd,0);
    uint32_t seg=xcb_generate_id(c);xcb_generic_error_t*e=xcb_request_check(c,xcb_shm_attach_fd_checked(c,seg,fd,0));
    if(e){printf("shm attach_fd error %d\n",e->error_code);free(e);}
    else{int k=0;for(int i=0;i<120;i++){uint32_t col=i*0x020305;xcb_change_gc(c,gc,XCB_GC_FOREGROUND,&col);
        xcb_rectangle_t q={i*4,i*4,400,300};xcb_poly_fill_rectangle(c,s->root,gc,1,&q);
        free(xcb_get_input_focus_reply(c,xcb_get_input_focus(c),NULL));
        double a=now();xcb_shm_get_image_reply_t*g=xcb_shm_get_image_reply(c,xcb_shm_get_image(c,s->root,0,0,w,h,~0u,XCB_IMAGE_FORMAT_Z_PIXMAP,seg,0),&e);
        if(!g){printf("shm get error %d\n",e?e->error_code:-1);break;}free(g);t[k++]=now()-a;}
      stat_("capture via shared memory",t,k);}}
  int k=0;for(int i=0;i<30;i++){double a=now();xcb_get_image_reply_t*g=xcb_get_image_reply(c,xcb_get_image(c,XCB_IMAGE_FORMAT_Z_PIXMAP,s->root,0,0,w,h,~0u),NULL);if(!g)break;free(g);t[k++]=now()-a;}
  stat_("capture via socket",t,k);xcb_disconnect(c);}

static void encode(const char*name,const char*mime,int w,int h,int fps){
  printf("%s %dx%d @%d\n",name,w,h,fps);
  puts("  .create");AMediaCodec*m=AMediaCodec_createCodecByName(name);puts("  .created");if(!m){puts("  cannot create");return;}
  AMediaFormat*f=AMediaFormat_new();AMediaFormat_setString(f,"mime",mime);
  AMediaFormat_setInt32(f,"width",w);AMediaFormat_setInt32(f,"height",h);AMediaFormat_setInt32(f,"color-format",0x7F000789);
  AMediaFormat_setInt32(f,"bitrate",20000000);AMediaFormat_setInt32(f,"frame-rate",fps);AMediaFormat_setInt32(f,"i-frame-interval",10);
  AMediaFormat_setInt32(f,"priority",0);AMediaFormat_setInt32(f,"operating-rate",fps*2);AMediaFormat_setInt32(f,"max-bframes",0);
  AMediaFormat_setInt32(f,"latency",1);AMediaFormat_setInt32(f,"vendor.qti-ext-enc-low-latency.enable",1);
  puts("  .configure");  int e=AMediaCodec_configure(m,f,NULL,NULL,AMEDIACODEC_CONFIGURE_FLAG_ENCODE);if(e){printf("  configure error %d\n",e);AMediaCodec_delete(m);return;}
  puts("  .surface");  ANativeWindow*win=NULL;e=AMediaCodec_createInputSurface(m,&win);if(e){printf("  surface error %d\n",e);AMediaCodec_delete(m);return;}
  ANativeWindow_setBuffersGeometry(win,w,h,WINDOW_FORMAT_RGBX_8888);
  puts("  .start");  e=AMediaCodec_start(m);puts("  .started");if(e){printf("  start error %d\n",e);return;}
  uint8_t*src=aligned_alloc(64,(size_t)w*h*4);for(size_t i=0;i<(size_t)w*h;i++)((uint32_t*)src)[i]=((i/w/24+i%w/12)&1)?0xeeeeee:0x203040;
  enum{N=240};static double sent[N],lat[N],cpy[N];int out=0,nc=0;size_t bytes=0;double t0=now();
  for(int i=0;i<N||(out<N&&now()-t0<N*1000.0/fps+800);){
    if(i<N&&now()>=t0+i*1000.0/fps){double a=now();
      for(int y=0;y<200;y++)memset(src+((size_t)(100+(i*4+y)%(h-120))*w+i*3%(w-500))*4,i*5,1600);
      ANativeWindow_Buffer b;if(i<3)puts("  .lock");if(ANativeWindow_lock(win,&b,NULL)){puts("  lock failed");break;}
      swizzle(b.bits,b.stride*4,src,w*4,w,h);sent[i]=a;ANativeWindow_unlockAndPost(win);cpy[nc++]=now()-a;i++;}
    AMediaCodecBufferInfo bi;ssize_t x=AMediaCodec_dequeueOutputBuffer(m,&bi,500);
    if(x>=0){if(out<3)printf("  .out %d flags %d\n",bi.size,bi.flags);if(!(bi.flags&2)&&out<N){lat[out]=now()-sent[out];out++;}bytes+=bi.size;AMediaCodec_releaseOutputBuffer(m,x,0);}}
  stat_("copy + colour swizzle",cpy,nc);stat_("copy + encode, total",lat,out);
  printf("  out %d/%d frames, %.1f Mbps\n",out,N,bytes*8/((now()-t0)*1000));
  AMediaCodec_stop(m);AMediaCodec_delete(m);ANativeWindow_release(win);free(src);}

static void nv12(uint8_t*Y,uint8_t*UV,int st,const uint8_t*s,int ss,int w,int h){ // BGRX -> NV12, BT.709 limited
  for(int y=0;y<h;y+=2){for(int k=0;k<2;k++){const uint8_t*a=s+(size_t)(y+k)*ss;uint8_t*d=Y+(size_t)(y+k)*st;
      for(int x=0;x<w;x+=16){uint8x16x4_t p=vld4q_u8(a+x*4);
        uint16x8_t l=vmull_u8(vget_low_u8(p.val[2]),vdup_n_u8(47)),g=vmull_u8(vget_high_u8(p.val[2]),vdup_n_u8(47));
        l=vmlal_u8(l,vget_low_u8(p.val[1]),vdup_n_u8(157));g=vmlal_u8(g,vget_high_u8(p.val[1]),vdup_n_u8(157));
        l=vmlal_u8(l,vget_low_u8(p.val[0]),vdup_n_u8(16));g=vmlal_u8(g,vget_high_u8(p.val[0]),vdup_n_u8(16));
        vst1q_u8(d+x,vaddq_u8(vcombine_u8(vrshrn_n_u16(l,8),vrshrn_n_u16(g,8)),vdupq_n_u8(16)));}}
    const uint8_t*a=s+(size_t)y*ss;uint8_t*d=UV+(size_t)(y/2)*st;
    for(int x=0;x<w;x+=16){uint8x16x4_t p=vld4q_u8(a+x*4);
      int16x8_t R=vreinterpretq_s16_u16(vshrq_n_u16(vpaddlq_u8(p.val[2]),1)),G=vreinterpretq_s16_u16(vshrq_n_u16(vpaddlq_u8(p.val[1]),1)),B=vreinterpretq_s16_u16(vshrq_n_u16(vpaddlq_u8(p.val[0]),1));
      int16x8_t u=vmulq_n_s16(B,112);u=vmlaq_n_s16(u,R,-26);u=vmlaq_n_s16(u,G,-86);int16x8_t v=vmulq_n_s16(R,112);v=vmlaq_n_s16(v,G,-102);v=vmlaq_n_s16(v,B,-10);
      uint8x8x2_t o={{vreinterpret_u8_s8(vadd_s8(vrshrn_n_s16(u,8),vdup_n_s8(-128))),vreinterpret_u8_s8(vadd_s8(vrshrn_n_s16(v,8),vdup_n_s8(-128)))}};vst2_u8(d+x,o);}}}
static void encbuf(const char*name,const char*mime,int w,int h,int fps){
  printf("%s %dx%d @%d (byte buffers)\n",name,w,h,fps);AMediaCodec*m=AMediaCodec_createCodecByName(name);AMediaFormat*f=AMediaFormat_new();
  AMediaFormat_setString(f,"mime",mime);AMediaFormat_setInt32(f,"width",w);AMediaFormat_setInt32(f,"height",h);AMediaFormat_setInt32(f,"color-format",21);
  AMediaFormat_setInt32(f,"bitrate",20000000);AMediaFormat_setInt32(f,"frame-rate",fps);AMediaFormat_setInt32(f,"i-frame-interval",10);AMediaFormat_setInt32(f,"priority",0);
  AMediaFormat_setInt32(f,"operating-rate",fps*2);AMediaFormat_setInt32(f,"max-bframes",0);AMediaFormat_setInt32(f,"latency",1);AMediaFormat_setInt32(f,"vendor.qti-ext-enc-low-latency.enable",1);
  int e=AMediaCodec_configure(m,f,NULL,NULL,1);if(!e)e=AMediaCodec_start(m);if(e){printf("  error %d\n",e);AMediaCodec_delete(m);return;}
  AMediaFormat*g=AMediaCodec_getInputFormat(m);int st=w,sl=h;AMediaFormat_getInt32(g,"stride",&st);AMediaFormat_getInt32(g,"slice-height",&sl);printf("  stride %d slice %d\n",st,sl);
  uint8_t*src=aligned_alloc(64,(size_t)w*(h+8)*4);for(size_t i=0;i<(size_t)w*(h+8);i++)((uint32_t*)src)[i]=((i/w/24+i%w/12)&1)?0xeeeeee:0x203040;
  enum{N=240};static double sent[N],lat[N],cpy[N];int out=0,nc=0,i=0,miss=0;size_t bytes=0;double t0=now();
  while((i<N||out<N)&&now()-t0<N*1000.0/fps+1000){
    if(i<N&&now()>=t0+i*1000.0/fps){ssize_t x=AMediaCodec_dequeueInputBuffer(m,0);if(x<0)miss++;else{double a=now();
      for(int y=0;y<200;y++)memset(src+((size_t)(100+(i*4+y)%(h-120))*w+i*3%(w-500))*4,i*5,1600);
      size_t z;uint8_t*b=AMediaCodec_getInputBuffer(m,x,&z);if(i==0)printf("  input size %zu\n",z);nv12(b,b+(size_t)st*sl,st,src,w*4,w,h);cpy[nc++]=now()-a;
      sent[i]=a;AMediaCodec_queueInputBuffer(m,x,0,(size_t)st*sl*3/2>z?z:(size_t)st*sl*3/2,(uint64_t)i*1000000/fps,0);i++;}}
    AMediaCodecBufferInfo bi;ssize_t x=AMediaCodec_dequeueOutputBuffer(m,&bi,500);
    if(x>=0){if(!(bi.flags&2)&&out<N){lat[out]=now()-sent[out];out++;}bytes+=bi.size;AMediaCodec_releaseOutputBuffer(m,x,0);}}
  stat_("convert to NV12",cpy,nc);stat_("convert + encode, total",lat,out);printf("  out %d/%d, no-input polls %d, %.1f Mbps\n",out,N,miss,bytes*8/((now()-t0)*1000));
  AMediaCodec_stop(m);AMediaCodec_delete(m);free(src);}
static void bool_(void*l){int(*f)(uint32_t)=l?dlsym(l,"ABinderProcess_setThreadPoolMaxThreadCount"):0;if(f)f(4);}
int main(int ac,char**av){setvbuf(stdout,0,_IOLBF,0);void*l=dlopen("libbinder_ndk.so",RTLD_NOW);void(*sp)(void)=l?dlsym(l,"ABinderProcess_startThreadPool"):0;
  printf("binder pool: %s\n",sp?"yes":"no");bool_(l);if(sp)sp();if(ac<2)capture();
  if(ac>1&&av[1][0]=='s')encode("c2.qti.avc.encoder","video/avc",1920,1080,60);else{encbuf("c2.qti.avc.encoder","video/avc",1920,1080,60);encbuf("c2.qti.hevc.encoder","video/hevc",1920,1080,60);}return 0;}
