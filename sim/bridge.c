/* Simulator-only inspection. All input goes through the fm1-base host. */
#include "emu_web.c"
#define EXPORT __attribute__((used, visibility("default")))
EXPORT int schema_map_choice(void){return map_open?map_choice:-1;}
EXPORT const char *schema_option_label(void){return choice_label(&syn.g,syn.sel,syn.field);}
EXPORT const uint16_t *schema_splash_pixels(void){return splash_fb;}
EXPORT const unsigned char *schema_snapshot(void) {
    static unsigned char snap[18 + sizeof(Graph)+2+3*MASTER_SLOTS];
    const unsigned char header[] = {syn.edit, syn.sel, syn.choice, syn.field,
        syn.slot, syn.mark+1, syn.failed, active(&syn), mem.current, syn.algorithm,
        syn.bank, syn.page, syn.oct+4, syn.mono, syn.g.root, arp, playing, recording};
    memcpy(snap,header,sizeof header);
    memcpy(snap+sizeof header,&syn.g,sizeof syn.g);
    unsigned char *out=snap+18+sizeof(Graph);
    *out++=master_sel;*out++=chain.count;
    memcpy(out,chain.stage,sizeof chain.stage);
    return snap;
}
EXPORT void schema_stop(void) {
    web_buttons(0);
    web_keys(0);
    app_panic();
    dirty_screen=1;
}

/* Isolated browser demonstration. No flash or saved object is read or written. */
EXPORT void schema_grid_demo(int wide){
 if(wide==5){
  chain=(MasterChain){3,{{3,22,38},{6,55,67},{5,48,62}}};
  reset_master();master_sel=1;syn.page=1;dirty_screen=1;
  static const uint8_t riff[]={49,0,56,61,49,0,59,56};
  memcpy(CURRENT_STEPS,riff,sizeof riff);CURRENT_LENGTH=sizeof riff;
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
 if(!syn.edit && syn.page==1){
  int stage=master_pick(x,y);if(stage>=0){master_sel=stage;dirty_screen=1;}
  return;
 }
 if(map_open||!syn.edit || y<28 || y>=172)return;
 Grid g=grid_measure_from(&syn.g,visible_root());uint32_t now=motion.last;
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
 for(int id=0;id<16;id++)if(syn.g.n[id].kind==OSC && syn.g.n[id].p[2].lane>=9){
  syn.sel=id;syn.field=2;dirty_screen=1;return 1;
 }
 return 0;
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
