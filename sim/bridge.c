/* Simulator-only inspection. All input goes through the fm1-base host. */
#include "emu_web.c"
#define EXPORT __attribute__((used, visibility("default")))
EXPORT uint32_t schema_mid_keys(void){return mid_keys;}
EXPORT int schema_picker(void){return picker.active?picker.op:-1;}
EXPORT int schema_map_choice(void){return map_open?map_choice:-1;}
EXPORT const char *schema_option_label(void){return choice_label(&syn.g,syn.sel,syn.field);}
EXPORT const uint16_t *schema_splash_pixels(void){return splash_fb;}
/* The browser supplies a fresh copy of the settled patch beneath each wipe. */
EXPORT int schema_intro(int t){
 if(t>=BRAND_END)return 0;
 if(t<BRAND_JOIN)brand_intro(t);
 else {
  brand_clear=brand_count(t);
  for(int top=0;top<240;top+=120){
   cv_begin(240,120,BRAND_BG);
   memcpy(cv_px,fb+240*top,240*120*sizeof(uint16_t));
   brand_grid_blit(top);
  }
  brand_clear=0;
 }
 return 1;
}
EXPORT const unsigned char *schema_snapshot(void) {
    static unsigned char snap[18 + sizeof(Graph)+2+3*MASTER_SLOTS+5];
    const unsigned char header[] = {syn.edit, syn.sel, syn.choice, syn.field,
        syn.slot, syn.mark+1, syn.failed, active(&syn), mem.current, syn.algorithm,
        syn.bank, syn.page, syn.oct+4, syn.mono, syn.g.root, arp, playing, recording};
    memcpy(snap,header,sizeof header);
    memcpy(snap+sizeof header,&syn.g,sizeof syn.g);
    unsigned char *out=snap+18+sizeof(Graph);
    *out++=master_sel;*out++=chain.count;
    memcpy(out,chain.stage,sizeof chain.stage);
    snap[385]=LIVE;
    snap[386]=guide.opened?guide.page+1:0;
    snap[387]=trial.menu||trial.active?trial.course+1:0;
    snap[388]=trial.active?trial.step+1:0;
    snap[389]=trial.active?cue()->action:0;
    return snap;
}
EXPORT const char *schema_prompt(void){
 return trial.active?cue()->prompt:trial.menu?courses[trial.course].name:0;
}
EXPORT int schema_practice_count(void){return COURSE_COUNT;}
EXPORT int schema_tempo(void){return mem.tempo;}
EXPORT int schema_length(void){return CURRENT_LENGTH;}
EXPORT int schema_routes(void){return packed_routes();}
EXPORT int schema_guide_count(void){return G_COUNT;}
EXPORT int schema_guide_index(void){return guide.index;}
EXPORT const char*schema_guide_overflow(void){
 for(int i=0;i<COURSE_COUNT;i++)if(text_w(&FONT_B,courses[i].name)>190)return courses[i].name;
 for(int i=0;i<COURSE_COUNT;i++)for(int j=0;j<courses[i].count;j++){
  const char*t=courses[i].cues[j].prompt;
  if(text_w(&FONT_XS,t)>212)return t;
 }
 for(int i=0;i<G_COUNT;i++){
  const Lesson*p=lessons+i;
  if(text_w(&FONT_B,p->title)>224)return p->title;
  for(int j=0;j<6;j++)if(text_w(&FONT_XS,p->lines[j])>203)return p->lines[j];
 }
 return 0;
}
EXPORT void schema_stop(void) {
    web_buttons(0);
    web_keys(0);
    app_panic();
    dirty_screen=1;
}

