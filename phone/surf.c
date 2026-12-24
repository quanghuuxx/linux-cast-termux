// Kiểm tra: GPU (EGL/GLES của Android) vẽ thẳng vào surface của bộ nén.
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES3/gl3.h>
#include <media/NdkMediaCodec.h>
#include <android/native_window.h>
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
static double now(void){struct timespec t;clock_gettime(CLOCK_MONOTONIC,&t);return t.tv_sec*1e3+t.tv_nsec/1e6;}
static double sent[400];static volatile int outn;static double sum,mx;
static void*drain(void*p){AMediaCodec*m=p;for(;;){AMediaCodecBufferInfo b;ssize_t x=AMediaCodec_dequeueOutputBuffer(m,&b,20000);if(x>=0){if(!(b.flags&2)){double l=now()-b.presentationTimeUs/1e3;sum+=l;if(l>mx)mx=l;outn++;}AMediaCodec_releaseOutputBuffer(m,x,0);}}return 0;}
int main(int c,char**v){setvbuf(stdout,0,_IOLBF,0);
  void*l=dlopen("libbinder_ndk.so",RTLD_NOW);int(*mt)(uint32_t)=dlsym(l,"ABinderProcess_setThreadPoolMaxThreadCount");void(*sp)(void)=dlsym(l,"ABinderProcess_startThreadPool");if(mt)mt(4);if(sp)sp();
  const char*mime=c>1?v[1]:"video/hevc";AMediaCodec*m=AMediaCodec_createEncoderByType(mime);AMediaFormat*f=AMediaFormat_new();
  AMediaFormat_setString(f,"mime",mime);AMediaFormat_setInt32(f,"width",1920);AMediaFormat_setInt32(f,"height",1080);AMediaFormat_setInt32(f,"color-format",0x7F000789);
  AMediaFormat_setInt32(f,"bitrate",20000000);AMediaFormat_setInt32(f,"frame-rate",60);AMediaFormat_setInt32(f,"i-frame-interval",10);AMediaFormat_setInt32(f,"priority",0);AMediaFormat_setInt32(f,"max-bframes",0);
  printf("configure %d\n",AMediaCodec_configure(m,f,0,0,1));ANativeWindow*w=0;printf("surface %d\n",AMediaCodec_createInputSurface(m,&w));printf("start %d\n",AMediaCodec_start(m));
  EGLDisplay d=eglGetDisplay(EGL_DEFAULT_DISPLAY);eglInitialize(d,0,0);EGLint a[]={EGL_RENDERABLE_TYPE,EGL_OPENGL_ES3_BIT,EGL_SURFACE_TYPE,EGL_WINDOW_BIT,EGL_RED_SIZE,8,EGL_GREEN_SIZE,8,EGL_BLUE_SIZE,8,EGL_ALPHA_SIZE,8,EGL_RECORDABLE_ANDROID,1,EGL_NONE};
  EGLConfig cf;EGLint n;eglChooseConfig(d,a,&cf,1,&n);EGLint ca[]={EGL_CONTEXT_CLIENT_VERSION,3,EGL_NONE};EGLContext cx=eglCreateContext(d,cf,0,ca);EGLSurface s=eglCreateWindowSurface(d,cf,w,0);
  printf("current %d err %x\n",eglMakeCurrent(d,s,s,cx),eglGetError());printf("GL %s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));eglSwapInterval(d,0);
  PFNEGLPRESENTATIONTIMEANDROIDPROC pt=(void*)eglGetProcAddress("eglPresentationTimeANDROID");pthread_t t;pthread_create(&t,0,drain,m);
  double t0=now();int i=0;double sw=0;for(;i<240;i++){double g=t0+i*1000./60;while(now()<g)usleep(300);double b=now();glClearColor(i%60/60.f,.3,.6,1);glClear(GL_COLOR_BUFFER_BIT);glEnable(GL_SCISSOR_TEST);glScissor(i*5%1500,i*3%800,300,200);glClearColor(1,1,1,1);glClear(GL_COLOR_BUFFER_BIT);glDisable(GL_SCISSOR_TEST);
    if(pt)pt(d,s,(int64_t)(b*1e6));eglSwapBuffers(d,s);double e=now()-b;if(e>sw)sw=e;if(i<4||i%60==0)printf("frame %d swap %.1f out %d\n",i,e,outn);}
  usleep(300000);printf("encoded %d/%d avg %.2f ms max %.2f ms, worst swap %.1f\n",outn,i,sum/(outn?outn:1),mx,sw);_exit(0);}
