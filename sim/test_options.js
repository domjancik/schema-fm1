const assert=require('node:assert/strict'),fs=require('node:fs');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize();e.web_boot();function tick(){for(let i=0;i<6;i++)e.web_render(735)}
for(let i=0;i<10;i++)tick();e.schema_grid_demo(3);tick();
function label(){const p=e.schema_option_label();if(!p)return '';const bytes=new Uint8Array(e.memory.buffer,p,32);return Buffer.from(bytes.slice(0,bytes.indexOf(0))).toString()}
e.web_enc(3,-2);tick();assert.equal(label(),'Pulse');
e.web_enc(4,-1);tick();assert.equal(label(),'Saw');
e.web_enc(4,2);tick();assert.equal(label(),'Triangle');
e.web_enc(4,10);tick();assert.equal(label(),'Triangle');
console.log('PASS: stored Wave 67 displays Pulse and each encoder step changes one waveform');
function loadOption(kind,field,value,child=0){
 const patch=Array(362).fill(0);patch[0]=kind;patch[6+field*4]=value;
 if(child){patch[1]=1;patch[2]=1;patch[22]=child}
 const packet=[125,83,67,72,1,3,1,0,...patch];packet.push((-packet.reduce((a,b)=>a+b))&127);
 const at=e.schema_usb_buf(),memory=new Uint8Array(e.memory.buffer);memory.set(packet,at);
 assert.equal(e.schema_usb_call(packet.length),10);assert.equal(memory[at+8],0);
 e.web_enc(3,field);tick();
}
for(const [kind,field,value,want,child] of [
 [8,2,0,'Low-pass'],[8,2,50,'Band-pass'],[8,2,100,'High-pass'],
 [4,0,0,'Velocity'],[4,0,50,'Pressure'],[4,0,100,'MIDI CC'],
 [5,0,100,'Macro 8'],[13,0,1,'2 above'],[3,3,67,'Square'],
 [22,1,25,'1/32'],[22,1,75,'1/8'],[23,1,100,'1/8 dot'],[23,2,75,'3'],[2,2,50,'']
]){
 loadOption(kind,field,value,child);assert.equal(label(),want);
}
console.log('PASS: filter, MIDI, macro, Layer Above, LFO and continuous width');
