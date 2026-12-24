// Cửa sổ toàn màn hình in ra mọi sự kiện chuột, phím (để thử)
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <stdio.h>
int main(){Display*d=XOpenDisplay(0);if(!d)return 1;setvbuf(stdout,0,_IOLBF,0);Window r=DefaultRootWindow(d);XSetWindowAttributes a={.override_redirect=1,.background_pixel=0x204060};
 Window w=XCreateWindow(d,r,0,0,3840,2160,0,CopyFromParent,InputOutput,CopyFromParent,CWOverrideRedirect|CWBackPixel,&a);
 XSelectInput(d,w,KeyPressMask|KeyReleaseMask|ButtonPressMask|ButtonReleaseMask|PointerMotionMask|ExposureMask);XMapRaised(d,w);XSync(d,0);XSetInputFocus(d,w,RevertToParent,CurrentTime);
 for(XEvent e;;){XNextEvent(d,&e);if(e.type==MotionNotify)printf("move %d %d\n",e.xmotion.x_root,e.xmotion.y_root);
 else if(e.type==ButtonPress||e.type==ButtonRelease)printf("button %d %s at %d %d\n",e.xbutton.button,e.type==ButtonPress?"down":"up",e.xbutton.x_root,e.xbutton.y_root);
 else if(e.type==KeyPress||e.type==KeyRelease){KeySym k;char b[16];XLookupString(&e.xkey,b,15,&k,0);printf("key %d %s %s state %x\n",e.xkey.keycode,e.type==KeyPress?"down":"up",XKeysymToString(k),e.xkey.state);}
 else if(e.type==MappingNotify)XRefreshKeyboardMapping(&e.xmapping);}}
