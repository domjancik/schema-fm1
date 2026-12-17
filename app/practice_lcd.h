static void practice_menu(void){
 cv_begin(240,128,GRID_BG);
 cv_rect(7,8,3,12,GRID_MINT);
 cv_text(15,5,&FONT_B,"Practice",C_WHITE);
 grid_fig(174,6,trial.course+1,&FONT_XS,GRID_MINT);
 cv_text(194,6,&FONT_XS,"/",GRID_MUTED);grid_fig(207,6,COURSE_COUNT,&FONT_XS,C_WHITE);
 cv_text(9,29,&FONT_XS,"Temporary sound, patterns and FX.",C_WHITE);
 cv_text(9,44,&FONT_XS,"GLO restores your session.",GRID_MUTED);
 int first=bound(trial.course-1,0,COURSE_COUNT-4);
 for(int row=0;row<4;row++){
  if(row==2){cv_blit(0,0);cv_begin(240,112,GRID_BG);}
  int i=first+row,y=row<2?66+31*row:31*(row-2),focus=i==trial.course;
  cv_rect(7,y,221,28,focus?GRID_MINT:grid_fill[0]);
  grid_fig(14,y+6,i+1,&FONT_XS,focus?GRID_BG:GRID_MUTED);
  cv_text(35,y+4,&FONT_B,courses[i].name,focus?GRID_BG:C_WHITE);
  cv_rect(231,y,2,28,focus?GRID_MINT:grid_fill[0]);
 }
 cv_text(9,68,&FONT_XS,trial.blocked?"Stop playback or finish editing":"SELECT  lesson    PLAY  begin",GRID_MINT);
 cv_text(9,88,&FONT_XS,"ALGO  skip 4      SEL  guide",GRID_MUTED);
 cv_blit(0,128);
}
static void practice_prompt(void){
 int count=courses[trial.course].count;
 cv_begin(240,28,GRID_BG);
 cv_rect(0,0,240,25,grid_fill[0]);
 if(practice_free()){
  cv_text(7,5,&FONT_B,syn.edit?"Free edit":syn.page==MACRO_PAGE?"Macros":syn.page==1?"Free FX":syn.page==2?"Free seq":syn.page==3?"MIDI":"Free play",GRID_MINT);
  cv_text(86,6,&FONT_XS,syn.edit?"HOME play":syn.page==MACRO_PAGE?(syn.bank?"M5-8":"M1-4"):syn.page==3?"Clock muted":recording?"REC":playing?"Playing":"EDIT grid",C_WHITE);
  cv_text(163,6,&FONT_XS,"GLO restore",C_WHITE);
  cv_blit(0,0);return;
 }
 grid_fig(6,5,trial.step+1,&FONT_XS,GRID_MINT);
 cv_text(24,5,&FONT_XS,cue()->prompt,C_WHITE);
 cv_rect(0,25,240*(trial.step+1)/count,3,GRID_MINT);
 cv_blit(0,0);
}
