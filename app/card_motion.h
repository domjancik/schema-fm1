/* Card geometry is presentation state. Coordinates stay in world pixels so
   that camera motion and branch motion compose without double scrolling. */
typedef struct {Slide x,y,w;int kind,parent,slot,live;uint32_t joined;} CardMotion;
static CardMotion card[16];
static int card_update(const Grid*a,int cw,uint32_t now,int animate){
 int moving=0;
 for(int i=0;i<16;i++){
  CardMotion*c=card+i;int k=a->span[i]?syn.g.n[i].kind:0;
  if(!k){
   if(c->live){float w=slide_at(&c->w,now);slide_to(&c->x,slide_at(&c->x,now)+w/2,now,180);slide_to(&c->y,slide_at(&c->y,now)+12,now,180);slide_to(&c->w,0,now,180);}
   c->live=0;if(animate&&slide_busy(&c->w,now))moving=1;else c->kind=0;continue;
  }
  int x=a->col[i]*cw,y=a->row[i]*32,w=a->span[i]*cw-2,slot=-1,parent=parent_id(&syn.g,i,&slot);
  if(!c->live && animate){
   slide_to(&c->x,x+w/2,now,0);slide_to(&c->y,y+16,now,0);slide_to(&c->w,0,now,0);
  }
  if(!c->live||parent!=c->parent||slot!=c->slot)c->joined=now;
  c->parent=parent;c->slot=slot;c->kind=k;c->live=1;
  int dur=animate?280:0;
  slide_to(&c->x,x,now,dur);slide_to(&c->y,y,now,dur);slide_to(&c->w,w,now,dur);
  if(animate&&(slide_busy(&c->x,now)||slide_busy(&c->y,now)||slide_busy(&c->w,now)||now-c->joined<280))moving=1;
 }
 return moving;
}
static int card_px(const Slide*s,uint32_t now){return near_px(slide_at(s,now));}
