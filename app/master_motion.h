/* Only geometry and colours are interpolated. DSP order, knob values and
   saved settings always come straight from the active master chain. */
typedef struct {
 Slide top,height,extra,wet,tone;
 int live,type,y,h,extra_px,left,right;
 uint32_t pulse;
} MasterCard;
static struct {
 MasterCard card[MASTER_SLOTS];
 Slide output;
 int ready,pending,focus;
 uint32_t last;
} fx_view;

static int master_pick(int x,int y){
 if(!fx_view.ready || audio_stats.open)return -1;
 y-=28;
 /* The selected card travels in front of the other cards. Hit test the
    last painted bounds in reverse paint order, not the target positions. */
 for(int j=chain.count;j>=0;j--){
  if(j==master_sel)continue;
  int i=j==chain.count?master_sel:j;
  MasterCard*c=&fx_view.card[master_id[i]];
  if(x>=c->left && x<c->right && y>=c->y && y<c->y+c->h+c->extra_px)return i;
 }
 return -1;
}
static int fx_slide(Slide*s,int goal,int span,uint32_t now){
 slide_to(s,goal,now,span);
 if(slide_busy(s,now))fx_view.pending=1;
 return near_px(slide_at(s,now));
}
static void fx_card(int x,int y,int w,int h,uint16_t rim,uint16_t fill,int weight){
 if(w<=0||h<=0)return;
 cv_rect(x,y,w,h,rim);
 if(w>2*weight && h>2*weight)cv_rect(x+weight,y+weight,w-2*weight,h-2*weight,fill);
}
static void fx_join(int center,int y,uint16_t rim,uint16_t fill){
 cv_rect(center-6,y-3,12,4,rim);cv_rect(center-5,y-2,10,4,fill);
}
static void fx_meter(int x,int y,int w,Slide*value,uint32_t now,uint16_t ink){
 float pos=slide_at(value,now)*w*.01f;
 int n=bound((int)pos,0,w);
 cv_rect(x,y,w,2,RGB(30,41,45));
 if(n)cv_rect(x,y,n,2,ink);
 if(n<w)for(int i=0;i<2;i++)aa_pixel(x+n,y+i,ink,(unsigned)((pos-n)*256));
}
static void fx_stage(int i,int target,int row,uint32_t now){
 int id=master_id[i],selected=i==master_sel;
 MasterCard*c=&fx_view.card[id];
 MasterStage stage=chain.stage[i];
 int blocked=chain.waiting&(1u<<i);
 uint16_t amber=RGB(255,184,91);
 int cold=!fx_view.ready,arriving=!c->live;
 if(arriving){
  slide_to(&c->top,target,now,0);
  slide_to(&c->height,0,now,0);
  slide_to(&c->extra,0,now,0);
 }
 if(arriving || stage.type!=c->type || (selected && (id!=fx_view.focus || c->top.goal!=target)))
  c->pulse=cold?now-180:now;
 c->live=1;c->type=stage.type;
 int span=cold?0:190;
 c->y=fx_slide(&c->top,target,span,now);
 c->h=fx_slide(&c->height,row,span,now);
 c->extra_px=fx_slide(&c->extra,selected?row+5:0,span,now);
 fx_slide(&c->wet,stage.wet,cold||arriving?0:155,now);
 fx_slide(&c->tone,stage.tone,cold||arriving?0:155,now);
 int open=bound(c->extra_px*256/(c->h+5),0,256);
 int inset=28*open/256;
 c->left=48-inset;c->right=192+inset;
 if(c->h<3)return;
 unsigned age=now-c->pulse;
 if(age<180)fx_view.pending=1;
 uint16_t rim=lcd_mix(grid_edge[1],GRID_MINT,selected?256:open);
 if(age<180)rim=lcd_mix(rim,RGB(219,255,244),(180-age)*256/180);
 if(blocked)rim=amber;
 int x=c->left,r=c->right,h=c->h;
 int dry=78*open/256,split=5*open/256;
 int y=c->y+split,wet=x+dry,extra=c->extra_px-split;
 int a=x+dry/2,b=(wet+r)/2;
 if(split>=3){
  int mid=c->y+split/2;
  cv_line(120,c->y,120,mid,rim);cv_line(a,mid,b,mid,rim);
  cv_line(a,mid,a,y,rim);cv_line(b,mid,b,y,rim);
 }
 if(dry){
  fx_card(x,y,dry,h,grid_edge[0],grid_fill[0],1);
  if(dry>=37 && h>=16)cv_text(a-11,y+(h-16)/2,&FONT_XS,"Dry",lcd_mix(grid_fill[0],C_WHITE,open));
 }
 fx_card(wet,y,r-wet,h,rim,blocked?GRID_BG:grid_fill[1],selected?2:1);
 if(!split)fx_join(120,y,rim,grid_fill[1]);
 if(h>=16){
  cv_text(wet+9,y+(h-16)/2,&FONT_B,effects[stage.type],blocked?GRID_MUTED:C_WHITE);
  if(blocked)cv_text(r-29,y+(h-16)/2,&FONT_XS,"OFF",amber);
  else if(extra<16 && r-wet>=text_w(&FONT_B,effects[stage.type])+52){
   grid_fig(r-41,y+(h-16)/2,stage.wet,&FONT_XS,GRID_MUTED);
   cv_text(r-19,y+(h-16)/2,&FONT_XS,"%",GRID_MUTED);
  }
  if(!blocked && open>64)fx_meter(wet+4,y+h-4,r-wet-8,&c->tone,now,lcd_mix(grid_fill[1],rim,open));
 }
 if(extra>0){
  y+=h;
  fx_card(x,y,r-x,extra,rim,grid_fill[2],selected?2:1);
  if(extra>=6){fx_join(a,y,rim,grid_fill[2]);fx_join(b,y,rim,grid_fill[2]);}
  if(extra>=16){
   int ty=y+(extra-16)/2;
   if(blocked){
    cv_text(x+9,ty,&FONT_XS,"RAM FULL   Dry only",amber);
    grid_fig(r-64,ty,stage.wet,&FONT_XS,GRID_MUTED);
    cv_text(r-42,ty,&FONT_XS,"% set",GRID_MUTED);
    return;
   }
   cv_text(x+10,ty,&FONT_B,"+  Mix",C_WHITE);
   fx_meter(x+64,y+extra/2,r-x-146,&c->wet,now,GRID_MINT);
   grid_fig(r-78,ty,stage.wet,&FONT_XS,GRID_MINT);
   cv_text(r-56,ty,&FONT_XS,"% wet",GRID_MINT);
  }
 }
}
static void master_grid(int full){
 uint32_t now=plat_ms();
 fx_view.last=now;fx_view.pending=0;
 if(full){
  cv_begin(240,28,GRID_BG);
  cv_text(7,3,&FONT_B,"MASTER FX",C_WHITE);
  cv_text(125,6,&FONT_XS,"SOUND",GRID_MUTED);grid_fig(168,6,mem.current+1,&FONT_XS,C_WHITE);
  cv_text(194,6,&FONT_XS,playing?"PLAY":"",GRID_MINT);cv_blit(0,0);
 }
 cv_begin(240,144,GRID_BG);
 for(int y=3;y<144;y+=8)for(int x=5;x<239;x+=8)cv_pset(x,y,RGB(38,51,49));
 fx_card(70,1,100,16,grid_edge[0],grid_fill[0],1);
 cv_text(91,1,&FONT_XS,"TRACK MIX",C_WHITE);
 int row=chain.count==4?20:24;
 int end=fx_slide(&fx_view.output,17+(chain.count+1)*row+5,fx_view.ready?190:0,now);
 /* Exposed only in the temporary gaps left by a travelling card. */
 cv_line(120,17,120,end,grid_edge[2]);
 for(int j=chain.count;j<MASTER_SLOTS;j++){
  MasterCard*c=&fx_view.card[master_id[j]];
  if(!fx_view.ready){memset(c,0,sizeof *c);continue;}
  if(c->live){c->live=0;slide_to(&c->height,c->h+c->extra_px,now,0);}
  int h=fx_slide(&c->height,0,190,now);
  if(h>1)fx_card(c->left,c->y,c->right-c->left,h,grid_edge[1],GRID_BG,1);
 }
 for(int i=0;i<chain.count;i++)if(i!=master_sel)
  fx_stage(i,17+i*row+(i>master_sel?row+5:0),row,now);
 fx_stage(master_sel,17+master_sel*row,row,now);
 fx_view.focus=master_id[master_sel];fx_view.ready=1;
 fx_card(70,end,100,16,grid_edge[2],grid_fill[2],1);
 fx_join(120,end,grid_edge[2],grid_fill[2]);cv_text(82,end,&FONT_XS,"MASTER OUT",C_WHITE);
 cv_blit(0,28);
 if(!full)return;
 cv_begin(240,68,GRID_BG);cv_rect(0,0,240,1,GRID_MINT);
 cv_text(5,2,&FONT_XS,"Stages",GRID_MUTED);grid_fig(45,2,chain.count,&FONT_XS,C_WHITE);
 cv_text(54,2,&FONT_XS,"/4",GRID_MUTED);cv_text(83,2,&FONT_XS,"FX RAM",GRID_MUTED);
 grid_fig(128,2,line_count(&chain)*8,&FONT_XS,GRID_MINT);cv_text(145,2,&FONT_XS,"/16 KiB",GRID_MUTED);
 cv_text(5,18,&FONT_XS,"K1 mix   K2 type   K3",C_WHITE);cv_text(124,18,&FONT_XS,master_field[chain.stage[master_sel].type],GRID_MINT);cv_text(172,18,&FONT_XS,master_units(chain.stage[master_sel]),C_WHITE);
 cv_text(5,34,&FONT_XS,"ENV insert   LFO delete   K4 move",C_WHITE);
 if(chain.waiting && !master_notice)
  cv_text(5,50,&FONT_XS,"Free 8 KiB: set a time FX mix to 0",RGB(255,184,91));
 else cv_text(5,50,&FONT_XS,master_notice?master_notice:trial.active?"SELECT stage    FX back":"SELECT stage   SAVE chain   FX back",GRID_MINT);
 cv_blit(0,172);
}
