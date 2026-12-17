/* Numeric values follow the synth immediately. Only the bars and the
   focus tint interpolate, with one short blit per changing row. */
static int perf_ease(int from,int to){
 int d=to-from;
 return from+(d>0?(d+2)/3:(d-2)/3);
}
static void perf_render(int full){
 static int width[8],heat[8],moving;
 unsigned now=plat_ms();
 if(!full && (!moving || now-perf.last<16 || audio_stats.open))return;
 int snap=!perf.last,focus=syn.bank*4+perf.row;
 perf.last=now;moving=0;
 if(full){
  cv_begin(240,28,GRID_BG);
  cv_rect(7,8,3,12,GRID_MINT);cv_text(15,5,&FONT_B,"Macros",C_WHITE);
  grid_fig(80,6,mem.current+1,&FONT_XS,GRID_MUTED);
  for(int j=0;j<2;j++){
   int x=130+53*j;
   cv_rect(x,4,49,20,syn.bank==j?GRID_MINT:grid_fill[0]);
   cv_text(x+9,7,&FONT_XS,j?"M5-8":"M1-4",syn.bank==j?GRID_BG:C_WHITE);
  }
  cv_blit(0,0);
 }
 for(int lane=0;lane<8;lane++){
  int selected=lane==focus,active=lane/4==syn.bank,value=syn.mac[lane];
  int end=value*218/100,h=selected?14:active?5:0;
  if(!full && width[lane]==end && heat[lane]==h)continue;
  width[lane]=snap?end:perf_ease(width[lane],end);
  heat[lane]=snap?h:perf_ease(heat[lane],h);
  moving|=width[lane]!=end || heat[lane]!=h;
  int idx=selected?perf.target:0;
  Destination d=lane_target(lane+1,idx);
  if(idx>=d.count)idx=0;
  Node*n=d.id<0?0:syn.g.n+d.id;
  int t=heat[lane],f=d.field;
  uint16_t ink=n?C_WHITE:GRID_MUTED,tint=active?GRID_MINT:GRID_MUTED;
  cv_begin(240,22,GRID_BG);
  cv_rect(6,0,228,21,RGB(20+t,29+2*t,29+2*t));
  if(active)cv_rect(6,0,2,21,selected?GRID_MINT:grid_edge[0]);
  cv_text(12,2,&FONT_XS,"M",tint);grid_fig(22,2,lane+1,&FONT_XS,tint);
  grid_fig(value==100?210:value>=10?216:222,2,value,&FONT_XS,n?tint:GRID_MUTED);
  cv_rect(11,18,218,2,GRID_BG);
  if(width[lane])cv_rect(11,18,width[lane],2,n?(active?GRID_MINT:grid_edge[0]):RGB(57,68,66));
  if(!n)cv_text(40,2,&FONT_XS,"Unmapped",GRID_MUTED);
  else{
   int x=36,layer=layer_index_for(&syn.g,d.id);
   if(layer>=0){
    cv_text(x,2,&FONT_XS,"L",tint);grid_fig(x+7,2,layer+1,&FONT_XS,tint);x+=18;
   }
   const char*kind=kinds[n->kind];
   cv_text(x,2,&FONT_XS,kind,ink);x+=text_w(&FONT_XS,kind);
   int copies=0,ordinal=0;
   for(int j=0;j<16;j++)if(syn.g.n[j].kind==n->kind){copies++;ordinal+=j<=d.id;}
   if(copies>1){grid_fig(x+1,2,ordinal,&FONT_XS,ink);x+=ordinal>9?14:8;}
   float v=node_value(&syn,n,f);
   const char*label=choice_label_at(&syn.g,d.id,f,v);
   if(!label)label=property_units(n->kind,f,v);
   if(!label)label=unit_text(v,0,"");
   int at=196-text_w(&FONT_XS,label);
   cv_text(at,2,&FONT_XS,label,tint);
   const char*field=fields[n->kind][f];
   if(x+5+text_w(&FONT_XS,field)<at)cv_text(x+4,2,&FONT_XS,field,ink);
   if(d.count>1)cv_text(28,2,&FONT_XS,"+",GRID_MINT);
   if(tune_field(n,f)?tune_part(n,1)>tune_part(n,2):endpoint(n->p[f],1)>endpoint(n->p[f],2)){
    cv_line(199,6,204,11,RGB(255,178,111));
    cv_rect(200,11,5,1,RGB(255,178,111));cv_rect(204,7,1,5,RGB(255,178,111));
   }
  }
  cv_blit(0,28+22*lane);
 }
 if(full){
  Destination d=destination(perf.row,perf.target);
  const char*name=0;
  if(focus<4 && d.count)for(unsigned i=0;i<sizeof factory_patches/sizeof *factory_patches;i++)
   if(!memcmp(&syn.g,factory_patches[i],sizeof syn.g)){name=factory_macros[i][focus];break;}
  cv_begin(240,36,GRID_BG);
  cv_text(8,2,&FONT_XS,syn.failed?"SAVE FAILED":name?name:d.count?fields[syn.g.n[d.id].kind][d.field]:"No target",GRID_MINT);
  if(d.count){
   cv_text(135,2,&FONT_XS,"Target",GRID_MUTED);
   grid_fig(177,2,perf.target<d.count?perf.target+1:1,&FONT_XS,C_WHITE);
   cv_text(194,2,&FONT_XS,"/",GRID_MUTED);grid_fig(207,2,d.count,&FONT_XS,C_WHITE);
  }
  cv_text(8,19,&FONT_XS,"SELECT bank    ALGO target    EDIT jump",GRID_MUTED);
  cv_blit(0,204);
 }
}
