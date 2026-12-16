#include <stdint.h>
#include "app/voice_cost.h"
#include "core.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
extern int schema_mix_block(Synth*,float*,int,uint32_t(*)(void),uint32_t,uint32_t);
static void nulltx(int a,int b){(void)a;(void)b;}
static void patch(Synth*s,int n,int fm){
 init(s,nulltx);memset(&s->g,0,sizeof s->g);s->fb.mode=2;
 s->g.n[0]=make_node(fm?FM:OSC);s->g.root=0;
 if(!fm){int p=wrap(&s->g,0,MUL);attach(&s->g,p,OSC,1);attach(&s->g,p,OSC,2);s->g.n[2].p[0].v=58;s->g.n[3].p[0].v=39;}
 wrap(&s->g,s->g.root,ENV);
 for(int i=0;i<n;i++)note_event(s,0,53+i,104);
}
static volatile float consumed;
static double run(int fast,int n,int fm){
 Synth s;patch(&s,n,fm);float out[128],sum=0;clock_t start=clock();
 for(int k=0;k<3500;k++){
  if(fast)schema_mix_block(&s,out,128,0,0,0);
  else for(int i=0;i<128;i++)out[i]=mix_sample(&s);
  sum+=out[k&127];
 }
 consumed=sum;return (clock()-start)*1e3/CLOCKS_PER_SEC;
}
static void compare(Synth a){
 Synth b=a;float out[128];float error=0;
 for(int k=0;k<128;k++){
  if(k==37){a.pitch=b.pitch=1.03f;a.mac[1]=b.mac[1]=77;}
  if(k==89){for(int j=0;j<12;j++)a.v[j].gate=b.v[j].gate=0;}
  schema_mix_block(&b,out,128,0,0,0);
  for(int j=0;j<128;j++){float delta=fabsf(mix_sample(&a)-out[j]);if(delta>error)error=delta;}
 }
 if(error>.0001f)fprintf(stderr,"DSP mismatch %g\n",error);
 assert(error<.0001f);
}
static void envelope_cutoff(void){
 Synth s;init(&s,nulltx);s.g=(Graph){0};
 s.g.n[0]=make_node(FILTER);
 int osc=attach(&s.g,0,OSC,0);s.g.n[osc].p[1].v=33;
 int env=free_id(&s.g);
 Node *e=&s.g.n[env];*e=make_node(ENV);
 e->p[0].v=10;e->p[1].v=10;e->p[2].v=25;e->p[3].v=10;
 s.g.n[0].p[0]=(Param){50,9+env,10,90};
 assert(valid(&s.g));note_event(&s,0,60,127);
 compare(s);
 float out[128];
 schema_mix_block(&s,out,128,0,0,0);
 float attack=resolved_at(&s,0,0);assert(attack>32 && attack<34);
 for(int i=0;i<3;i++)schema_mix_block(&s,out,100,0,0,0);
 assert(resolved_at(&s,0,0)>86);
 for(int i=0;i<10;i++)schema_mix_block(&s,out,128,0,0,0);
 assert(fabsf(resolved_at(&s,0,0)-30)<.01f);
 note_event(&s,0,60,0);schema_mix_block(&s,out,128,0,0,0);
 assert(resolved_at(&s,0,0)==10);
 // An attached signal is still multiplied, even when that signal is zero.
 int source=attach(&s.g,env,MACRO,0);s.mac[0]=0;
 assert(source>=0);note_event(&s,0,60,127);schema_mix_block(&s,out,128,0,0,0);
 assert(resolved_at(&s,0,0)==10);
 puts("PASS: standalone ADSR cutoff attack, decay, sustain, release and connected zero input");
}
static uint32_t ticks;
static uint32_t test_clock(void){ticks+=100;return ticks;}
int main(int argc,char**argv){
 envelope_cutoff();
 VoiceCostWindow window={0};
 assert(cost_tenths_percent(window)==-1);
 record_voice_cost(&window,360,1000,1);
 assert(cost_tenths_percent(window)==360);
 record_voice_cost(&window,540,1000,2);
 assert(cost_tenths_percent(window)==300);

 if(argc==2){Synth demo;patch(&demo,1,0);FILE*f=fopen(argv[1],"wb");assert(f);fwrite(&demo.g,sizeof demo.g,1,f);fwrite(demo.mac,8,1,f);fputc(demo.algorithm,f);fclose(f);return 0;}
 Synth s;for(int i=0;i<4;i++){patch(&s,3,0);s.g.n[0].p[1].v=i*33;compare(s);}
 patch(&s,1,0);
 Node *osc=&s.g.n[0];
 for(int v=0;v<=100;v++){
  osc->p[0].v=v;
  assert(node_value(&s,osc,0)==CENTER_CT+100*((int)(v*.48f+.5f)-24));
 }
 tune_enable(osc);tune_write(osc,0,CENTER_CT+695);
 tune_write(osc,1,CENTER_CT-250);tune_write(osc,2,CENTER_CT+250);
 osc->p[0].lane=26;
 assert(mapped_value(osc,0,0)==CENTER_CT+445);
 assert(mapped_value(osc,0,1)==CENTER_CT+945);
 assert(mapped_value(osc,0,.5f)==CENTER_CT+695);
 compare(s);
 osc->in[3]=TUNE_TAG+1;assert(mapped_value(osc,0,1)==CENTER_CT+995);
 osc->in[3]=TUNE_TAG+2;assert(mapped_value(osc,0,1)==CENTER_CT+695);
 osc->in[3]=TUNE_TAG;tune_write(osc,0,CENTER_CT-7);
 set_source(&osc->p[0],9+free_id(&s.g));
 s.g.n[driver_id(osc->p[0])]=make_node(LFO);assert(valid(&s.g));compare(s);
 puts("PASS: old tuning, cent offsets, semitone and octave resolution, relative driver DSP");
 patch(&s,2,1);for(int i=0;i<32;i++){s.algorithm=i;compare(s);}
 patch(&s,1,1);wrap(&s.g,s.g.root,FILTER);wrap(&s.g,s.g.root,GAIN);
 int a=wrap(&s.g,s.g.root,ADD);attach(&s.g,a,MIDI,1);attach(&s.g,a,MACRO,2);attach(&s.g,a,LFO,3);
 s.g.n[a].p[0].lane=2;compare(s);
 int drive=wrap(&s.g,s.g.root,RETIRED_DRIVE);attach(&s.g,drive,LFO,1);assert(upgrade_graph(&s.g));compare(s);
 patch(&s,5,0);float out[128];int kept=schema_mix_block(&s,out,128,test_clock,0,360);
 assert(kept>0&&kept<5&&sounding_count(&s)==kept&&s.voice_limit==kept&&s.sheds==5-kept);
 for(int i=0;i<8;i++)note_event(&s,0,72+i,95);
 assert(sounding_count(&s)==kept && s.steals==8);
 patch(&s,1,0);schema_mix_block(&s,out,128,0,0,0);note_event(&s,0,53,0);
 for(int i=0;i<32;i++)schema_mix_block(&s,out,128,0,0,0);
 assert(sounding_count(&s)==0);
 puts("PASS: reference audio, silent envelope retirement, deadline guard and admission cap.");
 for(int f=0;f<2;f++)for(int v=1;v<=8;v*=4){
  double old[3],now[3];
  for(int i=0;i<3;i++){old[i]=run(0,v,f);now[i]=run(1,v,f);}
  for(int i=0;i<3;i++)for(int j=i+1;j<3;j++){if(old[i]>old[j]){double t=old[i];old[i]=old[j];old[j]=t;}if(now[i]>now[j]){double t=now[i];now[i]=now[j];now[j]=t;}}
  printf("%s | %d voices | %.1f ms reference | %.1f ms block | %.2fx\n",f?"FM6 > ADSR":"3 Osc > Multiply > ADSR",v,old[1],now[1],old[1]/now[1]);
 }
}
