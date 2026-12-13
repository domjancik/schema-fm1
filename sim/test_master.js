const assert = require('node:assert/strict');
const fs = require('node:fs');
const mod = new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const e = new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function render(n=256){e.web_render(n);return new Float32Array(e.memory.buffer,e.web_out_l(),n);}
function tick(n=4){while(n--)render();}
function tap(mask){e.web_buttons(mask);tick();e.web_buttons(0);tick();}
function turn(role,delta){e.web_enc(role,delta);tick();}
function snap(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),385);}
function stages(){return Array.from(snap().slice(373,373+3*snap()[372]));}
tick(130);e.schema_grid_demo(5);tick();
const initial=stages();
tap(1024);assert.equal(snap()[16],1);
turn(2,1);assert.equal(snap()[8],1);assert.equal(snap()[16],1);assert.deepEqual(stages(),initial);
let sounded=false;for(let i=0;i<130;i++){render();sounded ||= !!snap()[7];}
assert.ok(sounded,'next steps sound on the new preset');tap(1024);
// Hold a played note until both histories contain signal. A preset switch kills
// the source voices. After input latency the remaining audio must be the master.
e.web_keys(1<<14);tick(55);turn(2,-1);e.web_keys(0);tick(4);
assert.equal(snap()[7],0);
let peak=0;for(let i=0;i<20;i++)for(const x of render())peak=Math.max(peak,Math.abs(x));
assert.ok(peak>0.0001,'master tail after switch: '+peak);
tap(4);assert.equal(snap()[372],4);tap(4);assert.equal(snap()[372],4);
turn(4,5);assert.equal(stages()[6],6,'full pool still lets K2 reach Long Delay');
function hasAmber(){
 const pixels=new Uint16Array(e.memory.buffer,e.web_fb(),57600);
 return pixels.subarray(28*240,172*240).includes(0xcbfd); // RGB565 BE (255,184,91)
}
tick(48);assert.ok(hasAmber(),'waiting FX must be visibly inactive');
turn(6,-1);assert.equal(snap()[371],1);tap(8);tick(48);
assert.ok(!hasAmber(),'no warning once the waiting stage is gone');assert.deepEqual(stages(),initial);
const bankLength=e.web_store_len(3);tap(128);assert.equal(e.web_store_len(3),bankLength,'saving master leaves sound bank alone');
e.web_boot();tick(130);assert.deepEqual(stages(),initial);
console.log('PASS: playback across preset changes, isolated tail peak',peak,'stage and line ceilings, move, delete, independent save and recall');

// The 0.9 settings record ends before the appended MasterChain. Rebuild that
// prefix from a real save, set its original effect fields, and boot through it.
const storage=e.web_store(0);
const oldLength=e.web_store_len(0)-16; // 13-byte chain plus 3 bytes alignment
const legacy=new Uint8Array(e.memory.buffer,storage,oldLength);
legacy[5]=5;
legacy[4+3+16+256+353+3]=61;
e.web_store_set_len(0,oldLength);e.web_boot();tick(130);
assert.deepEqual(stages(),[5,61,50]);
console.log('PASS: legacy single-effect settings migrate into one master stage');

tap(512);assert.equal(snap()[11],2);
turn(3,11);turn(2,1);tap(128);
const tempoOffset=4+3+16+256+353+2;
assert.equal(new Uint8Array(e.memory.buffer,e.web_store(0))[tempoOffset],131);
e.web_boot();tick(130);tap(512);turn(3,-1);tap(128);
assert.equal(new Uint8Array(e.memory.buffer,e.web_store(0))[tempoOffset],130);
console.log('PASS: SEQ + K1 global tempo survives sound change, SAVE and reboot');
// Exercise actual LCD frames with no browser or audio-worklet scheduling jitter.
const m=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
m._initialize?.();m.web_boot();
const frame=()=>m.web_render(735);
function spin(n){while(n--)frame()}
function view(){return new Uint8Array(m.memory.buffer,m.schema_snapshot(),385)}
function bodyHash(){
 const pixels=new Uint16Array(m.memory.buffer,m.web_fb(),57600);
 let h=0;
 for(let i=28*240;i<172*240;i++)h=(31*h+pixels[i])|0;
 return h;
}
function motion(label,action,check){
 const before=bodyHash();action();frame();check();
 const hashes=new Set([bodyHash()]);
 for(let i=0;i<20;i++){frame();hashes.add(bodyHash())}
 assert.ok(hashes.size>=4,label+' should animate, got '+hashes.size+' distinct frames');
 assert.notEqual(bodyHash(),before,label+' should change the resting grid');
 const end=bodyHash();spin(8);assert.equal(bodyHash(),end,label+' should settle');
}
spin(45);m.schema_grid_demo(5);spin(22);
motion('selection',()=>m.web_enc(0,-1),()=>assert.equal(view()[371],0));
motion('wet mix',()=>m.web_enc(3,60),()=>assert.equal(view()[374],82));
motion('tone',()=>m.web_enc(5,50),()=>assert.equal(view()[375],88));
motion('type',()=>m.web_enc(4,1),()=>assert.equal(view()[373],4));
motion('insert',()=>m.web_buttons(4),()=>assert.equal(view()[372],4));
m.web_buttons(0);frame();
motion('move',()=>m.web_enc(6,2),()=>assert.equal(view()[371],3));
motion('remove',()=>m.web_buttons(8),()=>assert.equal(view()[372],3));
m.web_buttons(0);frame();
m.web_enc(0,-2);spin(2);m.web_enc(0,1);spin(2);m.web_enc(0,-1);spin(22);
assert.equal(view()[371],0);
m.schema_pick_card(120,132);spin(25);assert.equal(view()[371],2);
// The outgoing third stage is still expanded on the first frame. Its
// left wing belongs to that visible card, outside the final collapsed row.
m.web_enc(0,-2);frame();assert.equal(view()[371],0);
m.schema_pick_card(32,113);assert.equal(view()[371],2);
spin(20);
m.web_enc(0,-1);frame();m.web_buttons(32);frame();m.web_buttons(0);frame();
const stats=bodyHash();spin(10);assert.equal(bodyHash(),stats,'motion must not overpaint GLO');
console.log('PASS: master motion, immediate edits, rapid retargeting and LCD picking');
