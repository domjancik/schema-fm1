#include <assert.h>
#include <stdio.h>
#include "core.h"
typedef struct {Graph g;uint8_t mac[8],algo;} Patch;
#include "app/factory_bank.h"
int schema_mix_block(Synth*,float*,int,uint32_t(*)(void),uint32_t,uint32_t);
static Synth s;
static float play(int frames){
 float out[128],peak=0;
 while(frames){int n=frames>128?128:frames;
 schema_mix_block(&s,out,n,0,0,0);
 for(int i=0;i<n;i++){assert(out[i]>=-2&&out[i]<=2);float x=out[i]<0?-out[i]:out[i];if(x>peak)peak=x;}
 frames-=n;}
 return peak;
}
static void check_glide(void){
 init(&s,0);s.mono=1;s.tempo=120;s.g=(Graph){0};
 s.g.n[0]=make_node(ADD);
 int glide=attach(&s.g,0,GLIDE,0),osc=attach(&s.g,glide,OSC,0),dry=attach(&s.g,0,OSC,1);
 assert(valid(&s.g));s.g.n[glide].p[0].v=100;
 Voice*v=&s.v[0];
 note_event(&s,0,60,100);play(1);
 assert(v->state[osc].ph[0]==tuning(60));
 note_event(&s,1,50,100);play(1);
 assert(v->state[osc].ph[0]==tuning(50));
 note_event(&s,0,72,100);play(1);
 assert(v->state[osc].ph[0]==tuning(60) && v->state[dry].ph[0]==tuning(72));
 assert(v->note==72 && !v->glide_offset);
 v->age=22050;v->state[osc].ph[0]=0;play(1);
 assert(v->state[osc].ph[0]==tuning(66));
 v->age=44100;v->state[osc].ph[0]=0;play(1);
 assert(v->state[osc].ph[0]==tuning(72));
 s.g.n[osc]=make_node(FM);s.g.n[glide].p[2].v=50;
 s.g.n[glide].p[1].v=50;
 note_event(&s,0,60,100);play(1);
 assert(v->state[osc].ph[0]==tuning(66) && v->state[glide].low==5512);
 note_event(&s,0,60,0);assert(!v->gate);
 panic_all(&s);note_event(&s,0,48,100);play(1);
 assert(v->state[osc].ph[0]==tuning(48));
 s.g.n[0]=make_node(WAIT);s.g.n[0].in[0]=glide;s.g.n[0].count=1;
 s.g.n[0].p[1].v=50;s.g.n[0].p[2].v=25;
 s.g.n[dry]=(Node){0};assert(valid(&s.g));
 note_event(&s,0,60,100);play(5512);
 assert(!v->state[osc].ph[0]);play(1);
 assert(v->state[osc].ph[0]==tuning(54));play(5512);
 assert(v->state[osc].ph[0]==tuning(54));
 puts("PASS: Glide isolated pitch, MIDI history, midpoint, FM6, Sync, Wait and retrigger");
}
int main(void){
 check_glide();
 init(&s,0);s.tempo=120;s.mac[0]=50;
 memcpy(&s.g,factory_patches[22-FIRST_FACTORY_SLOT],sizeof s.g);
 memcpy(s.mac,factory_patches[22-FIRST_FACTORY_SLOT]+sizeof s.g,8);assert(valid(&s.g));
 note_event(&s,0,60,100);
 int osc[3],num=0;
 for(int i=0;i<16;i++)if(s.g.n[i].kind==OSC)osc[num++]=i;
 assert(num==3);
 assert(play(3000)>.001f);
 assert(s.readout.value[osc[0]][3]>0 && !s.readout.value[osc[1]][3] && !s.readout.value[osc[2]][3]);
 play(6000);assert(s.readout.value[osc[1]][3]>0&&!s.readout.value[osc[2]][3]);
 play(8000);assert(s.readout.value[osc[2]][3]>0);
 assert(s.v[0].history[0].key && !s.v[0].history[1].key);
 note_event(&s,0,64,100);play(1000);
 assert(s.v[1].history[0].tick==3 && s.v[0].history[0].tick>60);
 note_event(&s,0,60,100);play(2000);assert(!s.readout.value[osc[2]][3]);
 puts("PASS independent notes, shared ADSR, three arrivals and clean retrigger");

 // A wait longer than a short key press must retain both gate edges.
 init(&s,0);s.g=(Graph){0};
 s.g.n[0]=make_node(WAIT);s.g.n[0].p[0].v=50;
 int env=attach(&s.g,0,ENV,0);
 attach(&s.g,env,OSC,0);
 s.g.n[env].p[3].v=0;
 note_event(&s,0,60,110);assert(!play(1000));
 note_event(&s,0,60,0);assert(!play(10025));
 assert(play(1000)>.01f);assert(!play(256));
 play(45000);assert(!sounding_count(&s));

 // Two extra attacks at sixteenth-note intervals, each half as loud.
 s.g.n[0].p[1].v=50;s.g.n[0].p[2].v=50;s.g.n[0].p[3].v=50;
 note_event(&s,0,60,110);assert(!play(1000));note_event(&s,0,60,0);
 int gap=timing_frames(120,0,.5f);assert(gap==5512);
 assert(!play(gap-1000));float peak=play(1000);
 for(int i=0;i<2;i++){
  assert(!play(gap-1000));float next=play(1000);
  assert(next>peak*.49f && next<peak*.51f);peak=next;
 }
 assert(!play(66000));assert(!sounding_count(&s));
 assert(!s.v[0].history[0].key);
 note_event(&s,0,60,100);play(128);panic_all(&s);
 assert(!play(25000));
 puts("PASS delayed key-up, repeats, decay, retirement and panic");

 // Taps with feedback own a separate ring. Recover from a wrap with no
 // previous voice's data, including non-tile-aligned render lengths.
 init(&s,0);memcpy(&s.g,factory_patches[22-FIRST_FACTORY_SLOT],sizeof s.g);
 memcpy(s.mac,factory_patches[22-FIRST_FACTORY_SLOT]+sizeof s.g,8);
 s.g.n[8].p[2].v=50;note_event(&s,0,60,100);
 play(87511);assert(s.v[0].history[1].key && !s.v[0].history[2].key);
 note_event(&s,0,60,100);play(257);assert(!s.readout.value[7][3]);
 puts("PASS feedback isolation and history wrap");
}
