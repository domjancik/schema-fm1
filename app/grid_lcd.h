/* Layout coordinates are global; the LCD only sees a four-row, three-column window. */
#define GRID_BG RGB(16,22,22)
#define GRID_MINT RGB(114,222,194)
#define GRID_MUTED RGB(160,177,173)
static int grid_left,grid_top;
static const uint16_t grid_fill[]={RGB(37,63,56),RGB(56,50,68),RGB(41,62,75)};
static const uint16_t grid_edge[]={RGB(119,163,148),RGB(165,138,187),RGB(106,157,162)};
static int grid_group(int k){return k<=MACRO||k==ABOVE?0:(k<=FILTER||k>=SATURATE)?1:2;}
static void grid_fig(int x,int y,int v,const felucca_font_t*f,uint16_t ink){
 char t[8];int i=7;t[i]=0;do{t[--i]='0'+v%10;v/=10;}while(v&&i);cv_text(x,y,f,t+i,ink);
}
#include "units.h"
/* The selected stage exposes the two inputs of its actual wet/dry mix.
   Shared geometry keeps LCD picking aligned as the selection expands. */
static int master_row_height(void){return chain.count==4?20:24;}
static int master_row_y(int stage){
 return 17+stage*master_row_height()+(stage>master_sel?master_row_height()+5:0);
}
static int master_pick(int x,int y){
 if(x<20 || x>=220)return -1;
 y-=28;
 for(int i=0;i<chain.count;i++){
  int top=master_row_y(i),height=master_row_height();
  if(i==master_sel)height=2*height+5;
  if(y>=top && y<top+height)return i;
 }
 return -1;
}
static void fx_card(int x,int y,int w,int h,uint16_t rim,uint16_t fill,int weight){
 cv_rect(x,y,w,h,rim);cv_rect(x+weight,y+weight,w-2*weight,h-2*weight,fill);
}
static void fx_join(int center,int y,uint16_t rim,uint16_t fill){
 cv_rect(center-6,y-3,12,4,rim);cv_rect(center-5,y-2,10,4,fill);
}
static void master_grid(void){
 cv_begin(240,28,GRID_BG);
 cv_text(7,3,&FONT_B,"MASTER FX",C_WHITE);
 cv_text(125,6,&FONT_XS,"SOUND",GRID_MUTED);grid_fig(168,6,mem.current+1,&FONT_XS,C_WHITE);
 cv_text(194,6,&FONT_XS,playing?"PLAY":"",GRID_MINT);cv_blit(0,0);
 cv_begin(240,144,GRID_BG);
 for(int y=3;y<144;y+=8)for(int x=5;x<239;x+=8)cv_pset(x,y,RGB(38,51,49));
 fx_card(70,1,100,16,grid_edge[0],grid_fill[0],1);
 cv_text(91,1,&FONT_XS,"TRACK MIX",C_WHITE);
 int h=master_row_height();
 for(int i=0;i<chain.count;i++){
  int y=master_row_y(i);MasterStage stage=chain.stage[i];
  if(i==master_sel){
   /* Fan the incoming signal out to the dry and processed branches. */
   cv_line(120,y,120,y+2,GRID_MINT);cv_line(59,y+2,159,y+2,GRID_MINT);
   cv_line(59,y+2,59,y+5,GRID_MINT);cv_line(159,y+2,159,y+5,GRID_MINT);
   y+=5;
   fx_card(20,y,78,h,grid_edge[0],grid_fill[0],1);
   fx_card(98,y,122,h,GRID_MINT,grid_fill[1],2);
   cv_text(35,y+(h-16)/2,&FONT_XS,"Dry",C_WHITE);
   cv_text(107,y+(h-16)/2,&FONT_B,effects[stage.type],C_WHITE);
   y+=h;
   fx_card(20,y,200,h,GRID_MINT,grid_fill[2],2);
   fx_join(59,y,GRID_MINT,grid_fill[2]);fx_join(159,y,GRID_MINT,grid_fill[2]);
   cv_text(32,y+(h-16)/2,&FONT_B,"+  Mix",C_WHITE);
   grid_fig(142,y+(h-16)/2,stage.wet,&FONT_XS,GRID_MINT);
   cv_text(164,y+(h-16)/2,&FONT_XS,"% wet",GRID_MINT);
  }else{
   fx_card(48,y,144,h,grid_edge[1],grid_fill[1],1);
   fx_join(120,y,grid_edge[1],grid_fill[1]);
   cv_text(58,y+(h-16)/2,&FONT_B,effects[stage.type],C_WHITE);
   grid_fig(151,y+(h-16)/2,stage.wet,&FONT_XS,GRID_MUTED);
   cv_text(173,y+(h-16)/2,&FONT_XS,"%",GRID_MUTED);
  }
 }
 int end=master_row_y(chain.count);
 fx_card(70,end,100,16,grid_edge[2],grid_fill[2],1);
 fx_join(120,end,grid_edge[2],grid_fill[2]);cv_text(82,end,&FONT_XS,"MASTER OUT",C_WHITE);
 cv_blit(0,28);
 cv_begin(240,68,GRID_BG);cv_rect(0,0,240,1,GRID_MINT);
 cv_text(5,2,&FONT_XS,"Stages",GRID_MUTED);grid_fig(45,2,chain.count,&FONT_XS,C_WHITE);
 cv_text(54,2,&FONT_XS,"/4",GRID_MUTED);cv_text(83,2,&FONT_XS,"FX RAM",GRID_MUTED);
 grid_fig(128,2,line_count(&chain)*8,&FONT_XS,GRID_MINT);cv_text(145,2,&FONT_XS,"/16 KiB",GRID_MUTED);
 cv_text(5,18,&FONT_XS,"K1 mix   K2 type   K3",C_WHITE);cv_text(124,18,&FONT_XS,master_field[chain.stage[master_sel].type],GRID_MINT);cv_text(172,18,&FONT_XS,master_units(chain.stage[master_sel]),C_WHITE);
 cv_text(5,34,&FONT_XS,"ENV insert   LFO delete   K4 move",C_WHITE);
 cv_text(5,50,&FONT_XS,master_notice?master_notice:"SELECT stage   SAVE chain   FX back",GRID_MINT);
 cv_blit(0,172);
}
/* The grid redraws moving cards independently of the footer. Only the small
   value area needs a refresh between those redraws. */
