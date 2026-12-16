const fs=require('node:fs'),assert=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=2){while(n--)e.web_render(735)}
function tap(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function keys(mask){e.web_keys(mask);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),386)}
function rx(s,x=0,y=0){e.web_midi_in(0,(s>=248?15:s>>4)|(s<<8)|(x<<16)|(y<<24));e.web_render(128)}
const REC=2048,PLAY=1024,SEQ=512,ENV=4,LFO=8,SAVE=128;
tick(50);tap(REC);keys(128);keys(0);tap(ENV);tap(ENV);tap(LFO);keys(256);keys(0);tap(PLAY);
function next(){
 e.schema_audio_only(Math.ceil((661500-e.schema_seq_phase())/120)+1);
}
assert.equal(e.schema_seq_head(),0);next();assert.equal(state()[7],0);
next();assert.equal(e.schema_seq_note(),62);next();assert.equal(e.schema_seq_head(),0);
tap(PLAY);tap(SAVE);
assert.equal(e.web_store_len(0),3764);
e.web_store_set_len(0,656);e.web_boot();tick(50);tap(PLAY);
assert.equal(e.schema_seq_note(),61);next();assert.equal(state()[7],0);
tap(PLAY);tap(SEQ);turn(4,1);turn(5,1);turn(6,-12);
assert.equal(state()[385],1);
tap(REC);tick(25);assert.equal(e.schema_seq_head(),-1);
tap(ENV);keys(128);keys(384);keys(256);keys(0);
assert.equal(e.schema_seq_count(),2);
while(state()[17])next();
assert.equal(state()[16],1);assert.equal(state()[7],0);
function gates(){
 const changes=[state()[7]];
 for(let i=0;i<160;i++){
  e.schema_audio_only(128);
  if(state()[7]!==changes.at(-1))changes.push(state()[7]);
 }
 assert.deepEqual(changes,[0,1,2,1,0]);
}
gates();tap(PLAY);tap(SAVE);
e.web_boot();tick(50);tap(PLAY);gates();tap(PLAY);
tap(SEQ);turn(6,12);tap(REC);
for(let i=0;i<34;i++){rx(144,60,77);rx(144,60,0)}
assert.equal(e.schema_seq_count(),32);
tap(PLAY);tick(8);tap(PLAY);assert.equal(state()[7],0);
tap(2);turn(5,2);tap(2);
tap(REC);rx(250);rx(248);rx(144,60,85);rx(248);rx(128,60);
assert.equal(e.schema_seq_count(),1);rx(252);assert.equal(state()[17],0);
rx(250);rx(248);assert.equal(state()[16],1);rx(252);assert.equal(state()[7],0);
console.log('PASS step rests, undo, migration, arm, real-time chord gates, silence, loop, save, capacity and MIDI clock');
