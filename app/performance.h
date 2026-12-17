enum { MACRO_PAGE=4 };
static struct {int row,target,tap;unsigned last;} perf;
typedef struct {int id,field,count;} Destination;
/* Direct assignments include parameters in nested drivers. A Macro
   source also listens to a lane without a property assignment. */
static Destination lane_target(int lane,int index){
 Destination d={-1,0,0};
 for(int i=0;i<16;i++){
  Node*n=syn.g.n+i;
  if(!n->kind)continue;
  for(int f=0;f<param_count(n);f++)if(source_id(n->p[f])==lane){
   if(!d.count || d.count==index){d.id=i;d.field=f;}
   d.count++;
  }
  if(n->kind==MACRO && !n->p[0].lane && (int)(n->p[0].v*.07f+.5f)==lane-1){
   if(!d.count || d.count==index){d.id=i;d.field=0;}
   d.count++;
  }
 }
 return d;
}
static Destination destination(int row,int index){
 return lane_target(4*syn.bank+row+1,index);
}
static void perf_first(void){
 perf.row=perf.target=0;perf.last=0;
 while(perf.row<3 && !destination(perf.row,0).count)perf.row++;
 if(!destination(perf.row,0).count)perf.row=0;
}
static void perf_turn(int e,int delta){
 if(e==EN_SELECT){
  syn.bank=bound(syn.bank+delta,0,1);perf_first();
 }else if(e==EN_ALGO){
  int len[4],total=0,pos=0;
  for(int i=0;i<4;i++){
   len[i]=destination(i,0).count;
   if(i==perf.row)pos=total+perf.target;
   total+=len[i];
  }
  if(!total)return;
  if(!len[perf.row] && delta>0)pos--;
  pos=(pos+delta%total+total)%total;
  for(int i=0;i<4;i++){
   if(pos<len[i]){perf.row=i;perf.target=pos;break;}
   pos-=len[i];
  }
 }else if(e>=EN_K1){
  if(perf.row!=e-EN_K1)perf.target=0;
  perf.row=e-EN_K1;
  int lane=4*syn.bank+perf.row;
  syn.mac[lane]=bound(syn.mac[lane]+delta,0,100);
 }
}
static void perf_edit(void){
 Destination d=destination(perf.row,perf.target);
 if(d.id>=0){grid_select(d.id);syn.field=d.field;}
}
