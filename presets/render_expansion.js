/* Render with the same WebAssembly firmware as the simulator. No MIDI ports. */
const fs = require('node:fs');
const assert = require('node:assert/strict');
const path = require('node:path');
const firmware = new WebAssembly.Module(fs.readFileSync('work/schema.wasm'));
const folder = 'outputs/FM1-Preset-Set';
const files = fs.readdirSync(folder).filter(name => /^(01[4-9]|02[0-6])-.*\.json$/.test(name)).sort();
assert.equal(files.length, 13);
function boot() {
  const e = new WebAssembly.Instance(firmware, {wasi_snapshot_preview1:new Proxy({}, {get:()=>()=>0})}).exports;
  e._initialize(); e.web_boot(); e.web_master(4096);
  for (let i=0;i<45;i++) e.web_render(735);
  return e;
}
function patch(e, op, slot, data=[]) {
  const packet=[125,83,67,72,1,op,1,slot,...data];
  packet.push((-packet.reduce((a,b)=>a+b,0))&127);
  const ram=new Uint8Array(e.memory.buffer), addr=e.schema_usb_buf();
  ram.set(packet,addr);
  const size=e.schema_usb_call(packet.length);
  assert(size>=10 && ram[addr+8]===0);
  return Array.from(ram.slice(addr+9,addr+size-1));
}
function midi(e,status,n,v) {
  e.web_midi_in(0,(status>>4)|(status<<8)|(n<<16)|(v<<24));
}
function render(data,slot,macro) {
  const e=boot(), copy=data.slice();
  copy[353]=macro;
  patch(e,3,0,copy); assert.deepEqual(patch(e,1,0),copy);
  const samples=[];
  function hold(seconds) {
    for(let remaining=Math.round(seconds*44100);remaining>0;) {
      const n=Math.min(512,remaining);e.web_render(n);
      samples.push(...new Float32Array(e.memory.buffer,e.web_out_l(),n));
      remaining-=n;
    }
  }
  const bass=slot===19?69:slot===21?45:53;
  // Keep the first voice sounding throughout two new, differently struck notes.
  midi(e,144,bass,78); hold(.76);
  midi(e,144,bass+7,61); hold(.32);
  midi(e,144,bass+12,112); hold(.61);
  midi(e,128,bass+12,0); hold(.12);
  midi(e,144,bass+12,94); hold(.36);
  for(const note of [bass,bass+7,bass+12]) midi(e,128,note,0);
  hold(1.05);return samples;
}
const chunks=[], bank=boot();
for(const file of files) {
  const slot=Number(file.slice(0,3)),data=JSON.parse(fs.readFileSync(path.join(folder,file))).data;
  patch(bank,4,slot-1,data);assert.deepEqual(patch(bank,2,slot-1),data);
  const audio=render(data,slot,50), closed=render(data,slot,0), open=render(data,slot,100);
  let energy=0,peak=0,delta=0;
  const pcm=Buffer.alloc(audio.length*2);
  for(let i=0;i<audio.length;i++) {
    const x=audio[i];assert(Number.isFinite(x));peak=Math.max(peak,Math.abs(x));energy+=x*x;
    delta+=(closed[i]-open[i])**2;pcm.writeInt16LE(Math.round(32767*x),2*i);
  }
  const rms=Math.sqrt(energy/audio.length),motion=Math.sqrt(delta/audio.length);
  console.log(file,'peak',peak.toFixed(3),'RMS',rms.toFixed(3),'macro difference',motion.toFixed(3));
  assert(peak>.025 && peak<.98 && rms>.004 && motion>.001);
  chunks.push(pcm);
}
// Capture just the emulated store. The demo gets its own disposable copy.
midi(bank,192,13,0);
for(let i=0;i<4;i++)bank.web_render(735);
bank.web_buttons(128);bank.web_render(1024);bank.web_buttons(0);bank.web_render(1024);
const store={};
for(let i=0;i<bank.web_nobj();i++){
  const len=bank.web_store_len(i);
  if(len>0)store[i]=Array.from(new Uint8Array(bank.memory.buffer,bank.web_store(i),len));
}
fs.writeFileSync('work/preset-demo-store.json',JSON.stringify(store));
function saveAudio(chunks,file){
const pcm=Buffer.concat(chunks),h=Buffer.alloc(44);
h.write('RIFF');h.writeUInt32LE(36+pcm.length,4);h.write('WAVEfmt ',8);h.writeUInt32LE(16,16);
h.writeUInt16LE(1,20);h.writeUInt16LE(1,22);h.writeUInt32LE(44100,24);h.writeUInt32LE(88200,28);
h.writeUInt16LE(2,32);h.writeUInt16LE(16,34);h.write('data',36);h.writeUInt32LE(pcm.length,40);
fs.writeFileSync(file,Buffer.concat([h,pcm]));
}
saveAudio(chunks.slice(0,8),'outputs/FM1-Presets-14-21.wav');
saveAudio(chunks.slice(8),'outputs/FM1-Presets-22-26.wav');
