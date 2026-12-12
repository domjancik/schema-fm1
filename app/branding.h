#include "brand_pixels.h"
#include "version.h"
#define BRAND_BG RGB(16,22,22)
static void brand_mask(int x,int y,int w,int h,const unsigned char*buf,uint16_t ink){
 for(int j=0;j<h;j++)for(int i=0;i<w;i++){
  int k=j*w+i,a=(buf[k>>1]>>(k&1?0:4))&15;
  if(a)cv_pset(x+i,y+j,lcd_mix(BRAND_BG,ink,(a*256+7)/15));
 }
}
void app_splash(void){
 lcd_fill(0,0,240,240,BRAND_BG);
 cv_begin(240,100,BRAND_BG);
 brand_mask((240-MARK_W)/2,0,MARK_W,MARK_H,brand_mark,RGB(104,224,196));cv_blit(0,38);
 cv_begin(240,80,BRAND_BG);
 brand_mask((240-WORD_W)/2,2,WORD_W,WORD_H,brand_word,C_WHITE);
 cv_text(76,47,&FONT_XS,"FM-1    v" SCHEMA_VERSION,RGB(161,183,175));cv_blit(0,143);
}
