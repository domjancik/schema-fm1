/* Reuse the grid canvas in two bands. No framebuffer or lesson copies. */
static void guide_heading(void){
 const Lesson *p=lessons+guide.page;
 cv_rect(7,8,3,12,GRID_MINT);
 cv_text(15,5,&FONT_B,"Guide",C_WHITE);
 cv_text(68,7,&FONT_XS,chapters[p->chapter],GRID_MINT);
 grid_fig(189,6,guide.page+1,&FONT_XS,C_WHITE);
 cv_text(205,6,&FONT_XS,"/",GRID_MUTED);
 grid_fig(216,6,G_COUNT,&FONT_XS,GRID_MUTED);
 int count=sizeof chapters/sizeof *chapters;
 for(int i=0;i<count;i++){
  int x=7+i*226/count;
  cv_rect(x,27,7+(i+1)*226/count-x-3,2,i==p->chapter?GRID_MINT:grid_fill[0]);
 }
}
static void guide_footer(void){
 cv_rect(0,72,240,40,RGB(24,35,34));
 cv_text(8,76,&FONT_XS,"SELECT  page",C_WHITE);
 cv_text(116,76,&FONT_XS,"ALGO  chapter",C_WHITE);
 cv_text(8,94,&FONT_XS,guide.index?"SEL  read":"SEL  index",GRID_MINT);
 cv_text(83,94,&FONT_XS,"K1 practice",C_WHITE);
 cv_text(169,94,&FONT_XS,"GLO close",GRID_MINT);
}
static void guide_step(const Lesson*p,int i,int top){
 int y=top+4;
 cv_rect(8,y,17,17,grid_fill[0]);
 grid_fig(13,y+1,i+1,&FONT_XS,GRID_MINT);
 cv_text(31,top,&FONT_XS,p->lines[i*2],C_WHITE);
 cv_text(31,top+15,&FONT_XS,p->lines[i*2+1],GRID_MUTED);
}
static void guide_render(void){
 if(!guide.redraw)return;
 guide.redraw=0;
 if(trial.menu){practice_menu();return;}
 const Lesson*p=lessons+guide.page;
 int first=bound(guide.page-2,0,G_COUNT-6);
 for(int band=0;band<2;band++){
  cv_begin(240,band?112:128,GRID_BG);
  if(!band)guide_heading();
  if(guide.index){
   for(int i=0;i<6;i++){
    int y=36+i*24;
    if((y>=128)!=band)continue;
    y-=128*band;
    int page=first+i,on=page==guide.page;
    if(on)cv_rect(6,y-4,228,23,GRID_MINT);
    grid_fig(12,y,page+1,&FONT_XS,on?GRID_BG:GRID_MUTED);
    cv_text(38,y,&FONT_XS,lessons[page].title,on?GRID_BG:C_WHITE);
   }
  }else if(!band){
   cv_text(8,35,&FONT_B,p->title,C_WHITE);
   guide_step(p,0,57);guide_step(p,1,93);
  }else{
   guide_step(p,2,1);
   if(p->key>=0){
    /* Same stagger and octave break as the FM-1's first twelve keys. */
    static const uint8_t x[]={0,9,18,27,36,45,54,72,81,90,99,108};
    static const uint8_t high[]={0,1,0,1,0,1,0,0,1,0,1,0};
    for(int k=0;k<12;k++){
     int active=k==p->key;
     cv_rect(8+x[k],high[k]?38:52,15,12,active?GRID_MINT:high[k]?grid_fill[0]:RGB(61,81,78));
    }
    cv_text(143,42,&FONT_B,actions[p->key],GRID_MINT);
   }else cv_text(9,44,&FONT_XS,"Tap a button or edit key for help",GRID_MINT);
  }
  if(band)guide_footer();
  cv_blit(0,128*band);
 }
}
