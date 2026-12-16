#include <assert.h>
#include <stdio.h>
#include "core.h"
#include "app/master_types.h"
#define PLAT_POOL
enum {EN_SELECT,EN_ALGO,EN_PRESET,EN_K1,EN_K2,EN_K3,EN_K4};
static MasterChain chain;
#include "app/master_fx.h"
#include "app/units.h"

static void check_echo(int type,int tone){
 chain=(MasterChain){1,{{type,100,tone}}};
 reset_master();
 unsigned stride=type==6?LONG_DELAY_STRIDE:1;
 unsigned expected=master_delay_tap(tone)*stride;
 process_fx(.5f);
 unsigned heard=0;
 for(unsigned i=1;i<=expected+2*stride;i++){
  float sample=process_fx(0);
  if(!heard && sample>.0001f)heard=i;
 }
 assert(heard>=expected && heard<expected+2*stride);
 printf("%s %s: first repeat at sample %u\n",effects[type],master_units(chain.stage[0]),heard);
}
static void check_master_capacity(void){
 chain=(MasterChain){3,{{3,100,10},{0,100,10},{5,100,80}}};
 master_sel=0;reset_master();
 int delay=master_state[1].line,room=master_state[2].line;
 assert(delay>=0 && room>=0 && delay!=room);
 for(int t=0;t<7;t++){
  master_turn(EN_K2,t-chain.stage[0].type);
  assert(chain.stage[0].type==t);
  assert(chain.waiting==time_effect(t) && line_count(&chain)==2);
 }
 assert(chain_valid(&chain));
 float sample=process_fx(.5f);
 assert(sample==.5f*.55f*.55f); /* Only the two active wet paths. */
 assert(master_state[0].line==-1 && master_state[2].valid==1);
 master_turn(EN_K4,1);
 assert(chain.waiting==2 && master_state[0].line==delay && master_state[2].line==room);
 reset_master(); /* Same leases on recall, even with a waiter before Reverb. */
 assert(chain.waiting==2);
 process_fx(.5f);
 master_sel=0;master_turn(EN_K1,-100);
 assert(!chain.waiting && master_state[1].line==delay && master_state[1].valid==0);
 assert(master_state[2].line==room && master_state[2].valid==1);
 master_turn(EN_K1,80);
 assert(chain.waiting==1);
 master_sel=1;master_remove();
 assert(!chain.waiting && master_state[0].line==delay && master_state[1].valid==1);
 master_sel=0;master_insert();master_turn(EN_K2,-2);
 assert(chain.waiting==2);
 master_sel=2;master_turn(EN_K2,-2);
 assert(!chain.waiting && master_state[1].line==room);
 puts("PASS: master RAM bypass, recall, move and automatic activation");
}
int main(void){
 check_master_capacity();
 for(int type=0;type<=6;type+=6){
  check_echo(type,0);check_echo(type,67);check_echo(type,100);
 }
 assert(!strcmp(master_units((MasterStage){6,100,100}),"743.0 ms"));
 assert(!strcmp(property_units(DELAY_FX,0,100),"185.0 ms"));
 assert(!strcmp(property_units(LFO,0,100),"30.05 Hz"));
 assert(!strcmp(property_units(ENV,0,100),"1000 ms"));
 assert(!strcmp(property_units(OSC,0,0),"-48.00 st"));
 assert(!strcmp(property_units(OSC,0,CENTER_CT+705),"7.05 st"));
 assert(!strcmp(property_units(OSC,0,CENTER_CT-7),"-0.07 st"));
}
