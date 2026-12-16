#pragma once
#include <stdint.h>
#ifndef APP_NAME
#include <string.h>
#endif
enum {
  EMPTY,
  FM,
  OSC,
  LFO,
  MIDI,
  MACRO,
  GAIN,
  ENV,
  FILTER,
  ADD,
  MUL,
  RETIRED_DRIVE, /* patch format ID 11 */
  LAYERS, ABOVE, SATURATE, COMPRESS_FX, TREMOLO_FX, PHASER_FX,
  CHORUS_FX, FLANGER_FX, DELAY_FX, REVERB_FX, LAG, WAIT, GLIDE,
  KINDS
};
static const char *const kinds[] = {"-",      "FM6",   "Osc",      "LFO",
                                    "MIDI",   "Macro", "Gain",     "ADSR",
                                    "Filter", "Add",   "Multiply", "","Layers","Above","Saturate","Comp","Tremolo","Phaser","Chorus","Flanger","Delay","Reverb","Lag","Wait","Glide"};
static const char *const fields[][4] = {
    {"", "", "", ""},
    {"Index", "Ratio", "Feedback", "Decay"},
    {"Tune", "Wave", "Width", "Level"},
    {"Rate", "Depth", "Offset", "Wave"},
    {"Source", "CC", "Depth", "Offset"},
    {"Lane", "Depth", "Offset", ""},
    {"Level", "", "", ""},
    {"Attack", "Decay", "Sustain", "Release"},
    {"Cutoff", "Resonance", "Mode", ""},
    {"A", "B", "C", "D"},
    {"", "", "", ""},
    {"Field", "From", "To", ""},{"L1","L2","L3","L4"},{"Offset","","",""},
    {"Drive","Output","Mix",""},
    {"Thresh","Ratio","Mix",""},
    {"Rate","Depth","Mix",""},
    {"Rate","Depth","Mix",""},
    {"Rate","Depth","Mix",""},
    {"Rate","Depth","Mix",""},
    {"Time","Feedback","Mix",""},
    {"Decay","Damping","Mix",""},{"Time","Sync","Feed","Mix"},{"Time","Sync","Repeat","Decay"},{"Time","Sync","Amount",""}};
static const char *const actions[] = {"Insert", "Input",  "Exchange", "Mark",
                                      "Move",   "Delete", "Store",    "Recall",
                                      "Left",   "Right",  "Map",      "Undo"};
