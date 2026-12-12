/* Presentation only. No motion state is read by the audio or graph editor. */
typedef struct {float from,goal;uint32_t start;int span;} Slide;
static float slide_at(const Slide *s,uint32_t now){
 if(!s->span || now-s->start>=(unsigned)s->span)return s->goal;
 float t=1.f-(now-s->start)/(float)s->span;
 return s->goal+(s->from-s->goal)*t*t*t;
}
static void slide_to(Slide*s,float dest,uint32_t now,int span){
 if(s->goal==dest&&span)return;
 s->from=slide_at(s,now);s->goal=dest;s->start=now;s->span=span;
}
static int slide_busy(const Slide*s,uint32_t now){return s->from!=s->goal&&now-s->start<(unsigned)s->span;}
static int near_px(float f){return (int)(f+(f<0?-.5f:.5f));}
static struct {Slide x,y,ruler;int ready,focus,previous,field,edit,xpx,ypx;uint32_t pulse,last;unsigned pending;} motion;
static uint16_t lcd_mix(uint16_t bg,uint16_t fg,unsigned a){
 unsigned b=256-a,r=((bg>>11)*b+(fg>>11)*a+128)>>8;
 unsigned g=(((bg>>5)&63)*b+((fg>>5)&63)*a+128)>>8;
 unsigned k=((bg&31)*b+(fg&31)*a+128)>>8;
 return (uint16_t)((r<<11)|(g<<5)|k);
}
static void aa_pixel(int x,int y,uint16_t ink,unsigned a){
 y+=cv_oy;if(!a||(unsigned)x>=cv_w||y<cv_y0||y>=cv_y1)return;
 uint16_t *p=cv_px+y*cv_w+x;*p=swap16(lcd_mix(swap16(*p),ink,a));
}
/* Split each stroke sample between its two neighbouring pixels. */
static void aa_line(float x,float y,float u,float v,uint16_t ink){
 float dx=u-x,dy=v-y;int steep=(dy<0?-dy:dy)>(dx<0?-dx:dx);
 if(steep){float t=x;x=y;y=t;t=u;u=v;v=t;}
 if(x>u){float t=x;x=u;u=t;t=y;y=v;v=t;}
 int start=near_px(x),end=near_px(u);float slope=u>x?(v-y)/(u-x):0;
 for(int i=start;i<=end;i++){
   float pos=y+(i-x)*slope;int j=(int)pos;if(pos<j)j--;
   unsigned a=(unsigned)((pos-j)*256.f);
   if(steep){aa_pixel(j,i,ink,256-a);aa_pixel(j+1,i,ink,a);}
   else{aa_pixel(i,j,ink,256-a);aa_pixel(i,j+1,ink,a);}
 }
}
