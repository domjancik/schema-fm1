/* Two bounded delay lines per voice. Clearing the write count logically empties
   a line immediately, including when a slot is reassigned during a live edit. */
static inline int fx_slot(const Graph *graph,int id){
 for(int i=0;i<id;i++)if(buffered_fx(graph->n[i].kind))return 1;
 return 0;
}
static inline float fx_tap(const int16_t *ring,const FxCursor *cursor,int delay){
 if((unsigned)delay>cursor->filled)return 0;
 return ring[(cursor->writes-delay)&511]*(1.f/32768);
}
static inline float room_cell(int16_t *ring,unsigned writes,int base,int length,float input,float feedback,int diffuse){
 int index=base+writes%(unsigned)length;
 float old=writes<(unsigned)length?0:ring[index]*(1.f/32768);
 float out=diffuse?old-feedback*input:old;
 ring[index]=(int16_t)(32767*limit(input+feedback*(diffuse?out:old)));
 return out;
}
static inline float run_effect(Voice *voice,int id,int kind,int slot,float input,
                               float a,float b,float wet){
 State *state=&voice->state[id];float result=input;
 if(kind==SATURATE){
  float gain=1+12*a;
  float hot=input*gain,abs=hot<0?-hot:hot;
  result=hot/(1+abs)*(1+b);
 }else if(kind==COMPRESS_FX){
  float level=input<0?-input:input;
  state->env+=(level-state->env)*(level>state->env?.055f:.0004f);
  float threshold=.025f+.95f*a;
  if(state->env>threshold)result=input*(threshold+(state->env-threshold)*(1-.94f*b))/state->env;
 }else if(kind==TREMOLO_FX || kind==PHASER_FX){
  state->ph[0]=cycle(state->ph[0]+(.1f+12*a*a)/44100);
  float wave=sine(state->ph[0]);
  if(kind==TREMOLO_FX)result=input*(1-b*(.5f+.5f*wave));
  else{
   float coeff=.5f+.44f*b*wave;
   for(int j=1;j<=4;j++){float next=state->ph[j]-coeff*result;
    state->ph[j]=result+coeff*next;result=next;}
   result=.5f*(input+result);
  }
 }else{
  FxCursor *cursor=&voice->fx_cursor[slot];
  if(cursor->owner!=1+id || cursor->kind!=kind){
   *cursor=(FxCursor){0};cursor->owner=1+id;cursor->kind=kind;
  }
  int16_t *ring=voice->fx_ring[slot];
  int stride=kind==DELAY_FX?16:kind==REVERB_FX?4:kind==CHORUS_FX?2:1;
  cursor->sum+=input;
  if(++cursor->phase>=stride){
   float sample=cursor->sum/stride;
   cursor->phase=0;cursor->sum=0;cursor->previous=cursor->next;
   if(kind==REVERB_FX){
    unsigned w=cursor->writes;
    float diffuse=room_cell(ring,w,0,61,sample,.55f,1);
    diffuse=room_cell(ring,w,61,89,diffuse,.55f,1);
    float decay=.35f+.61f*a;
    float reflections=.5f*(room_cell(ring,w,150,167,diffuse,decay,0)+room_cell(ring,w,317,193,diffuse,decay,0));
    cursor->next+=(reflections-cursor->next)*(1-.9f*b);
   }else{
    float delay=1+509*a*a,feedback=.89f*b;
    if(kind!=DELAY_FX){
     state->ph[0]=cycle(state->ph[0]+stride*(.08f+4*a*a)/44100);
     float sweep=.5f+.5f*sine(state->ph[0]);
     delay=kind==CHORUS_FX?190+280*b*sweep:2+180*b*sweep;
     feedback=kind==FLANGER_FX?.6f:0;
    }
    int whole=(int)delay;float first=fx_tap(ring,cursor,whole);
    cursor->next=first+(fx_tap(ring,cursor,whole+1)-first)*(delay-whole);
    ring[cursor->writes&511]=(int16_t)(32767*limit(sample+feedback*cursor->next));
   }
   cursor->writes++;if(cursor->filled<512)cursor->filled++;
  }
  result=cursor->previous+(cursor->next-cursor->previous)*((cursor->phase+1.f)/stride);
 }
 return input+wet*(result-input);
}
