const fs=require('node:fs'),a=require('node:assert/strict');
const e=new WebAssembly.Instance(new WebAssembly.Module(fs.readFileSync('work/schema.wasm')),
 {wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
e._initialize?.();e.web_boot();
function tick(n=2){while(n--)e.web_render(735)}
function tap(b){e.web_buttons(b);tick();e.web_buttons(0);tick()}
function keys(mask){e.web_keys(mask);tick();e.web_keys(0);tick()}
function turn(k,d){e.web_enc(k,d);tick()}
function s(){return new Uint8Array(e.memory.buffer,e.schema_snapshot(),390).slice()}
function prompt(){return Buffer.from(e.memory.buffer,e.schema_prompt(),80).toString().split('\0')[0]}
tick(60);
// Enter with existing unsaved settings and a real-time pattern.
tap(1);turn(4,5);turn(3,43);tap(1);
tap(512);turn(3,13);turn(5,1);tap(2048);keys(1<<17);keys(1<<20);tap(2048);
tap(2);turn(4,4);tap(64);
function session(){return [s(),e.schema_tempo(),e.schema_length(),e.schema_seq_count(),e.schema_routes(),e.web_store_writes()]}
const before=session();
a.equal(e.schema_seq_count(),2);
const paths=[
 'seq b1 a-24 rec n rest n undo n m play a30 edit b7 home play',
 'seq c1 a-40 d-4 rec n capture a32 play',
 'play fx b6 a65 c-10 env b2 a23 d-1 s1 play',
 'edit layer l1 b-100 l1 x s2 x l1 a3 map s-1 map n b15 l1 a3 c30',
 'fx a45 env b-2 env b2 s-1 a-25 s1 n undo',
 'arp chord c2 seq a-30 seq chord arp',
 'edit store ins g1 ins recall fine n left del reverse',
 'edit a1 b-1 ins s-12 ins input input b7 n',
 'edit undo map a1 map b20 n remap s2 map c20 d-50 home b85',
 'edit a3 undo map map ins s-12 ins b15 a3 n map',
 'edit ins s-12 ins a1 b3 a1 b2 n',
 'edit ins s-12 ins b10 n m',
 'edit ins s12 ins a2 b25 n x s-1 x',
 'edit x s1 x b33 a1 b41 home g7',
 'seq sel a1 b1 c1 d1 d-1 sel',
 'edit n mark s-4 g-1 move n reverse',
 'edit undo map map x s1 x map c20 d-15 n',
 'edit map s-1 map b59 a2 b-40 l1 s-1 a3 map s-1 map n',
 'edit ins s8 ins b40 ins s4 ins b-17 a2 b-100 b75',
 'play fx a65 home p1 fx play'
];
const buttons={seq:512,edit:16,play:1024,rec:2048,rest:4,env:4,undo:8,home:64,sel:2,fx:1,arp:256,layer:514};
const shortcuts={ins:0,input:1,x:2,map:10,left:8,del:5,reverse:11,store:6,recall:7,mark:3,move:4};
function act(t){
 if(t in buttons)return tap(buttons[t]);
 if(t in shortcuts)return keys(1<<shortcuts[t]);
 if(t==='n'||t==='m')return keys(1<<(t==='n'?14:19));
 if(t==='chord')return keys((1<<12)|(1<<16)|(1<<19));
 if(t==='capture'){keys((1<<13)|(1<<16));tick(155);a.equal(e.schema_seq_count(),3);a.equal(s()[16],1);return}
 if(t==='remap'||t==='fine'||t[0]==='l'){
  e.web_buttons(2);tick();
  if(t==='remap')keys(1<<10);else if(t==='fine')turn(4,7);else turn(0,+t.slice(1));
  e.web_buttons(0);tick();return
 }
 turn({a:3,b:4,c:5,d:6,s:0,g:1,p:2}[t[0]],+t.slice(1));
}
a.equal(e.schema_practice_count(),paths.length+4);
for(let i=0;i<paths.length;i++){
 e.schema_grid_demo(14+i);tick();let title=prompt();tap(1024);
 for(const token of paths[i].split(' ')){
  const step=s()[388],msg=prompt();act(token);
  a.equal(s()[388],step+1,title+' / '+msg+' via '+token);
 }
 a.equal(s()[389],61,title);
 if(i===0){a.equal(e.schema_length(),4);tap(1024);tick(10);a.equal(e.schema_seq_head(),1);a.equal(e.schema_seq_note(),0)}
 if(i===2)a.deepEqual([...s().slice(373,379)],[5,48,50,6,65,40]);
 if(i===3){
  e.web_keys(1<<14);let values=[];
  for(let j=0;j<45;j++){tick(1);values.push(e.schema_live_number())}
  a.ok(Math.min(...values)<=32 && Math.max(...values)>=98);
  e.web_keys(0);tick();
 }
 tap(128);tap(32);a.deepEqual(session(),before);console.log('PASS',title);
}
e.schema_grid_demo(15);tick();tap(1024);
for(const t of paths[1].split(' ').slice(0,6))act(t);
a.equal(s()[17],1);tap(32);a.deepEqual(session(),before);
console.log('PASS cancel live recording and restore pattern, MIDI, tempo, master and patch');
