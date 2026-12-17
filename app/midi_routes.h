/* Channel messages and realtime transport have independent sources.
   Keep the saved routes inside the two unused bytes after MasterChain. */
enum { CLOCK_AUTO, CLOCK_INTERNAL, CLOCK_USB, CLOCK_BLE, CLOCK_TRS };
static struct {unsigned input,channel,source,out;} routes;
static int clock_port=-1;
static unsigned resume_step, resume_ticks, out_ticks;
static const char *const midi_ports[]={"All","USB","BLE","TRS","Off"};
static const char *const clock_sources[]={"Auto","Internal","USB","BLE","TRS"};
static const char *const clock_outputs[]={"Off","USB","BLE","USB + BLE"};
static void read_routes(unsigned v){
 if((v>>13)!=5 || (v&7)>4 || ((v>>3)&31)>16 || ((v>>8)&7)>4)v=0;
 routes.input=v&7;routes.channel=(v>>3)&31;
 routes.source=(v>>8)&7;routes.out=(v>>11)&3;
 if(routes.out)routes.source=CLOCK_INTERNAL;
 clock_port=-1;resume_step=resume_ticks=out_ticks=0;
}
static unsigned packed_routes(void){
 return (5u<<13)|routes.input|(routes.channel<<3)|(routes.source<<8)|(routes.out<<11);
}
static void send_realtime(unsigned status){
 if(routes.out && !practice_clock_muted)plat_midi_send((status<<8)|15u,
    ((routes.out&1)?TO_USB:0)|((routes.out&2)?TO_BLE:0));
}
static void reset_clock_input(void){
 external_sync=0;clock_port=-1;clock_count=clock_tempo=0;
 resume_step=resume_ticks=ticks=0;
}
static int follows_midi(void){
 return external_sync || routes.source>=CLOCK_USB;
}
static void release_input(int source,int hard){
 if(capturing())for(int i=0;i<TAKE.count;i++)
  if(owners[i]>=128 && (!source || owners[i]/128==source))close_gate(i);
 for(int i=0;i<12;i++){
  Voice *v=&syn.v[i];
  if(v->source<1 || v->source>48 || (source && source!=v->source))continue;
  v->gate=v->deferred=0;
  if(hard && v->fade)retire_voice(&syn,v);
 }
 for(int i=1;i<=48;i++)if(!source || i==source)syn.sustain[i]=syn.last_key[i]=0;
 if(!source){syn.pitch=1;syn.pressure=0;memset(syn.cc,0,sizeof syn.cc);}
}
static void midi_turn(int e,int delta){
 if(e==EN_K1 || e==EN_K2){
  unsigned *field=e==EN_K1?&routes.input:&routes.channel;
  unsigned value=bound((int)*field+delta,0,e==EN_K1?4:16);
  if(value!=*field){release_input(0,1);*field=value;}
 }else if(e==EN_K3 || e==EN_K4){
  unsigned src=routes.source,out=routes.out;
  if(e==EN_K3){src=bound((int)src+delta,0,4);if(src!=CLOCK_INTERNAL)out=0;}
  else {out=bound((int)out+delta,0,3);if(out)src=CLOCK_INTERNAL;}
  if(src==routes.source && out==routes.out)return;
  if(playing || arp || capturing())transport_off();
  reset_clock_input();routes.source=src;routes.out=out;
 }
}
static void start_internal_take(void){
 begin_take();
 out_ticks=0;
 send_realtime(0xfa);
}
static void record_note(unsigned owner,unsigned stored,unsigned vel){
 if(!recording)return;
 if(!LIVE){if(vel && stored)step_entry(stored);return;}
 if(!capturing()){
  if(!vel || !stored || follows_midi())return;
  start_internal_take();
 }
 for(int i=0;i<TAKE.count;i++)if(owners[i]==owner)close_gate(i);
 if(!vel || !stored || TAKE.count==32)return;
 unsigned end=CURRENT_LENGTH*RESOLUTION;
 unsigned on=position()/UNIT;
 if(on>=end)return;
 unsigned i=TAKE.count;
 owners[i]=owner;
 TAKE.notes[i]=(TimedNote){on,end,stored-1,vel};
 TAKE.count++;
 if(!CURRENT_STEPS[on/RESOLUTION])CURRENT_STEPS[on/RESOLUTION]=stored;
}
static void clock_message(int port,int st,int x,int y){
 if(routes.source==CLOCK_INTERNAL || (routes.source>=CLOCK_USB && routes.source!=CLOCK_USB+port))return;
 if(st!=0xf8 && st!=0xfa && st!=0xfb && st!=0xfc && st!=0xf2)return;
 uint32_t now=plat_ms();
 if(external_sync && now-external_time>600){
  if(playing || arp || capturing())transport_off();
  reset_clock_input();dirty_screen=1;
 }
 if(external_sync && port!=clock_port)return;
 if(st==0xf8){
  unsigned old=clock_tempo;
  measure_clock(now);
  if(!external_sync || old!=clock_tempo)dirty_screen=1;
 }
 clock_port=port;external_time=now;external_sync=1;
 if(st==0xf8){
  /* Start and Continue take effect on the following timing clock. */
  if(recording && LIVE && !capturing()){
   begin_take();ticks=1;
  }else if(playing || arp || capturing()){
   step_phase=ticks*(STEP_PERIOD/6);
   if(!ticks)advance_step();
   ticks=(ticks+1)%6;
  }
  return;
 }
 if(st==0xfc){
  if(playing){resume_step=step_no;resume_ticks=ticks;}
  transport_off();
 }else if(st==0xf2){
  resume_step=(x&127)|((y&127)<<7);resume_ticks=0;
  if(playing){stop_step();step_no=resume_step%CURRENT_LENGTH;ticks=0;playhead=-1;}
 }else{
  if(recording && LIVE && !capturing())return;
  int was_arp=arp;
  if(was_arp){stop_step();step_no=0;ticks=0;}
  else {transport_off();playing=CURRENT_LENGTH!=0;}
  if(st==0xfa)resume_step=resume_ticks=0;
  if(playing){step_no=resume_step%CURRENT_LENGTH;ticks=resume_ticks;}
 }
 dirty_screen=1;
}
static void receive_message(int port,int st,int x,int y){
 if(st>=240){clock_message(port,st,x,y);return;}
 if(st<128 || x>127 || y>127 || routes.input==4 ||
    (routes.input && routes.input!=port+1) ||
    (routes.channel && routes.channel!=(st&15)+1))return;
 int type=st&240;
 if(type==144 || type==192)boot_pending=0;
 if(type==192)recall_patch(x);
 else if(type==176 && (x==120 || x==123))
  release_input(1+port*16+(st&15),x==120);
 else{
  if(type==144 || type==128)record_note(128*(1+port*16+(st&15))+x,x+1,type==144?y:0);
  if(type==160)syn.pressure=y;
  else midi(&syn,port,st,x,y);
 }
 dirty_screen=1;
}