/* Isolated browser demonstration. No flash or saved object is read or written. */
EXPORT void schema_audition_fx(int kind){
 if((trial.active && !practice_free()) || guide.opened)return;
 if(kind<SATURATE || kind>REVERB_FX || !syn.edit || syn.sel!=0 || picker.active)return;
 syn.choice=kind;
 if(syn.g.n[0].kind!=kind)command(&syn,2);
 dirty_screen=1;
}
EXPORT void schema_grid_demo(int wide){
 if(wide>=10){
  trial.course=bound(wide-10,0,COURSE_COUNT-1);
  boot_pending=0;guide.opened=guide.redraw=trial.menu=1;return;
 }
 if(wide==9){
  mode(&syn,1);memset(&syn.g,0,sizeof syn.g);
  Graph*g=&syn.g;g->n[0]=make_node(ENV);
  g->n[0].p[2].v=94;g->n[0].p[3].v=68;
  int filter=attach(g,0,FILTER,0),osc=attach(g,filter,OSC,0);
  g->n[osc].p[1].v=33;
  g->n[filter].p[1].v=45;
  syn.sel=filter;syn.field=syn.slot=syn.bank=0;syn.choice=ENV;
  open_driver();
  Node*env=g->n+syn.sel;
  env->p[0].v=56;env->p[1].v=66;env->p[2].v=24;env->p[3].v=54;
  g->n[filter].p[0].lo=9;g->n[filter].p[0].hi=89;
  leave_driver();dirty_screen=1;return;
 }
 if(wide==8){
  /* Seven real saw branches. M1 spreads matched pairs from unison. */
  mode(&syn,1);memset(&syn.g,0,sizeof syn.g);
  Graph*g=&syn.g;g->n[0]=make_node(ENV);
  int filter=attach(g,0,FILTER,0),mix=attach(g,filter,ADD,0);
  int low=attach(g,mix,ADD,0),high=attach(g,mix,ADD,1);
  static const int cents[]={-37,-19,-8,0,9,20,39};
  for(int i=0;i<7;i++){
   int id=attach(g,i<4?low:high,OSC,i%4);
   Node*n=&g->n[id];n->p[1].v=33;n->p[3].v=i==3?42:26;
   tune_enable(n);
   if(i!=3){
    n->p[0].lane=26;
    tune_write(n,1,CENTER_CT);tune_write(n,2,CENTER_CT+cents[i]);
   }
   if(i==4)syn.sel=id;
  }
  g->n[filter].p[0]=(Param){70,2,24,95};g->n[filter].p[1].v=12;
  g->n[0].p[0]=(Param){5,3,2,66};g->n[0].p[2].v=84;
  g->n[0].p[3]=(Param){22,4,7,72};
  syn.mac[0]=53;syn.mac[1]=79;syn.mac[2]=6;syn.mac[3]=32;
  syn.field=syn.slot=syn.bank=0;syn.choice=LFO;dirty_screen=1;return;
 }
 if(wide==7){
  mode(&syn,1);memset(&syn.g,0,sizeof syn.g);
  Graph*g=&syn.g;g->n[0]=make_node(ENV);
  int sum=attach(g,0,ADD,0),dry=attach(g,sum,OSC,0);
  int glide=attach(g,sum,GLIDE,1),saw=attach(g,glide,OSC,0);
  g->n[dry].p[3].v=42;g->n[saw].p[1].v=33;g->n[saw].p[3].v=56;
  g->n[glide].p[0].v=60;
  syn.sel=glide;syn.choice=GLIDE;syn.field=0;syn.slot=0;dirty_screen=1;return;
 }
 if(wide==6){
  memcpy(slot_at(21),factory_patches[22-FIRST_FACTORY_SLOT],sizeof(Patch));
  recall_patch(21);mode(&syn,1);
  int mix=syn.g.n[syn.g.root].in[1];grid_select(syn.g.n[mix].in[1]);syn.field=3;
  dirty_screen=1;return;
 }
 if(wide==5){
  chain=(MasterChain){3,{{3,22,38},{6,55,67},{5,48,62}}};
  reset_master();master_sel=1;syn.page=1;dirty_screen=1;
  static const uint8_t riff[]={49,0,56,61,49,0,59,56};
  memcpy(CURRENT_STEPS,riff,sizeof riff);CURRENT_LENGTH=sizeof riff;TAKE.count=0;
  Patch *second=slot_at(1);second->g.n[0]=make_node(OSC);second->g.n[0].p[1].v=65;
  return;
 }
 if(wide==4){
  mode(&syn,1);memset(&syn.g,0,sizeof syn.g);
  Graph *graph=&syn.g;graph->n[0]=make_node(DELAY_FX);
  int env=attach(graph,0,ENV,0),osc=attach(graph,env,OSC,0);
  graph->n[osc].p[1].v=33;graph->n[env].p[2].v=25;
  syn.sel=0;syn.choice=DELAY_FX;syn.field=2;syn.slot=1;dirty_screen=1;return;
 }
 if(wide==3){
  mode(&syn,1);memset(&syn.g,0,sizeof syn.g);Graph*g=&syn.g;g->n[0]=make_node(LAYERS);
  int top=attach(g,0,LFO,0),env=attach(g,0,ENV,1),osc=attach(g,env,OSC,0);
  g->n[0].p[0].v=0;g->n[top].p[0].v=18;g->n[osc].p[1].v=67;
  syn.sel=osc;syn.field=3;syn.choice=ABOVE;open_driver();leave_driver();
  g->n[osc].p[3].lo=10;g->n[osc].p[3].hi=95;
  syn.field=2;syn.choice=LFO;open_driver();g->n[syn.sel].p[0].v=36;leave_driver();
  g->n[osc].p[2].lo=15;g->n[osc].p[2].hi=85;syn.field=3;dirty_screen=1;return;
 }
 if(wide==2){
  mode(&syn,1);memset(&syn.g,0,sizeof syn.g);Graph*g=&syn.g;g->n[0]=make_node(LAYERS);
  int lfo=attach(g,0,LFO,0),env=attach(g,0,ENV,1),osc=attach(g,env,OSC,0);
  int tap=5;g->n[tap]=make_node(ABOVE);g->n[osc].p[3]=(Param){75,9+tap,10,95};
  g->n[0].p[0].v=0;g->n[lfo].p[0].v=25;g->n[lfo].p[2].v=50;
  syn.sel=tap;syn.field=syn.slot=0;syn.choice=ABOVE;dirty_screen=1;return;
 }
 mode(&syn,1);syn.sel=0;syn.choice=ADD;command(&syn,0);
 syn.choice=OSC;command(&syn,1);syn.field=3;syn.g.n[syn.sel].p[3].v=76;
 if(wide){int mix=parent_id(&syn.g,syn.sel,&(int){0});attach(&syn.g,mix,OSC,2);attach(&syn.g,mix,FM,3);wrap(&syn.g,mix,FILTER);wrap(&syn.g,mix,GAIN);syn.sel=0;syn.field=0;}
 dirty_screen=1;
}
EXPORT void schema_pick_card(int x,int y){
 if((trial.active && !practice_free()) || guide.opened)return;
 if(!syn.edit && syn.page==1){
  int stage=master_pick(x,y);if(stage>=0){master_sel=stage;dirty_screen=1;}
  return;
 }
 if(picker.active||map_open||!syn.edit || y<28 || y>=172)return;
 Grid g=grid_measure_from(&syn.g,visible_root());uint32_t now=motion.last;
 /* A tap on a visible join targets the base of that branch. */
 const Node*parent=&syn.g.n[syn.sel];
 CardMotion*base=card+syn.sel;
 int seam=35-motion.ypx+card_px(&base->y,now);
 if(y>=seam-6 && y<=seam+3 && syn.mark<0 && free_id(&syn.g)>=0){
  for(int i=0;i<parent->count;i++){
   int child=parent->in[i];
   int cx=5-motion.xpx+card_px(&base->x,now)+(2*(g.col[child]-g.col[syn.sel])+g.span[child])*(card_px(&base->w,now)+2)/(2*g.span[syn.sel]);
   if(x>=cx-9 && x<=cx+9){
    syn.slot=EDGE_BASE+i;picker.quick=0;edit_hint("Insert or Input under branch");return;
   }
  }
 }
 for(int j=g.count-1;j>=0;j--){
 int id=g.order[j];CardMotion*c=card+id;
 int ox=6-motion.xpx+card_px(&c->x,now),oy=35-motion.ypx+card_px(&c->y,now);
 if(x>=ox && x<ox+card_px(&c->w,now) && y>=oy && y<oy+32){
 grid_select(id);dirty_screen=1;return;}
 }
}

