/* Cost uses the same timed render interval as voice admission, including the
   shared output effects. Weight by block duration and by voices rendered. */
typedef struct {uint32_t elapsed,capacity;} VoiceCostWindow;
static inline void record_voice_cost(VoiceCostWindow *w,unsigned elapsed,unsigned budget,unsigned voices){
 if(voices && w->capacity<144000000u){
  w->elapsed+=elapsed;
  w->capacity+=budget*voices;
 }
}
static inline int cost_tenths_percent(VoiceCostWindow window){
 if(!window.capacity)return -1;
 return (int)(1000.f*window.elapsed/window.capacity+.5f);
}
