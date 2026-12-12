#include "core.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
extern int schema_mix_block(Synth*,float*,int,uint32_t(*)(void),uint32_t,uint32_t);
static void tx(int a,int b){(void)a;(void)b;}
static Synth s,reference;
int main(void){
 float block[128];
 for(int kind=SATURATE;kind<=REVERB_FX;kind++){
  init(&s,tx);memset(&s.g,0,sizeof s.g);s.g.n[0]=make_node(kind);
  int osc=attach(&s.g,0,OSC,0);assert(osc>=0 && valid(&s.g));
  note_event(&s,0,60,100);reference=s;int changed=0;
  for(int n=0;n<160;n++){schema_mix_block(&s,block,128,0,0,0);
   for(int i=0;i<128;i++){float expected=mix_sample(&reference);
    assert(isfinite(block[i])&&fabsf(block[i]-expected)<1e-5f);
    changed|=fabsf(block[i])>.0001f;
   }}
  assert(changed);
 }
 /* A full-wet delay must first produce silence, then reproduce the impulse.
    A new note must never read the previous voice's history. */
 Voice *voice=&s.v[0];memset(voice,0,sizeof *voice);float tail=0;
 for(int i=0;i<4096;i++){
  float value=run_effect(voice,0,DELAY_FX,0,i<16?.5f:0,.5f,0,1);
  if(i<1900)assert(value==0);if(value>tail)tail=value;
 }
 /* 128.25 delay-line samples splits the impulse 75/25. */
 assert(fabsf(tail-.375f)<.001f);
 memset(voice,0,__builtin_offsetof(Voice,fx_ring));
 for(int i=0;i<4096;i++)assert(run_effect(voice,0,DELAY_FX,0,0,.5f,0,1)==0);
 for(int kind=SATURATE;kind<=REVERB_FX;kind++)
  assert(run_effect(voice,0,kind,0,.3f,.4f,.5f,0)==.3f);
 memset(&s.g,0,sizeof s.g);s.g.n[0]=make_node(DELAY_FX);
 int chorus=attach(&s.g,0,CHORUS_FX,0);assert(valid(&s.g));
 attach(&s.g,chorus,REVERB_FX,0);assert(!valid(&s.g));
 for(int voices=1;voices<=4;voices+=3)for(int chain=0;chain<=1;chain++){
  init(&s,tx);memset(&s.g,0,sizeof s.g);s.g.n[0]=make_node(OSC);
  if(chain){wrap(&s.g,s.g.root,CHORUS_FX);wrap(&s.g,s.g.root,REVERB_FX);}
  for(int v=0;v<voices;v++)note_event(&s,0,60+v*3,100);
  clock_t start=clock();
  for(int n=0;n<2000;n++)schema_mix_block(&s,block,128,0,0,0);
  printf("host %d voices Osc%s: %.2f ms for 5.80 s audio\n",voices,chain?" + Chorus + Reverb":"",1000.*(clock()-start)/CLOCKS_PER_SEC);
 }
 puts("PASS: all effect blocks render and match the scalar engine");
}
