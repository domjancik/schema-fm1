/* One row per beat, one cell per sixteenth. On playback only redraw
   the two cells where the playhead changed. */
static void sequence_cell(int i,int head,int full){
 int value=i<CURRENT_LENGTH?CURRENT_STEPS[i]:0;
 int next=recording && !LIVE && i==CURRENT_LENGTH;
 int timed=TAKE.count || capturing();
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
  if(!timed){
   cv_rect(x+3,y+26,48,2,lit?grid_edge[0]:GRID_BG);
   cv_rect(x+3,y+26,3+note*45/127,2,lit?GRID_BG:GRID_MINT);
  }
 }else if(next){
  cv_rect(x+3,y+26,48,2,RGB(255,160,107));
  cv_text(x+21,y+6,&FONT_B,"+",RGB(255,160,107));
 }else if(!timed && i<CURRENT_LENGTH)cv_text(x+18,y+9,&FONT_XS,"REST",ink);
 else cv_rect(x+25,y+15,9,1,lit?GRID_BG:GRID_MUTED);
 if(timed && (!capturing() || i<=head)){
  int row=0;
  for(int j=0;j<TAKE.count;j++){
   TimedNote n=TAKE.notes[j];
   int a=n.on-i*RESOLUTION,b=n.off-i*RESOLUTION;
   if(a>=RESOLUTION || b<=0)continue;
   int left=bound(a,0,RESOLUTION)*48/RESOLUTION;
   int right=(bound(b,0,RESOLUTION)*48+RESOLUTION-1)/RESOLUTION;
   cv_rect(x+3+left,y+27-2*row,right-left,2,lit?GRID_BG:GRID_MINT);
   if(row<2)row++;
  }
 }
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
  cv_text(119,6,&FONT_XS,recording?(LIVE && !capturing()?"ARM":"REC"):playing?"PLAY":arp?"ARP":"STOP",recording?RGB(255,160,107):GRID_MINT);
  grid_fig(179,5,TAKE.count || capturing()?TAKE.count:CURRENT_LENGTH,&FONT_B,C_WHITE);
  cv_text(199,6,&FONT_XS,TAKE.count || capturing()?"/ 32":"/ 16",GRID_MUTED);
  cv_rect(0,27,240,1,RGB(48,64,61));
  cv_blit(0,0);
  cv_begin(240,144,GRID_BG);
  for(int i=0;i<16;i++)sequence_cell(i,head,1);
  cv_blit(0,28);
  cv_begin(240,68,GRID_BG);
  cv_rect(0,0,240,1,RGB(48,64,61));
  cv_text(7,5,&FONT_XS,follows_midi()?"MIDI":routes.out?"SEND":"K1 BPM",GRID_MUTED);
  cv_text(62,5,&FONT_XS,"K2 PAT",GRID_MUTED);
  cv_text(114,5,&FONT_XS,arp?"K3 ARP":"K3 REC",GRID_MUTED);
  cv_text(182,5,&FONT_XS,LIVE?"K4 LEN":"SEL MIDI",GRID_MUTED);
  if(follows_midi() && !clock_tempo)cv_text(7,21,&FONT_B,"---",C_WHITE);
  else grid_fig(7,21,external_sync?clock_tempo:mem.tempo,&FONT_B,GRID_MINT);
  grid_fig(62,21,mem.seq+1,&FONT_B,C_WHITE);
  cv_text(114,21,&FONT_B,arp?styles[mem.style]:LIVE?"Real":"Step",GRID_MINT);
  if(LIVE)grid_fig(182,21,LIMIT,&FONT_B,C_WHITE);
  else cv_text(182,23,&FONT_XS,external_sync?midi_ports[clock_port+1]:follows_midi()?"WAIT":routes.out?"SEND":"INT",C_WHITE);
  const char *hint=LIVE?"REC arm   PLAY loop   SEL MIDI":"REC replace    PLAY loop    SAVE";
  if(playing)hint=CURRENT_LENGTH?"EDIT sound    PLAY stop    SAVE":"Clock only     PLAY stop";
  if(recording){
   if(!LIVE)hint="ENV rest   LFO undo   PLAY loop";
   else if(!capturing())hint=follows_midi()?"Waiting for MIDI clock":"Play a note or ENV for silence";
   else hint=TAKE.count==32?"Full    REC end    PLAY loop":"REC end    PLAY loop    Auto loop";
  }
  if(trial.active && !recording)hint=playing?"EDIT sound    PLAY stop":"REC record    PLAY loop    SEL MIDI";
  cv_text(7,47,&FONT_XS,syn.failed?"SAVE FAILED":hint,C_WHITE);
  cv_blit(0,172);
 }else if(head!=previous && !audio_stats.open){
  if(previous>=0)sequence_cell(previous,head,0);
  if(head>=0)sequence_cell(head,head,0);
 }
 previous=head;
}
static void midi_render(void){
 cv_begin(240,28,GRID_BG);
 cv_rect(7,8,3,12,GRID_MINT);
 cv_text(15,5,&FONT_B,"MIDI",C_WHITE);
 cv_text(69,6,&FONT_XS,playing?"PLAY":arp?"ARP":recording?"REC":"",GRID_MINT);
 cv_text(151,6,&FONT_XS,"SEL   Sequence",GRID_MUTED);
 cv_blit(0,0);
 cv_begin(240,144,GRID_BG);
 static const char *const title[]={"Input port","Channel","Clock in","Clock out"};
 const char *choice[]={midi_ports[routes.input],"Omni",clock_sources[routes.source],clock_outputs[routes.out]};
 for(int i=0;i<4;i++){
  int y=i*36;
  cv_rect(6,y,228,33,i<2?grid_fill[0]:grid_fill[2]);
  cv_text(13,y+9,&FONT_XS,"K",GRID_MUTED);grid_fig(21,y+9,i+1,&FONT_XS,GRID_MUTED);
  cv_text(42,y+7,&FONT_B,title[i],C_WHITE);
  if(i==1 && routes.channel)grid_fig(141,y+7,routes.channel,&FONT_B,GRID_MINT);
  else cv_text(141,y+7,&FONT_B,choice[i],GRID_MINT);
 }
 cv_blit(0,28);
 cv_begin(240,68,GRID_BG);
 cv_text(8,6,&FONT_XS,external_sync?"Following":follows_midi()?"Waiting for":routes.out?"Send clock":"Internal",GRID_MUTED);
 if(external_sync || follows_midi())cv_text(80,6,&FONT_XS,external_sync?midi_ports[clock_port+1]:clock_sources[routes.source],GRID_MINT);
 if(!follows_midi() || clock_tempo){
  grid_fig(161,5,follows_midi()?clock_tempo:mem.tempo,&FONT_B,C_WHITE);
  cv_text(196,7,&FONT_XS,"BPM",GRID_MUTED);
 }
 cv_text(8,26,&FONT_XS,trial.active?"Practice: clock I/O is muted":routes.out?"PLAY sends Start, clock and Stop":routes.source==CLOCK_AUTO?"Auto follows the first clock":follows_midi()?"Start from the external device":"External clock ignored",C_WHITE);
 cv_text(8,47,&FONT_XS,trial.active?"SEL  sequence   HOME  play":syn.failed?"SAVE FAILED":"SAVE settings    HOME sound",GRID_MINT);
 cv_blit(0,172);
}
