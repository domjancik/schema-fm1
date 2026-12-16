const fs=require('node:fs'),a=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
const tick=(n=2)=>{while(n--)e.web_render(735)};
function press(button){e.web_buttons(1<<button);tick();e.web_buttons(0);tick()}
function tap(k){e.web_keys(1<<k);tick();e.web_keys(0);tick()}
const snap=()=>new Uint8Array(e.memory.buffer,e.schema_snapshot(),371).slice();
const pixel=(x,y)=>{const v=new Uint16Array(e.memory.buffer,e.web_fb(),57600)[240*y+x];return (v>>8)|(v<<8&65535)};
function caret(){
 for(let x=0;x<240;x++)if(pixel(x,81)===0xfdc8)return x;
 return -1;
}
e._initialize?.();e.web_boot();tick(45);e.schema_grid_demo(0);tick(32);
a.equal(e.web_lit_keys(),0);a.equal(e.schema_mid_keys(),0x407);a.equal(e.web_dim_keys(),4095);
a.equal(caret(),-1);
press(10);tick(25);a.equal(snap()[4],1);a.ok(Math.abs(caret()-119)<4);
a.equal(pixel(119,81),0xfdc8);a.notEqual(pixel(119,83),0xfdc8,'open center');
e.web_enc(1,1);tick(1);a.equal(snap()[4],6);
const frames=new Set();for(let i=0;i<24;i++){frames.add(caret());tick(1)}
a.ok(frames.size>=4);a.equal(caret(),176,'center of right input');
const original=snap();
tap(1);tick(22);
const newIndex=snap()[1],slot=18+22*newIndex,add=18+22*2;
a.equal(snap()[slot],6,'preview Gain');
a.equal(snap()[slot+2],original[add+3]);a.equal(snap()[add+3],newIndex);
press(4);tick(22);a.deepEqual(snap(),original,'cancel restores branch base');
e.schema_pick_card(62,81);tick(25);a.equal(snap()[4],5);
e.schema_pick_card(176,81);tick(25);a.equal(snap()[4],6);
e.web_enc(1,1);tick(25);a.equal(snap()[4],2);a.ok(caret()>220);
e.web_enc(1,-4);tick(28);a.ok(caret()>0&&caret()<15);
tap(1);a.equal(e.web_lit_keys(),2);a.equal(e.web_dim_keys(),0);
press(4);tick(26);a.ok(caret()>0&&caret()<15);
tap(3);a.equal(e.web_lit_keys(),8);a.ok(e.schema_mid_keys()&16);
press(6);a.equal(e.web_lit_keys()|e.web_dim_keys()|e.schema_mid_keys(),0);
console.log('PASS caret positions, animation, picker, mark and performance lights');
// The left input now spans two leaves, the right one only one.
press(4);press(11);a.equal(snap()[1],0);
tap(0);e.web_enc(1,1);tick();tap(0);
tap(1);tap(1);press(10);press(10);tick(28);
a.equal(snap()[1],2);e.web_enc(1,1);tick(28);
a.equal(pixel(81,97),0xfdc8,'center under the whole two-leaf branch');
e.web_enc(1,1);tick(28);
a.equal(pixel(157,97),0xfdc8,'the seam follows the two-column branch');
tap(1);tap(1);
const mix=18+22*2;
a.equal(snap()[mix+3],snap()[1],'Input lands at the displayed seam');
console.log('PASS uneven branches and actual insertion order');

press(10);tick(30); // back to the parent of the inserted oscillator
const at=snap()[1],parent=18+22*at;
const prev=snap();
e.web_enc(1,1);tick(28);
a.equal(snap()[4],6);
tap(0);tap(0);tick(25);
const wrapper=snap()[1];
a.equal(snap()[parent+1],prev[parent+1]);
a.equal(snap()[parent+3],wrapper);
a.equal(snap()[18+22*wrapper+2],prev[parent+3]);
tap(11);tick(25);a.deepEqual(snap().slice(18),prev.slice(18));
console.log('PASS: Insert wraps one input without changing sibling order, Undo restores graph');
