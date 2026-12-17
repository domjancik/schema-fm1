/* Numeric values follow the synth immediately. Only the bars and the
   focus tint interpolate, with one short blit per changing row. */
static int perf_ease(int from,int to){
 int d=to-from;
 return from+(d>0?(d+2)/3:(d-2)/3);
}
static void perf_render(int full){
 static int width[4],heat[4],moving;
 unsigned now=plat_ms();
 if(!full && (!moving || now-perf.last<16 || audio_stats.open))return;
 int snap=!perf.last;
 perf.last=now;moving=0;
 int factory=-1;
 if(!syn.bank)for(unsigned i=0;i<sizeof factory_patches/sizeof *factory_patches;i++)
  if(!memcmp(&syn.g,factory_patches[i],sizeof syn.g)){factory=i;break;}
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
 for(int r=0;r<4;r++){
  int selected=r==perf.row,lane=syn.bank*4+r,value=syn.mac[lane];
  int end=value*210/100,h=selected?12:0;
  if(!full && width[r]==end && heat[r]==h)continue;
  width[r]=snap?end:perf_ease(width[r],end);
  heat[r]=snap?h:perf_ease(heat[r],h);
  moving|=width[r]!=end || heat[r]!=h;
  int idx=selected?perf.target:0;
  Destination d=destination(r,idx);
  Node*n=d.id<0?0:syn.g.n+d.id;
  int t=heat[r],f=d.field;
  uint16_t ink=n?C_WHITE:GRID_MUTED;
  cv_begin(240,47,GRID_BG);
  cv_rect(6,1,228,45,RGB(22+t,32+2*t,32+2*t));
  if(selected)cv_rect(6,1,2,45,GRID_MINT);
  cv_text(13,4,&FONT_XS,"M",GRID_MINT);grid_fig(23,4,lane+1,&FONT_XS,GRID_MINT);
  const char*name=factory>=0?factory_macros[factory][r]:0;
  cv_text(40,2,&FONT_B,!n?"Unmapped":name?name:fields[n->kind][f],ink);
  grid_fig(value==100?200:value>=10?208:216,2,value,&FONT_B,n?GRID_MINT:GRID_MUTED);
  cv_rect(14,22,210,3,GRID_BG);
  if(width[r])cv_rect(14,22,width[r],3,n?(selected?GRID_MINT:grid_edge[0]):RGB(57,68,66));
  if(n){
   int x=14,layer=layer_index_for(&syn.g,d.id);
   if(layer>=0){
    cv_text(x,28,&FONT_XS,"L",GRID_MINT);grid_fig(x+7,28,layer+1,&FONT_XS,GRID_MINT);x+=19;
   }
   const char*kind=kinds[n->kind];
   cv_text(x,28,&FONT_XS,kind,ink);x+=text_w(&FONT_XS,kind);
   int copies=0,ordinal=0;
   for(int j=0;j<16;j++)if(syn.g.n[j].kind==n->kind){copies++;ordinal+=j<=d.id;}
   if(copies>1){grid_fig(x+2,28,ordinal,&FONT_XS,ink);x+=ordinal>9?15:9;}
   cv_text(x+5,28,&FONT_XS,fields[n->kind][f],GRID_MUTED);
   float v=node_value(&syn,n,f);
   const char*label=choice_label_at(&syn.g,d.id,f,v);
   if(!label)label=property_units(n->kind,f,v);
   if(!label)label=unit_text(v,0,"");
   int right=225;
   if(d.count>1){
    right-=37;
    grid_fig(right,28,idx+1,&FONT_XS,GRID_MUTED);
    cv_text(right+13,28,&FONT_XS,"/",GRID_MUTED);
    grid_fig(right+20,28,d.count,&FONT_XS,GRID_MUTED);
   }
   int at=right-text_w(&FONT_XS,label)-3;
   cv_text(at,28,&FONT_XS,label,GRID_MINT);
   if(tune_field(n,f)?tune_part(n,1)>tune_part(n,2):endpoint(n->p[f],1)>endpoint(n->p[f],2)){
    cv_line(at-10,32,at-5,37,RGB(255,178,111));
    cv_rect(at-9,37,5,1,RGB(255,178,111));cv_rect(at-5,33,1,5,RGB(255,178,111));
   }
  }
  cv_blit(0,28+47*r);
 }
 if(full){
  cv_begin(240,24,GRID_BG);
  cv_text(8,5,&FONT_XS,syn.failed?"SAVE FAILED":"ALGO targets    EDIT jump    SEL close",GRID_MUTED);
  cv_blit(0,216);
 }
}
