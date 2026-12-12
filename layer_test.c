#include "core.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
extern int schema_mix_block(Synth*,float*,int,uint32_t(*)(void),uint32_t,uint32_t);
static void tx(int a,int b){(void)a;(void)b;}
int main(void){
 Synth s;init(&s,tx);memset(&s.g,0,sizeof s.g);
 /* Upper layer emits .25 with its mix level zero. Lower layer drives Gain
    from 10 to 90 using that signal and feeds it a constant 1. */
 s.g.n[0]=make_node(LAYERS);int top=attach(&s.g,0,MACRO,0),low=attach(&s.g,0,RETIRED_DRIVE,1);
 int gain=attach(&s.g,low,GAIN,0),src=attach(&s.g,gain,MACRO,0),above=attach(&s.g,low,ABOVE,1);
 s.g.n[top].p[2].v=25;s.g.n[src].p[2].v=100;s.g.n[low].p[1].v=10;s.g.n[low].p[2].v=90;s.g.n[0].p[0].v=0;
 assert(upgrade_graph(&s.g));assert(valid(&s.g));note_event(&s,0,60,127);Synth r=s;float out[128];
 schema_mix_block(&s,out,128,0,0,0);
 for(int i=0;i<128;i++){assert(fabsf(out[i]-.3f*.22f)<1e-6f);assert(fabsf(out[i]-mix_sample(&r))<1e-6f);}
 s.g.n[above].p[0].v=1;schema_mix_block(&s,out,128,0,0,0);assert(fabsf(out[0]-.1f*.22f)<1e-6f);
 /* Direct Above must read each sample of this voice, also through intermediate stacks. */
 init(&s,tx);memset(&s.g,0,sizeof s.g);s.g.n[0]=make_node(LAYERS);
 int osc=attach(&s.g,0,OSC,0),mid=attach(&s.g,0,MACRO,1),last=attach(&s.g,0,ABOVE,2);
 s.g.n[mid].p[2].v=100;s.g.n[0].p[0].v=s.g.n[0].p[1].v=0;s.g.n[last].p[0].v=1;
 note_event(&s,0,65,100);note_event(&s,1,76,110);Synth expected=s;expected.g.root=osc;
 schema_mix_block(&s,out,128,0,0,0);for(int i=0;i<128;i++)assert(fabsf(out[i]-mix_sample(&expected))<1e-6f);
 assert(s.v[0].state[osc].ph[0]==expected.v[0].state[osc].ph[0]);
 assert(move_branch(&s.g,mid,0,0));schema_mix_block(&s,out,128,0,0,0);
 assert(fabsf(out[0]-.22f*(210.f/127.f))<1e-6f);
 /* Verify both attached fields against an independent, literal pulse oscillator.
    L1 sends .25, Width receives .75 from its own LFO with Depth zero. */
 init(&s,tx);memset(&s.g,0,sizeof s.g);s.g.n[0]=make_node(LAYERS);
 int u=attach(&s.g,0,MACRO,0),o=attach(&s.g,0,OSC,1);
 s.g.n[0].p[0].v=0;s.g.n[u].p[2].v=25;s.g.n[o].p[1].v=67;
 s.g.n[3]=make_node(ABOVE);s.g.n[4]=make_node(LFO);s.g.n[4].p[1].v=0;s.g.n[4].p[2].v=75;
 s.g.n[o].p[3]=(Param){99,9+3,20,100};s.g.n[o].p[2]=(Param){10,9+4,0,100};
 assert(valid(&s.g));note_event(&s,0,78,127);
 expected=s;expected.g.root=o;expected.g.n[o].p[3]=(Param){40,0,0,100};
 expected.g.n[o].p[2]=(Param){75,0,0,100};
 for(int j=0;j<4;j++){schema_mix_block(&s,out,128,0,0,0);
  for(int i=0;i<128;i++)assert(fabsf(out[i]-mix_sample(&expected))<1e-6f);}
 /* A nested Macro driving LFO.Offset must give the same 75% pulse width. */
 s.g.n[5]=make_node(MACRO);s.g.n[5].p[2].v=50;
 s.g.n[4].p[2]=(Param){0,9+5,50,100};assert(valid(&s.g));
 schema_mix_block(&s,out,128,0,0,0);
 for(int i=0;i<128;i++)assert(fabsf(out[i]-mix_sample(&expected))<1e-6f);
 s.edit=1;s.sel=o;s.field=3;
 schema_mix_block(&s,out,128,0,0,0);
 assert(fabsf(resolved_parameter(&s)-40)<1e-5f && s.g.n[o].p[3].v==99);
 s.field=2; /* All mapped properties come from the same rendered sample. */
 assert(fabsf(resolved_parameter(&s)-75)<1e-5f);
 panic_all(&s);schema_mix_block(&s,out,128,0,0,0);assert(resolved_parameter(&s)<0);
 s.g.n[o].p[2]=(Param){88,1,100,20};s.mac[0]=25;
 assert(fabsf(resolved_parameter(&s)-80)<1e-5f);
 puts("PASS: selected post-range value, nested mapping, idle and inverted macro");
 puts("PASS: nested driver on LFO.Offset controls Osc.Width");
 s.g.n[o].p[2].lane=9+3;assert(!valid(&s.g));s.g.n[o].p[2].lane=9+o;assert(!valid(&s.g));
 puts("PASS: simultaneous pulse width and layer-driven level, unique ownership, cycle rejection");
 puts("PASS: per-voice same-sample tap, offset, reorder, single evaluation");
 puts("PASS: muted upper layer drives separate stack, missing source is zero, block/reference agreement");
}
