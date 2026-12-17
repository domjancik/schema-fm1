const fs=require('node:fs'),a=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=3){while(n--)e.web_render(735)}
function button(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function key(k){e.web_keys(1<<k);tick();e.web_keys(0);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),385).slice()}
tick(50);e.schema_grid_demo(8);tick();button(64);
e.web_keys(1<<13);tick();button(2);a.equal(state()[11],4);a.equal(state()[7],1);
turn(1,3);button(16);a.equal(state()[1],9);a.equal(state()[3],0);
e.web_keys(0);tick();button(64);button(2);turn(4,-5);button(16);
a.equal(state()[1],1);a.equal(state()[3],0);a.equal(e.schema_live_number(),77);
button(64);button(2);turn(0,1);a.equal(state()[10],1);turn(1,1);
turn(2,21);a.equal(state()[11],4);a.equal(state()[8],21);turn(0,-1);
turn(6,5);button(128);a.equal(e.web_store_writes()>0,true);
button(2);a.equal(state()[11],0);button(34);a.equal(state()[11],0);
button(512);button(2);a.equal(state()[11],3);
console.log('PASS: macro page, playing, multi-target jump, bank, preset, SAVE and SEL shortcuts');
