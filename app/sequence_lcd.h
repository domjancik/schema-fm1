/* One row per beat, one cell per sixteenth. On playback only redraw
   the two cells where the playhead changed. */
static void sequence_cell(int i,int head,int full){
 int value=i<CURRENT_LENGTH?CURRENT_STEPS[i]:0;
 int next=recording && i==CURRENT_LENGTH;
 int lit=i==head;
 uint16_t bg=lit?GRID_MINT:value?grid_fill[0]:RGB(26,35,34);
 uint16_t ink=lit?GRID_BG:value?C_WHITE:GRID_MUTED;
 int x=full?6+(i%4)*58:0,y=full?4+(i/4)*35:0;
 if(full)cv_rect(x,y,54,31,bg);
 else cv_begin(54,31,bg);
 grid_fig(x+3,y+2,i+1,&FONT_XS,lit?GRID_BG:GRID_MUTED);
 if(value){
  static const char names[]="C C#D D#E F F#G G#A A#B ";
  int note=value-1,oct=note/12-1;
  char label[5]={names[note%12*2],0};
  int j=1;
  if(names[note%12*2+1]=='#')label[j++]='#';
  if(oct<0)label[j++]='-';
  label[j++]=(char)('0'+(oct<0?-oct:oct));
  cv_text(x+18,y+5,&FONT_B,label,ink);
  cv_rect(x+3,y+26,48,2,lit?grid_edge[0]:GRID_BG);
  cv_rect(x+3,y+26,3+note*45/127,2,lit?GRID_BG:GRID_MINT);
 }else if(next){
  cv_rect(x+3,y+26,48,2,RGB(255,160,107));
  cv_text(x+21,y+6,&FONT_B,"+",RGB(255,160,107));
 }else cv_rect(x+25,y+15,9,1,GRID_MUTED);
 if(!full)cv_blit(6+(i%4)*58,32+(i/4)*35);
}
static void sequence_render(int full){
 static int previous=-1;
 int head=playhead;
 if(full){
  cv_begin(240,28,GRID_BG);
  cv_rect(7,8,3,12,GRID_MINT);
  cv_text(15,5,&FONT_B,"Sequence",C_WHITE);
  grid_fig(88,5,mem.seq+1,&FONT_B,GRID_MINT);
  cv_text(119,6,&FONT_XS,recording?"REC":playing?"PLAY":arp?"ARP":"STOP",recording?RGB(255,160,107):GRID_MINT);
  grid_fig(179,5,CURRENT_LENGTH,&FONT_B,C_WHITE);
  cv_text(199,6,&FONT_XS,"/ 16",GRID_MUTED);
  cv_rect(0,27,240,1,RGB(48,64,61));
  cv_blit(0,0);
  cv_begin(240,144,GRID_BG);
  for(int i=0;i<16;i++)sequence_cell(i,head,1);
  cv_blit(0,28);
  cv_begin(240,68,GRID_BG);
  cv_rect(0,0,240,1,RGB(48,64,61));
  cv_text(7,5,&FONT_XS,external_sync?"MIDI CLOCK":"K1  TEMPO",GRID_MUTED);
  cv_text(134,5,&FONT_XS,"K2  PATTERN",GRID_MUTED);
  if(external_sync && !clock_tempo)cv_text(7,21,&FONT_B,"...",C_WHITE);
  else grid_fig(7,21,external_sync?clock_tempo:mem.tempo,&FONT_B,GRID_MINT);
  cv_text(41,24,&FONT_XS,"BPM",C_WHITE);
  grid_fig(134,21,mem.seq+1,&FONT_B,GRID_MINT);
  cv_text(159,24,&FONT_XS,recording?"LOCKED":"/ 16",GRID_MUTED);
  cv_text(7,47,&FONT_XS,syn.failed?"SAVE FAILED":recording?"Play notes   REC ends   PLAY loops":playing?"EDIT sound    PLAY stop    SAVE":CURRENT_LENGTH?"PLAY loop    REC replace    SAVE":"REC to start    One key per step",C_WHITE);
  cv_blit(0,172);
 }else if(head!=previous && !audio_stats.open){
  if(previous>=0)sequence_cell(previous,head,0);
  if(head>=0)sequence_cell(head,head,0);
 }
 previous=head;
}
