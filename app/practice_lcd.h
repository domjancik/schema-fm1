static void practice_menu(void){
 cv_begin(240,128,GRID_BG);
 cv_rect(7,8,3,12,GRID_MINT);
 cv_text(15,5,&FONT_B,"Practice",C_WHITE);
 cv_text(138,7,&FONT_XS,"GLO  exit",GRID_MUTED);
 cv_text(9,29,&FONT_XS,"Use a temporary sound. Your patch",C_WHITE);
 cv_text(9,44,&FONT_XS,"returns when you press GLO.",GRID_MUTED);
 for(int i=0;i<COURSE_COUNT;i++){
  if(i==2){cv_blit(0,0);cv_begin(240,112,GRID_BG);}
  int y=i<2?66+31*i:31*(i-2),focus=i==trial.course;
  cv_rect(7,y,226,28,focus?GRID_MINT:grid_fill[0]);
  grid_fig(15,y+6,i+1,&FONT_XS,focus?GRID_BG:GRID_MUTED);
  cv_text(35,y+4,&FONT_B,courses[i].name,focus?GRID_BG:C_WHITE);
 }
 cv_text(9,68,&FONT_XS,trial.blocked?"Stop playback or finish editing":"SELECT  lesson    PLAY  begin",GRID_MINT);
 cv_text(9,88,&FONT_XS,"SEL  back to guide",GRID_MUTED);
 cv_blit(0,128);
}
static void practice_prompt(void){
 int count=courses[trial.course].count;
 cv_begin(240,28,GRID_BG);
 cv_rect(0,0,240,25,grid_fill[0]);
 if(practice_free()){
  cv_text(7,5,&FONT_B,syn.edit?"Free edit":syn.page==MACRO_PAGE?"Macros":"Free play",GRID_MINT);
  cv_text(86,6,&FONT_XS,syn.edit?"HOME play":syn.page==MACRO_PAGE?(syn.bank?"M5-8":"M1-4"):"EDIT grid",C_WHITE);
  cv_text(163,6,&FONT_XS,"GLO restore",C_WHITE);
  cv_blit(0,0);return;
 }
 grid_fig(6,5,trial.step+1,&FONT_XS,GRID_MINT);
 cv_text(24,5,&FONT_XS,cue()->prompt,C_WHITE);
 cv_rect(0,25,240*(trial.step+1)/count,3,GRID_MINT);
 cv_blit(0,0);
}
