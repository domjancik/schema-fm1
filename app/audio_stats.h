#include "version.h"
/* Counters come from the DMA interrupt on the device. The simulator has
   no hardware timing to report. Copy block data under a short lock only. */
static void stats_num(int x,int y,uint32_t n,uint16_t ink){
 char v[11];int i=10;v[i]=0;do{v[--i]='0'+n%10;n/=10;}while(n);cv_text(x,y,&FONT_XS,v+i,ink);
}
static void stats_footer(int repaint){
 static unsigned mix,voices,cap;static int cost=-1;uint32_t now=plat_ms();
 if(now-audio_stats.last>=250){
   uint32_t lock=plat_lock();float peak=audio_stats.peak;audio_stats.peak=0;
   voices=0;for(int i=0;i<12;i++)voices+=syn.v[i].fade>0;
   cap=syn.voice_limit;
   VoiceCostWindow window=voice_cost;voice_cost=(VoiceCostWindow){0};
   plat_unlock(lock);cost=cost_tenths_percent(window);mix=(unsigned)(peak*100.f+.5f);audio_stats.last=now;
 }else if(!repaint)return;
 uint16_t warn=RGB(247,180,95);
 cv_begin(240,100,GRID_BG);cv_rect(0,0,240,1,GRID_MINT);
 cv_text(6,1,&FONT_XS,"GLO v" SCHEMA_VERSION,GRID_MINT);
 cv_text(81,1,&FONT_XS,"VOICES",GRID_MUTED);stats_num(120,1,voices,C_WHITE);
 cv_text(143,1,&FONT_XS,"CAP",GRID_MUTED);stats_num(167,1,cap,GRID_MINT);
 cv_text(196,1,&FONT_XS,syn.mono?"MONO":"POLY",GRID_MUTED);
 cv_text(6,17,&FONT_XS,"DSP %",GRID_MUTED);
 cv_text(92,17,&FONT_XS,"AVG/VOICE %",GRID_MUTED);
#ifdef PLAT_HOST
 cv_text(48,17,&FONT_XS,"HW",C_WHITE);cv_text(173,17,&FONT_XS,"HW",C_WHITE);
#else
 uint32_t cpu=plat_cpu_pct();
 stats_num(48,17,cpu,cpu>=90?warn:C_WHITE);
 if(cost<0)cv_text(173,17,&FONT_XS,"Idle",GRID_MUTED);
 else{
  char text[14];int pos=13;text[--pos]=0;text[--pos]='0'+cost%10;text[--pos]='.';
  unsigned whole=(unsigned)cost/10;do{text[--pos]='0'+whole%10;whole/=10;}while(whole);
  cv_text(173,17,&FONT_XS,text+pos,C_WHITE);
 }
#endif
 cv_text(6,33,&FONT_XS,"MIX PEAK %",GRID_MUTED);stats_num(67,33,mix,mix>100?warn:C_WHITE);
 cv_text(106,33,&FONT_XS,"CLIP BLOCKS +",GRID_MUTED);
 uint32_t clips=audio_stats.clipped-audio_stats.base_clips;stats_num(186,33,clips,clips?warn:C_WHITE);
 cv_text(6,49,&FONT_XS,"LATE",GRID_MUTED);
#ifdef PLAT_HOST
 cv_text(38,49,&FONT_XS,"HW",C_WHITE);
#else
 unsigned late=plat_xruns(),diff=late-audio_stats.since;
 stats_num(38,49,late,C_WHITE);cv_text(80,49,&FONT_XS,"+",GRID_MUTED);
 stats_num(89,49,diff,diff?warn:C_WHITE);
#endif
 cv_text(132,49,&FONT_XS,"SHEDS",GRID_MUTED);stats_num(172,49,syn.sheds,syn.sheds?warn:C_WHITE);
#ifdef PLAT_HOST
 #ifndef SIM_TARGET_RAM
 #define SIM_TARGET_RAM 0
 #define SIM_TARGET_POOL 0
 #endif
 unsigned ram=SIM_TARGET_RAM,pool=SIM_TARGET_POOL;
#else
 extern uint32_t _data_start[],_bss_end[],_pool_start[],_pool_end[];
 unsigned ram=(uintptr_t)_bss_end-(uintptr_t)_data_start,pool=(uintptr_t)_pool_end-(uintptr_t)_pool_start;
#endif
 cv_text(6,65,&FONT_XS,"RAM",GRID_MUTED);stats_num(31,65,(ram+1023)/1024,C_WHITE);
 cv_text(46,65,&FONT_XS,"/96",GRID_MUTED);cv_text(80,65,&FONT_XS,"POOL",GRID_MUTED);
 stats_num(110,65,(pool+1023)/1024,C_WHITE);cv_text(133,65,&FONT_XS,"/336 KiB",GRID_MUTED);
 unsigned blocks=0,lines=0,lags=0;
 for(int i=0;i<16;i++){blocks+=syn.g.n[i].kind!=0;lines+=buffered_fx(syn.g.n[i].kind);lags+=syn.g.n[i].kind==LAG;}
 cv_text(6,81,&FONT_XS,"Patch",GRID_MUTED);stats_num(35,81,blocks,C_WHITE);
 cv_text(51,81,&FONT_XS,"/16",GRID_MUTED);cv_text(78,81,&FONT_XS,"Time FX",GRID_MUTED);
 stats_num(120,81,lines,C_WHITE);cv_text(129,81,&FONT_XS,"/2",GRID_MUTED);
 cv_text(155,81,&FONT_XS,"Master",GRID_MUTED);stats_num(195,81,line_count(&chain),GRID_MINT);
 cv_text(206,81,&FONT_XS,"/2",GRID_MUTED);
 if(lags){
  cv_rect(0,80,240,20,GRID_BG);
  cv_text(5,81,&FONT_XS,"Blk",GRID_MUTED);stats_num(25,81,blocks,C_WHITE);cv_text(38,81,&FONT_XS,"/16",GRID_MUTED);
  cv_text(62,81,&FONT_XS,"Lag",GRID_MUTED);stats_num(84,81,lags,GRID_MINT);cv_text(93,81,&FONT_XS,"/4",GRID_MUTED);
  cv_text(116,81,&FONT_XS,"FX",GRID_MUTED);stats_num(134,81,lines,C_WHITE);cv_text(143,81,&FONT_XS,"/2",GRID_MUTED);
  cv_text(166,81,&FONT_XS,"Main",GRID_MUTED);stats_num(196,81,line_count(&chain),GRID_MINT);cv_text(205,81,&FONT_XS,"/2",GRID_MUTED);
 }
 cv_blit(0,140);
}
