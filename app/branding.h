#include "brand_pixels.h"
#include "version.h"
#define BRAND_BG RGB(16,22,22)
#define BRAND_INK RGB(104,224,196)
enum { BRAND_JOIN=620, BRAND_END=1000 };
/* Center, then the edges and corners clockwise. Zero leaves every mark visible. */
static int brand_clear;
static const unsigned char brand_order[9]={6,2,7,5,1,3,9,4,8};
static int brand_count(int t){
 return 1+8*(t-BRAND_JOIN)/(BRAND_END-BRAND_JOIN);
}
static int brand_ease(int t,int duration){
 int x=bound(t,0,duration)*256/duration;
 return (x*x*(768-2*x)+32768)>>16;
}
static void brand_mask(int x,int y,int w,int h,const unsigned char*buf,uint16_t ink){
 uint16_t palette[16];
 for(int a=1;a<16;a++)palette[a]=swap16(lcd_mix(BRAND_BG,ink,(a*256+7)/15));
 for(int j=bound(-y,0,h);j<h && y+j<(int)cv_h;j++){
  for(int i=bound(-x,0,w);i<w && x+i<240;i++){
   int k=j*w+i,a=(buf[k>>1]>>(k&1?0:4))&15;
   if(a)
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
 for(int col=-1;col<=1;col++)for(int row=-1;row<=1;row++){
  if(brand_order[(row+1)*3+col+1]<=brand_clear)continue;
  int diagonal=col && row;
  int p=brand_ease(t-(diagonal?280:col?235:190),diagonal?320:300);
  if(!p && (col||row))continue;
  int step=80+(96*(256-p)+128)/256;
  int alpha=(!col&&!row)?256:p*(diagonal?128:195)/256;
  brand_mask(72+col*step,center+row*step-top,MARK_W,MARK_H,brand_mark,
             lcd_mix(BRAND_BG,BRAND_INK,alpha));
 }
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
 if(brand_clear){
  /* Follow the tab and socket of the mark at each horizontal seam.
     Draw the surviving outlines last so shared strokes stay complete. */
  static const unsigned char tab[]={2,5,7,8,9,10,10,11,11,11,11,11};
  for(int y=0;y<(int)cv_h;y++){
   int line=top+y+6, row=line/80, offset=line%80;
   int half=offset<12?tab[offset]:0;
   uint16_t *dst=cv_px+y*240;
   for(int col=0;col<3;col++){
    int below=brand_order[3*(row<3?row:2)+col]>brand_clear;
    int edge=(row && offset<12)?brand_order[3*(row-1)+col]>brand_clear:below;
    for(int x=0;x<80;x++){
     if((x>=40-half && x<40+half)?below:edge)dst[80*col+x]=swap16(BRAND_BG);
    }
   }
  }
  brand_tiles(BRAND_JOIN,top);
 }
 cv_blit(0,top);
}
