#include "brand_pixels.h"
#include "version.h"
#define BRAND_BG RGB(16,22,22)
#define BRAND_INK RGB(104,224,196)
enum { BRAND_JOIN=620, BRAND_END=1000 };
static int brand_radius,brand_top;
static int brand_ease(int t,int duration){
 int x=bound(t,0,duration)*256/duration;
 return (x*x*(768-2*x)+32768)>>16;
}
static void brand_mask(int x,int y,int w,int h,const unsigned char*buf,uint16_t ink){
 uint16_t palette[16];
 for(int a=1;a<16;a++)palette[a]=swap16(lcd_mix(BRAND_BG,ink,(a*256+7)/15));
 for(int j=bound(-y,0,h);j<h && y+j<(int)cv_h;j++){
  int dy=y+j+brand_top-120;
  int rr=brand_radius*brand_radius-dy*dy;
  for(int i=bound(-x,0,w);i<w && x+i<240;i++){
   int k=j*w+i,a=(buf[k>>1]>>(k&1?0:4))&15;
   if(a && (!brand_radius || (x+i-120)*(x+i-120)>=rr))
    cv_px[(y+j)*240+x+i]=palette[a];
  }
 }
}
void app_splash(void){
#ifndef PLAT_HOST
 boot_pending=1;
#endif
 lcd_fill(0,0,240,240,BRAND_BG);
 cv_begin(240,100,BRAND_BG);
 brand_mask((240-MARK_W)/2,0,MARK_W,MARK_H,brand_mark,BRAND_INK);cv_blit(0,38);
 cv_begin(240,80,BRAND_BG);
 brand_mask((240-WORD_W)/2,2,WORD_W,WORD_H,brand_word,C_WHITE);
 cv_text(76,47,&FONT_XS,"FM-1    v" SCHEMA_VERSION,RGB(161,183,175));cv_blit(0,143);
}

/* The 96px mark has an 80px pitch. Adjacent strokes share the seam. */
static void brand_tiles(int t,int top){
 int center=38+(34*brand_ease(t-90,240)+128)/256;
 brand_top=top;
 for(int col=-1;col<=1;col++)for(int row=-1;row<=1;row++){
  int diagonal=col && row;
  int p=brand_ease(t-(diagonal?280:col?235:190),diagonal?320:300);
  if(!p && (col||row))continue;
  int step=80+(96*(256-p)+128)/256;
  int alpha=(!col&&!row)?256:p*(diagonal?128:195)/256;
  brand_mask(72+col*step,center+row*step-top,MARK_W,MARK_H,brand_mark,
             lcd_mix(BRAND_BG,BRAND_INK,alpha));
 }
 brand_top=0;
}
static void brand_intro(int t){
 int a=256-brand_ease(t,175);
 for(int top=0;top<240;top+=120){
  cv_begin(240,120,BRAND_BG);
  brand_tiles(t,top);
  if(top && a){
   brand_mask((240-WORD_W)/2,25,WORD_W,WORD_H,brand_word,lcd_mix(BRAND_BG,C_WHITE,a));
   cv_text(76,70,&FONT_XS,"FM-1    v" SCHEMA_VERSION,lcd_mix(BRAND_BG,RGB(161,183,175),a));
  }
  cv_blit(0,top);
 }
}
/* Composite directly into each LCD strip. No second framebuffer on the FM-1. */
static void brand_grid_blit(int top){
 if(brand_radius){
  for(int y=0;y<(int)cv_h;y++){
   int dy=top+y-120,rr=brand_radius*brand_radius-dy*dy;
   uint16_t *line=cv_px+y*240;
   for(int x=0;x<=120 && (120-x)*(120-x)>=rr;x++){
    line[x]=swap16(BRAND_BG);
    if(x)line[240-x]=swap16(BRAND_BG);
   }
  }
  brand_tiles(BRAND_JOIN,top);
 }
 cv_blit(0,top);
}
