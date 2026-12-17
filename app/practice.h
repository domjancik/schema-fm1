/* Practice edits the real graph but keeps a private copy of the player's
   patch and editor position. No trial can write a slot or change transport. */
enum { T_KEY=20,T_KNOB=40,T_NOTE=60,T_DONE,T_LAYER,T_SWITCH };
typedef struct {uint8_t action;int goal;const char *prompt;} Cue;
static const Cue mix_course[]={
 {T_NOTE,0,"Play any right key. Hear the saw."},
 {B_EDIT,0,"Tap EDIT to change the grid"},
 {T_KEY,0,"Tap Insert, the far left key"},
 {T_KNOB+EN_ALGO,ADD,"ALGO right to Combine: Add"},
 {T_KEY,0,"Insert again to keep Add"},
 {T_KEY+1,0,"Tap Input to add a second sound"},
 {T_KEY+1,0,"Input again to keep Osc"},
 {T_KNOB+EN_K2,12,"K2 up to +12 st for an octave"},
 {T_NOTE,0,"Play two pitches with one key"},
 {T_KNOB+EN_SELECT,ADD,"Turn SELECT to highlight Add"},
 {T_KNOB+EN_K1,1,"K1 right to select input B"},
 {T_KNOB+EN_K2,40,"Hold a note. K2 down to B = 40"},
 {T_DONE,0,"Free edit"}
};
static const Cue filter_course[]={
 {T_NOTE,0,"Play a right key. Hear the saw."},
 {B_EDIT,0,"Tap EDIT to shape the sound"},
 {T_KEY,0,"Insert below the oscillator"},
 {T_KNOB,FILTER,"SELECT right to preview Filter"},
 {T_KEY,0,"Insert again to keep Filter"},
 {T_KNOB+EN_K2,24,"Hold a note. K2 down to Cutoff 24"},
 {B_ENV,0,"Tap ENV to choose an envelope"},
 {T_KEY+10,0,"Map opens the Cutoff sources"},
 {T_KEY+10,0,"Map confirms Driver stack"},
 {T_KNOB+EN_K2,45,"K2 up to 203 ms of Attack"},
 {T_KNOB+EN_K1,2,"K1 right to select Sustain"},
 {T_KNOB+EN_K2,20,"K2 down to Sustain 20"},
 {T_KEY+10,0,"Tap Map to return to Cutoff"},
 {T_KNOB+EN_K3,10,"K3 up to 10 for a dark start"},
 {T_KNOB+EN_K4,90,"K4 down to 90 for the peak"},
 {T_NOTE,0,"Hold a note. Watch Cutoff rise."},
 {T_DONE,0,"Free edit"}
};
static const Cue macro_course[]={
 {B_EDIT,0,"Tap EDIT. Filter is selected."},
 {T_KEY+10,0,"Tap Map on Cutoff"},
 {T_KNOB,1,"SELECT right to Macro 1"},
 {T_KEY+10,0,"Map confirms the connection"},
 {T_KNOB+EN_K3,15,"K3 up to 15 for minimum Cutoff"},
 {T_KNOB+EN_K4,80,"K4 down to 80 for maximum Cutoff"},
 {B_HOME,0,"HOME returns to playing"},
 {B_SEL,0,"Tap SEL for full-screen macros"},
 {T_NOTE,0,"Hold a right key to hear Cutoff"},
 {T_KNOB+EN_K1,85,"Hold a note. Turn K1 up to 85"},
 {B_EDIT,0,"EDIT jumps back to Cutoff"},
 {T_DONE,0,"Free edit"}
};
static const Cue layer_course[]={
 {B_EDIT,0,"Tap EDIT to start a layer"},
 {T_LAYER,0,"Hold SEL and tap SEQ for L2"},
 {T_KNOB+EN_K2,12,"K2 up to +12 st on the new Osc"},
 {T_NOTE,0,"Play both layers together"},
 {T_SWITCH,0,"Hold SEL. SELECT right to MIX"},
 {T_KNOB+EN_K1,1,"K1 right to select L2"},
 {T_KNOB+EN_K2,40,"Hold a note. K2 down to L2 = 40"},
 {T_SWITCH,2,"Hold SEL. SELECT left to L2"},
 {T_DONE,0,"Free edit"}
};
#define COURSE(title,c) {title,c,sizeof c/sizeof *c}
static const struct Course {const char*name;const Cue*cues;int count;} courses[]={
 COURSE("Mix two oscillators",mix_course),COURSE("Sweep a filter",filter_course),
 COURSE("Map a macro",macro_course),COURSE("Play two layers",layer_course)
};
#undef COURSE
enum { COURSE_COUNT=sizeof courses/sizeof *courses };
static struct {
 int menu,course,active,step,blocked;
 Graph graph,undo,branch;
 int algorithm,oct,feedback;
 int sel,slot,field,choice,edit,page,bank,mark,failed;
 uint8_t macros[8],last[3];
} trial;
static const Cue *cue(void){return courses[trial.course].cues+trial.step;}
static int practice_free(void){return trial.active && cue()->action==T_DONE;}
static void trial_next(void){
 if(trial.step+1<courses[trial.course].count)trial.step++;
 dirty_screen=1;
}
static void trial_reset_notes(void){
 panic_all(&syn);
 memset(syn.down,0,sizeof syn.down);
 memset(&help,0,sizeof help);help.preview=-1;
 map_gesture.pending=map_open=macro_focus=perf.tap=picker.quick=0;
 dirty_screen=1;
}
static void trial_start(void){
 if(playing || arp || recording || picker.active || map_open || write_pending){
  trial.blocked=1;guide.redraw=1;return;
 }
 trial.graph=syn.g;trial.undo=syn.undo;trial.branch=syn.branch;
 trial.algorithm=syn.algorithm;trial.oct=syn.oct;trial.feedback=syn.fb.mode;
 memset(&syn.undo,0,sizeof syn.undo);
 trial.sel=syn.sel;trial.field=syn.field;trial.slot=syn.slot;trial.choice=syn.choice;
 trial.page=syn.page;trial.bank=syn.bank;trial.edit=syn.edit;trial.mark=syn.mark;trial.failed=syn.failed;
 memcpy(trial.macros,syn.mac,8);memcpy(trial.last,picker.last,3);
 memset(picker.last,0,3);trial_reset_notes();
 syn.g=(Graph){0};syn.g.n[0]=make_node(OSC);
 syn.g.n[0].p[1].v=33;syn.g.n[0].p[3].v=52;
 syn.sel=syn.field=syn.slot=syn.page=syn.bank=syn.edit=syn.failed=0;
 syn.choice=LFO;syn.mark=-1;syn.mac[0]=30;
 if(trial.course==2)syn.sel=wrap(&syn.g,0,FILTER);
 trial.active=1;trial.step=trial.menu=guide.opened=0;
}
static void trial_exit(void){
 pick_finish(0);trial_reset_notes();
 syn.g=trial.graph;syn.undo=trial.undo;syn.branch=trial.branch;
 syn.algorithm=trial.algorithm;syn.oct=trial.oct;
 memset(&syn.fb,0,sizeof syn.fb);syn.fb.mode=trial.feedback;
 syn.sel=trial.sel;syn.field=trial.field;syn.slot=trial.slot;syn.choice=trial.choice;
 syn.page=trial.page;syn.bank=trial.bank;syn.edit=trial.edit;syn.mark=trial.mark;syn.failed=trial.failed;
 memcpy(syn.mac,trial.macros,8);memcpy(picker.last,trial.last,3);
 trial.active=0;
}
static void trial_button(uint32_t b){
 unsigned hit=b&~buttons_old;
 buttons_old=b;
 if(hit&(1u<<B_GLO)){trial_exit();return;}
 int a=cue()->action;
 if(a==T_LAYER){
  if((b&(1u<<B_SEL)) && (hit&(1u<<B_SEQ)) && layer_change(0))trial_next();
  return;
 }
 if(a>=NB || !(hit&(1u<<a)))return;
 if(a==B_EDIT){
  if(syn.page==MACRO_PAGE)perf_edit();
  panel_mode(1);syn.page=0;
 }else if(a==B_HOME){panel_mode(0);syn.page=0;}
 else if(a==B_SEL){syn.page=MACRO_PAGE;perf_first();}
 else if(a==B_ENV)syn.choice=ENV;
 else grid_navigate(1u<<a);
 trial_next();
}
static void trial_key(int k,int v){
 int a=cue()->action;
 if(k>=12){
  key(&syn,k,v);
  if(v && a==T_NOTE)trial_next();
 }else if(v && a==T_KEY+k){
  if(k==10)map_press(0);
  else if(picker.active)pick_finish(1);
  else pick_start(k);
  trial_next();
 }
}
/* Goals use panel units. Tune advances by semitones. The attack cue
   shows the duration corresponding to its normalized setting. */
