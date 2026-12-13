/* A control line holds 256 unipolar samples, one every 256 audio frames.
   The low eight bits of age give the interpolation fraction. No audio data
   is copied and stale ring contents are excluded by the first valid tick. */
static inline unsigned timing_frames(int tempo,float time,float sync){
 int division=(int)(sync*4+.5f);
 if(!division)return (unsigned)(44100*time*time+.5f);
 int eighth=1323000/bound(tempo,40,240);
 return division==1?eighth/4:division==2?eighth/2:division==3?eighth:eighth*3/2;
}
static inline float control_lag(Synth*s,Voice*v,int id,float input,float a,float b,float c,float d){
 Node*n=s->g.n+id;
 float dry=unit(input);
 if(!n->count)return 0;
 int parent=n->in[0];
 const Node*src=s->g.n+parent;
 /* Above taps see the same pre-mix layer. Feedback changes what is written,
    so a feedback tap owns a private line even if its current gain is zero. */
 unsigned key=1+id;
 if(src->kind==ABOVE && !n->p[2].lane && !n->p[2].v){
  int layer=s->layer_index-1-bound((int)(v->state[parent].effective+.5f),0,2);
  if(layer<0)return 0;
  key=17+s->g.n[s->g.root].in[layer];
 }
 unsigned clock=v->age+v->shift,tick=clock>>8;
 int slot=0,unused=-1;
 for(;slot<LAG_LINES;slot++){
  ControlHistory*h=v->history+slot;
  if(h->key==key)break;
  if(unused<0 && (!h->key || (int)(tick-h->tick)>1))unused=slot;
 }
 if(slot==LAG_LINES){
  if(unused<0)return dry*(1-d);
  slot=unused;
 }
 ControlHistory*h=v->history+slot;
 uint8_t*line=v->controls[slot];
 int fresh=h->key!=key || (int)(tick-h->tick)>1;
 if(fresh){h->key=key;h->first=tick;}
 unsigned delay=timing_frames(s->tempo,a,b);
 if(delay+v->shift>v->linger)v->linger=delay+v->shift;
 float wet=0;
 if(delay<256){
  float past=tick>h->first?line[(tick-1)&255]*(1.f/255):0;
  wet=clock<delay?0:dry+(past-dry)*(delay*(1.f/256));
 }else if(clock>=delay){
  unsigned point=clock-delay,j=point>>8;
  if(j>=h->first){
   int x=line[j&255],y=(j+1==tick && (fresh||h->tick!=tick))?(int)(dry*255+.5f):line[(j+1)&255];
   wet=(x+(y-x)*((point&255)*(1.f/256)))*(1.f/255);
  }
 }
 /* Siblings process tiles of 32 samples. A later reader can be one tick behind. */
 if(fresh||(int)(tick-h->tick)>0){
  h->tick=tick;line[tick&255]=(uint8_t)(unit(dry+wet*c*.96f)*255+.5f);
 }
 return dry+(wet-dry)*d;
}

/* Portamento is local to this input. Keep the voice note intact for note-off,
   and let Wait supply its own local age for delayed and repeated attacks. */
static inline float glide_tuning(int base,float offset){
 if(!offset)return tuning(base);
 float pitch=base+offset;
 if(pitch<=0)return tuning(0);
 if(pitch>=127)return tuning(127);
 int key=(int)pitch;
 float f=pitch-key;
 /* Fractional semitone, quadratic approximation to 2^(f/12). */
 return tuning(key)*(1.f+f*(.0577623f+.0017008f*f));
}
static inline float glide_branch(Synth*s,Voice*v,int id,float time,float sync,float amount){
 Node*n=&s->g.n[id];
 if(!n->count)return 0;
 State*z=&v->state[id];
 if(!z->stage){
  z->stage=1;
  z->low=(float)timing_frames(s->tempo,time,sync);
  z->band=z->low?1.f/z->low:0;
 }
 float outer=v->glide_offset;
 if(v->age<z->low)
  v->glide_offset=outer+(v->previous_note-v->note-outer)*amount*(1.f-v->age*z->band);
 float sample=render_node(s,v,n->in[0],-1,0);
 v->glide_offset=outer;
 return sample;
}

/* Wait replays the gate, not samples. Latch scheduling on the first sample,
   so changing a knob cannot jump a playing branch to another repetition.
   Restart only this subtree and keep the rest of the voice running. */
static inline void restart_input(Synth*s,Voice*v,int root){
 unsigned mask=0;
 if(!walk(&s->g,root,&mask))return;
 for(int i=0;i<16;i++)if(mask&(1u<<i))memset(v->state+i,0,sizeof(State));
 for(int i=0;i<2;i++){
  int owner=v->fx_cursor[i].owner;
  if(owner && (mask&(1u<<(owner-1))))v->fx_cursor[i]=(FxCursor){0};
 }
}
static inline float wait_branch(Synth*s,Voice*v,int id,float a,float b,float c,float d){
 Node*n=s->g.n+id;
 if(!n->count)return 0;
 State*z=v->state+id;
 if(z->ph[5]!=-1.f){
  z->ph[5]=-1.f;
  unsigned period=timing_frames(s->tempo,a,b);
  int repeats=period>=128?(int)(4*c+.5f):0;
  z->low=(float)period;z->band=(float)repeats;z->last=1;z->stage=1;
 }
 unsigned period=(unsigned)z->low,count=(unsigned)z->band;
 unsigned age=v->age,shift=v->shift;
 unsigned end=shift+period*(1+count);
 if(end>v->linger)v->linger=end;
 if(age<period)return 0;
 unsigned start=period*z->stage;
 if((unsigned)z->stage<=count && age>=start+period){
  z->stage++;start+=period;z->last*=1-d;
  restart_input(s,v,n->in[0]);
 }
 int gate=v->gate;
 v->age=age-start;v->shift=shift+start;
 v->gate=!v->release_age || v->age<v->release_age-1;
 float y=render_node(s,v,n->in[0],-1,0)*z->last;
 /* Short ramps on retriggers avoid chopping a nonzero waveform. */
 if(period && v->age<64)y*=v->age*(1.f/64);
 if((unsigned)z->stage<=count && period-v->age<64)y*=(period-v->age)*(1.f/64);
 v->gate=gate;v->age=age;v->shift=shift;
 return y;
}