/* Offline loopback uses exactly the same request handler as physical USB. */
static uint8_t patch_io[384],patch_reply[384];
EXPORT uint8_t *schema_usb_buf(void){return patch_io;}
EXPORT unsigned schema_usb_call(unsigned n){
 if(n>sizeof patch_io)return 0;
 unsigned len=patch_request(patch_io,n,patch_reply);
 memcpy(patch_io,patch_reply,len);return len;
}

EXPORT int schema_upgrade_patch(void){
 Patch patch;memcpy(&patch,patch_io,sizeof patch);
 if(!upgrade_graph(&patch.g)||!patch_ok(&patch))return 0;
 memcpy(patch_io,&patch,sizeof patch);return 1;
}

EXPORT int schema_orbit_demo(void){
 Patch patch;memcpy(&patch,patch_io,sizeof patch);
 if(!patch_ok(&patch))return 0;
 *slot_at(10)=patch;recall_patch(10);mode(&syn,1);
 for(int id=0;id<16;id++)if(syn.g.n[id].kind==OSC && source_id(syn.g.n[id].p[2])>=9){
  syn.sel=id;syn.field=2;dirty_screen=1;return 1;
 }
 return 0;
}
/* The demo exposes the real three level drivers. Reject a changed topology
   rather than targeting a different parameter after a structural edit. */