typedef struct {
  uint8_t v, lane, lo, hi;
} Param;
typedef struct {
  uint8_t kind, count, in[4];
  Param p[4];
} Node;
static inline int param_count(const Node *n) {
  if(n->kind==ADD||n->kind==LAYERS)return n->count;
  int count=0;
  while(count<4 && fields[n->kind][count][0])count++;
  return count;
}
typedef struct {
  Node n[16];
  uint8_t root;
} Graph;
typedef struct {
  float ph[6], last, low, band, env, effective;
  int stage;
} State;
typedef struct {unsigned writes,filled;int owner,kind,phase;float sum,previous,next;} FxCursor;
enum { LAG_LINES=4 };
typedef struct { unsigned key, first, tick; } ControlHistory;
typedef struct {
  State state[16];
  int source, note, gate, deferred;
  int previous_note;float glide_offset;
  float inc, velocity, fade, last_sample;
  uint32_t age;
  ControlHistory history[LAG_LINES];
  unsigned release_age,linger,shift;
  FxCursor fx_cursor[2];
  int16_t fx_ring[2][512];
  uint8_t controls[LAG_LINES][256];
} Voice;
typedef struct {
  struct {
    float peaks[16], sum, trace;
    int16_t history[128];
    unsigned points, cursor, bucket;
    int mode, scope_id, scope_kind, voice_chosen;
  } fb;
  struct {unsigned capture,valid;float value[16][4];} readout;
  Graph g, branch, undo;
  Voice v[12];
  float layer_signal[4];int layer_index,driver_depth;
  int tempo;
  int voice_limit; uint32_t steals,sheds;float residual;
  int sel, slot, choice, field, mark, edit, oct, algorithm, mono, page, preset,
      bank, failed;
  uint8_t mac[8], down[27], sent[27], cc[128], pressure;
  uint8_t sustain[49],last_key[50]; /* panel, 48 MIDI channels, sequencer */
  float pitch;
  void (*tx)(int, int);
} Synth;
static int bound(int x, int l, int h) { return x < l ? l : x > h ? h : x; }
static int cap(int k) {
  return k == ADD || k == MUL || k==LAYERS ? 4
         : k == RETIRED_DRIVE ? 2 /* old file decoding */
                              : k >= SATURATE || k == FM || (k >= GAIN && k <= FILTER);
}
static Node make_node(int k) {
  static const uint8_t defaults[][4] = {{0},
                                        {42, 14, 10, 30},
                                        {50, 0, 50, 75},
                                        {20, 100, 50, 0},
                                        {0, 1, 100, 0},
                                        {0, 100, 0, 0},
                                        {100},
                                        {1, 25, 75, 18},
                                        {55, 10, 0},
                                        {100, 100, 100, 100},
                                        {0},
                                        {0, 0, 100},{100,100,100,100},{0},
   {35,40,65},{35,65,100},{30,65,100},{25,80,70},{30,65,45},{22,75,50},{80,45,35},{72,35,35},{35,0,0,100},{35,0,0,40},{40,0,100}};
  Node n = {0};
  n.kind = k;
  for (int i = 0; i < 4; i++)
    n.p[i] = (Param){defaults[k][i], 0, 0, 100};
  return n;
}
/* Wire values 1..8 select macros; 9..24 own a driver node in the shared pool. */
#include "app/pitch.h"
static int driver_id(Param p){return source_id(p)-9;}
static int driver_owner(const Graph*g,int root,int*field){
 for(int i=0;i<16;i++)if(g->n[i].kind)for(int j=0;j<4;j++)
  if(driver_id(g->n[i].p[j])==root){*field=j;return i;}
 return -1;
}
static inline int buffered_fx(int kind){return kind>=CHORUS_FX && kind<=REVERB_FX;}
static inline int driven(const Node*n){return source_id(n->p[0])>=9||source_id(n->p[1])>=9||source_id(n->p[2])>=9||source_id(n->p[3])>=9;}
static int walk(const Graph *g, int id, unsigned *seen) {
  if (id < 0 || id >= 16 || (*seen & (1u << id)))
    return 0;
  *seen |= 1u << id;
  const Node *n = g->n + id;
  if ((n->kind==LAYERS && (id!=g->root || !n->count)) || !n->kind || n->kind >= KINDS || n->count > cap(n->kind))
    return 0;
  if(!pitch_valid(n))return 0;
  for (int i = 0; i < 4; i++) {
    Param p = n->p[i];
    if (p.v > 100 || p.lo > 100 || p.hi > 100 || p.lane>124 || (p.lane && !source_id(p)) || (tune_field(n,i) && relative(p) && !extended(n)))
      return 0;
    if(source_id(p)>=9 && (i>=param_count(n)||n->kind==LAYERS||!walk(g,driver_id(p),seen)))return 0;
  }
  for (int i = 0; i < n->count; i++)
    if (!walk(g, n->in[i], seen))
      return 0;
  return 1;
}
static int graph_layout_ok(const Graph *g) {
  int buffered=0,lag=0;for(int i=0;i<16;i++){
  if(buffered_fx(g->n[i].kind) && ++buffered>2)return 0;
  if(g->n[i].kind==LAG && ++lag>LAG_LINES)return 0;
 }
  unsigned seen = 0;
  if (!walk(g, g->root, &seen))
    return 0;
  for (int i = 0; i < 16; i++)
    if (!!g->n[i].kind != !!(seen & (1u << i)))
      return 0;
  return 1;
}
static int valid(const Graph *g){
 for(int i=0;i<16;i++)if(g->n[i].kind==RETIRED_DRIVE)return 0;
 return graph_layout_ok(g);
}
static int free_id(const Graph *g) {
  for (int i = 0; i < 16; i++)
    if (!g->n[i].kind)
      return i;
  return -1;
}
static int parent_id(const Graph *g, int id, int *at) {
  for (int i = 0; i < 16; i++)
    for (int j = 0; j < g->n[i].count; j++)
      if (g->n[i].in[j] == id) {
        *at = j;
        return i;
      }
  return -1;
}
static void redirect(Graph *g, int old, int next) {
  int at = 0, p = parent_id(g, old, &at);
  if (p < 0){
    int owner=driver_owner(g,old,&at);
    if(owner>=0)set_source(&g->n[owner].p[at],9+next);else g->root=next;
  }
  else
    g->n[p].in[at] = next;
}
static int wrap(Graph *g, int id, int k) {
  int i = free_id(g);
  if (i < 0 || !cap(k))
    return -1;
  redirect(g, id, i);
  g->n[i] = make_node(k);
  g->n[i].in[0] = id;
  g->n[i].count = 1;
  return i;
}
static void insert_edge(Node *n, int pos, int id, Param level) {
  for (int j = n->count; j > pos; j--) {
    n->in[j] = n->in[j - 1];
    if (n->kind == ADD || n->kind==LAYERS)
      n->p[j] = n->p[j - 1];
  }
  n->in[pos] = id;
  if (n->kind == ADD || n->kind==LAYERS)
    n->p[pos] = level;
  n->count++;
}
static void cut_edge(Node *n, int pos) {
  n->count--;
  for (int j = pos; j < n->count; j++) {
    n->in[j] = n->in[j + 1];
    if (n->kind == ADD || n->kind==LAYERS)
      n->p[j] = n->p[j + 1];
  }
  if (n->kind == ADD || n->kind==LAYERS)
    n->p[n->count] = (Param){100, 0, 0, 100};
}
static int attach(Graph *g, int id, int k, int pos) {
  Node *n = g->n + id;
  int i = free_id(g);
  if (i < 0 || pos > n->count || n->count >= cap(n->kind))
    return -1;
  g->n[i] = make_node(k);
  insert_edge(n, pos, i, (Param){100, 0, 0, 100});
  return i;
}
static int move_branch(Graph *g, int src, int dst, int pos) {
  int at = 0, p = parent_id(g, src, &at);
  unsigned seen = 0;
  if (p < 0 || !walk(g, src, &seen) || (seen & (1u << dst)))
    return 0;
  Node *n = g->n + dst, *from = g->n + p;
  if ((p != dst && n->count >= cap(n->kind)) || pos > n->count)
    return 0;
  Param lev = (from->kind == ADD || from->kind==LAYERS) ? from->p[at] : (Param){100, 0, 0, 100};
  cut_edge(from, at);
  insert_edge(n, bound(pos, 0, n->count), src, lev);
  return 1;
}
static int save_branch(Synth *s, int id) {
  unsigned seen = 0;
  if (!walk(&s->g, id, &seen))
    return 0;
  memset(&s->branch, 0, sizeof s->branch);
  s->branch.root = id;
  for (int i = 0; i < 16; i++)
    if (seen & (1u << i))
      s->branch.n[i] = s->g.n[i];
  return 1;
}
static int recall(Synth *s, int dst, int pos) {
  Graph *b = &s->branch;
  Node *n = &s->g.n[dst];
  int map[16], j = 0;
  if (!valid(b) || pos > n->count || n->count >= cap(n->kind))
    return -1;
  for (int i = 0; i < 16; i++)
    if (b->n[i].kind) {
      while (j < 16 && s->g.n[j].kind)
        j++;
      if (j >= 16)
        return -1;
      map[i] = j++;
    }
  for (int i = 0; i < 16; i++)
    if (b->n[i].kind) {
      Node *c = &s->g.n[map[i]];
      *c = b->n[i];
      for(int f=0;f<4;f++)if(source_id(c->p[f])>=9)set_source(&c->p[f],9+map[driver_id(c->p[f])]);
      for (int a = 0; a < c->count; a++)
        c->in[a] = map[c->in[a]];
    }
  int root = map[b->root];
  insert_edge(n, pos, root, (Param){100, 0, 0, 100});
  return root;
}
static void discard_drivers(Graph*g,Node*n){
 for(int f=0;f<4;f++)if(source_id(n->p[f])>=9){unsigned used=0;
  if(walk(g,driver_id(n->p[f]),&used))for(int i=0;i<16;i++)if(used&(1u<<i))g->n[i]=(Node){0};
  n->p[f].lane=0;
 }
}
/* Decode old wrappers at load time. Work on a copy so an unsupported
   dynamically selected field/range never changes the stored graph. */
