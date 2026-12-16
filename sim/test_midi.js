const fs=require('node:fs'),assert=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=2){while(n--)e.web_render(735)}
function tap(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),385)}
function rx(port,s,x=0,y=0){e.web_midi_in(port,(s>=248?15:s===242?3:s>>4)|(s<<8)|(x<<16)|(y<<24));tick()}
function output(){
 const pkts=Array.from(new Uint32Array(e.memory.buffer,e.web_out_pkts(),e.web_out_n()),p=>(p>>8)&255);
 e.web_out_clear();return pkts;
}
const REC=2048,PLAY=1024,SEQ=512,SEL=2,SAVE=128;
tick(45);tap(SEQ);tap(SEL);assert.equal(state()[11],3);
rx(2,0x9f,60,100);assert.equal(state()[7],1);
turn(3,1);assert.equal(state()[7],0,'changing input releases notes');
turn(4,2); // USB, channel 2
rx(1,0x91,60,123);rx(0,0x90,60,123);assert.equal(state()[7],0);
rx(0,0x91,60,123);assert.equal(state()[7],1);
rx(0,0xb1,64,127);rx(0,0x91,60);assert.equal(state()[7],1);
rx(0,0xb1,64);assert.equal(state()[7],0);
rx(0,0xc0,3);assert.equal(state()[8],0);
rx(0,0xc1,3);assert.equal(state()[8],3);
turn(5,3);tap(SAVE);e.web_boot();tick(40);
tap(REC);for(const k of [60,64,67,72]){rx(0,0x91,k,100);rx(0,0x81,k)}
tap(REC);rx(0,0xfa);assert.equal(state()[16],0,'USB clock rejected');
rx(1,0xfa);assert.equal(state()[16],1);assert.equal(e.schema_seq_head(),-1);
rx(1,0xf8);assert.equal(e.schema_seq_note(),61);
for(let i=0;i<5;i++)rx(1,0xf8);
assert.equal(e.schema_seq_head(),0);rx(1,0xf8);assert.equal(e.schema_seq_note(),65);
rx(0,0xfc);assert.equal(state()[16],1);
rx(1,0xfc);assert.equal(state()[16],0);assert.equal(state()[7],0);
rx(1,0xfb);for(let i=0;i<6;i++)rx(1,0xf8);
assert.equal(e.schema_seq_note(),68);
rx(1,0xfc);rx(1,0xf2,3);rx(1,0xfb);rx(1,0xf8);
assert.equal(e.schema_seq_note(),73);
tick(42);assert.equal(state()[16],0,'clock loss');assert.equal(state()[7],0);
assert.deepEqual(output(),[],'no clock echo');
tap(SEL);turn(6,1);tap(SAVE);e.web_boot();tick(40);
tap(PLAY);rx(0,0xfc);assert.equal(state()[16],1,'internal rejects external Stop');
const first=output();assert.equal(first[0],250);assert.ok(first.includes(248));
e.schema_audio_only(44100*4);assert.deepEqual(output(),Array(192).fill(248));
rx(0,0xb1,123);assert.equal(state()[16],1,'channel panic keeps the sequencer playing');
tap(PLAY);assert.equal(output().at(-1),252);tick(20);assert.deepEqual(output(),[]);
tap(SEQ);turn(4,1);tap(PLAY);assert.equal(output()[0],250,'clock with empty pattern');
tap(SEL);turn(6,-1);assert.equal(output().at(-1),252);
turn(5,-1);rx(2,0xfa);rx(2,0xf8);rx(0,0xfa);rx(0,0xf8);
assert.deepEqual(output(),[]);
console.log('PASS MIDI input port and channel, recording, sync, continue, position, loss, 24 PPQN, stop, persistence');
