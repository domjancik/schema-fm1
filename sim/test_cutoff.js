const fs=require('node:fs'),assert=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=3){while(n--)e.web_render(735)}
function snap(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),386)}
function map(){e.web_keys(1<<10);tick();e.web_keys(0);tick()}
tick(48);e.schema_grid_demo(9);tick();
assert.equal(snap()[1],1);assert.equal(snap()[3],0);
assert.equal(e.schema_live_number(),-1);
map();assert.equal(snap()[18+22*snap()[1]],7);assert.equal(snap()[19+22*snap()[1]],0);
map();assert.equal(snap()[1],1);
e.web_keys(1<<12);
const values=[],brightness=[];
for(let i=0;i<66;i++){
 tick(1);values.push(e.schema_live_number());
 const out=new Float32Array(e.memory.buffer,e.web_out_l(),735);
 let diff=0,power=0;
 for(let j=1;j<out.length;j++){diff+=(out[j]-out[j-1])**2;power+=out[j]**2}
 brightness.push(diff/power);
}
const peak=Math.max(...values);
assert.ok(values[1]<22 && peak>=85 && values.at(-1)===28,values.join(','));
assert.ok(brightness[18]>brightness[65]*2,'saw brightens audibly near the peak');
e.web_keys(0);tick(6);assert.equal(e.schema_live_number(),9);
tick(66);assert.equal(snap()[7],0);
console.log('PASS: Map opens bare ADSR, cutoff peaks at',peak,'then sustains at 28 and releases to 9. Brightness ratio',brightness[18]/brightness[65]);
