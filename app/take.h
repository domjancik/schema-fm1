/* One sixteenth = 6 MIDI clocks = 126 ticks. Keep absolute event
   positions in musical time, so tempo changes never rescale the take. */
enum { RESOLUTION=126, UNIT=STEP_PERIOD/RESOLUTION };
_Static_assert(STEP_PERIOD%RESOLUTION==0,"exact musical subdivisions");
#define TAKE settings.live.slot[mem.seq]
#define LIVE settings.live.mode
#define LIMIT settings.live.length
static uint16_t owners[32];
static unsigned sounding, cursor;
static int capturing(void){return recording && LIVE && playhead>=0;}
static int timed_loop(void){return playing && TAKE.count && playhead>=0;}
static unsigned position(void){
 return playhead*STEP_PERIOD+step_phase;
}
static void release_take(void){
 for(unsigned i=0;sounding;i++)if(sounding&(1u<<i)){
  note_event(&syn,80+i,TAKE.notes[i].pitch,0);
  sounding&=~(1u<<i);
 }
 cursor=0;
}
static int take_valid(int slot){
 Take *t=&settings.live.slot[slot];
 unsigned end=mem.lengths[slot]*RESOLUTION;
 if(t->count>32)return 0;
 for(int i=0;i<t->count;i++){
  TimedNote n=t->notes[i];
  if(n.pitch>127 || !n.vel || n.vel>127 || n.on>=n.off || n.off>end ||
     (i && n.on<t->notes[i-1].on))return 0;
 }
 return 1;
}
static void begin_take(void){
 CURRENT_LENGTH=LIMIT;
 memset(CURRENT_STEPS,0,16);
 TAKE.count=0;
 memset(owners,0,sizeof owners);
 step_no=1%CURRENT_LENGTH;
 ticks=step_phase=0;
 playhead=0;
 dirty_screen=1;
}
static void close_gate(unsigned i){
 TimedNote *n=&TAKE.notes[i];
 n->off=bound(position()/UNIT,n->on+1,CURRENT_LENGTH*RESOLUTION);
 owners[i]=0;
}
static void finish_take(void){
 for(unsigned i=0;i<TAKE.count;i++)if(owners[i])close_gate(i);
 recording=0;
 dirty_screen=1;
}
static void step_entry(unsigned stored){
 if(CURRENT_LENGTH<16)CURRENT_STEPS[CURRENT_LENGTH++]=stored;
 if(CURRENT_LENGTH==16)recording=0;
}
/* Split at each gate edge. Process releases before attacks, including
   repeated pitches. Only inspect outstanding gates and the next onset. */
static unsigned take_span(unsigned span,unsigned bpm){
 unsigned now=position(),end=now+span*bpm;
 for(unsigned i=0,bits=sounding;bits;i++,bits>>=1)if(bits&1){
  TimedNote n=TAKE.notes[i];
  unsigned off=n.off*UNIT;
  if(off<=now){
   note_event(&syn,80+i,n.pitch,0);
   sounding&=~(1u<<i);
  }else if(off<end)end=off;
 }
 while(cursor<TAKE.count){
  TimedNote n=TAKE.notes[cursor];
  unsigned on=n.on*UNIT,off=n.off*UNIT;
  if(on>now){if(on<end)end=on;break;}
  if(off>now){
   note_event(&syn,80+cursor,n.pitch,n.vel);
   sounding|=1u<<cursor;
   if(off<end)end=off;
  }
  cursor++;
 }
 return (end-now+bpm-1)/bpm;
}
