static int driver_scope(const Graph*g,int id,int*owner,int*field){
 int at;while(id>=0){int up=parent_id(g,id,&at);if(up<0){*owner=driver_owner(g,id,field);return *owner>=0?id:-1;}id=up;}return -1;
}
static int leave_driver(void){
 int owner,field;
 if(driver_scope(&syn.g,syn.sel,&owner,&field)<0)return 0;
 grid_select(owner);syn.field=field;return 1;
}
static int open_driver(void){
 Graph*g=&syn.g;int id=syn.sel,f=syn.field;
 Node*n=g->n+id;if(f>=param_count(n)||n->kind==LAYERS)return 0;
 int root=driver_id(n->p[f]);
 if(root<0){int k=syn.choice;root=free_id(g);if(root<0)return 0;
  if(k==LAYERS || k==RETIRED_DRIVE || k==ADD || (tune_field(n,f) && k!=ENV))k=LFO;
  if(k==LAG){int count=0;for(int i=0;i<16;i++)count+=g->n[i].kind==LAG;if(count>=LAG_LINES)return 0;}
  if(buffered_fx(k)){int count=0;for(int i=0;i<16;i++)count+=buffered_fx(g->n[i].kind);if(count>=2)return 0;}
  syn.undo=*g;g->n[root]=make_node(k);n->p[f].lane=9+root;
 }
 grid_select(root);return 1;
}
static int detach_scope(void){
 int owner,field,root=driver_scope(&syn.g,syn.sel,&owner,&field);unsigned seen=0;
 if(root<0||!walk(&syn.g,root,&seen))return 0;
 syn.undo=syn.g;syn.g.n[owner].p[field].lane=0;
 for(int i=0;i<16;i++)if(seen&(1u<<i))syn.g.n[i]=(Node){0};
 grid_select(owner);syn.field=field;syn.mark=-1;return 1;
}
static int layer_index_for(const Graph*g,int id){
 const Node*n=&g->n[g->root];if(n->kind!=LAYERS||id==g->root)return -1;
 int slot=0;while(id>=0){int up=parent_id(g,id,&slot);if(up==g->root)return slot;if(up<0)up=driver_owner(g,id,&slot);id=up;}return -1;
}
static int map_layer_above(void){
 Graph *g=&syn.g;
 int layer=layer_index_for(g,syn.sel);
 if(layer<1)return 0;
 Node *owner=&g->n[syn.sel];
 if(syn.field>=param_count(owner))return 0;
 Param *property=&owner->p[syn.field];
 int tap=driver_id(*property);
 int upper=g->n[g->root].in[layer-1];
 if(tap<0 || g->n[tap].kind!=ABOVE || g->n[tap].p[0].v || g->n[tap].p[0].lane){
  unsigned replaced=0;
  if(tap>=0){if(!walk(g,tap,&replaced))return 0;}
  else{tap=free_id(g);if(tap<0)return 0;}
  syn.undo=*g;
  for(int i=0;i<16;i++)if(replaced&(1u<<i))g->n[i]=(Node){0};
  g->n[tap]=make_node(ABOVE);
  property->lane=9+tap;
 }
 syn.mark=-1;grid_select(upper);return 1;
}
static int visible_root(void){
 int o,f,scope=driver_scope(&syn.g,syn.sel,&o,&f);if(scope>=0)return scope;
 int i=layer_index_for(&syn.g,syn.sel);return i<0?syn.g.root:syn.g.n[syn.g.root].in[i];
}
static void layer_switch(int delta){
 Node*n=&syn.g.n[syn.g.root];if(n->kind!=LAYERS)return;
 int size=n->count+1,pos=(layer_index_for(&syn.g,syn.sel)+1+size+delta%size)%size;
 grid_select(pos?n->in[pos-1]:syn.g.root);
}
static int layer_change(int remove){
 Graph*g=&syn.g,prior=*g;int root=g->root,index=layer_index_for(g,syn.sel),next=-1;
 if(remove){
  Node*n=&g->n[root];if(index<0||n->count<2)return 0;
  unsigned seen=0;if(!walk(g,n->in[index],&seen))return 0;cut_edge(n,index);
  for(int i=0;i<16;i++)if(seen&(1u<<i))g->n[i]=(Node){0};
  next=n->in[bound(index,0,n->count-1)];
 }else{
  if(g->n[root].kind!=LAYERS){root=wrap(g,root,LAYERS);index=0;}
  if(root>=0)next=attach(g,root,OSC,index<0?g->n[root].count:index+1);
 }
 if(next<0||!valid(g)){*g=prior;return 0;}
 syn.undo=prior;syn.mark=-1;grid_select(next);return 1;
}
