const fs=require('node:fs'),assert=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=2){while(n--)e.web_render(735)}
function tap(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function key(k){e.web_keys(1<<k);tick();e.web_keys(0);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),385)}
const REC=2048,PLAY=1024,SEQ=512,HOME=64,EDIT=16;
tick(50);tap(REC);assert.equal(state()[11],2);
const notes=[7,11,14,19,15,14,11,8];
for(const k of notes)key(k);
tap(REC);turn(3,17);tap(128);tap(PLAY);
assert.equal(state()[16],1);
function testClock(bpm,count){
 let phase=e.schema_seq_phase(),head=e.schema_seq_head();
 for(let i=0;i<count;i++){
  // Render right up to a step boundary with no input or LCD polling.
  const samples=Math.ceil((661500-phase)/bpm);
  e.schema_audio_only(samples);
  assert.equal(e.schema_seq_head(),head);
  e.schema_audio_only(1);
  head=(head+1)%notes.length;
  phase+=(samples+1)*bpm-661500;
  assert.equal(e.schema_seq_phase(),phase);
  assert.equal(e.schema_seq_head(),head);
  assert.equal(e.schema_seq_note(),54+notes[head]);
 }
}
testClock(137,256);
tap(HOME);assert.equal(state()[16],1);
tap(EDIT);assert.equal(state()[0],1);
for(let i=0;i<12;i++){
 turn(4,i%2?1:-1);
 assert.equal(state()[16],1);
 testClock(137,2);
}
key(0);key(0);assert.equal(state()[16],1);testClock(137,8);
tap(EDIT);assert.equal(state()[0],0);assert.equal(state()[16],1);
tap(EDIT);tap(HOME);assert.equal(state()[16],1);testClock(137,4);
tap(SEQ);turn(3,-97);testClock(40,10);
turn(3,200);testClock(240,20);
tap(PLAY);assert.equal(e.schema_seq_note(),0);assert.equal(state()[7],0);
e.web_boot();tick(50);tap(PLAY);testClock(137,16);tap(PLAY);
tap(REC);for(let i=0;i<16;i++)key(i);
assert.equal(state()[17],0);
tap(PLAY);turn(4,1);assert.equal(state()[16],0);assert.equal(state()[7],0);
console.log('PASS: recorded pitch, fractional sample timing, live edits, HOME, tempo changes, persistence and stop');
