/* The 7-bit lane byte stores the source (0, macros 1..8, drivers 9..24).
   Groups 1..4 are relative, with sign bits for the From and To magnitudes.
   The oscillator has no child edges. For extended Tune, in[0..2] are the
   hundreds of biased cents, v/lo/hi the remainders. in[3] selects the grid.
   Old OSC nodes retain the original rounding, including modulated Tune. */
enum { TUNE_TAG=96, CENTER_CT=4800, FULL_CT=9600 };
static inline int source_id(Param p){return p.lane<25?p.lane:p.lane%25;}
static inline int relative(Param p){return p.lane>=25;}
static inline void set_source(Param *p,int source){
 p->lane=source?p->lane-source_id(*p)+source:0;
}
static inline int tune_field(const Node*n,int f){return n->kind==OSC && f==0;}
static inline int extended(const Node*n){return n->kind==OSC && n->in[3]>=TUNE_TAG;}
static inline int raw_part(Param p,int j){return !j?p.v:j==1?p.lo:p.hi;}
static inline int endpoint(Param p,int j){
 int v=raw_part(p,j);
 return j && relative(p) && ((p.lane/25-1)&j)?-v:v;
}
static inline int tune_part(const Node*n,int j){
 int v=raw_part(n->p[0],j);
 return extended(n)?100*n->in[j]+v:CENTER_CT+100*((int)(v*.48f+.5f)-24);
}
static inline void tune_write(Node*n,int j,int ct){
 Param *p=n->p;
 ct=bound(ct,0,FULL_CT);
 n->in[j]=ct/100;
 if(!j)p->v=ct%100;else if(j==1)p->lo=ct%100;else p->hi=ct%100;
}
static inline void tune_enable(Node*n){
 if(extended(n))return;
 for(int j=0;j<3;j++)tune_write(n,j,tune_part(n,j));
 n->in[3]=TUNE_TAG+(n->p[0].lane!=0);
}
static inline int manual_value(const Node*n,int f){
 return tune_field(n,f)?tune_part(n,0):n->p[f].v;
}
static inline float mapped_value(const Node*n,int f,float t){
 Param p=n->p[f];
 if(tune_field(n,f) && extended(n)){
  float low=tune_part(n,1);
  float ct=low+(tune_part(n,2)-low)*t;
  if(relative(p))ct+=tune_part(n,0)-CENTER_CT;
  int step=n->in[3]==TUNE_TAG+1?100:n->in[3]==TUNE_TAG+2?1200:0;
  if(step){
   float delta=ct-(relative(p)?tune_part(n,0):CENTER_CT);
   ct+=step*(int)(delta/step+(delta<0?-.5f:.5f))-delta;
  }
  return ct<0?0:ct>FULL_CT?FULL_CT:ct;
 }
 float v;
 if(relative(p)){
  int lo=endpoint(p,1);
  v=p.v+lo+(endpoint(p,2)-lo)*t;
  return v<0?0:v>100?100:v;
 }
 v=p.lo+(p.hi-p.lo)*t;
 return tune_field(n,f)?CENTER_CT+100*((int)(v*.48f+.5f)-24):v;
}
static inline int pitch_valid(const Node*n){
 if(!extended(n))return 1;
 if(n->in[3]>TUNE_TAG+2 || n->p[0].lane>=50)return 0;
 for(int i=0;i<3;i++)if(raw_part(n->p[0],i)>99 || tune_part(n,i)>FULL_CT)return 0;
 return 1;
}