static inline int upgrade_graph(Graph *graph){
 if(valid(graph))return 1;
 if(!graph_layout_ok(graph))return 0;
 Graph copy=*graph;
 for(int i=0;i<16;i++){
  Node *wrapper=&copy.n[i];if(wrapper->kind!=RETIRED_DRIVE)continue;
  if(!wrapper->count){*wrapper=make_node(GAIN);continue;}
  int target=wrapper->in[0];
  if(copy.n[target].kind==RETIRED_DRIVE||driven(wrapper))return 0;
  if(wrapper->count==2){
   for(int f=0;f<3;f++)if(wrapper->p[f].lane)return 0;
   int f=(wrapper->p[0].v*3+50)/100;
   if(f>=param_count(&copy.n[target])||source_id(copy.n[target].p[f])>=9)return 0;
   Param *property=&copy.n[target].p[f];
   property->lane=9+wrapper->in[1];property->lo=wrapper->p[1].v;property->hi=wrapper->p[2].v;
  }
  redirect(&copy,i,target);*wrapper=(Node){0};
 }
 if(!valid(&copy))return 0;
 *graph=copy;return 1;
}
/* Positions 0..4 are gaps. The next four designate existing input edges.
   This is editor state only, never part of a stored graph. */
enum { EDGE_BASE=5 };
static inline int input_edge(const Synth*s){
 int edge=s->slot-EDGE_BASE;
 return s->mark<0 && edge>=0 && edge<s->g.n[s->sel].count?edge:-1;
}
static void command(Synth *s, int op) {
  Graph *g = &s->g, prior = *g;
  int x = s->sel, k = s->choice, r = x, at = 0, p = parent_id(g, x, &at);
  Node *n = &g->n[x];
  int edge=input_edge(s);
  int pos = bound(s->slot, 0, n->count);
  s->failed = 0;
  switch (op) {
  case 0:
    r = wrap(g, edge>=0?n->in[edge]:x, k);
    break;
  case 1:
    r = edge>=0?wrap(g,n->in[edge],k):attach(g,x,k,pos);
    break;
  case 2:
    if (n->count > cap(k))
      r = -1;
    else {
      Node t = make_node(k);
      t.count = n->count;
      memcpy(t.in, n->in, n->count);
      discard_drivers(g,n);*n = t;
    }
    break;
  case 3:
    if(edge>=0)s->slot=edge;
    s->mark = x;
    return;
  case 4:
    if (s->mark < 0 || !move_branch(g, s->mark, x, pos))
      r = -1;
    break;
  case 5:
    if (n->count > 1 || (!n->count && p < 0 && driver_owner(g,x,&at)<0)) {
      r = -1;
      break;
    }
    if (n->count) {
      r = n->in[0];
      redirect(g, x, r);
    } else {
      r = p;
      if(p<0){r=driver_owner(g,x,&at);g->n[r].p[at].lane=0;}else cut_edge(&g->n[p], at);
    }
    discard_drivers(g,n);*n = (Node){0};
    break;
  case 6:
    save_branch(s, x);
    return;
  case 7:
    r = edge>=0?-1:recall(s, x, pos);
    break;
  case 8:
  case 9:
    if (p < 0 ||
        !move_branch(g, x, p,
                     bound(at + (op == 8 ? -1 : 1), 0, g->n[p].count - 1)))
      r = -1;
    break;
  case 10:return; /* The panel owns the Map chooser. */
  case 11:
    if (valid(&s->undo)) {
      *g = s->undo;
      r = g->root;
    } else
      r = -1;
    break;
  }
  if (r < 0 || !valid(g)) {
    *g = prior;
    s->failed = 1;
    return;
  }
  s->undo = prior;
  s->sel = r;
  s->mark = -1;
  s->slot = g->n[r].count;
  s->field = 0;
}

