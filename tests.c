#include "core.h"
#include <assert.h>
#include <stdio.h>
#ifndef APP_NAME
#include <string.h>
#endif
static int ons, offs, last;
static void tx(int n, int v) {
  if (v)
    ons++;
  else
    offs++;
  last = n;
}
static Synth s;
int main(void) {
  init(&s, tx);
  {
    static Synth plain, live;
    init(&plain, tx);init(&live, tx);
    live.fb.mode=2;
    plain.g.n[plain.g.root].p[2].v=0;live.g=plain.g;
    key(&plain,5,100);key(&live,5,100);
    for(int i=0;i<8192;i++)assert(sample(&plain)==sample(&live));
    assert(live.fb.peaks[0]>.1f && live.fb.peaks[plain.g.root]>0);
    assert(!plain.fb.peaks[0] && live.fb.points>=64);
    int varied=0;for(int j=1;j<128;j++)varied |= live.fb.history[j]!=live.fb.history[0];
    assert(varied);
    live.sel=live.g.root;sample(&live);assert(live.fb.points==0);
    key(&plain,5,0);key(&live,5,0);ons=offs=0;
  }
  assert(valid(&s.g));
  key(&s, 0, 100);
  assert(last == 53 && ons == 1);
  s.oct = 1;
  mode(&s, 1);
  assert(offs == 1 && last == 53);
  mode(&s, 0);
  key(&s, 0, 100);
  assert(ons == 1);
  key(&s, 0, 0);
  key(&s, 0, 90);
  assert(last == 65);
  key(&s, 0, 0);
  assert(ons == offs);
  mode(&s, 1);
  key(&s, 0, 80);
  key(&s, 0, 0);
  assert(ons == 2);
  init(&s, tx);
  int a = wrap(&s.g, 0, ADD);
  assert(a >= 0);
  int b = attach(&s.g, a, OSC, 0);
  assert(b >= 0);
  Node *mix = &s.g.n[a];
  mix->p[0] = (Param){20, 1, 90, 10};
  assert(move_branch(&s.g, b, a, 1));
  assert(mix->in[1] == b && mix->p[1].lane == 1);
  Graph old = s.g;
  assert(!move_branch(&s.g, a, b, 0));
  assert(!memcmp(&old, &s.g, sizeof old));
  assert(save_branch(&s, b));
  int c = recall(&s, a, 1);
  assert(c >= 0 && c != b);
  s.g.n[c].p[0].v = 5;
  assert(s.g.n[b].p[0].v != 5);
  assert(attach(&s.g, a, OSC, 3) >= 0);
  assert(recall(&s, a, 0) < 0);
  assert(wrap(&s.g, a, MUL) >= 0);
  assert(valid(&s.g));
  init(&s, tx);
  int d = wrap(&s.g, 0, RETIRED_DRIVE);
  assert(d >= 0);
  assert(attach(&s.g, d, MACRO, 1) >= 0);
  s.g.n[d].p[1].v = 100;
  s.g.n[d].p[2].v = 0;
  s.g.n[0].p[0] = (Param){40, 1, 0, 100};
  assert(!valid(&s.g) && upgrade_graph(&s.g));
  s.mac[0] = 100;
  key(&s, 5, 100);
  float energy = 0;
  for (int i = 0; i < 4096; i++) {
    float x = sample(&s);
    assert(x >= -1 && x <= 1);
    energy += x * x;
  }
  assert(energy > 0 && s.v[0].state[0].effective == 0);
  key(&s, 5, 0);
  for (int i = 0; i < 100000; i++)
    sample(&s);
  assert(!active(&s));
  midi(&s, 1, 0x90, 60, 90);
  midi(&s, 2, 0x90, 60, 80);
  midi(&s, 1, 0x90, 60, 0);
  assert(active(&s) == 1);
  midi(&s, 2, 0xb0, 123, 0);
  assert(!active(&s));
  for (int i = 0; i < 32; i++) {
    s.algorithm = i;
    key(&s, 2, 100);
    for (int j = 0; j < 512; j++) {
      float x = sample(&s);
      assert(x >= -1 && x <= 1);
    }
    key(&s, 2, 0);
  }
  panic_all(&s);
  assert(!active(&s) && ons == offs);
  init(&s, tx);
  for (int i = 0; i < 27; i++)
    key(&s, i, 100);
  assert(active(&s) == 12);
  mode(&s, 1);
  assert(ons == offs && active(&s) == 0);
  for (int i = 0; i < 27; i++)
    key(&s, i, 0);
  for (int i = 0; i < 14; i++)
    assert(wrap(&s.g, s.g.root, GAIN) >= 0);
  assert(wrap(&s.g, 0, GAIN) < 0 && valid(&s.g));
  midi(&s, 0, 144, 65, 100);
  midi(&s, 0, 144, 68, 90);
  midi(&s, 0, 128, 65, 0);
  for (int i = 0; i < 45000; i++)
    sample(&s);
  midi(&s, 0, 144, 68, 110);
  assert(active(&s) == 1);
  midi(&s, 0, 176, 64, 127);
  midi(&s, 0, 128, 68, 0);
  assert(active(&s) == 1);
  midi(&s, 0, 176, 64, 0);
  assert(active(&s) == 0);
  init(&s, tx);
  for (int i = 0; i < 10000; i++) {
    unsigned r = (unsigned)i * 2654435761u;
    s.sel = (r >> 8) % 16;
    if (!s.g.n[s.sel].kind)
      s.sel = s.g.root;
    s.choice = 1 + (r >> 16) % (KINDS - 1);
    s.slot = r % 5;
    command(&s, (r >> 24) % 12);
    assert(valid(&s.g));
  }
  printf("ok: graph, DSP, panel, MIDI, 10000 edits. Synth %zu Graph %zu\n",
         sizeof s, sizeof s.g);
}
