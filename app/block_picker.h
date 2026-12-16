/* The live audition owns syn.undo as its immutable starting graph.
   Only the displaced undo slot needs extra graph storage. */
static struct {
 Graph undo;
 int active,quick,op,sel,field,slot,mark,choice,index;
 unsigned allowed;
 uint8_t last[3];
} picker;
static const uint8_t pick_order[]={
 OSC,FM,LFO,MIDI,MACRO,ABOVE,
 GAIN,ENV,COMPRESS_FX,FILTER,SATURATE,TREMOLO_FX,PHASER_FX,CHORUS_FX,FLANGER_FX,DELAY_FX,REVERB_FX,LAG,WAIT,GLIDE,
 ADD,MUL,LAYERS
};
enum { PICK_COUNT=sizeof pick_order };
static int pick_category(int i){return i<6?0:i<20?1:2;}
static int pick_group(int i){return i<2?0:i<6?1:i<9?2:i<11?3:i<15?4:i<17?5:i<20?6:7;}
static int pick_next(int i,int dir){
 do{i=(i+dir+PICK_COUNT)%PICK_COUNT;}while(!(picker.allowed&(1u<<i)));
 return i;
}
static void pick_restore(void){
 syn.g=syn.undo;syn.sel=picker.sel;syn.slot=picker.slot;syn.mark=picker.mark;
 syn.field=picker.field;syn.choice=picker.choice;syn.failed=0;
}
static void pick_preview(int i){
 pick_restore();picker.index=i;syn.choice=pick_order[i];
 if(picker.op!=2 || syn.g.n[syn.sel].kind!=syn.choice)command(&syn,picker.op);
}
static void pick_finish(int accept){
 picker.quick=0;
 if(!picker.active)return;
 picker.active=0;dirty_screen=1;
 if(!accept || (picker.op==2 && syn.undo.n[picker.sel].kind==syn.choice)){
  pick_restore();syn.undo=picker.undo;
 }else edit_hint(edit_done[picker.op]);
}
static void pick_start(int op){
 Node*n=&syn.g.n[syn.sel];
 int under=op!=2 && input_edge(&syn)>=0;
 if((op!=2 && free_id(&syn.g)<0) || (!under && op==1 && n->count>=cap(n->kind)) ||
    (!under && op==0 && n->kind==LAYERS)){
  syn.failed=1;edit_hint(op==1 && n->count>=cap(n->kind)?"ALGO selects an existing input":"No room here for a new block");return;
 }
 int buffered=0,lags=0;
 Graph available=syn.g;
 if(op==2){discard_drivers(&available,&available.n[syn.sel]);available.n[syn.sel].kind=0;}
 for(int j=0;j<16;j++)buffered+=buffered_fx(available.n[j].kind);
 picker.allowed=0;
 for(int j=0;j<16;j++)lags+=available.n[j].kind==LAG;
 int first=-1;
 for(int i=0;i<PICK_COUNT;i++){
  int k=pick_order[i];
  if(cap(k)<(under||op==0?1:op==1?0:n->count))continue;
  if(k==LAYERS && (under || syn.sel!=syn.g.root || op==1 || (op==2&&!n->count)))continue;
  if(k==ABOVE && layer_index_for(&syn.g,syn.sel)<1 && !(op==1&&n->kind==LAYERS&&syn.slot>0))continue;
  if(k==LAG&&lags>=LAG_LINES)continue;
  if(buffered_fx(k) && buffered>=2)continue;
  picker.allowed|=1u<<i;
  if(k==(under||op==0?GAIN:op==1?OSC:n->kind))first=i;
 }
 if(!picker.allowed){syn.failed=1;edit_hint("No compatible blocks");return;}
 picker.active=1;picker.op=op;picker.sel=syn.sel;picker.slot=syn.slot;
 picker.mark=syn.mark;picker.field=syn.field;picker.choice=syn.choice;
 picker.undo=syn.undo;syn.undo=syn.g;help.hint=0;dirty_screen=1;
 pick_preview(first<0?pick_next(-1,1):first);
}
static void pick_turn(int encoder,int delta){
 int i=picker.index,dir=delta>0?1:-1;
 delta=bound(delta,-PICK_COUNT*2,PICK_COUNT*2);
 while(delta){
  int start=i,cat=pick_category(i);
  picker.last[cat]=i+1;
  do{
   i=pick_next(i,dir);
   if(i==start || encoder==EN_SELECT)break;
  }while(encoder==EN_ALGO?pick_category(i)==cat:pick_group(i)==pick_group(start));
  if(encoder!=EN_SELECT && i!=start){
   int saved=picker.last[pick_category(i)]-1;
   if(encoder==EN_ALGO && saved>=0 && (picker.allowed&(1u<<saved)))i=saved;
   else if(dir<0){
    int prev=pick_next(i,-1);
    while(prev<i && (encoder==EN_ALGO?pick_category(prev)==pick_category(i):pick_group(prev)==pick_group(i))){
     i=prev;prev=pick_next(i,-1);
    }
   }
  }
  delta-=dir;
 }
 if(i!=picker.index)pick_preview(i);
}
