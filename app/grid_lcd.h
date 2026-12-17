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
#include "master_motion.h"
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
  if(!label && (w>=49 || tune_field(&syn.g.n[id],f)))label=property_units(kind,f,raw);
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
 if(!syn.edit||picker.active||map_open||help.map||audio_stats.open||(buttons_old&(1u<<B_SEL)))return;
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
  /* Zoom a relative pitch range around the base. A few cents of vibrato
     would otherwise occupy less than one pixel on a 96-semitone scale. */
  int tune=tune_field(node,syn.field),base=manual_value(node,syn.field);
  int left=0,span=tune?FULL_CT:100,ends[2];
  for(int i=0;i<2;i++){
   ends[i]=tune?tune_part(node,i+1):endpoint(p,i+1);
   if(relative(p))ends[i]+=base-(tune?CENTER_CT:0);
  }
  if(tune && relative(p)){
   int radius=12;
   for(int i=0;i<2;i++){
    int d=ends[i]-base;if(d<0)d=-d;
    if(d>radius)radius=d;
   }
   left=base-radius;span=radius*2;
  }
  stored=bound(((base-left)*225+span/2)/span,0,224);
  int live=bound((int)((actual-left)*225/span+.5f),0,224);
  if(actual>=0){
   int start=relative(p)?stored:0;
   cv_rect(x+(live<start?live:start),y+2,(live<start?start-live:live-start)+1,3,GRID_MINT);
  }
  for(int i=0;i<2;i++){
   int at=bound(((ends[i]-left)*225+span/2)/span,0,224);
   cv_rect(x+at,y+1,2,5,GRID_MUTED);
  }
  if(actual>=0)cv_rect(x+live,y,2,7,GRID_MINT);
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
 if(k==GLIDE){aa_line(x,y+9,x+3,y+9,ink);aa_line(x+3,y+9,x+9,y+1,ink);aa_line(x+9,y+1,x+12,y+1,ink);}
 else if(k==LAG||k==WAIT){aa_line(x,y+9,x+4,y+9,ink);aa_line(x+4,y+9,x+4,y+1,ink);aa_line(x+4,y+1,x+11,y+1,ink);aa_line(x+8,y+4,x+8,y+9,ink);}
 else if(k==ADD||k==GAIN){aa_line(x,y+5,x+10,y+5,ink);aa_line(x+5,y,x+5,y+10,ink);}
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
 if(practice_free()){cv_text(189,6,&FONT_XS,"GLO exit",GRID_MINT);return;}
 cv_text(190,6,&FONT_XS,syn.fb.mode==2?"LIVE":syn.fb.mode?"METER":"OFF",GRID_MUTED);
 grid_fig(221,6,mem.current+1,&FONT_XS,C_WHITE);
}
/* Recognize factory routing regardless of destination slot or knob positions. */
static void macro_readout(int lane){
 int count=0,id=0,field=0;
 for(int i=0;i<16;i++)if(syn.g.n[i].kind)
  for(int f=0;f<param_count(&syn.g.n[i]);f++)if(source_id(syn.g.n[i].p[f])==lane){
   count++;id=i;field=f;
  }
 const char *name=0;
 if(count && lane<=4)for(unsigned j=0;j<sizeof factory_patches/sizeof factory_patches[0];j++)
  if(!memcmp(&syn.g,factory_patches[j],sizeof syn.g)){name=factory_macros[j][lane-1];break;}
 cv_text(7,4,&FONT_B,"M",GRID_MINT);grid_fig(20,4,lane,&FONT_B,GRID_MINT);
 Node*n=&syn.g.n[id];
 cv_text(37,4,&FONT_B,name?name:count?fields[n->kind][field]:"Unmapped",C_WHITE);
 if(count==1){
  float value=node_value(&syn,n,field);
  const char*label=choice_label_at(&syn.g,id,field,value);
  if(!label)label=property_units(n->kind,field,value);
  if(!label)label=unit_text(value,0,"");
  cv_text(168,5,&FONT_XS,label,GRID_MINT);
 }else if(count)cv_text(168,5,&FONT_XS,unit_text(count,0," targets"),GRID_MINT);
}
static const char *pitch_mode(const Node*n){
 int mode=extended(n)?n->in[3]-TUNE_TAG:1;
 return mode==0?"K2  Continuous":mode==1?"K2  Semitone":"K2  Octave";
}
static void draw_range(const Node*n,int f,int x,int y){
 for(int j=1;j<=2;j++,x+=86){
  cv_text(x,y,&FONT_XS,j==1?"K3":"K4",GRID_MUTED);
  const char*label=tune_field(n,f)?unit_text((tune_part(n,j)-CENTER_CT)*.01f,2," st"):unit_text(endpoint(n->p[f],j),0,"");
  cv_text(x+19,y,&FONT_XS,label,C_WHITE);
 }
}
static void grid_render(int full){
 uint32_t now=plat_ms();unsigned redraw=motion.pending;motion.last=now;
 int sel=syn.sel,root=visible_root(),layer=layer_index_for(&syn.g,sel);const Grid a=grid_measure_from(&syn.g,root);
 int cols=bound(a.cols,1,3),cw=228/cols,rh=32;
 grid_follow(&grid_left,a.col[sel],a.span[sel],cols,a.cols);
 const Node*parent=&syn.g.n[sel];
 int edge=input_edge(&syn);
 int caret=syn.edit&&!picker.active&&!map_open&&!help.map&&(edge>=0||parent->count<cap(parent->kind))&&(syn.mark>=0||free_id(&syn.g)>=0);
 int slot=bound(syn.slot,0,parent->count);
 int seam=slot<parent->count?a.col[parent->in[slot]]:a.col[sel]+a.span[sel];
 int child=edge>=0?parent->in[edge]:-1;
 int center2=edge>=0?2*a.col[child]+a.span[child]:2*seam;
 if(caret && a.span[sel]>cols)
  grid_follow(&grid_left,edge>=0?center2/2:seam-(slot>0),1,cols,a.cols);
 if(caret && parent->count)grid_follow(&grid_top,a.row[sel]-1,2,4,a.rows);
 else grid_follow(&grid_top,a.row[sel],1,4,a.rows);
 static int last_view=-1;int cold=!motion.ready||last_view!=root;last_view=root;
 int newfocus=cold||motion.focus!=sel||motion.edit!=syn.edit;
 if(newfocus){motion.previous=motion.edit?motion.focus:-1;motion.pulse=now;motion.focus=sel;motion.edit=syn.edit;}
 slide_to(&motion.x,grid_left*cw,now,cold?0:180);
 slide_to(&motion.y,grid_top*rh-(4-bound(a.rows,1,4))*rh/2,now,cold?0:180);
 slide_to(&motion.ruler,manual_value(&syn.g.n[sel],syn.field)*226.f/(tune_field(&syn.g.n[sel],syn.field)?FULL_CT:100),now,(cold||newfocus||motion.field!=syn.field)?0:155);
 motion.field=syn.field;motion.ready=1;
 motion.xpx=near_px(slide_at(&motion.x,now));motion.ypx=near_px(slide_at(&motion.y,now));
 int x0=6-motion.xpx,y0=7-motion.ypx;
 motion.pending=((slide_busy(&motion.x,now)||slide_busy(&motion.y,now)||(syn.edit&&now-motion.pulse<180))?1:0)|
  (syn.edit&&slide_busy(&motion.ruler,now)?2:0);
 if(card_update(&a,cw,now,!cold && syn.edit))motion.pending|=1;
 static Slide cursor;
 static int shown;
 if(caret){
  /* Position within the moving parent, using leaf spans rather than input count. */
  float at=parent->count?(.5f*center2-a.col[sel])/a.span[sel]:.5f;
  slide_to(&cursor,at,now,shown&&!newfocus?135:0);
  if(slide_busy(&cursor,now))motion.pending|=1;
 }
 shown=caret;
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
 cv_rect(0,27,240,1,RGB(48,64,61));brand_grid_blit(0);}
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
   int line=0;for(int f=0;f<4;f++){int lane=source_id(block->p[f]);if(!lane)continue;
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
 if(caret){
  CardMotion*p=card+sel;
  int w=card_px(&p->w,now),y=y0+card_px(&p->y,now);
  int x=x0+card_px(&p->x,now)+near_px(slide_at(&cursor,now)*(w+2))-1;
  if(x>=4&&x<=235&&y>=6&&y<140&&w>=12){
   x=bound(x,6,233);
   /* Shallow open chevron points upstream and rests on the seam. */
   uint16_t ink=RGB(255,184,64);
   for(int j=-5;j<=5;j++){
    int dy=(j<0?-j:j)-2;
    cv_rect(x+j,y+dy-1,1,3,GRID_BG);
    cv_pset(x+j,y+dy,ink);
   }
  }
 }
 int end=y0+card_px(&card[root].y,now)+rh,cx=x0+card_px(&card[root].x,now)+card_px(&card[root].w,now)/2;
 if(end>0&&end<142&&cx>2&&cx<238){cv_line(cx-3,end,cx,end+3,GRID_MUTED);cv_line(cx,end+3,cx+3,end,GRID_MUTED);}
 if(a.cols>cols){cv_rect(6,141,228,2,RGB(45,58,55));cv_rect(6+228*motion.xpx/(cw*a.cols),141,228*cols/a.cols,2,GRID_MINT);}
 if(a.rows>4){cv_rect(237,6,2,128,RGB(45,58,55));cv_rect(237,6+128*bound(motion.ypx,0,rh*a.rows)/(rh*a.rows),2,128*4/a.rows,GRID_MINT);}
 grid_values(1);brand_grid_blit(28);}
 if(audio_stats.open && !help.map)return;
 if(!full){if(!picker.active&&!syn.g.n[sel].p[syn.field].lane&&!(buttons_old&(1u<<B_SEL))&&!map_open&&!help.map&&(redraw&2)&&syn.edit&&fields[syn.g.n[sel].kind][syn.field][0]){cv_begin(226,3,GRID_BG);ruler_strip(0,0,now);cv_blit(7,215);}return;}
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
 }else if(syn.edit && picker.active){
  int i=picker.index,cat=pick_category(i);
  const char*group[]={"Sound","Control","Dynamics","Tone","Modulation","Space","Timing","Routing"};
  const char*names[]={"Create","Modify","Combine"};
  cv_text(5,2,&FONT_XS,"ALGO",GRID_MUTED);
  for(int j=0;j<3;j++){
   int x=40+j*66;
   if(cat==j)cv_rect(x,2,62,15,grid_edge[j]);
   cv_text(x+7,2,&FONT_XS,names[j],cat==j?GRID_BG:GRID_MUTED);
  }
  cv_text(6,19,&FONT_XS,"K1",GRID_MUTED);
  cv_text(26,19,&FONT_XS,group[pick_group(i)],C_WHITE);
  cv_text(121,19,&FONT_XS,"SELECT   Block",GRID_MUTED);
  cv_text(6,34,&FONT_XS,kinds[pick_order[pick_next(i,-1)]],GRID_MUTED);
  cv_text(82,32,&FONT_B,kinds[syn.choice],GRID_MINT);
  cv_text(170,34,&FONT_XS,kinds[pick_order[pick_next(i,1)]],GRID_MUTED);
  cv_text(6,51,&FONT_XS,((const char*[]){"Insert","Input","Exchange"})[picker.op],GRID_MINT);
  cv_text(64,51,&FONT_XS,"Apply",C_WHITE);
  cv_text(142,51,&FONT_XS,"EDIT  Cancel",C_WHITE);
 }else if(syn.edit && map_open){
  Node *owner=&map_draft;
  int f=syn.field;
  cv_text(5,1,&FONT_XS,"SELECT",GRID_MUTED);
  cv_text(49,0,&FONT_B,map_names[map_choice],C_WHITE);
  cv_text(148,1,&FONT_XS,"MAP apply",GRID_MINT);
  cv_text(7,17,&FONT_XS,relative(owner->p[f])?"K1  Relative":"K1  Absolute",GRID_MINT);
  if(tune_field(owner,f))cv_text(112,17,&FONT_XS,pitch_mode(owner),C_WHITE);
  else cv_text(112,17,&FONT_XS,fields[owner->kind][f],C_WHITE);
  draw_range(owner,f,7,33);
  cv_text(7,50,&FONT_XS,!map_choice&&layer>0?"Left  Layer Above     EDIT cancel":tune_field(owner,f)?"SEL fine range     EDIT cancel":"SELECT source     EDIT cancel",GRID_MUTED);
 }else if(syn.edit && (buttons_old&(1u<<B_SEL))){
  Node *block=&syn.g.n[sel];int owner,field;
  int inside=driver_scope(&syn.g,sel,&owner,&field)>=0;
  cv_rect(0,0,240,18,GRID_MINT);
  cv_text(6,2,&FONT_XS,"SEL HELD",GRID_BG);
  cv_text(74,2,&FONT_XS,kinds[block->kind],GRID_BG);
  cv_text(131,2,&FONT_XS,fields[block->kind][syn.field],GRID_BG);
  if(tune_field(block,syn.field)){
   cv_text(7,19,&FONT_XS,"K2  Fine",GRID_MUTED);
   cv_text(60,19,&FONT_B,property_units(OSC,0,tune_part(block,0)),C_WHITE);
   cv_text(146,19,&FONT_XS,"1 cent / tick",GRID_MINT);
  }else cv_text(7,18,&FONT_B,syn.field<param_count(block)?"MAP   Choose source":"No parameter selected",C_WHITE);
  if(block->p[syn.field].lane)draw_range(block,syn.field,7,36);
  cv_text(7,52,&FONT_XS,inside?"PLAY  Back to owner":block->p[syn.field].lane?"Hold MAP source    SELECT layers":"SELECT  Layers    SEQ  Add layer",GRID_MINT);
 }else if(syn.edit){
  Node*n=syn.g.n+sel;Param p=n->p[syn.field];
  int owner=-1,of=0;int scope=driver_scope(&syn.g,sel,&owner,&of);
  if(p.lane){
   cv_text(6,2,&FONT_XS,relative(p)?"REL":"ABS",GRID_MINT);
   if(source_id(p)>=9)cv_text(31,2,&FONT_XS,"MAP >",C_WHITE);
   else {cv_text(31,2,&FONT_XS,"M",C_WHITE);grid_fig(42,2,source_id(p),&FONT_XS,C_WHITE);}
   draw_range(n,syn.field,66,2);
  }else if(help.hint)cv_text(6,2,&FONT_XS,help.hint,GRID_MINT);
  else if(scope>=0){
   cv_text(6,2,&FONT_XS,fields[syn.g.n[owner].kind][of],GRID_MINT);
   cv_text(72,2,&FONT_XS,"MAP back / hold source",C_WHITE);
  }else if(n->kind==ABOVE){
   int src=layer-1-bound((int)(param_value(&syn,n->p[0])+.5f),0,2);
   cv_text(7,3,&FONT_XS,src<0?"NO SOURCE":"FROM L",GRID_MINT);
   if(src>=0)grid_fig(48,3,src+1,&FONT_XS,GRID_MINT);
  }else cv_text(7,2,&FONT_XS,tune_field(n,syn.field)?"K2 semitones   SEL + K2 cents":"ALGO input    MAP source    Hold SEL",GRID_MUTED);
  int count=param_count(n),has=syn.field<count;
  cv_text(7,17,&FONT_M,has?fields[n->kind][syn.field]:"Signal",C_WHITE);
  if(has&&!p.lane){
   const char *label=choice_label(&syn.g,sel,syn.field);
   if(!label)label=property_units(n->kind,syn.field,manual_value(n,syn.field));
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
    if(source_id(n->p[i])>=9)cv_rect(x+w-6,51,4,4,GRID_MINT);
    if(sel)cv_rect(x,65,w,2,GRID_MINT);
  }
  if(syn.failed&&!help.hint){cv_rect(77,0,103,17,GRID_BG);cv_text(82,3,&FONT_XS,"EDIT REFUSED",RGB(247,180,95));}
 }else{
  if(macro_focus && !syn.page)macro_readout(macro_focus);
  else{
  cv_text(7,4,&FONT_B,arp?styles[mem.style]:"FM algorithm",C_WHITE);
  grid_fig(115,4,syn.algorithm+1,&FONT_B,GRID_MINT);
  cv_text(155,4,&FONT_XS,syn.mono?"MONO":"POLY",GRID_MUTED);
  }
  cv_text(7,25,&FONT_XS,syn.bank?"M5-8":"M1-4",GRID_MUTED);
  for(int j=0;j<4;j++)grid_fig(51+42*j,24,syn.mac[4*syn.bank+j],&FONT_B,C_WHITE);
  cv_text(7,49,&FONT_XS,syn.failed?"SAVE FAILED":recording?"RECORD":playing?"PLAYING   SEQ > BPM":arp?"ARP ON":"SEL macros   Hold GLO guide",GRID_MINT);
  if(syn.fb.mode==2)feedback_scope(151,42);else {cv_text(163,49,&FONT_XS,"BPM",GRID_MUTED);grid_fig(202,49,mem.tempo,&FONT_XS,C_WHITE);}
 }
 brand_grid_blit(172);
}
