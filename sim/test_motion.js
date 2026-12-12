/* Exercise exact UI frames without browser scheduling jitter. */
const fs=require('node:fs'), assert=require('node:assert/strict');
const mod=new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_master(2500);e.web_boot();
function tick(){e.web_render(735)}
function wait(n){for(let i=0;i<n;i++)tick()}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),371)}
function pixel(x,y){let v=new Uint16Array(e.memory.buffer,e.web_fb(),57600)[y*240+x];return ((v<<8)|(v>>8))&65535}
function ruler(){let n=0;const ink=pixel(7,216);for(let x=7;x<233;x++)if(pixel(x,216)===ink)n++;return n}
wait(45);e.schema_grid_demo();wait(32);
const start=ruler();e.web_enc(4,-60);tick();const first=ruler();
assert.equal(state()[18+3*22+6+3*4],16,'the actual patch must already use the new value');
assert(first>45 && first<=start,'ruler should move separately from value');
const bins=new Set();for(let i=0;i<22;i++){tick();bins.add(ruler())}
assert(bins.size>=3 && Math.abs(ruler()-36)<=1);
e.schema_pick_card(55,66);tick();
assert.equal(state()[1],0);
const selected=pixel(6,65);wait(24);assert.notEqual(pixel(6,65),selected,'highlight should settle');
console.log('PASS: immediate value and selection; intermediate ruler and highlight frames');

const host=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
host._initialize?.();host.web_boot();
const step=()=>host.web_render(735);
function frames(n){for(let i=0;i<n;i++)step()}
function button(i){host.web_buttons(1<<i);frames(2);host.web_buttons(0);step()}
function snap(){return new Uint8Array(host.memory.buffer,host.schema_snapshot(),371)}
function dot(x,y){const n=new Uint16Array(host.memory.buffer,host.web_fb(),57600)[240*y+x];return ((n>>8)|(n<<8))&65535}
function bar(axis){for(let i=0;i<(axis?128:228);i++)if((axis?dot(237,34+i):dot(6+i,169))===0x76f8)return i;return -1}
frames(45);host.schema_grid_demo(1);frames(32);
const mint=dot(6,169);
assert.equal(mint,0x76f8);
button(9);button(9);button(9);
assert.equal(snap()[1],5);
const xs=new Set();for(let i=0;i<20;i++){step();xs.add(bar(0))}
assert(xs.size>=3 && bar(0)===57,'horizontal scrollbar follows actual animated position');
button(10);button(10);button(10);button(10);
const ys=new Set();for(let i=0;i<20;i++){step();ys.add(bar(1))}
assert(ys.size>=3 && bar(1)>0,'vertical scroll has intermediate frames');
console.log('PASS: four-branch demo, horizontal and vertical scrolling');

/* The two-input example starts with Osc on the right. Move it left. The
   routing changes on the key event, while its interior crosses the LCD. */
