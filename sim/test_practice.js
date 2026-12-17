const fs=require('node:fs'),a=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=3){while(n--)e.web_render(735)}
function button(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function key(k){e.web_keys(1<<k);tick();e.web_keys(0);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),390).slice()}
tick(55);e.schema_grid_demo(8);tick();turn(4,2);
const saved=state(),writes=e.web_store_writes();
function begin(index){
 e.web_buttons(32);tick(35);e.web_buttons(0);tick();turn(3,1);turn(0,-8);turn(0,index);
 a.equal(state()[387],index+1);button(1024);a.equal(state()[388],1);
 button(128);turn(2,5);a.equal(e.web_store_writes(),writes);
}
function done(){
 a.equal(state()[389],61);
 e.web_keys(1<<15);tick();button(32);e.web_keys(0);tick();
 a.deepEqual(state(),saved);a.equal(e.web_store_writes(),writes);
}
begin(0);key(14);button(16);key(0);turn(1,1);key(0);key(1);key(1);
turn(4,15);key(14);
a.equal(state()[388],10);
button(1024);a.equal(state()[388],10,'PLAY cannot skip the SELECT lesson');
turn(0,-1);a.equal(state()[388],10,'the other oscillator is not Add');
turn(0,7);a.equal(state()[388],11,'fast SELECT stops at Add');
turn(3,1);turn(4,-20);
a.equal(state()[18+22*state()[1]],9);done();
begin(1);key(14);button(16);key(0);turn(0,12);key(0);turn(4,-10);
button(4);key(10);key(10);turn(4,55);turn(3,2);turn(4,-40);
key(10);turn(5,10);turn(6,-20);key(14);done();
begin(2);button(16);key(10);turn(0,1);key(10);turn(5,5);turn(6,-5);
button(64);button(2);a.equal(state()[11],4);key(15);turn(3,20);button(16);done();
begin(3);button(16);button(514);turn(4,12);key(16);
function layer(d){e.web_buttons(2);tick();turn(0,d);e.web_buttons(0);tick()}
layer(1);turn(3,1);turn(4,-20);layer(-1);done();
begin(1);key(14);button(16);key(0);button(32);a.deepEqual(state(),saved);
console.log('PASS all four practice paths, disabled writes, exit during a preview and restoration of unsaved edits');
