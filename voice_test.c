#include "core.h"
#include <assert.h>
#include <stdio.h>
static void no_tx(int n,int v){(void)n;(void)v;}
static int sounding(Synth*s){int n=0;for(int i=0;i<12;i++)n+=s->v[i].fade>0;return n;}
int main(void){
 Synth s;init(&s,no_tx);
 for(int i=0;i<16;i++){note_event(&s,0,60,100);assert(sounding(&s)==1);note_event(&s,0,60,0);}
 init(&s,no_tx);
 note_event(&s,1,60,100);note_event(&s,2,60,100);
 assert(sounding_count(&s)==2);
 midi(&s,0,176,64,127);note_event(&s,1,60,0);
 assert(s.v[0].deferred && s.v[0].gate);note_event(&s,1,60,110);
 assert(!s.v[0].deferred && sounding_count(&s)==2);midi(&s,0,176,64,0);
 note_event(&s,1,60,0);voice_budget(&s,1);
 assert(!s.v[0].fade && s.v[1].gate && s.sheds==1);
 note_event(&s,2,67,96);assert(sounding_count(&s)==1 && s.steals==1);
 puts("PASS: channels, sustain, release priority and cap");
 puts("PASS: repeated note reuses its release tail");
}
