#include "../core.h"
/* The voice state includes audio rings and control histories. Keep the
   contiguous, zero-initialised bank in the dedicated buffer region. */
static PLAT_POOL Synth syn;
#include "grid.h"
#include "layers.h"
#include "options.h"
typedef struct {
  Graph g;
  uint8_t mac[8], algo;
} Patch;
#include "factory_bank.h"
typedef struct {
  uint32_t magic;
  uint8_t seq, effect, style, lengths[16], patterns[16][16];
  Graph branch;
  uint8_t current, mono, tempo, fx;
  int8_t octave;
} Memory;
_Static_assert(sizeof(Memory) <= PLAT_STORE_MAX,
               "settings must fit one journal sector");
#include "master_types.h"
typedef struct { uint16_t on,off; uint8_t pitch,vel; } TimedNote;
typedef struct { TimedNote notes[32]; uint8_t count; } Take;
static struct {
 Memory legacy;
 MasterChain master;
 uint16_t midi_flags;
 struct { Take slot[16]; uint8_t mode,length; } live;
} settings;
enum { OLD_SETTINGS=sizeof(Memory)+16 };
_Static_assert(__builtin_offsetof(__typeof__(settings),live)==OLD_SETTINGS,"preserve settings prefix");
_Static_assert(sizeof settings<=PLAT_STORE_MAX,"timed patterns must fit one sector");
#define mem settings.legacy
#define chain settings.master
typedef struct {
  uint32_t magic;
  Patch patches[8];
} PatchBank;
_Static_assert(sizeof(PatchBank) <= PLAT_STORE_MAX, "bank size");
static PLAT_POOL PatchBank banks[16];
#define CURRENT_LENGTH mem.lengths[mem.seq]
#define CURRENT_STEPS mem.patterns[mem.seq]
static unsigned ticks, external_time;
static int external_sync;
static unsigned clock_start,clock_count,clock_tempo;
static void measure_clock(unsigned now){
#ifndef PLAT_HOST
 /* Timestamp at the USB/TRS input instead of measuring LCD polling delay. */
 now=plat_midi_in_t24();
#endif
 if(!clock_count){clock_start=now;clock_count=1;return;}
 if(++clock_count==13){
  unsigned span=now-clock_start;
#ifdef PLAT_HOST
  const unsigned unit=1;
#else
  const unsigned unit=1000*PLAT_TICKS_PER_US;
#endif
  if(span>=124*unit && span<=752*unit)clock_tempo=bound((30000*unit+span/2)/span,40,240);
  clock_start=now;clock_count=1;
 }
}
static Patch *slot_at(int i) { return &banks[i / 8].patches[i % 8]; }
static int bank_ok(int id) {
  PatchBank *b = &banks[id];
  if (b->magic != 0x53425000u + (unsigned)id)
    return 0;
  for (int i = 0; i < 8; i++) {
    Patch *p = b->patches + i;
    if (!graph_layout_ok(&p->g) || p->algo > 31)
      return 0;
    for (int j = 0; j < 8; j++)
      if (p->mac[j] > 100)
        return 0;
  }
  return 1;
}
static uint32_t buttons_old, keys_old;
/* A sixteenth lasts 44100 * 15 / BPM samples. Carry the fractional
   remainder through tempo changes, independent of input and LCD work. */
enum { STEP_PERIOD=44100*15 };
static unsigned step_phase;
static volatile int playhead;
static void advance_step(void);
static int playing, recording, arp, step_no, generated, dirty_screen,
    write_pending;
/* UI-only hold gesture. Shortcut presses during the gesture never reach key(). */
static struct {int held,entered,map,preview;uint32_t start,hint_at;const char *hint;} help;
static int macro_focus;static uint32_t macro_at;
static void edit_hint(const char*t){help.hint=t;help.hint_at=plat_ms();dirty_screen=1;}
static const char*const edit_desc[]={"Wrap block with chosen type","Add an input at the selected slot","Replace block type, keep inputs","Mark branch to move","Move marked branch to selected input","Remove block, reconnect single input","Store selected branch","Recall stored branch as an input","Shift branch one input left","Shift branch one input right","Choose macro or driver stack","Restore previous routing edit"};
static const char*const edit_done[]={"Block inserted","Input added","Block type replaced","Marked: select destination, then Move","Branch moved","Block removed","Branch stored","Branch recalled","Branch shifted left","Branch shifted right","Macro assignment changed","Previous routing restored"};
#include "block_picker.h"
#include "voice_cost.h"
static VoiceCostWindow voice_cost;
static struct {uint32_t since,last,base_clips;int open;volatile uint32_t clipped;volatile float peak;} audio_stats;
static uint32_t held_arp;
static unsigned arp_seed=1;
#include "master_fx.h"
static const char *const styles[] = {"Up",      "Down",   "Bounce", "Reverse",
                                     "Outside", "Inside", "Random"};
