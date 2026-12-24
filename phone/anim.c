// Vẽ hình chuyển động lên màn hình X để thử
#include <xcb/xcb.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
int main(int c,char**v){int n=c>1?atoi(v[1]):300;xcb_connection_t*x=xcb_connect(0,0);if(xcb_connection_has_error(x)){puts("no X");return 1;}
 xcb_screen_t*s=xcb_setup_roots_iterator(xcb_get_setup(x)).data;xcb_get_geometry_reply_t*g=xcb_get_geometry_reply(x,xcb_get_geometry(x,s->root),0);printf("root %dx%d\n",g->width,g->height);
 xcb_window_t w=xcb_generate_id(x);uint32_t a[]={0x204060,1};xcb_create_window(x,s->root_depth,w,s->root,0,0,g->width,g->height,0,1,s->root_visual,XCB_CW_BACK_PIXEL|XCB_CW_OVERRIDE_REDIRECT,a);xcb_map_window(x,w);
 xcb_gcontext_t k=xcb_generate_id(x);xcb_create_gc(x,k,w,0,0);uint32_t cols[]={0xff0000,0x00ff00,0x0000ff,0xffffff};
 if(c>2){static uint32_t px[1920*64];for(int i=0;i<n;i++){for(int y=0;y<1080;y+=64){for(int k=0;k<1920*64;k+=1){static uint32_t z=1;z^=z<<13;z^=z>>17;z^=z<<5;px[k]=z&0xffffff;}xcb_put_image(x,2,w,k,1920,64,0,y,0,s->root_depth,sizeof px,(void*)px);}xcb_flush(x);free(xcb_get_input_focus_reply(x,xcb_get_input_focus(x),0));}return 0;}
 for(int i=0;i<n;i++){xcb_clear_area(x,0,w,(i*8)%1500,200,440,320);for(int j=0;j<4;j++){xcb_change_gc(x,k,XCB_GC_FOREGROUND,&cols[j]);xcb_rectangle_t r={(i*8+8)%1500+j*100,220,90,280};xcb_poly_fill_rectangle(x,w,k,1,&r);}
  free(xcb_get_input_focus_reply(x,xcb_get_input_focus(x),0));usleep(16000);}
 return 0;}
