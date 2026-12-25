// App X để thử clipboard:
//   clip own FILE [KHÚC] [SELECTION] : sao chép nội dung FILE; KHÚC > 0 thì gửi chia khúc (INCR)
//   clip paste                       : cửa sổ toàn màn hình, mỗi lần nhấn V thì dán và in "độ_dài mã_băm"
//   clip who                         : in chủ của PRIMARY
#include <X11/Xlib.h>
#include <X11/Xatom.h>
#include <X11/Xutil.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define A(n) XInternAtom(d,n,0)
int main(int c,char**v){Display*d=XOpenDisplay(0);if(!d||c<2)return 1;setvbuf(stdout,0,_IOLBF,0);Window r=DefaultRootWindow(d);
 Atom clip=A(c>4?v[4]:"CLIPBOARD"),utf=A("UTF8_STRING"),tg=A("TARGETS"),inc=A("INCR");XEvent e;
 if(!strcmp(v[1],"who"))return printf("%lx\n",XGetSelectionOwner(d,XA_PRIMARY)),0;
 if(!strcmp(v[1],"own")){FILE*f=fopen(v[2],"rb");static char b[4<<20];long n=fread(b,1,sizeof b,f),piece=c>3?atol(v[3]):0,at=-1;Window w=XCreateSimpleWindow(d,r,0,0,1,1,0,0,0),to=0;Atom prop=0;
  XSetSelectionOwner(d,clip,w,CurrentTime);
  for(;;){XNextEvent(d,&e);
   if(e.type==SelectionClear){puts("lost");return 0;}
   if(e.type==SelectionRequest){XSelectionRequestEvent*q=&e.xselectionrequest;XEvent o={.xselection={.type=SelectionNotify,.requestor=q->requestor,.selection=q->selection,.target=q->target,.property=q->property,.time=q->time}};
    if(q->target==tg){Atom l[]={tg,utf};XChangeProperty(d,q->requestor,q->property,XA_ATOM,32,0,(void*)l,2);}
    else if(q->target==utf&&piece){to=q->requestor;prop=q->property;at=0;XSelectInput(d,to,PropertyChangeMask);XChangeProperty(d,to,prop,inc,32,0,(void*)&n,1);}
    else if(q->target==utf)XChangeProperty(d,q->requestor,q->property,utf,8,0,(void*)b,n);
    else o.xselection.property=None;
    XSendEvent(d,q->requestor,0,0,&o);}
   if(e.type==PropertyNotify&&at>=0&&e.xproperty.window==to&&e.xproperty.atom==prop&&e.xproperty.state==PropertyDelete){long k=n-at<piece?n-at:piece;XChangeProperty(d,to,prop,utf,8,0,(void*)(b+at),k);at=k?at+k:-1;}}}
 XSetWindowAttributes a={.override_redirect=1};Window w=XCreateWindow(d,r,0,0,3840,2160,0,CopyFromParent,InputOutput,CopyFromParent,CWOverrideRedirect,&a);
 XSelectInput(d,w,KeyPressMask);XMapRaised(d,w);XSync(d,0);XSetInputFocus(d,w,RevertToParent,CurrentTime);puts("ready");
 for(;;){XNextEvent(d,&e);if(e.type==KeyPress&&XLookupKeysym(&e.xkey,0)==XK_v)XConvertSelection(d,clip,utf,A("P"),w,e.xkey.time);
  if(e.type==SelectionNotify){if(!e.xselection.property){puts("none");continue;}Atom t;int f;unsigned long n,left;unsigned char*p;XGetWindowProperty(d,w,A("P"),0,1<<22,1,AnyPropertyType,&t,&f,&n,&left,&p);unsigned h=5381;for(unsigned long i=0;i<n;i++)h=h*33^p[i];printf("%lu %u\n",n,h);XFree(p);}}}
