/* Block renderer. Only the audio thread owns the plan and scratch buffers. */
#ifndef PLAT_HOST
#define APP_NAME "Sound-1"
void *memcpy(void*,const void*,unsigned);
void *memset(void*,int,unsigned);
int memcmp(const void*,const void*,unsigned);
#endif
#include "../core.h"
#define TILE 32
#define BLOCK_MAX 128
typedef struct {
 Graph graph;
 uint8_t macros[8],order[16],layer[16];int count,algo,ready;
 struct Coeff {float p[4],a,b,c,d,attack,decay,release,freq,ratio[6];int wave;float transpose;} c[16];
} RenderPlan;
static RenderPlan plan;
static float lanes[16][TILE],trace[BLOCK_MAX];
static void prepare(Synth*s){
 if(plan.ready&&plan.algo==s->algorithm&&!memcmp(&plan.graph,&s->g,sizeof(Graph))&&!memcmp(plan.macros,s->mac,8))return;
 plan.graph=s->g;memcpy(plan.macros,s->mac,8);plan.algo=s->algorithm;plan.ready=1;plan.count=0;
 uint8_t stack[16];int sp=0;plan.layer[s->g.root]=0;stack[sp++]=s->g.root;
 while(sp){
  int id=stack[--sp];Node*n=&s->g.n[id];plan.order[plan.count++]=id;
  if(n->kind!=WAIT && n->kind!=GLIDE && !driven(n))for(int i=0;i<n->count;i++){plan.layer[n->in[i]]=n->kind==LAYERS?i:plan.layer[id];stack[sp++]=n->in[i];}
  struct Coeff*k=plan.c+id;
  for(int j=0;j<4;j++)k->p[j]=node_value(s,n,j);
  k->a=k->p[0]*.01f;k->b=k->p[1]*.01f;k->c=k->p[2]*.01f;k->d=k->p[3]*.01f;
  if(n->kind==ENV){k->attack=1/(1+44100*k->a*k->a);k->decay=1/(1+11025*k->b*k->b);k->release=1/(1+44100*k->d*k->d);}
  if(n->kind==OSC||n->kind==LFO){k->wave=(int)((n->kind==OSC?k->b:k->d)*3+.5f);k->transpose=(k->p[0]-CENTER_CT)*.01f;k->freq=(.05f+k->a*k->a*30)/44100;}
  if(n->kind==FILTER)k->freq=.004f+.7f*k->a*k->a;
  if(n->kind==FM)for(int j=0;j<6;j++)k->ratio[j]=(!j||((s->algorithm>>(j-1))&1))?1+j*.002f:1+(int)(k->b*7+.5f);

 }
}
static float wrapped_sine(float ph){
 float x=ph*4-2,y=x*(x<0?-x:x)-2*x;
 return y*(.775f+.225f*(y<0?-y:y));
}
static void voice_block(Synth*s,Voice*v,int frames,float*out,int first){
 if(!v->gate&&!v->release_age)v->release_age=v->age+1;
 for(int off=0;off<frames;off+=TILE){
  int m=frames-off;if(m>TILE)m=TILE;
  static const float zero[TILE]={0};
  for(int t=plan.count-1;t>=0;t--){
   int id=plan.order[t];Node*n=&plan.graph.n[id];struct Coeff*k=plan.c+id;State*z=v->state+id;
   float*y=lanes[id];const float*x=n->count?lanes[n->in[0]]:zero;
   z->effective=k->p[0];
   if(n->kind>=SATURATE && n->kind<=REVERB_FX && !driven(n)){
    int slot=n->kind>=CHORUS_FX?fx_slot(&plan.graph,id):0;
    for(int i=0;i<m;i++)y[i]=run_effect(v,id,n->kind,slot,x[i],k->a,k->b,k->c);
   }else switch((driven(n)||n->kind==WAIT||n->kind==GLIDE)?-1:n->kind){
   case LAG:{
    unsigned age=v->age;s->layer_index=plan.layer[id];
    for(int i=0;i<m;i++){v->age=age+i;y[i]=control_lag(s,v,id,x[i],k->a,k->b,k->c,k->d);}
    v->age=age;s->layer_index=0;break;}
   case ABOVE:{
    int src=plan.layer[id]-1-bound((int)(k->p[0]+.5f),0,2);
    if(src<0)memset(y,0,m*sizeof(float));else memcpy(y,lanes[plan.graph.n[plan.graph.root].in[src]],m*sizeof(float));
    break;}
   case LAYERS:{
    memset(y,0,m*sizeof(float));for(int l=0;l<n->count;l++){const float*in=lanes[n->in[l]];float gain=k->p[l]*.01f;
     if(gain)for(int i=0;i<m;i++)y[i]+=in[i]*gain;}break;}
   case -1:{
    /* Only the driven subtree needs sample-rate property overrides. Its
       siblings and downstream processors still use the block kernels. */
    unsigned age=v->age;s->fb.voice_chosen=!first;
    for(int i=0;i<m;i++){
     if(first&&s->fb.mode==2)s->fb.trace=trace[off+i];
     s->layer_index=plan.layer[id];for(int l=0;l<s->layer_index;l++)s->layer_signal[l]=lanes[plan.graph.n[plan.graph.root].in[l]][i];
     s->readout.capture=first && off+i==frames-1;
     v->age=age+i;y[i]=render_node(s,v,id,-1,0);
     if(first&&s->fb.mode==2)trace[off+i]=s->fb.trace;
    }
    s->readout.capture=0;s->layer_index=0;v->age=age;continue;
   }
   case OSC:case LFO:{
    int osc=n->kind==OSC;float inc=osc?glide_tuning(v->note,k->transpose)*s->pitch:k->freq,ph=z->ph[0];
    float width=osc?k->c:.5f;
    for(int i=0;i<m;i++){
     ph+=inc;if(ph>=1)ph-=1;
     float val=k->wave==0?wrapped_sine(ph):k->wave==1?2*ph-1:k->wave==2?(ph<width?1:-1):1-4*(ph>.5f?ph-.5f:.5f-ph);
     y[i]=osc?val*k->d:unit(k->c+.5f*val*k->b);
    }z->ph[0]=ph;break;}
   case ADD:case MUL:{
    if(!n->count){memset(y,0,m*sizeof *y);break;}
    for(int i=0;i<m;i++)y[i]=n->kind==ADD?x[i]*k->a:x[i];
    for(int j=1;j<n->count;j++){const float*src=lanes[n->in[j]];
     if(n->kind==MUL)for(int i=0;i<m;i++)y[i]*=src[i];
     else for(int i=0;i<m;i++)y[i]+=src[i]*k->p[j]*.01f;
    }for(int i=0;i<m;i++)y[i]=limit(y[i]*.03125f)*32;break;}
   case ENV:{
    float env=z->env;int stage=z->stage;
    for(int i=0;i<m;i++){
     if(!v->gate)env=unit(env-k->release);else if(!stage){env+=k->attack;if(env>=1){env=1;stage=1;}}
     else env+=(k->c-env)*k->decay;
     y[i]=x[i]*env;
    }z->env=env;z->stage=stage;break;}
   case FM:{
    float inc[6];for(int j=0;j<6;j++)inc[j]=v->inc*s->pitch*k->ratio[j];
    for(int i=0;i<m;i++){
     float mix=0,mod=n->count?x[i]:z->last*k->c*.45f,dec=1/(1+(v->age+(unsigned)i)*k->d*.00028f);
     for(int j=5;j>=0;j--){z->ph[j]=cycle(z->ph[j]+inc[j]);float val=sine(z->ph[j]+mod*k->a*1.7f);
      if(j==5)z->last=val;if(!j||((s->algorithm>>(j-1))&1)){mix+=val;mod=0;}else mod=val*dec;}
     y[i]=mix*.36f;
    }break;}
   case FILTER:{
    float low=z->low,band=z->band,q=1.35f-1.2f*k->b;
    for(int i=0;i<m;i++){low=limit(low+k->freq*band);float high=x[i]-low-q*band;band=limit(band+k->freq*high);y[i]=k->c<.33f?low:k->c<.66f?band:high;}
    z->low=low;z->band=band;break;}
   case GAIN:for(int i=0;i<m;i++)y[i]=x[i]*k->a;break;
   case MIDI:case MACRO:{
    float val=n->kind==MACRO?unit(k->c+k->b*s->mac[(int)(k->a*7+.5f)]*.01f):
     unit(k->d+k->c*(k->a<.33f?v->velocity:(k->a<.66f?s->pressure:s->cc[(int)(k->b*127+.5f)])/127.f));
    for(int i=0;i<m;i++)y[i]=val;break;}
   default:memset(y,0,m*sizeof *y);break;
   }
   if(s->fb.mode){float pk=s->fb.peaks[id];for(int i=0;i<m;i++){float a=y[i]<0?-y[i]:y[i];if(a>pk)pk=a;}s->fb.peaks[id]=pk;
    if(first&&s->fb.mode==2&&s->sel==id)memcpy(trace+off,y,m*sizeof(float));}
  }
  float*x=lanes[s->g.root];for(int i=0;i<m;i++){v->last_sample=x[i]*v->velocity*v->fade;out[off+i]+=v->last_sample;if(!v->gate && v->age+i+1>=v->release_age+v->linger)v->fade=unit(v->fade-.00002268f);}
  v->age+=m;if(!v->gate && (!v->fade||(s->g.n[s->g.root].kind==ENV&&!v->state[s->g.root].env))){v->fade=0;break;}
 }
}
/* Returning the processed count also lets timing adaptation distinguish silence. */
int schema_mix_block(Synth*s,float*out,int n,uint32_t (*clock24)(void),uint32_t start,uint32_t budget){
 if(n<1||n>BLOCK_MAX)return 0;
 s->readout.valid=0;
 memset(out,0,n*sizeof(float));if(s->fb.mode==2)memset(trace,0,n*sizeof(float));
 Voice*pool[12];int num=0;
 for(int i=0;i<12;i++)if(s->v[i].fade){
  Voice*v=s->v+i;int j=num++;while(j&&victim_first(pool[j-1],v)){pool[j]=pool[j-1];j--;}pool[j]=v;
 }
 unsigned worst=0;int done=0;
 if(num)prepare(s);
 for(int i=0;i<num;i++){
  unsigned now=clock24?clock24():0;
  if(i&&clock24 && now-start+worst>=budget){
   for(int j=i;j<num;j++){retire_voice(s,pool[j]);s->sheds++;}
   s->voice_limit=i;break;
  }
  voice_block(s,pool[i],n,out,i==0);done++;
  if(clock24){unsigned dt=clock24()-now;if(dt>worst)worst=dt;}
 }
 if(s->fb.mode==2)for(int i=0;i<n;i++){s->fb.trace=trace[i];feedback_history(s);}
 float r=s->residual;for(int i=0;i<n;i++){out[i]=(out[i]+r)*.22f;r*=.94f;if(r<.00001f&&r>-.00001f)r=0;}s->residual=r;
 return done;
}