static void transmit(int n, int v) {
  plat_midi_send((v ? 0x9009u : 0x8008u) | ((uint32_t)n << 16) |
                     ((uint32_t)v << 24),
                 TO_USB | TO_BLE);
}
#include "take.h"
static void stop_step(void) {
  release_take();
  if (generated) {
    note_event(&syn, 80, generated - 1, 0);
    generated = 0;
  }
}
static void send_realtime(unsigned status);
static void transport_off(void) {
  if(playing || arp || capturing())send_realtime(0xfc);
  if(capturing())finish_take();
  stop_step();
  playing = recording = arp = step_no = 0;
  held_arp = 0;
  step_phase=STEP_PERIOD;
  ticks=0;
  playhead=-1;
}
static int map_open,map_choice,unsupported_slot;
static struct {int pending,node,field;uint32_t started;} map_gesture;
enum { MAP_LAYER_ABOVE=10 };
static const char *const map_names[]={"Driver stack","Macro 1","Macro 2","Macro 3","Macro 4","Macro 5","Macro 6","Macro 7","Macro 8","Unmapped","Layer Above"};
/* Layer Above sits immediately to the left of Driver stack. */
static void turn_map_source(int delta){
 int first=syn.g.n[syn.sel].kind==LAYERS?1:0;
 if(layer_index_for(&syn.g,syn.sel)>0)first=-1;
 int position=map_choice==MAP_LAYER_ABOVE?-1:map_choice;
 position=bound(position+delta,first,9);
 map_choice=position<0?MAP_LAYER_ABOVE:position;
}
#include "map_edit.h"
static void map_press(int change_source){
 Node *node=&syn.g.n[syn.sel];
 Param *p=&node->p[syn.field];
 if(!map_open && !change_source){
  if(source_id(*p)>=9){open_driver();return;}
  if(leave_driver())return;
 }
 if(syn.field>=param_count(node)){edit_hint("Select a parameter");return;}
 if(!map_open){
  map_open=1;map_draft=*node;
  map_choice=source_id(*p)<=8?source_id(*p):0;
  if(tune_field(node,syn.field) && !p->lane)tune_enable(&map_draft);
  if(node->kind==LAYERS&&!map_choice)map_choice=1;
  help.hint=0;return;}
 int f=syn.field;
 map_open=0;
 if(map_choice==MAP_LAYER_ABOVE){
  int ok=map_layer_above();if(ok)apply_draft(node,f);syn.failed=!ok;
  edit_hint(ok?"Mapped: editing source layer":"No free block for Layer Above");return;
 }
 if(!map_choice){
  if(source_id(*p)>=9)syn.undo=syn.g;
  if(!open_driver())edit_hint("No space for driver");
  else apply_draft(node,f);
  return;
 }
 int lane=map_choice==9?0:map_choice;
 if(source_id(*p)==lane && !lane)return;
 syn.undo=syn.g;
 if(source_id(*p)>=9){unsigned used=0;if(!walk(&syn.g,driver_id(*p),&used))return;
  for(int i=0;i<16;i++)if(used&(1u<<i))syn.g.n[i]=(Node){0};}
 p->lane=lane;apply_draft(node,f);syn.mark=-1;
}
static void map_key(int down,int sel_held){
 if(!down){
  if(map_gesture.pending){map_gesture.pending=0;map_press(0);}
 }else{
  int owner,field;
  int navigation=source_id(syn.g.n[syn.sel].p[syn.field])>=9 ||
                 driver_scope(&syn.g,syn.sel,&owner,&field)>=0;
  if(map_open || sel_held || !navigation)map_press(sel_held);
  else{
   map_gesture.pending=1;map_gesture.started=plat_ms();
   map_gesture.node=syn.sel;map_gesture.field=syn.field;
  }
 }
 dirty_screen=1;
}
#include "performance.h"
static void recall_patch(int index) {
 pick_finish(0);
 map_gesture.pending=0;
 map_open=0;
 Graph graph=slot_at(index)->g;
 unsupported_slot=!upgrade_graph(&graph);
 if(unsupported_slot){mem.current=index;edit_hint("Legacy patch: unsupported routing");syn.failed=1;return;}
  stop_step();
  panic_all(&syn);
  Patch *p = slot_at(index);
  syn.g = graph;
  memcpy(syn.mac, p->mac, 8);
  syn.algorithm = p->algo;
  syn.sel = syn.g.root;
  syn.field = syn.slot = 0;
  syn.mark = -1;
  memset(&syn.undo, 0, sizeof syn.undo);
  mem.current = index;
  if(syn.page==MACRO_PAGE)perf_first();
}
static int boot_pending;
static int practice_clock_muted;
static void panel_buttons(uint32_t);
#include "midi_routes.h"
static void panel_mode(int);
static void panel_turn(int,int);
#include "guide.h"
static int memory_ok(void) {
  if (mem.magic != 0x53464d31u || mem.current > 127 || mem.seq > 15 ||
      mem.tempo < 40 || mem.tempo > 240 || mem.fx > 100 || mem.effect > 5 || mem.style > 6 ||
      mem.octave < -4 || mem.octave > 4)
    return 0;
  for (int i = 0; i < 16; i++) {
    if (mem.lengths[i] > 16)
      return 0;
    for (int j = 0; j < 16; j++)
      if (mem.patterns[i][j] > 128)
        return 0;
  }
  for (int i = 0; i < 16; i++)
    if (mem.branch.n[i].kind)
      return graph_layout_ok(&mem.branch);
  return 1;
}
void app_init(void) {
  practice_clock_muted=0;
  trial.active=trial.menu=trial.blocked=trial.course=0;
  guide=(struct Guide){0};perf.tap=0;
  memset(&picker,0,sizeof picker);
  init(&syn, transmit);syn.fb.mode=2;
  buttons_old = keys_old = 0;memset(&help,0,sizeof help);help.preview=-1;
  transport_off();
  write_pending = 0;
  int loaded=plat_store_load(OBJ_SETTINGS,&settings,sizeof settings);
  if ((loaded!=sizeof mem && loaded!=OLD_SETTINGS && loaded!=sizeof settings) ||
      !memory_ok()) {
    loaded=0;
    mem = (Memory){0};
    mem.magic = 0x53464d31u;
    mem.tempo = 120;
  }
  if(loaded!=sizeof settings || LIVE>1 || !LIMIT || LIMIT>16){
    memset(&settings.live,0,sizeof settings.live);
    LIMIT=16;
  }
  for(int i=0;i<16;i++)if(!take_valid(i)){
    settings.live.slot[i].count=0;
    mem.lengths[i]=0;
  }
  if(loaded<OLD_SETTINGS || !chain_valid(&chain))chain=(MasterChain){1,{{mem.effect,mem.fx,mem.effect==0?100:50}}};
  read_routes(loaded>=OLD_SETTINGS?settings.midi_flags:0);
  master_sel=0;master_notice=0;reset_master();
  clock_count=clock_tempo=0;
  external_sync = 0;
  for (int b = 0; b < 16; b++) {
    PatchBank *bank = &banks[b];
    if (plat_store_load(OBJ_BANK + b, bank, sizeof *bank) ==
            (int)sizeof *bank &&
        bank_ok(b))
      continue;
    memset(bank, 0, sizeof *bank);
    bank->magic = 0x53425000u + b;
    for (int j = 0; j < 8; j++) {
      Patch *p = &bank->patches[j];
      unsigned slot = b * 8 + j + 1;
      unsigned factory = slot - FIRST_FACTORY_SLOT;
      if (factory < sizeof factory_patches / sizeof factory_patches[0]) {
        memcpy(p, factory_patches[factory], sizeof *p);
        continue;
      }
      p->g = syn.g;
      p->algo = (b * 8 + j) % 32;
      p->g.n[0].p[0].v = 42 + 6 * j;
      p->g.n[0].p[1].v = 14 + 14 * (b / 4);
    }
  }
  syn.branch = mem.branch;
  if(syn.branch.n[syn.branch.root<16?syn.branch.root:0].kind && !upgrade_graph(&syn.branch))memset(&syn.branch,0,sizeof syn.branch);
  syn.oct = mem.octave;
  syn.mono = mem.mono;
  recall_patch(mem.current);
  syn.sel = 0;
  if (!syn.g.n[0].kind)
    syn.sel = syn.g.root;
}
void app_panic(void) {
  transport_off();
  panic_all(&syn);
  reset_master();
}
int schema_mix_block(Synth*,float*,int,uint32_t (*)(void),uint32_t,uint32_t);
static unsigned budget_cooldown;
void app_overload(void){
 int n=sounding_count(&syn);
 if(n)voice_budget(&syn,n>1?n-1:1);
 budget_cooldown=22050;
}
void app_render(int32_t *lr, uint32_t frames, uint32_t master) {
  static float mixed[128];
  /* A host callback may be larger. Never overrun the fixed workspace. */
  syn.tempo=external_sync&&clock_tempo?(int)clock_tempo:mem.tempo;
  float gain = (float)master * (8300000.f / 4096);
  float peak=0;
  for(uint32_t off=0;off<frames;off+=128){
   unsigned n=frames-off;if(n>128)n=128;
#ifndef PLAT_HOST
   uint32_t start=plat_ticks24(),budget=n*240000u/441u;
   unsigned prior_sheds=syn.sheds;
   int used=0;
#endif
   for(unsigned pos=0;pos<n;){
    unsigned span=n-pos;
    if(!follows_midi() && (playing || arp || capturing())){
     if(step_phase>=STEP_PERIOD){
      step_phase-=STEP_PERIOD;
      out_ticks=0;
      advance_step();
     }
     unsigned bpm=mem.tempo;
     if(step_phase+span*bpm>STEP_PERIOD)
      span=(STEP_PERIOD-step_phase+bpm-1)/bpm;
     if(timed_loop())span=take_span(span,bpm);
     step_phase+=span*bpm;
     /* Six 24-PPQN pulses per step, tied to the same fractional sample
        clock as the synth. Each audio block is shorter than one pulse. */
     if(routes.out && out_ticks<6 && step_phase>out_ticks*(STEP_PERIOD/6)){
      send_realtime(0xf8);
      out_ticks++;
     }
    }else if(follows_midi() && (timed_loop() || capturing())){
     /* Interpolate inside each pulse, never run past the next clock. */
     unsigned bpm=clock_tempo?clock_tempo:mem.tempo;
     unsigned ceiling=(ticks?ticks:6)*(STEP_PERIOD/6)-1;
     if(timed_loop())span=take_span(span,bpm);
     step_phase+=span*bpm;
     if(step_phase>ceiling)step_phase=ceiling;
    }
#ifdef PLAT_HOST
    schema_mix_block(&syn,mixed+pos,span,0,0,0);
#else
    /* Both sides of a note boundary share one audio interrupt deadline. */
    int voices=schema_mix_block(&syn,mixed+pos,span,plat_ticks24,start,budget*3/4);
    if(voices>used)used=voices;
#endif
    pos+=span;
   }
   for (uint32_t i = 0; i < n; i++) {
    float raw=mixed[i],mag=raw<0?-raw:raw;
    if(mag>peak)peak=mag;
    float x=limit(raw);
    x = process_fx(x);
    lr[2*(off+i)]=lr[2*(off+i)+1]=(int32_t)(gain*x);
   }
#ifndef PLAT_HOST
   if(used){
    unsigned elapsed=plat_ticks24()-start;
    if(audio_stats.open)record_voice_cost(&voice_cost,elapsed,budget,(unsigned)used);
    if(syn.sheds!=prior_sheds)budget_cooldown=22050;
    int safe=bound((int)((budget*used*3/4)/(elapsed?elapsed:1)),1,12);
    if(safe<syn.voice_limit){voice_budget(&syn,safe);budget_cooldown=22050;}
    else if(budget_cooldown>n)budget_cooldown-=n;
    else {budget_cooldown=0;if(safe>syn.voice_limit && elapsed<budget*2/3){syn.voice_limit++;budget_cooldown=4410;}}
   }
#endif
  }
  if(peak>1.f)audio_stats.clipped++;
  if(peak>audio_stats.peak)audio_stats.peak=peak;
}
static void advance_step(void) {
  if(capturing()){
    if(step_no){
      playhead=step_no;
      step_no=(step_no+1)%CURRENT_LENGTH;
      return;
    }
    /* Open gates already extend to the loop boundary. */
    recording=0;playing=1;dirty_screen=1;
  }
  if(playing && TAKE.count){
    if(!step_no)release_take();
    playhead=step_no;
    step_no=(step_no+1)%CURRENT_LENGTH;
    return;
  }
  stop_step();
  if (arp && held_arp) {
    int keys[27], count = 0;
    for (int k = 0; k < 27; k++)
      if (held_arp & (1u << k))
        keys[count++] = k;
    int idx = step_no % count;
    if (mem.style == 1)
      idx = count - 1 - idx;
    if ((mem.style == 2 || mem.style == 3) && count > 1) {
      int span = 2 * count - 2;
      idx = step_no % span;
      if (idx >= count)
        idx = span - idx;
      if (mem.style == 3)
        idx = count - 1 - idx;
    }
    if (mem.style == 4 || mem.style == 5) {
      if (mem.style == 5)
        idx = count - 1 - idx;
      idx = (idx & 1) ? count - 1 - idx / 2 : idx / 2;
    }
    if (mem.style == 6) {
      arp_seed = arp_seed * 1664525u + 1013904223u;
      idx = (arp_seed >> 16) % count;
    }
    step_no = (step_no + 1) & 0x3fffffff;
    generated = 1 + bound(53 + keys[idx] + 12 * syn.oct, 0, 127);
  } else if (playing && CURRENT_LENGTH) {
    playhead=step_no;
    generated=CURRENT_STEPS[step_no];
    step_no=(step_no+1)%CURRENT_LENGTH;
  }
  if (generated)
    note_event(&syn, 80, generated - 1, 100);
}
static void panel_turn(int e, int delta) {
  if (!delta)
    return;
  dirty_screen = 1;
  macro_focus=0;
  if(help.map)return;
  if(map_open){map_turn(e,delta,buttons_old&(1u<<B_SEL));return;}
  if(e!=EN_SELECT || syn.mark<0)help.hint=0;
  syn.failed = 0;
  if (e == EN_PRESET) {
    if(trial.active && courses[trial.course].cues!=change_course)return;
    recall_patch(bound(mem.current + delta, 0, 127));
    return;
  }
  if(!syn.edit && syn.page==MACRO_PAGE){perf_turn(e,delta);return;}
  if(!syn.edit && syn.page==3){midi_turn(e,delta);return;}
  if(!syn.edit && syn.page==2 && (e==EN_K1 || e==EN_K2 || (!arp && (e==EN_K3 || e==EN_K4)))){
    if(e==EN_K1 && !follows_midi())mem.tempo=bound(mem.tempo+delta,40,240);
    if(e==EN_K3 && !recording)LIVE=delta>0;
    if(e==EN_K4 && !recording && LIVE)LIMIT=bound(LIMIT+delta,1,16);
    if(e==EN_K2 && !recording){
      int target=bound(mem.seq+delta,0,15);
      if(target!=mem.seq){
        stop_step();
        mem.seq=target;
        if(playing && !CURRENT_LENGTH)transport_off();
        else if(playing){step_no%=CURRENT_LENGTH;playhead=-1;}
      }
    }
    return;
  }
  if (!syn.edit && syn.page==1 && !(arp && e==EN_K3)){master_turn(e,delta);return;}
  if (!syn.edit) {
    if (e == EN_ALGO)
      syn.algorithm = bound(syn.algorithm + delta, 0, 31);
    else if (e == EN_SELECT)
      syn.bank = bound(syn.bank + delta, 0, 1);
    else if (e >= EN_K1) {
      int j = e - EN_K1 + 4 * syn.bank;
      if (arp && e == EN_K3)
        mem.style = bound(mem.style + delta, 0, 6);
      else{
        syn.mac[j] = bound(syn.mac[j] + delta, 0, 100);
        macro_focus=j+1;macro_at=plat_ms();
      }
    }
    return;
  }
  if(picker.active){
    if(e==EN_SELECT||e==EN_ALGO||e==EN_K1)pick_turn(e,delta);
    return;
  }
  picker.quick=0;
  if(e==EN_SELECT){if(buttons_old&(1u<<B_SEL))layer_switch(delta);else grid_turn(delta,visible_root());}
  if(e==EN_ALGO){
    grid_input_turn(delta);
    int edge=input_edge(&syn);
    if(edge>=0){
      static char label[]="Under input 1   Insert or Input";
      label[12]='1'+edge;edit_hint(label);
    }else if(syn.g.n[syn.sel].count==cap(syn.g.n[syn.sel].kind))
      edit_hint("Insert below selected block");
    return;
  }
  Node*n=&syn.g.n[syn.sel];
  int available=param_count(n),fine=buttons_old&(1u<<B_SEL);
  if(e==EN_K1)syn.field=bound(syn.field+delta,0,available?available-1:0);
  if(syn.field>=available)return;
  Param *p=&n->p[syn.field];
  if(e==EN_K2){
    if(tune_field(n,syn.field))adjust_range(n,0,0,delta,fine);
    else p->v=step_choice(parameter_choice(n->kind,syn.field),p->v,delta);
  }
  if((e==EN_K3 || e==EN_K4) && p->lane)
    adjust_range(n,syn.field,e==EN_K3?1:2,delta,fine);
}
static void panel_mode(int edit){
  /* Keep source 80 sounding while the physical keys change roles. */
  if(recording || arp)transport_off();
  mode(&syn,edit);
}
static void panel_buttons(uint32_t b) {
  uint32_t hit = b & ~buttons_old;
  /* Practice edits a temporary session, never the player's journal. */
  if(trial.active)hit&=~(1u<<B_SAVE);
  if((buttons_old^b)&(1u<<B_SEL))dirty_screen=1;
  if((hit&(1u<<B_SEL)) && !syn.edit && (syn.page==0 || syn.page==MACRO_PAGE))perf.tap=1;
  if(hit&~(1u<<B_SEL))perf.tap=0;
  if(perf.tap && !(b&(1u<<B_SEL))){
   perf.tap=0;
   if(!syn.edit && (syn.page==0 || syn.page==MACRO_PAGE)){
    syn.page=syn.page?0:MACRO_PAGE;perf_first();audio_stats.open=0;dirty_screen=1;
   }
  }
  buttons_old=b;
  uint32_t ed=1u<<B_EDIT;
  if(picker.active && hit){
    if(hit&ed){pick_finish(0);return;}
    if(hit&(1u<<B_HOME))pick_finish(0);
    else return;
  }
  if(hit && syn.edit)picker.quick=!!(hit&((1u<<B_ENV)|(1u<<B_LFO)));
  if(map_open && (hit&(1u<<B_EDIT))){map_open=0;dirty_screen=1;return;}
  if(hit&(1u<<B_HOME)){map_open=0;
    help.held=help.map=0;help.hint=0;panel_mode(0);syn.page=0;dirty_screen=1;return;
  }
  if(hit&ed){
    help.held=1;help.entered=!syn.edit;help.start=plat_ms();help.preview=-1;
    if(help.entered){if(syn.page==MACRO_PAGE)perf_edit();panel_mode(1);syn.page=0;edit_hint("Left 12 keys edit. Hold EDIT for map");}
  }
  if(help.held && (b&ed) && !help.map && plat_ms()-help.start>=320){help.map=1;dirty_screen=1;}
  if(help.held && !(b&ed)){
    if(!help.entered && !help.map){panel_mode(0);syn.page=0;}
    help.held=help.map=0;help.hint=0;dirty_screen=1;
    if(help.entered)edit_hint("Left 12 keys edit. Hold EDIT for map");
  }
  if(macro_focus && (hit || plat_ms()-macro_at>=1800)){macro_focus=0;dirty_screen=1;}
  if(help.hint && plat_ms()-help.hint_at>=2200){help.hint=0;dirty_screen=1;}
  if(!hit || help.held)return;
  dirty_screen=1;
  syn.oct = bound(
      syn.oct + !!(hit & (1u << B_OCTUP)) - !!(hit & (1u << B_OCTDN)), -4, 4);
  if (hit & (1u << B_SAVE)){
    if(unsupported_slot && (syn.edit || syn.page==0 || syn.page==MACRO_PAGE))edit_hint("Choose a writable preset");
    else write_pending=1;
  }
  if(hit&(1u<<B_GLO)){
    if(b&(1u<<B_SEL)){app_panic();syn.mono=!syn.mono;}
    else{
      audio_stats.open=!audio_stats.open;
      if(audio_stats.open){voice_cost=(VoiceCostWindow){0};audio_stats.since=plat_xruns();audio_stats.base_clips=audio_stats.clipped;audio_stats.peak=0;audio_stats.last=plat_ms()-250;}
    }
  }
  if(!syn.edit && syn.page==2 && recording){
    if(hit&(1u<<B_ENV)){
      if(!LIVE)step_entry(0);
      else if(!capturing() && !follows_midi())start_internal_take();
      return;
    }
    if(hit&(1u<<B_LFO)){
      if(!LIVE && CURRENT_LENGTH)CURRENT_LENGTH--;
      return;
    }
  }
  if(!syn.edit && syn.page==1){
    if(hit&(1u<<B_ENV)){master_insert();return;}
    if(hit&(1u<<B_LFO)){master_remove();return;}
  }
  if (hit & (1u << B_ENV))
    syn.choice = ENV;
  if(map_open)return;
  if(syn.edit && (b&(1u<<B_SEL)) && (hit&(1u<<B_PLAY)) && leave_driver())return;
  if (hit & (1u << B_LFO))
    syn.choice = LFO;
  if(syn.edit && (b&(1u<<B_SEL)) && (hit&(1u<<B_SEQ))){int ok=layer_change(0);syn.failed=!ok;edit_hint(ok?"New layer below":"Layer or block limit reached");return;}
  if (syn.edit){if(hit&(1u<<B_FX)){int next=(syn.fb.mode+2)%3;memset(&syn.fb,0,sizeof syn.fb);syn.fb.mode=next;}grid_navigate(hit);return;}
  if((hit&(1u<<B_SEL)) && (syn.page==2 || syn.page==3)){
    syn.page=syn.page==2?3:2;audio_stats.open=0;return;
  }
  if((b&(1u<<B_SEL)) && (hit&(1u<<B_SEQ))){syn.page=3;audio_stats.open=0;return;}
  if (hit & (1u << B_FX))
    syn.page = syn.page == 1 ? 0 : 1;
  if (hit & (1u << B_SEQ)){
    syn.page = syn.page == 2 ? 0 : 2;
    if(syn.page==2)audio_stats.open=0;
  }
  if (hit & (1u << B_ARP)) {
    int start = !arp;
    transport_off();
    release_keys(&syn);
    arp = start;
    if(arp)send_realtime(0xfa);
  }
  if (hit & (1u << B_REC)) {
    int start = !recording;
    transport_off();
    recording = start;
    if (start){
      syn.page=2;
      audio_stats.open=0;
      if(!LIVE){CURRENT_LENGTH=0;TAKE.count=0;}
    }
  }
  if (hit & (1u << B_PLAY)) {
    int start = !playing;
    transport_off();
    playing = start && (CURRENT_LENGTH || routes.out);
    if(playing)send_realtime(0xfa);
    if(!CURRENT_LENGTH && syn.page!=3)syn.page=2;
  }
}
/* Steady command groups, with the bright layer reserved for live actions. */
static void panel_lights(uint32_t btn,uint32_t keys){
 uint32_t b=btn|(recording?1u<<B_REC:0)|(playing?1u<<B_PLAY:0)|(arp?1u<<B_ARP:0);
 if(practice_free())b|=1u<<B_GLO;
 else if(trial.active){
  int a=cue()->action;
  if(a<NB)b|=1u<<a;
  if(a==T_LAYER || a==T_SWITCH || a==T_REMAP || a==T_FINE)b|=1u<<B_SEL;
  if(a==T_REMAP)keys|=1u<<10;
  if(a==T_LAYER)b|=1u<<B_SEQ;
  if(a>=T_KEY && a<T_KEY+12)keys|=1u<<(a-T_KEY);
  plat_leds(b,keys);plat_lights_mid(0,(a==T_NOTE || a==T_CHORD || a==T_CAPTURE)?0x7fff000u:0);return;
 }
 if(guide.opened){
  int k=lessons[guide.page].key;
  uint32_t lit=keys|(k>=0 && !guide.index?1u<<k:0);
  plat_lights(b|(1u<<B_GLO),lit,0,4095u&~lit,2);
  plat_lights_mid(0,0);return;
 }
 if(!syn.edit){
  plat_leds(b,keys);plat_lights_mid(0,0);return;
 }
 const uint32_t map=1u<<10,mark=1u<<3,move=1u<<4;
 uint32_t mid=7u|map,dim=4095u;
 if(picker.active || map_open){
  keys|=picker.active?1u<<picker.op:map;
  mid=dim=0;
 }else if((btn&(1u<<B_SEL)) && !help.held){
  mid=map;dim=1u<<5;
 }else if(syn.mark>=0){
  keys|=mark;mid|=move;
 }
 b|=1u<<B_EDIT;
 /* Match plat_leds' normal green PLAY and button glow. */
 b=(b&~(1u<<B_PLAY))|(b&(1u<<B_PLAY)?LED_PLAY_GREEN:0);
 uint32_t all=((1u<<NB)-1u-(1u<<B_PLAY))|LED_PLAY_GREEN;
 plat_lights(b,keys,all&~b,dim&~(mid|keys),2);
 plat_lights_mid(0,mid&~keys);
}

