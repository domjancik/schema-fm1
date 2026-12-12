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
int main(void){
 for(int type=0;type<=6;type+=6){
  check_echo(type,0);check_echo(type,67);check_echo(type,100);
 }
 assert(!strcmp(master_units((MasterStage){6,100,100}),"743.0 ms"));
 assert(!strcmp(property_units(DELAY_FX,0,100),"185.0 ms"));
 assert(!strcmp(property_units(LFO,0,100),"30.05 Hz"));
 assert(!strcmp(property_units(ENV,0,100),"1000 ms"));
 assert(!strcmp(property_units(OSC,0,0),"-24 st"));
}
