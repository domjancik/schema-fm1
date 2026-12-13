// Compare both ends of all four performance knobs against actual audio.
const fs=require('node:fs'),assert=require('node:assert/strict');
const mod=new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const folder='outputs/FM1-Preset-Set';
function boot(){
 const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
 e._initialize();e.web_boot();e.web_master(4096);
 for(let i=0;i<32;i++)e.web_render(1024);
 return e;
}
function patch(e,op,slot,data=[]){
 const a=[125,83,67,72,1,op,1,slot,...data];a.push((-a.reduce((x,y)=>x+y,0))&127);
 const mem=new Uint8Array(e.memory.buffer),ptr=e.schema_usb_buf();mem.set(a,ptr);
 const n=e.schema_usb_call(a.length);assert(n>=10&&mem[ptr+8]===0);
 return Array.from(mem.slice(ptr+9,ptr+n-1));
}
function render(data,lane,value){
 const e=boot(),a=data.slice();a[353+lane]=value;patch(e,3,0,a);
 const samples=new Float32Array(512*210);
 for(let i=0;i<210;i++){
  if(i===0)e.web_keys(1<<15);
  if(i===112||i===162)e.web_keys(0);if(i===159)e.web_keys(1<<20);
  e.web_render(512);
  samples.set(new Float32Array(e.memory.buffer,e.web_out_l(),512),512*i);
 }
 return samples;
}
const bank=boot(),files=fs.readdirSync(folder).filter(f=>f.endsWith('.json'));
assert.equal(files.length,23);
for(const f of files){
 const a=JSON.parse(fs.readFileSync(folder+'/'+f)).data;
 assert.deepEqual(patch(bank,2,+f.slice(0,3)-1),a,f);
 for(let i=0;i<4;i++){
  const low=render(a,i,0),high=render(a,i,100);let diff=0;
  for(let j=0;j<low.length;j++)diff+=(low[j]-high[j])**2;
  assert(Number.isFinite(diff)&&diff>.000001,f+' M'+(i+1)+' has no audible change');
 }
}
console.log('PASS: 23 factory slots match JSON, all 92 performance macros change the rendered sound');