EXPORT int schema_ripple(int index,int time){
 if(index<0||index>2||mem.current!=21)return -1;
 Node*layers=&syn.g.n[syn.g.root];
 if(layers->kind!=LAYERS||layers->count!=2)return -1;
 Node*mix=&syn.g.n[layers->in[1]];
 if(mix->kind!=ADD || mix->count!=3)return -1;
 int osc=mix->in[index],driver=driver_id(syn.g.n[osc].p[3]);
 if(syn.g.n[osc].kind!=OSC || driver<0 || syn.g.n[driver].kind!=LAG)return -1;
 Node*tap=syn.g.n+driver;
 Param p=tap->p[0];
 int mapped=p.lane==index+2 && !p.lo && p.hi==100;
 int enabled=!picker.active && !map_open && (mapped||(!p.lane&&syn.edit)) && !tap->p[1].lane && tap->p[1].v<13;
 if(time>=0 && enabled){
  if(syn.edit){grid_select(driver);syn.field=0;}
  if(mapped)syn.mac[index+1]=bound(time,0,100);
  else panel_turn(EN_K2,time-p.v);
  dirty_screen=1;
 }
 float level=resolved_at(&syn,osc,3);
 int ms=(timing_frames(syn.tempo,param_value(&syn,tap->p[0])*.01f,param_value(&syn,tap->p[1])*.01f)*10+220)/441;
 return (mapped?syn.mac[index+1]:p.v) | (ms<<8) | (bound((int)(level+.5f),0,100)<<20)
        | (!enabled?1<<28:0);
}
EXPORT int schema_live_number(void){
 float value=resolved_parameter(&syn);return value<0?-1:(int)(value+.5f);
}
EXPORT const char *schema_live_label(void){
 float value=resolved_parameter(&syn);
 if(value<0)return "Idle";
 const char *label=choice_label_at(&syn.g,syn.sel,syn.field,value);
 return label?label:property_units(syn.g.n[syn.sel].kind,syn.field,value);
}
/* Exercise the audio interrupt independently of the panel and LCD clock. */
EXPORT int schema_seq_mode(void){return LIVE;}
EXPORT int schema_seq_count(void){return TAKE.count;}
EXPORT int schema_seq_head(void){return playhead;}
EXPORT int schema_seq_phase(void){return step_phase;}
EXPORT int schema_seq_note(void){return generated;}
EXPORT void schema_audio_only(unsigned frames){
 int32_t lr[256];
 while(frames){
  unsigned n=frames>128?128:frames;
  app_render(lr,n,4096);
  frames-=n;
 }
}
