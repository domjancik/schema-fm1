/* Touching-card layout in leaf columns and parent-relative rows.
   Every node is visited once in each pass. No dynamic allocation. */
typedef struct { int col[16], row[16], span[16], order[16], count, rows, cols; } Grid;
static Grid grid_measure_from(const Graph *g,int root) {
  Grid a={0};
  a.order[a.count++]=root;
  for(int j=0;j<a.count;j++){
    int id=a.order[j];const Node *n=&g->n[id];
    for(int k=0;k<n->count;k++){
      int child=n->in[k];a.order[a.count++]=child;a.row[child]=a.row[id]+1;
      if(a.rows<a.row[child])a.rows=a.row[child];
    }
  }
  for(int j=a.count-1;j>=0;j--){
    int id=a.order[j];const Node*n=&g->n[id];
    if(!n->count)a.span[id]=1;
    for(int k=0;k<n->count;k++)a.span[id]+=a.span[n->in[k]];
  }
  for(int j=0;j<a.count;j++){
    int id=a.order[j],col=a.col[id];const Node*n=&g->n[id];
    for(int k=0;k<n->count;k++){int ch=n->in[k];a.col[ch]=col;col+=a.span[ch];}
    a.row[id]=a.rows-a.row[id];
  }
  a.rows++;a.cols=a.span[root];return a;
}
static inline Grid grid_measure(const Graph*g){return grid_measure_from(g,g->root);}
static void grid_follow(int *offset,int at,int size,int visible,int total){
  if(size>visible){if(*offset<at||*offset+visible>at+size)*offset=at+(size-visible)/2;}
  else if(at<*offset)*offset=at;
  else if(at+size>*offset+visible)*offset=at+size-visible;
  *offset=bound(*offset,0,total>visible?total-visible:0);
}
static void grid_select(int id){
 if(id<0 || id==syn.sel)return;
 syn.sel=id;syn.field=0;syn.slot=syn.g.n[id].count;syn.failed=0;
}
/* Reverse a root-first, right-to-left walk to get each input subtree
   from left to right, followed by the block it feeds. */
static void grid_turn(int delta,int root){
 uint8_t stack[16],order[16];int depth=0,len=0,here=0;
 stack[depth++]=root;
 while(depth){
  int id=stack[--depth];const Node*n=&syn.g.n[id];
  if(id==syn.sel)here=len;
  order[len++]=id;
  for(int i=0;i<n->count;i++)stack[depth++]=n->in[i];
 }
 grid_select(order[(here+len-delta%len)%len]);
}
static void grid_input_turn(int delta){
 const Node*n=&syn.g.n[syn.sel];int count=n->count,edge=input_edge(&syn);
 int gap=bound(syn.slot,0,count);
 if(syn.mark>=0 || free_id(&syn.g)<0 || !count){
  syn.slot=bound(gap+delta,0,count);return;
 }
 /* Full parents still accept a wrapper. Skip their unavailable inner gaps.
    Going past either end restores ordinary Insert on the selected parent. */
 if(count==cap(n->kind)){
  int at=edge>=0?edge:delta<0?count:-1;
  at=bound(at+delta,-1,count);
  syn.slot=at<0?0:at==count?count:EDGE_BASE+at;
 }else{
  int at=bound((edge>=0?2*edge+1:2*gap)+delta,0,2*count);
  syn.slot=at/2+(at%2?EDGE_BASE:0);
 }
}
static void grid_navigate(uint32_t hits){
 int at=0,sel=syn.sel,parent=parent_id(&syn.g,sel,&at);
 Node*n=&syn.g.n[sel];
 if((hits&(1u<<B_REC))&&n->count)grid_select(n->in[input_edge(&syn)>=0?input_edge(&syn):bound(syn.slot,0,n->count-1)]);
 else if((hits&(1u<<B_PLAY))&&parent>=0){grid_select(parent);syn.slot=at;}
 else if(parent>=0){
   Node*p=&syn.g.n[parent];
   int delta=!!(hits&(1u<<B_SEQ))-!!(hits&(1u<<B_ARP));
   if(delta)grid_select(p->in[bound(at+delta,0,p->count-1)]);
 }
}
