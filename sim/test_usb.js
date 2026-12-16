const assert=require('node:assert/strict'),fs=require('node:fs');
const mod=new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();for(let i=0;i<32;i++)e.web_render(735);
function req(op,slot=0,data=[],bad=false){
 let a=[125,83,67,72,1,op,7,slot,...data];a.push((128-a.reduce((s,x)=>s+x,0)%128+(bad?1:0))%128);
 const mem=new Uint8Array(e.memory.buffer),base=e.schema_usb_buf();mem.set(a,base);
 let n=e.schema_usb_call(a.length);let r=mem.slice(base,base+n);
 assert.equal(r[5],op+32);assert.equal(r[6],7);assert.equal(r.reduce((s,x)=>s+x,0)%128,0);
 return [r[8],Array.from(r.slice(9,-1))];
}
assert.equal(req(0)[0],0);
const initial=req(1)[1];assert.equal(initial.length,362);
// Blank Schéma storage must expose the release bank through the normal slot API.
const factoryFiles=fs.readdirSync('outputs/FM1-Preset-Set').filter(name=>name.endsWith('.json'));
assert.equal(factoryFiles.length,23);
for(const name of factoryFiles){
 const slot=Number(name.slice(0,3))-1;
 const expected=JSON.parse(fs.readFileSync('outputs/FM1-Preset-Set/'+name)).data;
 const [status,actual]=req(2,slot);
 assert.equal(status,0);
 assert.deepEqual(actual,expected,'Factory slot '+(slot+1)+' must match '+name);
}
const prev=req(2,17)[1],neighbor=req(2,16)[1];e.schema_grid_demo(process.env.DRIVER_PATCH?3:2);let edited=req(1)[1];assert.notDeepEqual(edited,initial);
assert.deepEqual(req(2,17)[1],prev);assert.equal(req(4,17,edited)[0],0);
assert.deepEqual(req(2,17)[1],edited);assert.deepEqual(req(2,16)[1],neighbor);
assert.equal(req(3,0,initial)[0],0);assert.deepEqual(req(1)[1],initial);
let broken=[...edited];broken[352]=127;
assert.notEqual(req(3,0,broken)[0],0);assert.notEqual(req(4,17,initial,true)[0],0);
broken=[...edited];broken[15*22+1]=127;assert.notEqual(req(4,17,broken)[0],0);
assert.deepEqual(req(2,17)[1],edited);assert.deepEqual(req(1)[1],initial);
console.log('PASS: live/slot read and write, isolation, invalid patch and checksum rejection');
// Cold boot a second instance from the store bytes produced by the slot write.
const reboot=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
reboot._initialize?.();
for(let i=0;i<e.web_nobj();i++){
 const n=e.web_store_len(i);if(n<=0)continue;
 const bytes=new Uint8Array(e.memory.buffer,e.web_store(i),n).slice();
 new Uint8Array(reboot.memory.buffer,reboot.web_store(i),n).set(bytes);reboot.web_store_set_len(i,n);
}
reboot.web_boot();
let q=[125,83,67,72,1,2,1,17];q.push((-q.reduce((s,v)=>s+v))&127);
let addr=reboot.schema_usb_buf(),mem=new Uint8Array(reboot.memory.buffer);mem.set(q,addr);
assert.equal(reboot.schema_usb_call(q.length),372);
assert.deepEqual(Array.from(mem.slice(addr+9,addr+371)),edited);
console.log('PASS: saved USB patch survives a simulated cold boot');
const legacy=Array(362).fill(0);
legacy[0]=11;legacy[1]=2;legacy[2]=1;legacy[3]=2;
legacy[6]=100;legacy[10]=10;legacy[14]=90;legacy[22]=2;legacy[44]=3;
assert.equal(req(3,0,legacy)[0],0);
const migrated=req(1)[1];assert.equal(migrated[352],1);assert.equal(migrated[0],0);
assert.deepEqual(migrated.slice(22+18+1,22+22),[11,10,90]);
legacy[7]=1;assert.notEqual(req(3,0,legacy)[0],0);
assert.deepEqual(req(1)[1],migrated);
console.log('PASS: USB converts fixed Drive into Osc.Level attachment and rejects dynamic fields atomically');
e.schema_grid_demo(8);
const seven=req(1)[1];
assert.equal(seven[9*22+7],26);
assert.equal(req(4,99,seven)[0],0);
assert.deepEqual(req(2,99)[1],seven);
assert.equal(req(3,99,seven)[0],0);
assert.deepEqual(req(1)[1],seven);
for(const [field,badValue] of [[5,99],[7,25],[2,97],[7,125]]){
 const broken=seven.slice();broken[9*22+field]=badValue;
 assert.notEqual(req(3,99,broken)[0],0);
 assert.deepEqual(req(1)[1],seven);
}
console.log('PASS: USB pitch and relative mappings round-trip, malformed encodings rejected');