const bmod=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
bmod._initialize?.();bmod.web_boot();
const frame=()=>bmod.web_render(735);
function advance(n){while(n--)frame()}
function patch(){return new Uint8Array(bmod.memory.buffer,bmod.schema_snapshot(),371)}
function press(op){bmod.web_keys(1<<op);advance(2);bmod.web_keys(0);frame()}
function region(){let v=new Uint16Array(bmod.memory.buffer,bmod.web_fb(),57600),h=0;for(let y=72;y<88;y++)for(let x=15;x<220;x++)h=(h*31+v[y*240+x])|0;return h}
advance(45);bmod.schema_grid_demo(0);advance(32);
let osc=patch()[1], mix=2;
press(8);
assert.equal(patch()[18+22*mix+2],osc,'input order updates immediately');
let moving=new Set();for(let i=0;i<22;i++){frame();moving.add(region())}
assert(moving.size>=5,'moving branches must show intermediate card positions');
console.log('PASS: immediate input reorder and animated card travel');
press(5);
assert.equal(patch()[18+osc*22],0,'deleted branch immediately leaves the graph');
moving.clear();for(let i=0;i<22;i++){frame();moving.add(region())}
assert(moving.size>=5,'remaining branch expands after deletion');
press(1);
assert.equal(patch()[18+mix*22+1],2,'inserted input is immediately connected');
moving.clear();for(let i=0;i<22;i++){frame();moving.add(region())}
assert(moving.size>=5,'inserted branch arrives over intermediate frames');
console.log('PASS: immediate delete and insert with visible intermediate geometry');
// The 240px editor footer lists all four Osc properties and marks Level.
const tabs=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
tabs._initialize?.();tabs.web_boot();
function spin(n){while(n--)tabs.web_render(735)}
spin(40);tabs.schema_grid_demo(0);spin(32);
function tabPixel(x){let v=new Uint16Array(tabs.memory.buffer,tabs.web_fb(),57600)[237*240+x];return ((v<<8)|(v>>8))&65535}
assert.equal(tabPixel(216),0x76f8,'underline identifies Level on the LCD');
tabs.web_enc(3,-1);spin(2);
assert.equal(tabPixel(158),0x76f8,'KNOB1 moves the underline to Width');
assert.notEqual(tabPixel(216),0x76f8);
console.log('PASS: LCD parameter strip follows KNOB1');
tabs.web_buttons(1<<10);spin(2);tabs.web_buttons(0);spin(2);
tabs.web_enc(3,12);spin(2);
let info=new Uint8Array(tabs.memory.buffer,tabs.schema_snapshot(),371);
assert.equal(info[1],2);assert.equal(info[3],1,'Add offers only connected inputs A and B');
console.log('PASS: parameter selector stops at last available input');
// Structural walk of the two-branch example, including a reordered input.
function navTurn(d){tabs.web_enc(0,d);spin(2);tabs.schema_snapshot();return info[1]}
assert.equal(navTurn(-1),3,'before Add is its right-hand source, Osc');
assert.equal(navTurn(-1),0,'before Osc is its left sibling FM6');
assert.equal(navTurn(3),1,'three detents reach the output, ADSR');
assert.equal(navTurn(1),0,'wrap to the leftmost source');
tabs.web_keys(1<<9);spin(3);tabs.web_keys(0);spin(2);
assert.equal(navTurn(1),2,'after moving FM6 to the right it leads directly to Add');
console.log('PASS: SELECT follows the live input order in either direction');

const h=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
h._initialize?.();h.web_boot();
function hf(n){while(n--)h.web_render(735)}
function hs(){return new Uint8Array(h.memory.buffer,h.schema_snapshot(),371)}
hf(45);h.schema_grid_demo(0);hf(32);
const oldGraph=Array.from(hs().slice(18));
h.web_buttons(16);hf(31);
assert.equal(hs()[0],1,'holding EDIT keeps routing active');
h.web_keys((1<<5)|(1<<17));hf(3);
assert.deepEqual(Array.from(hs().slice(18)),oldGraph,'Delete only previews');
assert.equal(hs()[7],1,'right-hand notes still play');
h.web_buttons(0);hf(4);h.web_keys(0);hf(4);
assert.equal(hs()[7],0);assert.deepEqual(Array.from(hs().slice(18)),oldGraph);
h.web_keys(1<<5);hf(4);assert.notDeepEqual(Array.from(hs().slice(18)),oldGraph,'fresh Delete executes');
h.web_keys(0);hf(2);h.web_buttons(16);hf(2);h.web_buttons(0);hf(2);assert.equal(hs()[0],0,'tap still exits');
console.log('PASS: held EDIT previews Delete, allows right-hand playing, releases safely and tap exits');
// A diagnostic view must preserve the sound being investigated.
const diag=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
diag._initialize?.();diag.web_boot();
function dt(n){while(n--)diag.web_render(735)}
function ds(){return new Uint8Array(diag.memory.buffer,diag.schema_snapshot(),371)}
dt(45);diag.web_keys((1<<15)|(1<<19));dt(4);let initialMono=ds()[13];
diag.web_buttons(1<<5);dt(3);diag.web_buttons(0);dt(3);
assert.equal(ds()[7],2,'GLO diagnostics retain held voices');assert.equal(ds()[13],initialMono);
diag.web_keys(0);dt(3);assert.equal(ds()[7],0);
console.log('PASS: GLO diagnostics leave notes and polyphony intact');
