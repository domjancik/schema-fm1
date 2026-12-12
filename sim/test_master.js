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
turn(4,5);assert.equal(stages()[6],4,'full delay pool restricts newly inserted stage to lightweight types');
turn(6,-1);assert.equal(snap()[371],1);tap(8);assert.deepEqual(stages(),initial);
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