static struct {uint8_t x,y,width,field;int last;} badge[16];
static unsigned badge_due;
static void grid_values(int repaint){
 uint32_t now=plat_ms();
 if(!repaint && (int32_t)(now-badge_due)<0)return;
 badge_due=now+80;
 for(int id=0;id<16;id++){
  int w=badge[id].width,f=badge[id].field;
  if(!w || (audio_stats.open && badge[id].y+15>140))continue;
  uint32_t lock=plat_lock();float raw=resolved_at(&syn,id,f);plat_unlock(lock);
  ParameterChoice choice=parameter_choice(syn.g.n[id].kind,f);
  int v=raw<0?-1:choice==CONTINUOUS?(int)(raw+.5f):choice_index(choice,raw);
  if(v==badge[id].last && !repaint)continue;
  badge[id].last=v;
  int left=repaint?badge[id].x:0,top=repaint?badge[id].y-28:0;
  int kind=syn.g.n[id].kind;
  uint16_t surface=grid_fill[grid_group(kind)];
  if(!repaint)cv_begin(w,15,surface);
  const char *label=raw<0?"Idle":choice_label_at(&syn.g,id,f,raw);
  if(!label && w>=49)label=property_units(kind,f,raw);
  if(!label)label=unit_text(v,0,"");
  char short_label[16];
  if(text_w(&FONT_XS,label)>w){
   unsigned i=0;
   while(label[i] && i+1<sizeof short_label){short_label[i]=label[i];i++;}
   short_label[i]=0;
   while(i && text_w(&FONT_XS,short_label)>w)short_label[--i]=0;
   label=short_label;
  }
  int value_x=w-text_w(&FONT_XS,label);
  const char *field=fields[kind][f];
  if(w>=92 && text_w(&FONT_XS,field)+4<=value_x)
   cv_text(left,top,&FONT_XS,field,GRID_MUTED);
  cv_text(left+value_x,top,&FONT_XS,label,raw<0?GRID_MUTED:GRID_MINT);
  if(!repaint)cv_blit(badge[id].x,badge[id].y);
 }
}
/* Refresh the mapped value and its ruler independently of the scope and tabs. */
static void mapped_readout(int full){
 static uint32_t next_update;
 static int last_value,last_option;
 if(!syn.edit||map_open||help.map||audio_stats.open||(buttons_old&(1u<<B_SEL)))return;
 Node *node=&syn.g.n[syn.sel];Param p=node->p[syn.field];
 if(!p.lane||syn.field>=param_count(node))return;
 uint32_t now=plat_ms();
 if(!full && (int32_t)(now-next_update)<0)return;
 next_update=now+40;
 uint32_t lock=plat_lock();float actual=resolved_parameter(&syn);plat_unlock(lock);
 ParameterChoice choice=parameter_choice(node->kind,syn.field);
 int value=actual<0?-1:(int)(actual+.5f);
 int option=choice!=CONTINUOUS && value>=0?choice_index(choice,actual):-1;
 if(!full && value==last_value && option==last_option)return;
 last_value=value;last_option=option;
 int x=full?82:0,y=full?17:0;
 if(!full)cv_begin(68,23,GRID_BG);
 const char *label=actual<0?"Idle":choice_label_at(&syn.g,syn.sel,syn.field,actual);
 if(!label)label=property_units(node->kind,syn.field,actual);
 if(label)cv_text(x,y+3,&FONT_XS,label,actual<0?GRID_MUTED:GRID_MINT);
 else {cv_text(x,y+4,&FONT_XS,"LIVE",GRID_MUTED);grid_fig(x+32,y+2,value,&FONT_B,GRID_MINT);}
 if(!full){cv_blit(82,189);cv_begin(226,7,GRID_BG);}
 x=full?7:0;y=full?41:0;
 uint16_t track=RGB(52,66,63);
 int stored;
 if(choice==CONTINUOUS){
  cv_rect(x,y+2,226,3,track);
  int width=bound((int)(actual*2.26f+.5f),0,226);
  if(width)cv_rect(x,y+2,width,3,GRID_MINT);
  stored=(p.v*225+50)/100;
 }else{
  int count=choice_count(choice);
  for(int i=0;i<count;i++){
   int start=i*226/count;
   cv_rect(x+start,y+2,(i+1)*226/count-start-2,3,i==option?GRID_MINT:track);
  }
  stored=(2*choice_index(choice,p.v)+1)*226/(2*count);
 }
 cv_rect(x+bound(stored,0,224),y,2,7,RGB(247,180,95));
 if(!full)cv_blit(7,213);
}
static void grid_icon(int x,int y,int k,uint16_t ink){
 if(k==ADD||k==GAIN){aa_line(x,y+5,x+10,y+5,ink);aa_line(x+5,y,x+5,y+10,ink);}
 else if(k==MUL){aa_line(x,y,x+10,y+10,ink);aa_line(x,y+10,x+10,y,ink);}
 else if(k==ENV||k==FILTER){aa_line(x,y+10,x+3,y,ink);aa_line(x+3,y,x+6,y+5,ink);aa_line(x+6,y+5,x+9,y+5,ink);aa_line(x+9,y+5,x+12,y+10,ink);}
 else {for(int j=0;j<12;j++){static const int h[]={5,3,1,0,1,3,5,7,9,10,9,7,5};aa_line(x+j,y+h[j],x+j+1,y+h[j+1],ink);}}
}
static uint16_t grid_rim(int id,uint32_t now){
 int group=grid_group(syn.g.n[id].kind);
 unsigned age=now-motion.pulse;
 unsigned fade=age<180?(180-age)*256/180:0;
 if(syn.edit&&id==motion.focus)return lcd_mix(GRID_MINT,RGB(219,255,244),fade);
 if(syn.edit&&id==motion.previous)return lcd_mix(grid_edge[group],GRID_MINT,fade/2);
 return grid_edge[group];
}
static void ruler_strip(int x,int y,uint32_t now){
 const Node *node=&syn.g.n[syn.sel];
 ParameterChoice choice=parameter_choice(node->kind,syn.field);
 int count=choice_count(choice);
 if(count){
  int selected=choice_index(choice,node->p[syn.field].v);
  for(int i=0;i<count;i++){
   int start=226*i/count,end=226*(i+1)/count;
   cv_rect(x+start,y,end-start-2,3,i==selected?GRID_MINT:RGB(52,66,63));
  }
  return;
 }
 cv_rect(x,y,226,3,RGB(52,66,63));
 float pos=slide_at(&motion.ruler,now);int w=bound((int)pos,0,226);
 cv_rect(x,y,w,3,GRID_MINT);
 if(w<226){unsigned a=(unsigned)((pos-w)*256);for(int i=0;i<3;i++)aa_pixel(x+w,y+i,GRID_MINT,a);}
}
#include "card_motion.h"
/* Keep the tabs in the same order as layer_switch: MIX, then L1..L4. */
static void layer_header(int layer,int count){
 static const char *const names[]={"MIX","L1","L2","L3","L4"};
 int held=(buttons_old&(1u<<B_SEL))!=0;
 if(held)cv_rect(3,4,62,19,RGB(37,63,56));
 cv_text(6,6,&FONT_XS,held?"< SELECT >":"SEL+SELECT",held?GRID_MINT:GRID_MUTED);
 for(int slot=0;slot<=count;slot++){
  int x=68+24*slot,selected=slot==layer+1;
  cv_rect(x,3,22,20,selected?GRID_MINT:RGB(36,48,45));
  cv_text(x+(slot?5:2),6,&FONT_XS,names[slot],selected?GRID_BG:C_WHITE);
 }
 cv_text(190,6,&FONT_XS,syn.fb.mode==2?"LIVE":syn.fb.mode?"METER":"OFF",GRID_MUTED);
 grid_fig(221,6,mem.current+1,&FONT_XS,C_WHITE);
}
static void grid_render(int full){
 uint32_t now=plat_ms();unsigned redraw=motion.pending;motion.last=now;
 int sel=syn.sel,root=visible_root(),layer=layer_index_for(&syn.g,sel);const Grid a=grid_measure_from(&syn.g,root);
 int cols=bound(a.cols,1,3),cw=228/cols,rh=32;
 grid_follow(&grid_left,a.col[sel],a.span[sel],cols,a.cols);
 grid_follow(&grid_top,a.row[sel],1,4,a.rows);
 static int last_view=-1;int cold=!motion.ready||last_view!=root;last_view=root;
 int newfocus=cold||motion.focus!=sel||motion.edit!=syn.edit;
 if(newfocus){motion.previous=motion.edit?motion.focus:-1;motion.pulse=now;motion.focus=sel;motion.edit=syn.edit;}
 slide_to(&motion.x,grid_left*cw,now,cold?0:180);
 slide_to(&motion.y,grid_top*rh-(4-bound(a.rows,1,4))*rh/2,now,cold?0:180);
 slide_to(&motion.ruler,syn.g.n[sel].p[syn.field].v*2.26f,now,(cold||newfocus||motion.field!=syn.field)?0:155);
 motion.field=syn.field;motion.ready=1;
 motion.xpx=near_px(slide_at(&motion.x,now));motion.ypx=near_px(slide_at(&motion.y,now));
 int x0=6-motion.xpx,y0=7-motion.ypx;
 motion.pending=((slide_busy(&motion.x,now)||slide_busy(&motion.y,now)||(syn.edit&&now-motion.pulse<180))?1:0)|
  (syn.edit&&slide_busy(&motion.ruler,now)?2:0);
 if(card_update(&a,cw,now,!cold && syn.edit))motion.pending|=1;
 if(full){
 cv_begin(240,28,GRID_BG);
 const Node *patch=&syn.g.n[syn.g.root];
 if(syn.edit && patch->kind==LAYERS)layer_header(layer,patch->count);
 else{
  int brand_y=(27-SMALL_H)/2;
  cv_rect(7,brand_y,3,SMALL_H,GRID_MINT);brand_mask(15,brand_y,SMALL_W,SMALL_H,brand_small,C_WHITE);
  if(patch->kind==LAYERS){
   if(layer<0)cv_text(136,6,&FONT_XS,"MIX",GRID_MINT);
   else{cv_text(136,6,&FONT_XS,"L",GRID_MINT);grid_fig(143,6,layer+1,&FONT_XS,GRID_MINT);}
  }else cv_text(136,6,&FONT_XS,syn.edit?"EDIT":"PLAY",GRID_MINT);
  cv_text(165,6,&FONT_XS,syn.fb.mode==2?"LIVE":syn.fb.mode?"METER":"OFF",syn.fb.mode?GRID_MINT:GRID_MUTED);
  grid_fig(210,5,mem.current+1,&FONT_B,C_WHITE);
 }
 cv_rect(0,27,240,1,RGB(48,64,61));cv_blit(0,0);}
 if(full||(redraw&1)){
 memset(meter_pos,0,sizeof meter_pos);
 memset(badge,0,sizeof badge);
 cv_begin(240,144,GRID_BG);
 for(int y=6;y<141;y+=8)for(int x=5;x<239;x+=8)cv_pset(x,y,RGB(38,51,49));
 /* A removed card leaves a shrinking outline, never an interactive node. */
 for(int i=0;i<16;i++)if(!card[i].live && card[i].kind){
  CardMotion*c=card+i;int x=x0+card_px(&c->x,now),y=y0+card_px(&c->y,now),w=card_px(&c->w,now);
  if(w>1){uint16_t ink=grid_edge[grid_group(c->kind)];cv_rect(x,y,w,1,ink);cv_rect(x,y+30,w,1,ink);cv_rect(x,y,1,30,ink);cv_rect(x+w-1,y,1,30,ink);}
 }
 for(int j=0;j<a.count;j++){
  int id=a.order[j],k=syn.g.n[id].kind,group=grid_group(k);
  CardMotion*c=card+id;int x=x0+card_px(&c->x,now),y=y0+card_px(&c->y,now),w=card_px(&c->w,now);
  if(w<5)continue;
  if(y+rh<=0||y>=144||x+w<=0||x>=240)continue;
  int active=syn.edit&&sel==id;uint16_t edge=grid_rim(id,now);
  cv_rect(x,y,w,rh,edge);int t=active?2:1;cv_rect(x+t,y+t,w-2*t,rh-2*t,grid_fill[group]);
  int l=bound(x,4,236),r=bound(x+w,4,236);
  /* Narrow cards travel with the viewport. Keep wide parent labels visible. */
  int left=(w>228?l:x)+7;if(w>=25)grid_icon(left,y+11,k,edge);
  if(w>=63)cv_text(left+18,y+7,&FONT_B,kinds[k],C_WHITE);
  const Node *block=&syn.g.n[id];
  int mapped=block->p[0].lane||block->p[1].lane||block->p[2].lane||block->p[3].lane;
  int badge_w=0;
  int value_room=r-6-(left+18+text_w(&FONT_B,kinds[k])+4);
  if(mapped && value_room>=24 && y+8>=0 && y+23<=144){
   int field=0;while(field<3 && !block->p[field].lane)field++;
   if(sel==id && block->p[syn.field].lane)field=syn.field;
   badge_w=value_room>=94?94:value_room>=49?49:24;
   badge[id].width=badge_w;badge[id].field=field;badge[id].x=r-badge_w-6;
   badge[id].y=28+y+8;badge[id].last=-2;
  }
  if(mapped&&w>=120){
   int line=0;for(int f=0;f<4;f++){int lane=block->p[f].lane;if(!lane)continue;
    int x=left+55+(line/2)*82,yy=y+1+(line%2)*14;line++;
    if(badge_w && f==badge[id].field){
     const char *source=lane>=9?kinds[syn.g.n[lane-9].kind]:map_names[lane];
     int links=0;for(int h=0;h<4;h++)links+=block->p[h].lane!=0;
     if(links==1)yy=y+8;
     if(x+48<=r-badge_w-6){cv_text(x,yy,&FONT_XS,"<",GRID_MUTED);cv_text(x+9,yy,&FONT_XS,source,C_WHITE);}
    }else if(x+75<=r-badge_w-6){cv_text(x,yy,&FONT_XS,fields[k][f],GRID_MINT);cv_text(x+34,yy,&FONT_XS,"<",GRID_MUTED);cv_text(x+43,yy,&FONT_XS,(lane>=9?kinds[syn.g.n[lane-9].kind]:map_names[lane]),C_WHITE);}
   }
  }else if(mapped && !badge_w)cv_text(r-13,y+2,&FONT_XS,"*",GRID_MINT);
  else if(!mapped && r-l>=102)grid_fig(r-20,y+8,id,&FONT_XS,edge);
  if(syn.fb.mode && left>=0 && left+48<=240 && r-l>=30 && y+25>=0 && y+27<=144){
    int width=bound(r-l-14,1,48);
    meter_pos[id].x=left;meter_pos[id].y=28+y+25;meter_pos[id].w=width;
    cv_rect(left,y+25,width,2,RGB(18,27,26));
    cv_rect(left,y+25,width*live_view.meter[id]/30,2,RGB(247,180,95));
  }
  if(syn.mark==id)cv_rect(r-6,y+4,3,5,GRID_MINT);
 }
 /* A parent's top studs fit into its children's bottom recesses. Cut the lip
    with the child's own rim before filling the stud with the parent colour. */
 for(int j=0;j<a.count;j++){
  int id=a.order[j],y=y0+card_px(&card[id].y,now),k=syn.g.n[id].kind;
  if(y<1||y>=140)continue;
  for(int b=0;b<syn.g.n[id].count;b++){
   int ch=syn.g.n[id].in[b];CardMotion*c=card+ch,*p=card+id;
   int cx=x0+card_px(&p->x,now)+(2*(a.col[ch]-a.col[id])+a.span[ch])*(card_px(&p->w,now)+2)/(2*a.span[id])-1;
   int sx=x0+card_px(&c->x,now)+card_px(&c->w,now)/2,sy=y0+card_px(&c->y,now)+rh;
   unsigned age=now-c->joined;
   uint16_t link=lcd_mix(grid_rim(id,now),GRID_MINT,age<280?(280-age)*256/280:0);
   if(sx!=cx||sy!=y){int lift=bound((sx>cx?sx-cx:cx-sx)/6,0,10);aa_line(sx,sy-2,cx,y-4-lift,link);aa_line(cx,y-4-lift,cx,y,link);}
   if(cx<4||cx>236)continue;
   uint16_t edge=link;
   uint16_t rim=grid_rim(ch,now);
   cv_rect(cx-9,y-6,18,6,rim);cv_rect(cx-8,y-5,16,5,GRID_BG);
   cv_rect(cx-6,y-4,12,5,edge);cv_rect(cx-5,y-3,10,5,grid_fill[grid_group(k)]);
  }
 }
 int end=y0+card_px(&card[root].y,now)+rh,cx=x0+card_px(&card[root].x,now)+card_px(&card[root].w,now)/2;
 if(end>0&&end<142&&cx>2&&cx<238){cv_line(cx-3,end,cx,end+3,GRID_MUTED);cv_line(cx,end+3,cx+3,end,GRID_MUTED);}
 if(a.cols>cols){cv_rect(6,141,228,2,RGB(45,58,55));cv_rect(6+228*motion.xpx/(cw*a.cols),141,228*cols/a.cols,2,GRID_MINT);}
 if(a.rows>4){cv_rect(237,6,2,128,RGB(45,58,55));cv_rect(237,6+128*bound(motion.ypx,0,rh*a.rows)/(rh*a.rows),2,128*4/a.rows,GRID_MINT);}
 grid_values(1);cv_blit(0,28);}
 if(audio_stats.open && !help.map)return;
 if(!full){if(!syn.g.n[sel].p[syn.field].lane&&!(buttons_old&(1u<<B_SEL))&&!map_open&&!help.map&&(redraw&2)&&syn.edit&&fields[syn.g.n[sel].kind][syn.field][0]){cv_begin(226,3,GRID_BG);ruler_strip(0,0,now);cv_blit(7,215);}return;}
 cv_begin(240,68,GRID_BG);cv_rect(0,0,240,1,RGB(62,78,74));
 if(syn.edit && help.map){
  static const uint8_t xpos[12]={0,16,33,49,66,82,99,132,148,165,181,198};
  static const uint8_t upper[12]={0,1,0,1,0,1,0,0,1,0,1,0};
  static const char*const caps[]={"Ins","In","Swap","Mark","Move","Del","Store","Load","Left","Right","Map","Undo"};
  cv_text(6,1,&FONT_XS,"EDIT MAP",GRID_MINT);
  cv_text(63,1,&FONT_XS,"Hold a key to preview",GRID_MUTED);
  for(int k=0;k<12;k++){
    int x=5+xpos[k],y=upper[k]?17:34,active=k==help.preview;
    cv_rect(x,y,31,16,active?GRID_MINT:upper[k]?RGB(46,67,63):RGB(73,88,83));
    cv_text(x+2,y,&FONT_XS,caps[k],active?GRID_BG:C_WHITE);
  }
  cv_text(6,51,&FONT_XS,help.preview<0?"Release EDIT to return":edit_desc[help.preview],C_WHITE);
 }else if(syn.edit && map_open){
  Node *owner=&syn.g.n[sel];
  cv_text(7,3,&FONT_XS,kinds[owner->kind],GRID_MUTED);
  cv_text(65,3,&FONT_XS,fields[owner->kind][syn.field],GRID_MINT);
  cv_text(7,19,&FONT_M,map_names[map_choice],C_WHITE);
  int layer_number=layer_index_for(&syn.g,sel);
  if(!map_choice && layer_number>0)cv_text(145,22,&FONT_XS,"< Layer Above",GRID_MINT);
  if(map_choice==MAP_LAYER_ABOVE && layer_number>0){
   cv_text(143,22,&FONT_XS,"Edit L",GRID_MINT);
   grid_fig(171,22,layer_number,&FONT_XS,GRID_MINT);
  }
  cv_text(7,49,&FONT_XS,"SELECT choose   MAP apply   EDIT cancel",GRID_MINT);
 }else if(syn.edit && (buttons_old&(1u<<B_SEL))){
  Node *block=&syn.g.n[sel];int owner,field;
  int inside=driver_scope(&syn.g,sel,&owner,&field)>=0;
  cv_rect(0,0,240,18,GRID_MINT);
  cv_text(6,2,&FONT_XS,"SEL HELD",GRID_BG);
  cv_text(74,2,&FONT_XS,kinds[block->kind],GRID_BG);
  cv_text(131,2,&FONT_XS,fields[block->kind][syn.field],GRID_BG);
  cv_text(7,18,&FONT_B,syn.field<param_count(block)?"MAP   Choose source":"No parameter selected",C_WHITE);
  if(syn.field<param_count(block)){
   Param range=block->p[syn.field];
   cv_text(7,36,&FONT_XS,"K3 From",GRID_MUTED);grid_fig(55,36,range.lo,&FONT_XS,C_WHITE);
   cv_text(107,36,&FONT_XS,"K4 To",GRID_MUTED);grid_fig(148,36,range.hi,&FONT_XS,C_WHITE);
  }
  cv_text(7,52,&FONT_XS,inside?"PLAY  Back to owner":"SELECT  Layers    SEQ  Add layer",GRID_MINT);
 }else if(syn.edit){
  Node*n=syn.g.n+sel;Param p=n->p[syn.field];
  cv_text(7,3,&FONT_XS,(const char*[]){"CRT","MOD","CMB"}[grid_group(syn.choice)],GRID_MUTED);
  cv_text(33,3,&FONT_XS,kinds[syn.choice],GRID_MINT);
  cv_text(85,3,&FONT_XS,"M",GRID_MUTED);grid_fig(96,3,p.lane,&FONT_XS,GRID_MUTED);
  grid_fig(119,3,p.lo,&FONT_XS,GRID_MUTED);cv_text(142,3,&FONT_XS,">",GRID_MUTED);grid_fig(154,3,p.hi,&FONT_XS,GRID_MUTED);
  cv_text(186,3,&FONT_XS,"IN",GRID_MUTED);grid_fig(207,3,syn.slot,&FONT_XS,GRID_MUTED);
  int owner=-1,of=0;int scope=driver_scope(&syn.g,sel,&owner,&of);
  if(scope>=0){cv_rect(0,1,240,16,GRID_BG);cv_text(6,2,&FONT_XS,kinds[syn.g.n[owner].kind],GRID_MUTED);
   cv_text(44,2,&FONT_XS,fields[syn.g.n[owner].kind][of],GRID_MINT);cv_text(100,2,&FONT_XS,p.lane>=9?"MAP open / hold: source":"MAP back / hold: source",C_WHITE);}
  else if(p.lane>=9){
   cv_rect(0,1,240,16,GRID_BG);
   cv_text(6,2,&FONT_XS,"Tap MAP open   Hold: source",GRID_MINT);
   grid_fig(163,2,p.lo,&FONT_XS,GRID_MUTED);cv_text(186,2,&FONT_XS,">",GRID_MUTED);
   grid_fig(200,2,p.hi,&FONT_XS,GRID_MUTED);
  }
  if(help.hint&&scope<0&&p.lane<9){cv_rect(0,1,240,16,GRID_BG);cv_text(6,2,&FONT_XS,help.hint,GRID_MINT);}
  if(n->kind==ABOVE&&p.lane<9&&!help.hint&&scope<0){
   int src=layer-1-bound((int)(param_value(&syn,n->p[0])+.5f),0,2);
   cv_rect(0,1,82,16,GRID_BG);cv_text(7,3,&FONT_XS,src<0?"NO SOURCE":"FROM L",GRID_MINT);
   if(src>=0)grid_fig(48,3,src+1,&FONT_XS,GRID_MINT);
  }
  if(scope<0&&p.lane<9&&!help.hint){
   cv_rect(180,1,60,16,GRID_MINT);cv_text(186,2,&FONT_XS,"Hold SEL",GRID_BG);
  }
  int count=param_count(n),has=syn.field<count;
  cv_text(7,17,&FONT_M,has?fields[n->kind][syn.field]:"Signal",C_WHITE);
  if(has&&!p.lane){
   const char *label=choice_label(&syn.g,sel,syn.field);
   if(!label)label=property_units(n->kind,syn.field,p.v);
   if(label)cv_text(82,20,&FONT_XS,label,GRID_MINT);
   else grid_fig(114,19,p.v,&FONT_B,GRID_MINT);
   ruler_strip(7,43,now);
  }
  mapped_readout(1);
  if(syn.fb.mode==2)feedback_scope(151,17);
  cv_text(7,50,&FONT_XS,"K1",GRID_MUTED);
  if(!count)cv_text(32,50,&FONT_XS,"No parameters",GRID_MUTED);
  for(int i=0;i<count;i++){
    int x=29+i*205/count,w=29+(i+1)*205/count-x-2,sel=i==syn.field;
    cv_rect(x,49,w,18,sel?RGB(37,63,56):RGB(24,34,32));
    cv_text(x+3,50,&FONT_XS,fields[n->kind][i],sel?C_WHITE:GRID_MUTED);
    if(n->p[i].lane>=9)cv_rect(x+w-6,51,4,4,GRID_MINT);
    if(sel)cv_rect(x,65,w,2,GRID_MINT);
  }
  if(syn.failed&&!help.hint){cv_rect(77,0,103,17,GRID_BG);cv_text(82,3,&FONT_XS,"EDIT REFUSED",RGB(247,180,95));}
 }else{
  cv_text(7,4,&FONT_B,syn.page==1?effects[mem.effect]:syn.page==2?"Sequence":arp?styles[mem.style]:"FM algorithm",C_WHITE);
  grid_fig(115,4,syn.page==1?mem.fx:syn.page==2?mem.seq+1:syn.algorithm+1,&FONT_B,GRID_MINT);
  cv_text(155,4,&FONT_XS,syn.mono?"MONO":"POLY",GRID_MUTED);
  if(syn.page==2){
   cv_text(7,24,&FONT_XS,"K1 TEMPO",GRID_MUTED);grid_fig(68,22,mem.tempo,&FONT_B,GRID_MINT);
   cv_text(96,24,&FONT_XS,"BPM",GRID_MUTED);cv_text(146,24,&FONT_XS,external_sync?"CLOCK MIDI":"CLOCK INT",C_WHITE);
  }else{
  cv_text(7,25,&FONT_XS,syn.bank?"M5-8":"M1-4",GRID_MUTED);
  for(int j=0;j<4;j++)grid_fig(51+42*j,24,syn.mac[4*syn.bank+j],&FONT_B,C_WHITE);
  }
  cv_text(7,49,&FONT_XS,syn.failed?"SAVE FAILED":recording?"RECORD":playing?"SEQUENCE PLAY":arp?"ARP ON":"EDIT   STACK",GRID_MINT);
  if(syn.fb.mode==2)feedback_scope(151,42);else {cv_text(163,49,&FONT_XS,"BPM",GRID_MUTED);grid_fig(202,49,mem.tempo,&FONT_XS,C_WHITE);}
 }
 cv_blit(0,172);
}
