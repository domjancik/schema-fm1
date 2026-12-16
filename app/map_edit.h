/* MAP edits a pending copy. EDIT and HOME cancel without touching the sound. */
static Node map_draft;
static void adjust_range(Node*n,int field,int part,int delta,int fine){
 Param *p=n->p+field;
 if(tune_field(n,field)){
  tune_enable(n);
  tune_write(n,part,tune_part(n,part)+delta*(fine?1:100));
  return;
 }
 int v=bound(endpoint(*p,part)+delta,relative(*p)?-100:0,100);
 if(relative(*p)){
  int signs=(p->lane/25-1)&~part;
  p->lane=source_id(*p)+25*(1+signs+(v<0?part:0));
 }
 if(part==1)p->lo=v<0?-v:v;else p->hi=v<0?-v:v;
}
static void map_turn(int e,int delta,int fine){
 int f=syn.field;
 Param *p=&map_draft.p[f];
 if(e==EN_SELECT){turn_map_source(delta);return;}
 if(e==EN_K1){
  int rel=delta>0;
  if(relative(*p)==rel)return;
  int pitch=tune_field(&map_draft,f);
  if(pitch)tune_enable(&map_draft);
  p->lane=source_id(*p)+25*rel;
  if(pitch){
   map_draft.in[3]=TUNE_TAG;
   int span=rel?12:2400;
   tune_write(&map_draft,1,CENTER_CT-span);
   tune_write(&map_draft,2,CENTER_CT+span);
  }else{
   p->lo=rel?25:0;p->hi=rel?25:100;
   if(rel)p->lane+=25;
  }
 }else if(e==EN_K2 && tune_field(&map_draft,f)){
  tune_enable(&map_draft);
  map_draft.in[3]=bound(map_draft.in[3]+delta,TUNE_TAG,TUNE_TAG+2);
 }else if(e==EN_K3 || e==EN_K4)adjust_range(&map_draft,f,e==EN_K3?1:2,delta,fine);
}
static void apply_draft(Node*n,int f){
 Param *p=n->p+f;
 int lane=source_id(*p);
 if(!lane)return;
 *p=map_draft.p[f];set_source(p,lane);
 if(tune_field(n,f))memcpy(n->in,map_draft.in,4);
}
