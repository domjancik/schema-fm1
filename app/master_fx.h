static const char *const effects[]={"Delay","Chorus","Phaser","Drive","Filter","Reverb","Long Delay"};
static const char *const master_field[]={"Time","Rate","Rate","Gain","Cutoff","Decay","Time"};
static int time_effect(int type){return type==0 || type==1 || type==5 || type==6;}
static int line_count(const MasterChain *c){
 int n=0;for(int i=0;i<c->count;i++)n+=time_effect(c->stage[i].type);return n;
}
static int chain_valid(const MasterChain *c){
 if(!c->count || c->count>MASTER_SLOTS)return 0;
 for(int i=0;i<c->count;i++)if(c->stage[i].type>6 || c->stage[i].wet>100 || c->stage[i].tone>100)return 0;
 return line_count(c)<=MASTER_LINES;
}
static unsigned master_delay_tap(unsigned tone){return 64+4032*tone/100;}
enum { LONG_DELAY_STRIDE=8 };
typedef struct {
 float phase;
 union {float z[5];struct {float sum,from,to;unsigned phase;} slow;};
 unsigned pos,valid;int line;
} MasterState;
static MasterState master_state[MASTER_SLOTS];
static PLAT_POOL int16_t master_line[MASTER_LINES][MASTER_SAMPLES];
static int master_sel;
static const char *master_notice;
static void reset_stage(int i){
 MasterState *s=&master_state[i];*s=(MasterState){.line=-1};
 if(time_effect(chain.stage[i].type)){
  int used=0;
  for(int j=0;j<chain.count;j++)if(j!=i && master_state[j].line>=0)used|=1<<master_state[j].line;
  s->line=(used&1)?1:0;
 }
}
static void reset_master(void){
 for(int i=0;i<MASTER_SLOTS;i++)master_state[i].line=-1;
 for(int i=0;i<chain.count;i++)reset_stage(i);
}
static float past_sample(const MasterState *s,unsigned delay){
 return delay>s->valid?0:master_line[s->line][(s->pos-delay)&(MASTER_SAMPLES-1)]/32768.f;
}
static float process_fx(float x){
 for(int i=0;i<chain.count;i++){
  MasterStage p=chain.stage[i];if(!p.wet)continue;
  MasterState *s=&master_state[i];float y=x;
  if(p.type==2 || p.type==1)s->phase=cycle(s->phase+.000001f+.00000016f*p.tone);
  if(p.type==2){
   float a=.5f+.35f*sine(s->phase);
   for(int j=0;j<4;j++){float t=s->z[j]-a*y;s->z[j]=y+a*t;y=t;}
   y=.5f*(x+y);
  }else if(p.type==3)y=limit((1.f+.08f*p.tone)*x);
  else if(p.type==4){s->z[4]+=(.002f+.0000312f*p.tone*p.tone)*(x-s->z[4]);y=s->z[4];}
  else if(p.type==6){
   s->slow.sum+=x;
   if(++s->slow.phase==LONG_DELAY_STRIDE){
    s->slow.phase=0;s->slow.from=s->slow.to;
    s->slow.to=past_sample(s,master_delay_tap(p.tone));
    float sample=s->slow.sum/LONG_DELAY_STRIDE+.45f*s->slow.to;
    master_line[s->line][s->pos]=(int16_t)(limit(sample)*32767);
    s->slow.sum=0;s->pos=(s->pos+1)&(MASTER_SAMPLES-1);
    if(s->valid<MASTER_SAMPLES)s->valid++;
   }
   float echo=s->slow.from+(s->slow.to-s->slow.from)*(s->slow.phase+1.f)/LONG_DELAY_STRIDE;
   y=.55f*x+.7f*echo;
  }else{
   unsigned d=p.type==1?(unsigned)(680+175*sine(s->phase)):p.type==0?master_delay_tap(p.tone):MASTER_SAMPLES;
   float past=past_sample(s,d),feedback=p.type==1?0:.45f;
   if(p.type==5){past=(past+past_sample(s,1777)+past_sample(s,2791))/3;feedback=.70f+.0026f*p.tone;}
   master_line[s->line][s->pos]=(int16_t)(limit(x+feedback*past)*32767);
   s->pos=(s->pos+1)&(MASTER_SAMPLES-1);if(s->valid<MASTER_SAMPLES)s->valid++;
   y=.55f*x+.7f*past;
  }
  x=limit(x+p.wet*.01f*(y-x));
 }
 return x;
}
static void master_turn(int e,int d){
 master_notice=0;
 MasterStage *p=&chain.stage[master_sel];
 if(e==EN_SELECT)master_sel=bound(master_sel+d,0,chain.count-1);
 if(e==EN_K1){p->wet=bound(p->wet+d,0,100);if(!p->wet)reset_stage(master_sel);}
 if(e==EN_K3)p->tone=bound(p->tone+d,0,100);
 if(e==EN_K2){
  int type=bound(p->type+d,0,6);
  /* Skip unavailable types, so a full pool cannot trap the picker. */
  if(!time_effect(p->type)&&line_count(&chain)==MASTER_LINES){
   type=bound(type,2,4);
   if(type==p->type)master_notice="Time FX RAM full";
  }
  if(type!=p->type){p->type=type;reset_stage(master_sel);}
 }
 if(e==EN_K4){
  int target=bound(master_sel+d,0,chain.count-1);
  while(master_sel!=target){
   int j=master_sel+(target>master_sel?1:-1);
   MasterStage tmp=chain.stage[j];chain.stage[j]=chain.stage[master_sel];chain.stage[master_sel]=tmp;
   MasterState state=master_state[j];master_state[j]=master_state[master_sel];master_state[master_sel]=state;
   master_sel=j;
  }
 }
}
static void master_insert(void){
 if(chain.count==MASTER_SLOTS){master_notice="Stage limit reached";return;}
 int i=++master_sel;
 for(int j=chain.count++;j>i;j--){chain.stage[j]=chain.stage[j-1];master_state[j]=master_state[j-1];}
 chain.stage[i]=(MasterStage){3,25,50};reset_stage(i);master_notice=0;
}
static void master_remove(void){
 if(chain.count==1){chain.stage[0].wet=0;reset_stage(0);master_notice="Dry output";return;}
 int i=master_sel;
 for(int j=i;j+1<chain.count;j++){chain.stage[j]=chain.stage[j+1];master_state[j]=master_state[j+1];}
 chain.count--;
 master_sel=bound(i,0,chain.count-1);master_notice=0;
}
