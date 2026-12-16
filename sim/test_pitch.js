const fs=require('node:fs'),a=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=3){while(n--)e.web_render(735)}
function button(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function key(k){e.web_keys(1<<k);tick();e.web_keys(0);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),385).slice()}
function selected(){const s=state(),at=18+22*s[1];return s.slice(at,at+22)}
function cents(){const n=selected();return [6,8,9].map((j,t)=>n[2+t]*100+n[j]-4800)}
tick(48);e.schema_grid_demo(8);tick();
a.equal(state()[1],9);a.deepEqual(cents(),[0,0,9]);
const snapshot=state().slice(18,371);
turn(4,7);e.web_buttons(2);tick();turn(4,-5);turn(5,-50);turn(6,41);e.web_buttons(0);tick();
a.deepEqual(cents(),[695,-50,50]);
turn(5,-2);turn(6,2);a.deepEqual(cents(),[695,-250,250]);
a.equal(e.schema_live_number(),4800+710);
key(10);a.equal(e.schema_map_choice(),1);
turn(3,-1);turn(4,1);button(16);a.deepEqual(cents(),[695,-250,250]);
key(10);turn(4,1);key(10);a.equal(selected()[5],97);a.equal(e.schema_live_number(),5495);
key(10);turn(4,-1);turn(0,-1);key(10);
a.equal(selected()[0],3,'attached driver opens on LFO');
key(10);a.equal(state()[1],9);a.deepEqual(cents(),[695,-250,250]);
a.ok(selected()[7]>=34);a.equal(e.schema_live_number(),-1);
e.web_keys(1<<16);tick(10);a.ok(Math.abs(e.schema_live_number()-5495)<=250);
e.web_keys(0);tick();
key(10);a.equal(selected()[0],3);key(10);a.equal(state()[1],9);
button(128);const saved=state().slice(18,371);e.web_boot();tick(45);
a.deepEqual(state().slice(18,371),saved);
a.notDeepEqual(snapshot,saved);
console.log('PASS: semitones and cents, direct endpoints past 100 ct, map cancel, relative macro, LFO, save and reboot');
