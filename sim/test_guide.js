const fs=require('node:fs'),assert=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=2){while(n--)e.web_render(735)}
function tap(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function key(k){e.web_keys(1<<k);tick();e.web_keys(0);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function snap(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),387).slice()}
function page(){return snap()[386]}
function open(){e.web_buttons(32);tick(36);e.web_buttons(0);tick();assert.ok(page())}
function close(){tap(32);assert.equal(page(),0)}
tick(50);
const ptr=e.schema_guide_overflow();
assert.equal(ptr,0,ptr?Buffer.from(e.memory.buffer,ptr,60).toString().split('\0')[0]:'');
const before=snap(),writes=e.web_store_writes();
tap(32);assert.equal(page(),0);tap(32);
e.web_keys(1<<3);tick();open();assert.equal(page(),1);assert.equal(snap()[7],1);
e.web_keys(0);tick();assert.equal(snap()[7],0);
const count=e.schema_guide_count();assert.equal(count,60);
for(let i=1;i<=count;i++){assert.equal(page(),i);turn(0,1)}
tap(2);assert.equal(e.schema_guide_index(),1);turn(1,-1);assert.ok(page()<count);
tap(2);assert.equal(e.schema_guide_index(),0);
for(let k=0;k<12;k++){
 key(k);assert.equal(snap()[7],0);assert.ok(e.web_lit_keys()&(1<<k));
}
for(let b=0;b<14;b++)if(b!==5 && b!==6)tap(1<<b);
for(let i=2;i<=6;i++)turn(i,1);
assert.equal(e.web_store_writes(),writes);close();
assert.deepEqual(snap(),before);
tap(16);key(0);assert.equal(e.schema_picker(),0);
const preview=snap();open();key(5);tap(128);close();
assert.equal(e.schema_picker(),0);assert.deepEqual(snap(),preview);
tap(16);key(10);assert.ok(e.schema_map_choice()>=0);
const draft=snap(),lane=e.schema_map_choice();open();turn(0,1);key(10);tap(64);
assert.equal(page(),0);assert.equal(e.schema_map_choice(),lane);assert.deepEqual(snap(),draft);
tap(16);tap(64);tap(2048);key(4);key(6);tap(1024);
open();const phase=e.schema_seq_phase();tick(3);assert.notEqual(e.schema_seq_phase(),phase);
tap(1024);assert.equal(snap()[16],1);close();tap(1024);
assert.equal(snap()[7],0);
console.log('PASS: 60 guide lessons and font bounds, button lookups, LEDs, note releases, previews, mapping and uninterrupted playback');
