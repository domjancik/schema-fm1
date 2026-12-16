/* The audio interrupt owns capture. UI copies a bounded snapshot, then draws
   outside the lock. Meter smoothing and trigger search never run in the ISR. */
typedef struct {uint8_t meter[16];int16_t trace[64];int sel,kind,mode;} LiveView;
static LiveView live_view;
static struct {uint8_t x,y,w;} meter_pos[16];
static unsigned changed_meters;static int changed_scope;
static uint32_t feedback_due;
static void feedback_poll(void){
 uint32_t now=plat_ms();
 int id=syn.sel,kind=syn.g.n[id].kind,mode=syn.fb.mode;
 changed_meters=0;changed_scope=0;
 int change=live_view.sel!=id||live_view.kind!=kind||live_view.mode!=mode;
 if(!change && (!mode||(int32_t)(now-feedback_due)<0))return;
 feedback_due=now+100;
 LiveView next=live_view;
 next.sel=id;next.kind=kind;next.mode=mode;
 int16_t history[128];unsigned count=0,cur=0;
 float peaks[16];uint32_t lock=plat_lock();
 memcpy(peaks,syn.fb.peaks,sizeof peaks);memset(syn.fb.peaks,0,sizeof peaks);
 if(mode==2 && syn.fb.scope_id==id && syn.fb.scope_kind==kind){
   memcpy(history,syn.fb.history,sizeof history);count=syn.fb.points;cur=syn.fb.cursor;
 }
 plat_unlock(lock);
 for(int i=0;i<16;i++){
   int level=(int)(unit(peaks[i])*30+.5f);
   int decay=next.meter[i]>3?next.meter[i]-3:0;
   next.meter[i]=!mode?0:level>decay?level:decay;
 }
 int offset=0;
 if(!feedback_control(&syn.g.n[id])&&count>=65){
   for(unsigned back=0;back<count-64;back++){
     unsigned pos=cur-64-back;
     if(history[(pos-1)&127]<=0 && history[pos&127]>0){offset=(int)back;break;}
   }
 }
 for(unsigned j=0;j<64;j++){
   unsigned ago=64-j+offset;
   next.trace[j]=ago>count?0:history[(cur-ago)&127];
 }
 for(int i=0;i<16;i++)if(next.meter[i]!=live_view.meter[i])changed_meters|=1u<<i;
 changed_scope=memcmp(next.trace,live_view.trace,sizeof next.trace)!=0;
 live_view=next;
 if(change)dirty_screen=1;
}
static void feedback_scope(int x,int y){
 int control=feedback_control(&syn.g.n[syn.sel]);
 cv_rect(x,y,82,24,RGB(10,17,17));
 int base=y+(control?21:12);
 cv_line(x+3,base,x+78,base,RGB(56,76,71));
 for(int i=1;i<64;i++){
   float a=live_view.trace[i-1]*(10.f/32767),b=live_view.trace[i]*(10.f/32767);
   if(control){a*=2;b*=2;}
   aa_line(x+2+(i-1)*(77.f/63),base-a,x+2+i*(77.f/63),base-b,RGB(255,188,101));
 }
}
static void feedback_blit(void){
 if(!syn.fb.mode)return;
 for(int i=0;i<16;i++)if((changed_meters&(1u<<i))&&meter_pos[i].w){
   int w=meter_pos[i].w;cv_begin(w,2,RGB(18,27,26));
   cv_rect(0,0,w*live_view.meter[i]/30,2,RGB(247,180,95));
   cv_blit(meter_pos[i].x,meter_pos[i].y);
 }
 if(!(syn.edit&&(buttons_old&(1u<<B_SEL)))&&!map_open&&!audio_stats.open&&!help.map&&changed_scope&&syn.fb.mode==2){
   cv_begin(82,24,RGB(10,17,17));feedback_scope(0,0);
   cv_blit(151,172+(syn.edit?17:42));
 }
}