static int practice_value(int e){
 const Node*n=&syn.g.n[syn.sel];
 Param p=n->p[syn.field];
 if(e==EN_K1)return syn.mac[4*syn.bank];
 if(e==EN_K3 || e==EN_K4)return endpoint(p,e==EN_K3?1:2);
 if(tune_field(n,syn.field))return (tune_part(n,0)-CENTER_CT)/100;
 return p.v;
}
static void trial_turn(int e,int delta){
 if(!delta)return;
 int a=cue()->action,goal=cue()->goal;
 if(a==T_SWITCH){
  if(e==EN_SELECT && (buttons_old&(1u<<B_SEL))){
   layer_switch(delta>0?1:-1);dirty_screen=1;
   if(layer_index_for(&syn.g,syn.sel)+1==goal)trial_next();
  }
  return;
 }
 if(a!=T_KNOB+e)return;
 if(picker.active || map_open || (e==EN_K1 && syn.edit) || e==EN_SELECT){
  /* Do not scroll past the lesson's destination on a fast turn. */
  int dir=delta>0?1:-1;
  for(int i=0;i<32 && delta;i++,delta-=dir){
   panel_turn(e,dir);
   int current=picker.active?syn.choice:map_open?map_choice:
               e==EN_SELECT?syn.g.n[syn.sel].kind:syn.field;
   if(current==goal){
    trial_next();break;
   }
  }
 }else{
  /* A direction alone says nothing about how much the sound changed. */
  int remaining=goal-practice_value(e);
  if(remaining){
   delta=remaining>0?bound(delta,0,remaining):bound(delta,remaining,0);
   if(!delta)return;
   panel_turn(e,delta);
  }
  if(practice_value(e)!=goal)return;
  trial_next();
 }
}
