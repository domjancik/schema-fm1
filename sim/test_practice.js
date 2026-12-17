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
 e.web_buttons(32);tick(35);e.web_buttons(0);tick();turn(3,1);turn(0,-32);turn(0,index);
 a.equal(state()[387],index+1);button(1024);a.equal(state()[388],1);
 button(128);turn(2,5);a.equal(e.web_store_writes(),writes);
}
// In both octave lessons the new sine beats against the saw's second
// harmonic. Check the resulting balance, not just the knob position.
function listen(){
 e.web_keys(1<<16);tick(5);
 let re=0,im=0,x=0,y=0,diff=0,power=0,last=0,i=0;
 for(let j=0;j<16;j++){
  tick(1);
  for(const sample of new Float32Array(e.memory.buffer,e.web_out_l(),735)){
   const phase=i++*2*Math.PI*440/44100;
   x+=sample*Math.cos(phase);y+=sample*Math.sin(phase);
   re+=sample*Math.cos(2*phase);im+=sample*Math.sin(2*phase);
   diff+=(sample-last)**2;power+=sample**2;last=sample;
  }
 }
 e.web_keys(0);tick(64);
 a.ok(power>0);
 return {octave:20*Math.log10(Math.hypot(re,im)/Math.hypot(x,y)),brightness:diff/power};
}
function target(knob,delta){
 const step=state()[388],dir=Math.sign(delta);
 turn(knob,dir);a.equal(state()[388],step,'one click must not complete step '+step);
 turn(knob,-dir);a.equal(state()[388],step);
 turn(knob,delta-2*dir);a.equal(state()[388],step,'still short of goal');
 turn(knob,8*dir);a.equal(state()[388],step+1,'clamp at goal');
}
function blend(){
 const before=listen().octave;
 target(4,-60);
 a.equal(e.schema_live_number(),40);
 const after=listen().octave;
 a.ok(before>3 && after>-12 && after<-5,[before,after]);
 console.log('Octave relative to root (dB)',before.toFixed(1),after.toFixed(1));
}
function done(){
 a.equal(state()[389],61);
 const original=state(),patch=original.slice(18,371);
 // Free editing uses the standard picker, grid navigation and Map chooser.
 key(0);a.equal(e.schema_picker(),0);
 key(0);a.equal(e.schema_picker(),-1);
 a.notDeepEqual(state().slice(18,371),patch);
 key(10);turn(0,1);key(10);
 a.equal(state()[18+22*state()[1]+7],1);
 key(6);button(128);button(64);a.equal(state()[0],0);
 e.web_keys(1);tick();a.equal(state()[7],1);e.web_keys(0);tick();
 button(2);a.equal(state()[11],4);turn(3,12);button(2);
 turn(2,1);turn(1,1);button(8192);
 button(128);button(512);a.equal(state()[11],2);
 button(2048);key(13);button(4);button(1024);a.equal(state()[16],1);
 button(1);a.equal(state()[11],1);button(4);turn(3,25);
 button(1024);button(64);
 a.equal(state()[8],original[8]);a.equal(state()[11],0);
 a.deepEqual(Array.from(state().slice(15,18)),[0,0,0]);
 button(16);a.equal(state()[0],1);
 key(0);a.equal(e.schema_picker(),0);
 e.web_keys(1<<15);tick();button(32);e.web_keys(0);tick();
 a.deepEqual(state(),saved);a.equal(e.web_store_writes(),writes);
}
begin(0);key(14);button(16);key(0);turn(1,1);key(0);key(1);key(1);
turn(4,15);key(14);
a.equal(state()[388],10);
button(1024);a.equal(state()[388],10,'PLAY cannot skip the SELECT lesson');
turn(0,-1);a.equal(state()[388],10,'the other oscillator is not Add');
turn(0,7);a.equal(state()[388],11,'fast SELECT stops at Add');
turn(3,1);blend();
a.equal(state()[18+22*state()[1]],9);done();
begin(1);key(14);button(16);key(0);turn(0,12);key(0);
const open=listen().brightness;
target(4,-31);a.equal(e.schema_live_number(),24);
a.ok(open>listen().brightness*2);
button(4);key(10);key(10);target(4,44);a.equal(e.schema_live_number(),45);
turn(3,2);target(4,-55);a.equal(e.schema_live_number(),20);
key(10);target(5,10);target(6,-10);
e.web_keys(1<<14);tick(12);a.ok(e.schema_live_number()>85);
tick(32);a.equal(e.schema_live_number(),26);e.web_keys(0);tick();done();
begin(2);button(16);key(10);turn(0,1);key(10);target(5,15);target(6,-20);
button(64);button(2);a.equal(state()[11],4);key(15);const dark=listen().brightness;
target(3,55);a.ok(listen().brightness>dark*2);
button(16);a.equal(e.schema_live_number(),70);done();
begin(3);button(16);button(514);turn(4,12);key(16);
function layer(d){e.web_buttons(2);tick();turn(0,d);e.web_buttons(0);tick()}
layer(1);turn(3,1);blend();layer(-1);done();
begin(1);key(14);button(16);key(0);button(32);a.deepEqual(state(),saved);
console.log('PASS all four practice paths, disabled writes, exit during a preview and restoration of unsaved edits');