static float limit(float x) { return x > 1 ? 1 : x < -1 ? -1 : x; }
static float unit(float x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
static float cycle(float x) {
  x -= (int)x;
  return x < 0 ? x + 1 : x;
}
static float sine(float phase) {
  float x = cycle(phase) * 4 - 2;
  float y = x * (x < 0 ? -x : x) - 2 * x;
  return y * (.775f + .225f * (y < 0 ? -y : y));
}
#include "app/effect_blocks.h"
static float tuning(int note) {
  static const float semis[] = {1,         1.0594631f, 1.122462f, 1.189207f,
                                1.259921f, 1.33484f,   1.414214f, 1.498307f,
                                1.587401f, 1.681793f,  1.781797f, 1.887749f};
  note = bound(note, 0, 127);
  return .00018539227f * semis[note % 12] * (1u << (note / 12));
}
static float param_value(Synth *s, Param p) {
  int lane=source_id(p);
  if(!lane || lane>8)return p.v;
  if(!relative(p))return p.lo+(p.hi-p.lo)*s->mac[lane-1]*.01f;
  int lo=endpoint(p,1);
  float v=p.v+lo+(endpoint(p,2)-lo)*s->mac[lane-1]*.01f;
  return v<0?0:v>100?100:v;
}
static inline float node_value(Synth*s,const Node*n,int f){
 Param p=n->p[f];
 if(!tune_field(n,f))return param_value(s,p);
 int lane=source_id(p);
 if(!lane || lane>8)return tune_part(n,0);
 if(!extended(n))return CENTER_CT+100*((int)(param_value(s,p)*.48f+.5f)-24);
 return mapped_value(n,f,s->mac[lane-1]*.01f);
}
/* A stack is voice-local. Macro mappings also have a value at idle. */
static inline float resolved_at(Synth *s,int id,int field){
 Param p=s->g.n[id].p[field];
 if(source_id(p)<9)return node_value(s,&s->g.n[id],field);
 return (s->readout.valid&(1u<<id))?s->readout.value[id][field]:-1;
}
static inline float resolved_parameter(Synth *s){return resolved_at(s,s->sel,s->field);}
static float render_node(Synth*,Voice*,int,int,float);
#include "app/signal_time.h"
static inline __attribute__((always_inline)) float render_value(Synth *s, Voice *v, int id, int override,float value) {
  Node *n = s->g.n + id;
  State *z = v->state + id;
  float p[4];
  for(int j=0;j<4;j++){
    Param q=n->p[j];
    if(j==override)p[j]=value;
    else if(source_id(q)<9)p[j]=node_value(s,n,j);
    else{
      s->driver_depth++;
      float signal=render_node(s,v,driver_id(q),-1,0);
      s->driver_depth--;
      p[j]=mapped_value(n,j,unit(signal));
    }
  }
  if(s->readout.capture){
    memcpy(s->readout.value[id],p,sizeof p);
    s->readout.valid|=1u<<id;
  }
  z->effective = p[0];
  float a = p[0] * .01f, b = p[1] * .01f, c = p[2] * .01f, d = p[3] * .01f;
  if(n->kind==LAYERS){
    float mix=0;for(int i=0;i<n->count;i++){s->layer_index=i;float raw=render_node(s,v,n->in[i],-1,0);s->layer_signal[i]=raw;mix+=raw*p[i]*.01f;}
    s->layer_index=0;return mix;
  }
  if(n->kind==ABOVE){int src=s->layer_index-1-bound((int)(p[0]+.5f),0,2);return src>=0?s->layer_signal[src]:0;}
  if(n->kind==GLIDE)return glide_branch(s,v,id,a,b,c);
  if(n->kind==WAIT)return wait_branch(s,v,id,a,b,c,d);
  float x = n->count ? render_node(s, v, n->in[0], -1, 0) : 0;
  if(n->kind==LAG)return control_lag(s,v,id,x,a,b,c,d);
  if(n->kind>=SATURATE)return run_effect(v,id,n->kind,n->kind>=CHORUS_FX?fx_slot(&s->g,id):0,x,a,b,c);
  float inc = (v->glide_offset?glide_tuning(v->note,v->glide_offset):v->inc) * s->pitch;
  switch (n->kind) {
  case ADD:
  case MUL:
    if (n->kind == ADD)
      x *= a;
    for (int j = 1; j < n->count; j++) {
      float y = render_node(s, v, n->in[j], -1, 0);
      x = n->kind == ADD ? x + y * p[j] * .01f : x * y;
    }
    return limit(x * .03125f) * 32;
  case FM: {
    // Each bit breaks the chain after one operator and adds that carrier to the
    // mix.
    float mix = 0, mod = n->count ? x : z->last * c * .45f;
    float decay = 1 / (1 + v->age * d * .00028f);
    for (int j = 5; j >= 0; j--) {
      int carrier = !j || ((s->algorithm >> (j - 1)) & 1);
      float ratio = carrier ? 1 + j * .002f : 1 + (int)(b * 7 + .5f);
      z->ph[j] = cycle(z->ph[j] + inc * ratio);
      float out = sine(z->ph[j] + mod * a * 1.7f);
      if (j == 5)
        z->last = out;
      if (carrier) {
        mix += out;
        mod = 0;
      } else
        mod = out * decay;
    }
    return mix * .36f;
  }
  case OSC:
  case LFO: {
    float step =
        n->kind == OSC
            ? glide_tuning(v->note,(p[0]-CENTER_CT)*.01f+v->glide_offset) * s->pitch
            : (.05f + a * a * 30) / 44100;
    float ph = z->ph[0] = cycle(z->ph[0] + step);
    int wave = (int)((n->kind == OSC ? b : d) * 3 + .5f);
    float y = wave == 0   ? sine(ph)
              : wave == 1 ? 2 * ph - 1
              : wave == 2 ? (ph < (n->kind == OSC ? c : .5f) ? 1 : -1)
                          : 1 - 4 * (ph > .5f ? ph - .5f : .5f - ph);
    return n->kind == OSC ? y * d : unit(c + .5f * y * b);
  }
  case MIDI:
    return unit(d + c * (a < .33f ? v->velocity
                                  : (a < .66f ? s->pressure
                                              : s->cc[(int)(b * 127 + .5f)]) /
                                        127.f));
  case MACRO:
    return unit(c + b * s->mac[(int)(a * 7 + .5f)] * .01f);
  case GAIN:
    return x * a;
  case ENV:
    if (!v->gate)
      z->env = unit(z->env - 1 / (1 + 44100 * d * d));
    else if (!z->stage) {
      z->env += 1 / (1 + 44100 * a * a);
      if (z->env >= 1) {
        z->env = 1;
        z->stage = 1;
      }
    } else
      z->env += (c - z->env) / (1 + 11025 * b * b);
    /* A leaf ADSR generates a control signal inside a property stack.
       Never feed a constant into an empty audio branch. */
    if(!n->count && s->driver_depth)return z->env;
    return x * z->env;
  case FILTER: {
    float f = .004f + .7f * a * a;
    z->low = limit(z->low + f * z->band);
    float high = x - z->low - (1.35f - 1.2f * b) * z->band;
    z->band = limit(z->band + f * high);
    return c < .33f ? z->low : c < .66f ? z->band : high;
  }
  default:
    return 0;
  }
}
static float render_node(Synth*s,Voice*v,int id,int override,float value){
  float x=render_value(s,v,id,override,value);
  if(s->fb.mode){
    float magnitude=x<0?-x:x;
    if(magnitude>s->fb.peaks[id])s->fb.peaks[id]=magnitude;
    if(s->fb.mode==2 && id==s->sel && !s->fb.voice_chosen)s->fb.trace=x;
  }
  return x;
}
static int feedback_control(const Node *n){
 int kind=n->kind;
 return (kind==ENV && !n->count)||kind==MACRO||kind==MIDI||kind==LFO||kind==LAG;}
static void feedback_history(Synth*s){
  int kind=s->g.n[s->sel].kind;
  if(s->fb.scope_id!=s->sel||s->fb.scope_kind!=kind){
    s->fb.cursor=s->fb.points=s->fb.bucket=0;s->fb.sum=0;
    s->fb.scope_id=s->sel;s->fb.scope_kind=kind;
  }
  unsigned n=feedback_control(&s->g.n[s->sel])?560:7;
  s->fb.sum+=s->fb.trace;
  if(++s->fb.bucket==n){
    s->fb.history[s->fb.cursor++ &127]=(int16_t)(32767*limit(s->fb.sum/n));
    if(s->fb.points<128)s->fb.points++;
    s->fb.sum=0;s->fb.bucket=0;
  }
}
static float mix_sample(Synth *s) {
  if(s->fb.mode==2){s->fb.trace=0;s->fb.voice_chosen=0;}
  float out = 0;
  for (int i = 0; i < 12; i++) {
    Voice *v = s->v + i;
    if (!v->fade)
      continue;
    if(!v->gate&&!v->release_age)v->release_age=v->age+1;
    out += render_node(s, v, s->g.root, -1, 0) * v->velocity * v->fade;
    if(s->fb.mode==2)s->fb.voice_chosen=1;
    v->age++;
    if (!v->gate && v->age>=v->release_age+v->linger)
      v->fade = unit(v->fade - .00002268f);
  }
  if(s->fb.mode==2)feedback_history(s);
  return out * .22f;
}
static inline float sample(Synth*s){return limit(mix_sample(s));}
static int active(Synth *s) {
  int n = 0;
  for (int i = 0; i < 12; i++)
    n += s->v[i].gate;
  return n;
}
/* Voices are pooled by sounding note, including deferred and releasing notes. */
static int sounding_count(const Synth*s){int n=0;for(int i=0;i<12;i++)n+=s->v[i].fade>0;return n;}
static int victim_first(const Voice*a,const Voice*b){
 if(a->gate!=b->gate)return !a->gate;
 if(a->deferred!=b->deferred)return a->deferred;
 return a->age>b->age;
}
static void retire_voice(Synth*s,Voice*v){
 s->residual+=v->last_sample;v->last_sample=0;v->gate=v->deferred=0;v->fade=0;
}
static inline void voice_budget(Synth*s,int cap){
 s->voice_limit=bound(cap,1,12);
 for(int n=sounding_count(s);n>s->voice_limit;n--){
  Voice*victim=0;for(int i=0;i<12;i++)if(s->v[i].fade && (!victim||victim_first(&s->v[i],victim)))victim=&s->v[i];
  if(victim){retire_voice(s,victim);s->sheds++;}
 }
}
static void note_event(Synth *s, int source, int note, int vel) {
 Voice *same=0,*free_v=0,*victim=0;int n=0;
 for(int i=0;i<12;i++){
  Voice*v=&s->v[i];if(!v->fade){if(!free_v)free_v=v;continue;}n++;
  if(v->source==source&&v->note==note)same=v;
  if(!victim||victim_first(v,victim))victim=v;
 }
 if(!vel){
  if(same&&same->gate){if(source>0&&source<49&&s->sustain[source])same->deferred=1;else same->gate=same->deferred=0;}
  return;
 }
 Voice*best=same?same:((free_v&&n<(s->mono?1:s->voice_limit))?free_v:victim);
 if(!best)return;
 if(best->fade){if(!same)s->steals++;retire_voice(s,best);}
 memset(best,0,__builtin_offsetof(Voice,fx_ring));
 int input=source>=80?49:source;
 best->previous_note=note;
 if((unsigned)input<50){
  if(s->last_key[input])best->previous_note=s->last_key[input]-1;
  s->last_key[input]=note+1;
 }
 best->source=source;best->note=note;best->velocity=vel/127.f;best->gate=1;best->fade=1;best->inc=tuning(note);
}
static void release_keys(Synth *s) {
  for (int i = 0; i < 27; i++)
    if (s->sent[i]) {
      int note = s->sent[i] - 1;
      s->tx(note, 0);
      s->sent[i] = 0;
    }
  for (int i = 0; i < 12; i++)
    if (!s->v[i].source)
      s->v[i].fade = s->v[i].gate = 0;
}
static void panic_all(Synth *s) {
  release_keys(s);s->residual=0;
  memset(s->v, 0, sizeof s->v);
  memset(s->sustain, 0, sizeof s->sustain);
  memset(s->last_key,0,sizeof s->last_key);
}
static void mode(Synth *s, int edit) {
  release_keys(s);
  s->edit = edit;
  s->mark = -1;
}
static void key(Synth *s, int k, int vel) {
  if (k < 0 || k >= 27 || s->down[k] == !!vel)
    return;
  s->down[k] = !!vel;
  if (vel && s->edit && k < 12) {
    command(s, k);
    return;
  }
  if (vel)
    s->sent[k] = bound(53 + k + 12 * s->oct, 0, 127) + 1;
  if (!s->sent[k])
    return;
  int note = s->sent[k] - 1;
  note_event(s, 0, note, vel);
  s->tx(note, vel);
  if (!vel)
    s->sent[k] = 0;
}
static void midi(Synth *s, int port, int st, int x, int y) {
  if (port < 0 || port > 2 || (unsigned)x > 127 || (unsigned)y > 127)
    return;
  int src = 1 + port * 16 + (st & 15);
  switch (st & 240) {
  case 128:
  case 144:
    note_event(s, src, x, (st & 240) == 144 ? y : 0);
    break;
  case 176:
    s->cc[x] = y;
    if (x == 64) {
      s->sustain[src] = y >= 64;
      if (y < 64)
        for (int i = 0; i < 12; i++)
          if (s->v[i].source == src && s->v[i].deferred)
            s->v[i].gate = 0;
    }
    if (x == 120 || x == 123)
      panic_all(s);
    if (x >= 16 && x < 24)
      s->mac[x - 16] = y * 100 / 127;
    break;
  case 208:
    s->pressure = x;
    break;
  case 224:
    s->pitch = 1 + ((x + y * 128) - 8192) * .0000141f;
    break;
  }
}
static void init(Synth *s, void (*tx)(int, int)) {
  memset(s, 0, sizeof *s);
  s->tx = tx;
  s->tempo=120;
  s->voice_limit=12;
  s->pitch = 1;
  s->mark = -1;
  s->choice = ADD;
  s->g.n[0] = make_node(FM);
  wrap(&s->g, 0, ENV);
}
