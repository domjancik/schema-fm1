#include "guide_pages.h"
/* The guide owns panel gestures only. Sound, transport and editor state
   stay in place, including any pending block or mapping preview. */
static struct Guide {
 int page,context;
 unsigned opened,index,pending,started,redraw;
} guide;
#include "practice.h"
static int guide_context(void){
 if(picker.active)return G_Picker;
 if(map_open)return G_Range;
 if(!syn.edit){
  if(syn.page==MACRO_PAGE)return G_Perform;
  if(syn.page==1)return G_Fx;
  if(syn.page==2)return recording?(LIVE?G_Real:G_Step):G_Seq;
  if(syn.page==3)return G_Midi;
  return arp?G_Arp:G_Start;
 }
 int owner,field;
 if(driver_scope(&syn.g,syn.sel,&owner,&field)>=0)return G_Driver;
 if(syn.mark>=0)return G_Move;
 Node *n=syn.g.n+syn.sel;
 if(n->p[syn.field].lane)return G_Range;
 switch(n->kind){
 case FILTER:return syn.field==0?G_Envelope:G_Filter;
 case OSC:return syn.field==0?G_Tune:G_Osc;
 case ENV:return G_Adsr;
 case ADD:return G_Add;
 case MUL:return G_Multiply;
 case FM:return G_Fm;
 case MIDI:case MACRO:return G_Control;
 case ABOVE:return G_Above;
 case LAYERS:return G_Layers;
 case LFO:return G_Lfo;
 case WAIT:return G_Wait;
 case GLIDE:return G_Glide;
 case LAG:return G_Lag;
 default:return n->kind>=SATURATE?G_PatchFx:G_Edit;
 }
}
static void guide_jump(int page){
 guide.page=page;guide.index=0;guide.redraw=1;
}
static void guide_turn(int encoder,int delta){
 if(!delta)return;
 if(encoder==EN_K1 || (trial.menu && (encoder==EN_SELECT || encoder==EN_ALGO))){
  if(encoder==EN_ALGO)delta*=4;
  if(trial.menu)trial.course=bound(trial.course+delta,0,COURSE_COUNT-1);
  trial.menu=1;trial.blocked=0;guide.redraw=1;return;
 }
 if(trial.menu)return;
 int p=guide.page;
 if(encoder==EN_SELECT)p=bound(p+delta,0,G_COUNT-1);
 else if(encoder==EN_ALGO){
  int chapter=bound(lessons[p].chapter+delta,0,(int)(sizeof chapters/sizeof *chapters)-1);
  p=0;while(p<G_COUNT-1 && lessons[p].chapter<chapter)p++;
 }else return;
 guide.page=p;guide.redraw=1;
}
static void guide_key(int key){
 if(trial.menu)return;
 static const uint8_t shortcuts[]={G_Insert,G_Add,G_Swap,G_Mark,G_Move,G_Delete,
   G_Store,G_Recall,G_Left,G_Right,G_Map,G_Undo};
 guide_jump(shortcuts[key]);
}
static int guide_buttons(uint32_t b){
 unsigned hit=b&~buttons_old,glo=1u<<B_GLO;
 if(!guide.opened){
  if(!(b&glo))guide.pending=0;
  if((hit&glo) && !(b&(1u<<B_SEL)) && !help.held){
   guide.pending=1;guide.started=plat_ms();
  }
  if(!guide.pending || plat_ms()-guide.started<480)return 0;
  guide.pending=0;guide.opened=1;guide.redraw=1;
  int context=guide_context();
  if(context!=guide.context)guide_jump(context);
  guide.context=context;
  audio_stats.open=0;map_gesture.pending=0;help.hint=0;
 }else if(hit&(glo|(1u<<B_HOME))){
  trial.menu=0;guide.opened=0;guide.index=0;dirty_screen=1;
 }else if(trial.menu){
  if(hit&(1u<<B_SEL)){trial.menu=0;guide.redraw=1;}
  else if(hit&(1u<<B_PLAY))trial_start();
 }else if(hit&(1u<<B_SEL)){
  guide.index=!guide.index;guide.redraw=1;
 }else if(hit){
  static const uint8_t jump[NB]={
   [B_FX]=G_Fx,[B_ENV]=G_Envelope,[B_LFO]=G_Lfo,[B_EDIT]=G_Edit,
   [B_SAVE]=G_Save,[B_ARP]=G_Arp,[B_SEQ]=G_Seq,[B_PLAY]=G_Loop,
   [B_REC]=G_Step,[B_OCTDN]=G_Play,[B_OCTUP]=G_Play};
  for(int i=0;i<NB;i++)if(hit&(1u<<i)){
   guide_jump(i==B_REC && LIVE?G_Real:jump[i]);break;
  }
 }
 buttons_old=b;
 return 1;
}
