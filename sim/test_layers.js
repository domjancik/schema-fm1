const assert=require('node:assert/strict'),fs=require('node:fs');
const mod=new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=3){while(n--)e.web_render(735)}
function state(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),371)}
function buttons(mask){e.web_buttons(mask);tick()}
function key(n){e.web_keys(1<<n);tick();e.web_keys(0);tick()}
function turn(n){e.web_enc(0,n);tick()}
tick(45);e.schema_grid_demo(2);tick();assert.equal(state()[1],5);
buttons(2);turn(-1);assert.equal(state()[1],1);turn(-1);assert.equal(state()[1],0);turn(1);
buttons(2|512);buttons(2);assert.equal(state()[19],3);
let inserted=Array.from(state().slice(18));key(5);assert.equal(state()[19],2);
buttons(0);key(11);assert.deepEqual(Array.from(state().slice(18)),inserted);
console.log('PASS: layer navigation, insertion, removal and undo using panel events');
function tabSelected(slot){
 const fb=new Uint16Array(e.memory.buffer,e.web_fb(),57600);
 const raw=fb[21*240+68+slot*24+3],rgb=((raw<<8)|(raw>>8))&65535;
 return ((rgb>>5)&63)>47;
}
function tabs(current,count){for(let i=0;i<5;i++)assert.equal(tabSelected(i),i===current,'active layer tab '+i);assert.ok(current<=count)}
tick(45);e.schema_grid_demo(2);tick();tabs(2,2);
buttons(2);turn(-1);tabs(1,2);turn(-1);tabs(0,2);turn(-1);tabs(2,2);
buttons(2|512);buttons(2);tabs(3,3);buttons(2|512);buttons(2);tabs(4,4);
turn(1);tabs(0,4);buttons(0);tabs(0,4);
console.log('PASS: native tab highlight follows held SELECT, wraparound, added layers and release');