static void panel_input(void) {
  touch_poll();
  uint32_t keys = touch_keys(), btn = plat_buttons(), pkt;
  int port;
  uint32_t f = plat_lock();
  if(keys || btn)boot_pending=0;
  /* Snapshot the input mode once. The gesture that finishes a lesson
     must not also act on the newly unlocked patch. */
  int practicing=trial.active && (!practice_free() || (btn&(1u<<B_GLO)));
  if(practicing)trial_button(btn);
  int reading=practicing || (!trial.active && guide_buttons(btn));
  if(!reading)panel_buttons(btn);
  if(trial.active && cue()->action==T_CAPTURE && playing && !recording)trial_next();
  for (int e = 0; e < NE; e++) {
    int delta=plat_enc(e);
    if(delta)boot_pending=0;
    if(practicing && trial.active)trial_turn(e,delta);
    else if(reading && !practicing)guide_turn(e,delta);
    else if(!reading)panel_turn(e, delta);
  }
  if(map_gesture.pending){
   if(!syn.edit || picker.active || help.held || syn.sel!=map_gesture.node || syn.field!=map_gesture.field)
    map_gesture.pending=0;
   else if((keys&(1u<<10)) && plat_ms()-map_gesture.started>=360){
    map_gesture.pending=0;map_press(1);dirty_screen=1;
   }
  }
  for (int k = 0; k < 27; k++)
    if (((keys ^ keys_old) >> k) & 1) {
      int v = (keys & (1u << k)) ? bound(touch_vel(k), 1, 127) : 0;
      if(practicing && trial.active){trial_key(k,v);continue;}
      if(practicing)continue;
      if(reading && v){
        if(k<12){guide_key(k);continue;}
        if(recording)continue;
      }
      if(k<12 && syn.edit && help.held && v){
        help.map=1;help.preview=k;dirty_screen=1;continue;
      }
      if(v && syn.edit && k<12 && !map_open){
        if(picker.active){
          if(k==picker.op)pick_finish(1);
          else if(k==11)pick_finish(0);
          continue;
        }
        int quick=picker.quick;picker.quick=0;
        if(k<3 && !quick){pick_start(k);continue;}
      }
      if(syn.edit && k<12 && (map_open||k==10)){
       if(k==10)map_key(v,btn & (1u<<B_SEL));
       continue;
      }
      if (arp && v && !(syn.edit && k<12)) {
        held_arp |= 1u << k;
        syn.down[k] = 1;
      } else {
        held_arp &= ~(1u << k);
        if (arp && !held_arp)
          stop_step();
        int before=syn.sel,marked=syn.mark;
        if(v && k==5 && syn.edit && (btn&(1u<<B_SEL))){if(detach_scope()){edit_hint("Driver removed");continue;}int ok=layer_change(1);syn.failed=!ok;edit_hint(ok?"Layer removed":"Select a layer; keep one stack");continue;}
        key(&syn, k, v);
        if(v && syn.edit && k<12){
          Node*n=&syn.g.n[before];
          const char*msg=edit_done[k];
          if(syn.failed){
            msg="Edit refused. Check branch or slot";
            if(k==1 && input_edge(&syn)<0 && n->count>=cap(n->kind))msg="No free input on this block";
            if(k==7 && input_edge(&syn)>=0)msg="Choose a gap for Recall";
            if(k==4 && syn.mark<0)msg="Mark a branch before Move";
            if(k==5 && n->count>1)msg="Move inputs out before Delete";
          }
          int source=k==4?marked:syn.sel,slot=0;
          if(!syn.failed && (k==1||k==4||k==7||k==8||k==9) && source>=0){
            int dst=parent_id(&syn.g,source,&slot);
            if(dst>=0){
              static char route[48]; /* Both names come from the fixed kind table. */
              char *end=route;const char*parts[]={kinds[syn.g.n[source].kind]," > ",kinds[syn.g.n[dst].kind],"   input "};
              for(int j=0;j<4;j++)for(const char*t=parts[j];*t;t++)*end++=*t;
              *end++='1'+slot;*end=0;msg=route;
            }
          }
          edit_hint(msg);
        }
      }
      record_note(k+1,syn.sent[k],v);
      dirty_screen = 1;
    }
  static uint8_t pressure[27];
  for (int k = 0; k < 27; k++) {
    if (!syn.sent[k]) {
      pressure[k] = 0;
      continue;
    }
    uint8_t v = touch_pressure(k);
    if (pressure[k] != v) {
      pressure[k] = v;
      syn.pressure = v;
      plat_midi_send(0xA00Au | ((uint32_t)(syn.sent[k] - 1) << 16) |
                         ((uint32_t)v << 24),
                     TO_USB | TO_BLE);
    }
  }
  keys_old = keys;
  for (int i = 0; i < 32 && plat_midi_in(&pkt, &port); i++) {
    int st = (pkt >> 8) & 255, x = (pkt >> 16) & 127, y = (pkt >> 24) & 127;
    if(!trial.active || (!recording && ((st&240)==128 || (st&240)==144)))receive_message(port,st,x,y);
  }
  if(external_sync && plat_ms()-external_time>600){
    if(playing || arp || capturing())transport_off();
    reset_clock_input();
    dirty_screen=1;
  }
  plat_unlock(f);
  panel_lights(btn,keys);
}
void app_input_only(void) { panel_input(); }

