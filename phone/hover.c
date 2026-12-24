// Trang nền tối giả lập: bảng, biểu đồ, dòng sáng lên khi rê chuột. Chạy N khung rồi đứng yên và ghi ảnh gốc ra PPM.
// hover N ref.ppm
#include <xcb/xcb.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
static xcb_connection_t*x;static xcb_gcontext_t g;static xcb_window_t w;
static void R(uint32_t c,int X,int Y,int W,int H){xcb_change_gc(x,g,XCB_GC_FOREGROUND,&c);xcb_rectangle_t r={X,Y,W,H};xcb_poly_fill_rectangle(x,w,g,1,&r);}
static uint32_t rowc[]={0x15171c,0x181b21},chips[]={0x3a1c22,0x173326,0x1b2a45,0x3b3118,0x2d1f42};
static void row(int i,int hot){uint32_t b=hot?0x252a33:rowc[i&1];int y=120+i*30;R(b,60,y,1100,30);srand(i*77+1);
 for(int c=0;c<6;c++){R(chips[(i+c)%5],80+c*180,y+6,60,18);for(int k=0;k<9;k++)R(hot?0xe8eaed:0x9aa0a6,150+c*180+k*9,y+9+rand()%4,1+rand()%6,8);}}
int main(int c,char**v){int n=atoi(v[1]);x=xcb_connect(0,0);if(xcb_connection_has_error(x))return 1;xcb_screen_t*s=xcb_setup_roots_iterator(xcb_get_setup(x)).data;
 w=xcb_generate_id(x);uint32_t a[]={0x101216,1};xcb_create_window(x,s->root_depth,w,s->root,0,0,1920,1080,0,1,s->root_visual,XCB_CW_BACK_PIXEL|XCB_CW_OVERRIDE_REDIRECT,a);xcb_map_window(x,w);g=xcb_generate_id(x);xcb_create_gc(x,g,w,0,0);
 R(0x1d2129,0,0,1920,60);for(int i=0;i<30;i++)row(i,0);
 for(int i=0;i<600;i++){int h=200+120*sin(i*.02)+60*sin(i*.11);R(0x1f4f7a,1220+i,700-h,1,h);R(0x4aa3ff,1220+i,700-h,1,3);R(0x5a2430,1220+i,1000-h/2,1,h/2);}
 int hot=-1;for(int i=0;i<n;i++){int r=(int)(15+14*sin(i*.045));if(r!=hot){if(hot>=0)row(hot,0);row(r,1);hot=r;}
  // hộp chú giải bán trong chạy theo chuột trên biểu đồ
  int tx=1220+(i*5)%450,ty=300+40*sin(i*.03);R(0x2a2f3a,1220,150,600,60);R(0x3d4656,tx,155,140,50);R(0xffffff,tx+10,170,60,4);(void)ty;
  if(i%90==45){R(0x33141a,1220,220,600,90);}if(i%90==89){R(0x101216,1220,220,600,90);}
  free(xcb_get_input_focus_reply(x,xcb_get_input_focus(x),0));usleep(16000);}
 xcb_get_image_reply_t*im=xcb_get_image_reply(x,xcb_get_image(x,2,w,0,0,1920,1080,~0u),0);uint8_t*p=xcb_get_image_data(im);FILE*f=fopen(v[2],"wb");fprintf(f,"P6\n1920 1080\n255\n");for(int i=0;i<1920*1080;i++){uint8_t o[3]={p[i*4+2],p[i*4+1],p[i*4]};fwrite(o,1,3,f);}fclose(f);sleep(c>3?atoi(v[3]):1);return 0;}