void app_ui_init(void) {
  touch_on(1);
  if(!boot_pending)lcd_fill(0, 0, 240, 240, C_BLACK);
  dirty_screen = 1;
}
#include "patch_usb.h"
#include "lcd_motion.h"
#include "branding.h"
#include "live_lcd.h"
#include "grid_lcd.h"
#include "sequence_lcd.h"
#include "audio_stats.h"
#include "practice_lcd.h"
#include "guide_lcd.h"
#include "performance_lcd.h"
void app_say(const char *a, const char *b) {
  cv_begin(240, 40, C_BLACK);
  cv_text(8, 2, &FONT_B, a, C_HI);
  cv_text(8, 21, &FONT_B, b, C_WHITE);
  cv_blit(0, 200);
}
void app_frame(void) {
  panel_input();
  if (write_pending) {
    if(recording)transport_off();
    Patch *p = slot_at(mem.current);
    int settings_only=!syn.edit && syn.page!=0 && syn.page!=MACRO_PAGE;
    if(!settings_only){p->g = syn.g;
    p->algo = syn.algorithm;
    memcpy(p->mac, syn.mac, 8);
    }
    if(valid(&syn.branch)||!graph_layout_ok(&mem.branch))mem.branch = syn.branch;
    mem.octave = syn.oct;
    mem.mono = syn.mono;
    settings.midi_flags=packed_routes();
    int b = mem.current / 8;
    syn.failed =
        (!settings_only && plat_store_save(OBJ_BANK + b, &banks[b], sizeof banks[b]) != 0) ||
        plat_store_save(OBJ_SETTINGS, &settings, sizeof settings) != 0;
    write_pending = 0;
    dirty_screen = 1;
  }
  if(guide.opened){guide_render();return;}
  feedback_poll();
  if(boot_pending){
    static uint32_t start,last;
    uint32_t now=plat_ms();
    if(boot_pending==1){start=now;last=now-16;boot_pending=2;}
    uint32_t t=now-start;
    if(t<BRAND_END){
      if(now-last<16)return;
      last=now;
      if(t<BRAND_JOIN){brand_intro(t);return;}
      brand_clear=brand_count(t);
      grid_render(1);
      brand_clear=0;
      return;
    }
    boot_pending=0;
  }
  int full=dirty_screen;dirty_screen=0;
  if(!syn.edit && syn.page==MACRO_PAGE){
    perf_render(full);
  }else if(!syn.edit && syn.page==3){
    if(full)midi_render();
  }else if(!syn.edit && syn.page==2){
    sequence_render(full);
  }else if(!syn.edit && syn.page==1){
    if(full || (fx_view.pending && !audio_stats.open && plat_ms()-fx_view.last>=16))
      master_grid(full);
  }else {
    fx_view.ready=0;
    if(full || (motion.pending && plat_ms()-motion.last>=16))grid_render(full);
    if(!full){feedback_blit();grid_values(0);mapped_readout(0);}
  }
  if(trial.active && full && !(practice_free() && syn.edit && syn.g.n[syn.g.root].kind==LAYERS))practice_prompt();
  if(audio_stats.open && !help.map)stats_footer(full);
}
#ifdef PLAT_HOST
int app_expect(const char *w, int *got) {
  if (!strcmp(w, "effect"))
    *got = chain.stage[master_sel].type;
  else if (!strcmp(w, "wet"))
    *got = chain.stage[master_sel].wet;
  else if (!strcmp(w, "arp_style"))
    *got = mem.style;
  else if (!strcmp(w, "preset"))
    *got = mem.current;
  else if (!strcmp(w, "algo"))
    *got = syn.algorithm;
  else if (!strcmp(w, "sequence"))
    *got = mem.seq;
  else if (!strcmp(w, "gates"))
    *got = active(&syn);
  else if (!strcmp(w, "edit"))
    *got = syn.edit;
  else if (!strcmp(w, "octave"))
    *got = syn.oct;
  else if (!strcmp(w, "kind"))
    *got = syn.g.n[syn.sel].kind;
  else if (!strcmp(w, "running"))
    *got = playing;
  else if (!strcmp(w, "nodes")) {
    *got = 0;
    for (int i = 0; i < 16; i++)
      *got += !!syn.g.n[i].kind;
  } else
    return 0;
  return 1;
}
#endif
