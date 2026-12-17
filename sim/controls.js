const $=id=>document.getElementById(id),svg=$('panel'),P=fm1Panel(svg);
const names=['','FM6','Osc','LFO','MIDI','Macro','Gain','ADSR','Filter','Add','Multiply','','Layers','Above',"Saturate","Comp","Tremolo","Phaser","Chorus","Flanger","Delay","Reverb","Lag","Wait","Glide"];
const actions=['Insert','Input','Exchange','Mark','Move','Delete','Store','Recall','Left','Right','Map','Undo'];
const letters='awsedftgyhujkolp;zxcvbnm,./';
const fields=['','Index Ratio Feedback Decay','Tune Wave Width Level','Rate Depth Offset Wave','Source CC Depth Offset','Lane Depth Offset','Level','Attack Decay Sustain Release','Cutoff Resonance Mode','A B C D','','','L1 L2 L3 L4','Offset','Drive Output Mix','Thresh Ratio Mix','Rate Depth Mix','Rate Depth Mix','Rate Depth Mix','Rate Depth Mix','Time Feedback Mix','Decay Damping Mix','Time Sync Feed Mix','Time Sync Repeat Decay','Time Sync Amount'];
const ctx=$('lcd').getContext('2d'),pixels=ctx.createImageData(240,240);
const panelOnly=false;
const gridDemo=false;
const lesson=gridDemo===13?Math.max(0,(Number(location.hash.split('-')[1])||1)-1):0;
const timingBank=null;
const orbit=@@ORBIT@@;
const presetLibrary=null;
const storeKey=presetLibrary?'schema-fm1-library-14-21':'schema-fm1-v1';
let storage={},ac,node,gain,muted=false,master=2650,started=false,live=false,lastGraph='',snap,queue=[];
try{storage=(panelOnly||gridDemo)?{}:JSON.parse(localStorage.getItem(storeKey)||'{}')||{}}catch{}
if(presetLibrary && !Object.keys(storage).length)storage=presetLibrary.store;
function status(t,bad=false){$('status').textContent=t;$('status').classList.toggle('error',bad)}
function draw(fb){
 const d=pixels.data;
 for(let i=0;i<57600;i++){
   const v=fb[i],rgb=((v>>8)|(v<<8))&65535,j=i*4;
   d[j]=(rgb>>11)*255/31;d[j+1]=((rgb>>5)&63)*255/63;d[j+2]=(rgb&31)*255/31;d[j+3]=255;
 }
 ctx.putImageData(pixels,0,0);$('native').getContext('2d').putImageData(pixels,0,0)
}
const mod=new WebAssembly.Module(binary);
function preview(){
 const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
 e._initialize?.();
 for(const [i,a] of Object.entries(storage)){
   if(+i>=0&&+i<e.web_nobj()&&a.length<=e.web_store_max()){
    new Uint8Array(e.memory.buffer,e.web_store(+i),a.length).set(a);e.web_store_set_len(+i,a.length)
   }
 }
 e.web_master(master);e.web_boot();for(let i=0;i<30;i++)e.web_render(1024);
 if(gridDemo){if(orbit){new Uint8Array(e.memory.buffer,e.schema_usb_buf(),362).set(orbit);e.schema_orbit_demo();}else e.schema_grid_demo(gridDemo===13?10+lesson:gridDemo===12?9:gridDemo===11?8:gridDemo===10?7:gridDemo===9?6:gridDemo===7?5:gridDemo===6?4:gridDemo===5?3:gridDemo===4?2:gridDemo===2?1:0);for(let i=0;i<16;i++)e.web_render(1024)}
 panelLights(e.web_lit_buttons(),e.web_lit_keys(),e.web_dim_keys(),e.schema_mid_keys());
 if(gridDemo===9)showTaps([0,1,2].map(i=>e.schema_ripple(i,-1)));
 const readyFrame=new Uint16Array(e.memory.buffer,e.web_fb(),57600).slice();
 draw(new Uint16Array(e.memory.buffer,e.schema_splash_pixels(),57600));
 const frame=new Uint16Array(e.memory.buffer,e.web_fb(),57600);
 const begin=performance.now()+520;
 function animate(now){
   if(!started && now<begin){requestAnimationFrame(animate);return}
   if(!started){
     frame.set(readyFrame);
     const more=e.schema_intro(Math.floor(now-begin));
     draw(frame);
     if(more){requestAnimationFrame(animate);return}
   }else if(!live)draw(readyFrame);
   document.body.dataset.boot='ready'
 }
 requestAnimationFrame(animate);
 const addr=e.schema_live_label(),bytes=new Uint8Array(e.memory.buffer);
 update(new Uint8Array(e.memory.buffer,e.schema_snapshot(),390).slice(),addr?String.fromCharCode(...bytes.slice(addr,bytes.indexOf(0,addr))):'',-1,e.schema_live_number(),-1,e.schema_prompt()?String.fromCharCode(...bytes.slice(e.schema_prompt(),bytes.indexOf(0,e.schema_prompt()))):'')
}
const meter=Array.from({length:14},(_,i)=>{const bar=document.createElement('i');bar.style.height=5+i*1.2+'px';$('meter').append(bar);return bar});
function panelLights(b,k,dim,mid){
 P.lights(b,k,0,dim&~mid);
 P.keys.forEach(({g},i)=>g.classList.toggle('mid',!!(mid&(1<<i))));
}
// Opt-in Web MIDI is independent of the patch manager's SysEx connection.
let midiAccess, midiInput, clockOutput, sendingClock=false;
function sendClock(rt){
 if(!clockOutput || (rt!==250 && !sendingClock))return;
 try{
  clockOutput.send([rt]);
  sendingClock=rt!==252;
 }catch{
  clockOutput=null;sendingClock=false;
  $('midi-info').textContent='Clock destination unavailable. Choose another output.';
 }
}
function selectMidi(){
 const input=midiAccess.inputs.get($('midi-in').value);
 const out=midiAccess.outputs.get($('midi-out').value);
 if(input!==midiInput){
  if(midiInput){midiInput.removeEventListener('midimessage',readMidi);stop()}
  midiInput=input;
  if(input)input.addEventListener('midimessage',readMidi);
 }
 if(out!==clockOutput){sendClock(252);clockOutput=out}
 $('midi-info').textContent=out?'Set Clock out to USB on the MIDI screen. Press PLAY to start a new clock.':'Choose a clock destination to sync an external instrument.';
}
function readMidi({data}){
 const [st,x=0,y=0]=data;
 if(st<128 || (st>=240 && ![242,248,250,251,252].includes(st)))return;
 const cin=st===242?3:st>=248?15:st>>4;
 send('midi',cin|(st<<8)|(x<<16)|(y<<24));
}
function refreshMidi(){
 for(const [id,ports] of [['midi-in',midiAccess.inputs],['midi-out',midiAccess.outputs]]){
  const el=$(id),prior=el.value;
  el.replaceChildren(new Option('Off',''));
  for(const port of ports.values())if(port.state!=='disconnected')el.add(new Option(port.name||port.id,port.id));
  el.value=prior;if(el.selectedIndex<0)el.selectedIndex=0;
  el.disabled=false;el.onchange=selectMidi;
 }
 selectMidi();
}
$('midi-enable').onclick=async()=>{
 if(midiAccess){
  midiAccess.onstatechange=null;
  $('midi-in').value=$('midi-out').value='';selectMidi();midiAccess=null;
  $('midi-in').disabled=$('midi-out').disabled=true;
  $('midi-enable').textContent='Connect MIDI';$('midi-info').textContent='Disconnected.';return;
 }
 try{
  if(!navigator.requestMIDIAccess)throw Error('Use Chrome or Edge for Web MIDI.');
  start();
  midiAccess=await navigator.requestMIDIAccess({sysex:false});
  refreshMidi();midiAccess.onstatechange=refreshMidi;
  $('midi-enable').textContent='Disconnect MIDI';
 }catch(err){$('midi-info').textContent=err.message}
};
addEventListener('pagehide',()=>sendClock(252));
function frame({data:m}){
 if(m.rt){sendClock(m.rt);return}
 if(m.patch){patchReply(m.patch,false);return}
 if(m.ready){live=true;for(const item of queue)node.port.postMessage(item);queue=[];status(gridDemo?'Example patch · Changes stay in this session.':'Audio on · Escape stops all notes. SAVE keeps your patch in this browser.');return}
 if(m.fb)draw(m.fb);
 if(m.taps)showTaps(m.taps);
 panelLights(m.b,m.k,m.dim,m.mid);
 document.body.dataset.peak=muted?0:m.peak;
 const level=muted?0:Math.min(14,Math.ceil(Math.sqrt(m.peak)*34));
 meter.forEach((bar,i)=>bar.style.background=i<level?(i<11?'#88dac8':'#f6ca79'):'#37433f');
 if(m.store&&gridDemo)status('Demo changes stay in this session.');
 if(m.store&&!gridDemo&&!panelOnly)try{storage=m.store;localStorage.setItem(storeKey,JSON.stringify(storage));status('Saved in this browser · Preset '+(1+m.snap[8]))}catch{status('Storage unavailable. Keep this tab open to retain changes.',true)}
 update(m.snap,m.option,m.mapChoice,m.liveNumber,m.picker,m.prompt)
}
async function start(){
 if(started){if(ac?.state==='suspended')ac.resume();return}
 started=true;
 try{
  ac=new AudioContext({sampleRate:44100,latencyHint:'interactive'});
  await ac.resume();
  const url='data:text/javascript;charset=utf-8,'+encodeURIComponent(processor);
  await ac.audioWorklet.addModule(url);
  node=new AudioWorkletNode(ac,'schema',{numberOfInputs:0,numberOfOutputs:1,outputChannelCount:[2],processorOptions:{module:mod,storage,master,demo:gridDemo,lesson,orbit}});
  node.onprocessorerror=()=>status('Audio processor stopped. Reload the simulator to restart.',true);
  gain=ac.createGain();node.connect(gain).connect(ac.destination);node.port.onmessage=frame;
  $('sound').textContent='Mute audio';$('sound').classList.add('on')
 }catch(err){started=false;status('Audio could not start. Open this file in Chrome or Edge. '+err.message,true)}
}
function send(...args){start();if(live)node.port.postMessage(args);else queue.push(args)}
$('sound').onclick=()=>{
 if(!gain){start();return}
 muted=!muted;gain.gain.setTargetAtTime(muted?0:1,ac.currentTime,.008);
 $('sound').textContent=muted?'Unmute audio':'Mute audio';$('sound').classList.toggle('on',!muted)
};
const held=new Map();
let masks={buttons:0,keys:0};
function sync(){
 for(const type of ['buttons','keys']){
   let m=0;for(const [t,b] of held.values())if(t===type)m|=b;
   if(m!==masks[type]){masks[type]=m;send(type,m)}
   const list=type==='buttons'?P.buttons:P.keys;
   list.forEach(({g},i)=>{g.classList.toggle('held',!!(m&(1<<i)));g.setAttribute('aria-pressed',String(!!(m&(1<<i))))})
 }
}
function hold(id,type,bits){held.set(id,[type,bits]);sync()}
function release(id){if(held.delete(id))sync()}
function stop(){
 held.clear();queue=[];sync();if(started)send('stop');
}
$('panic').onclick=stop;
addEventListener('blur',stop);
document.addEventListener('visibilitychange',()=>{if(document.hidden)stop()});
$('routing').onclick=()=>{hold('route','buttons',1<<PANEL_BTN[snap[0]?'HOME':'EDIT']);release('route')};
$('credits').onclick=()=>document.querySelector('dialog').showModal();
$('lcd').onclick=()=>$('lcd').classList.toggle('big');
$('lcd').onkeydown=e=>{if(e.key==='Enter')$('lcd').click()};
function target(g,role,label){
 g.setAttribute('tabindex','0');g.setAttribute('role',role);g.setAttribute('aria-label',label);
 g.oncontextmenu=e=>e.preventDefault();
}
function press(g,type,i,label){
 target(g,'button',label);
 g.onpointerdown=e=>{if(e.button!==0)return;e.preventDefault();g.setPointerCapture(e.pointerId);hold(e.pointerId,type,1<<i)};
 g.onlostpointercapture=g.onpointercancel=g.onpointerup=e=>release(e.pointerId);
 g.onkeydown=e=>{if(['Enter',' '].includes(e.key)&&!e.repeat){e.preventDefault();hold('focus',type,1<<i)}};
 g.onkeyup=e=>{if(['Enter',' '].includes(e.key))release('focus')};
 g.onblur=()=>release('focus')
}
$('native').onclick=e=>{
 const r=$('native').getBoundingClientRect();
 if(snap && (snap[0] || snap[11]===1))send('pick',Math.floor(240*(e.clientX-r.left)/r.width),Math.floor(240*(e.clientY-r.top)/r.height));
};
const labels=[];
P.keys.forEach(({g},i)=>{
 g.dataset.note=i;press(g,'keys',i,'Key '+i);
 // The landing page builds its panel in a hidden container.
 const face=g.querySelector('.keyface');
 const b={x:face.x.baseVal.value,y:face.y.baseVal.value,width:face.width.baseVal.value,height:face.height.baseVal.value};
 const cx=b.x+b.width/2, length=b.height*.31;
 P.el('rect',{x:cx-3.2,y:b.y+13,width:6.4,height:length,rx:3.2,class:'key-slot','pointer-events':'none'},g);
 P.el('rect',{x:cx-2,y:b.y+14,width:4,height:length-2,rx:2,class:'key-led','pointer-events':'none'},g);
 const t=P.text(g,b.x+b.width/2,b.y+b.height-15,letters[i].toUpperCase(),16,'#122e29');
 t.setAttribute('class','legend');labels.push(t)
});
P.buttons.forEach(({g,bit,label})=>{
 g.dataset.button=label.split(' ')[0];press(g,'buttons',bit,label)
});
const defs=P.el('defs',{});
// The silicone surrounds and keycaps use the same mint under different lighting.
const surfaces={
 shell:['#383939','#18191a','#0d0e0f'],dial:['#343536','#18191a','#080909'],
 tray:['#9de0d2','#7dc8b9','#6fb7a9'],cap:['#b4ecdf','#98dfcf','#81c9bb'],
 button:['#c1eee5','#a6e1d5','#90cfc1']
};
for(const [id,colors] of Object.entries(surfaces)){
 const grad=P.el('linearGradient',{id,x2:id==='shell'?'88%':0,y2:'100%'},defs);
 colors.forEach((c,i)=>P.el('stop',{offset:i/2,'stop-color':c},grad))
}
for(const rect of svg.querySelectorAll(':scope > rect')){
 const w=rect.width.baseVal.value;
 if(w===236)continue; // LCD bezel
 rect.setAttribute('fill',w===992?'url(#shell)':'url(#tray)');
 rect.setAttribute('stroke',w===992?'#414342':'#97d6c7');
 rect.setAttribute('stroke-width',1.5);
}
for(const el of svg.querySelectorAll('.keyface,.btnface')){
 el.setAttribute('fill',el.classList.contains('btnface')?'url(#button)':'url(#cap)');
 el.setAttribute('stroke','#bbebdf');
 el.setAttribute('stroke-width',1);
}
P.text(svg,418,312,'FM-1',20,'#d0d7d5');
P.text(svg,774,141,'M-VAVE',15,'#a5b0ac');
function spin(k){k.ind.setAttribute('transform','rotate('+k.angle+' '+k.x+' '+k.y+')')}
function turn(k,n){
 if(k.role==='master'){
 master=Math.max(0,Math.min(4096,master+n*64));k.angle=master*300/4096-150;send('volume',master);
 status('Master volume · '+Math.round(master/40.96)+'%')
 }else{
 k.angle+=n*12;send('turn',k.role,n);
 }
 spin(k)
}
for(const k of Object.values(P.knobs)){
 const g=k.g;g.dataset.knob=k.label;target(g,'slider',k.label);
 g.querySelector('.knobface').setAttribute('fill','url(#dial)');
 g.querySelector('.knobface').setAttribute('stroke','#111313');
 g.querySelector('circle').setAttribute('fill','#0d0e0f');
 if(k.role==='master')k.angle=master*300/4096-150;spin(k);
 for(let i=0;i<31;i++){
 const a=i/30*Math.PI*5/3+Math.PI*2/3,r=k.r+6;
 P.el('line',{x1:k.x+Math.cos(a)*r,y1:k.y+Math.sin(a)*r,x2:k.x+Math.cos(a)*(r+(i%5?2:4)),y2:k.y+Math.sin(a)*(r+(i%5?2:4)),stroke:'#868f8b','stroke-width':1,'pointer-events':'none'},g)
 }
 let origin;
 g.onpointerdown=e=>{e.preventDefault();g.setPointerCapture(e.pointerId);origin=e.clientX-e.clientY;start()};
 g.onpointermove=e=>{
 if(!g.hasPointerCapture(e.pointerId))return;
 const delta=e.clientX-e.clientY-origin,n=Math.trunc(delta/6);if(n){origin+=n*6;turn(k,n*(e.shiftKey?5:1))}
 };
 g.addEventListener('wheel',e=>{e.preventDefault();turn(k,-Math.sign(e.deltaY)*(e.shiftKey?5:1))},{passive:false});
 g.onkeydown=e=>{if(e.key.startsWith('Arrow')){e.preventDefault();turn(k,(['ArrowUp','ArrowRight'].includes(e.key)?1:-1)*(e.shiftKey?5:1))}}
}
addEventListener('keydown',e=>{
 if(e.target.closest?.('#patch-manager, #midi-ports') && e.key!=='Escape')return;
 if(e.key==='Escape'){stop();$('lcd').classList.remove('big');return}
 if(e.repeat||e.ctrlKey||e.metaKey||e.altKey||document.querySelector('dialog').open)return;
 const k=letters.indexOf(e.key.toLowerCase());
 if(e.code==='BracketLeft'||e.code==='BracketRight')hold(e.code,'buttons',e.code==='BracketLeft'?16:2);
 else if(k>=0&&e.key.length===1){e.preventDefault();hold(e.code,'keys',1<<k)}
});
addEventListener('keyup',e=>release(e.code));
let previousSelection=-1;
const icons=['M2 12 C5 -2 9 -2 12 12 S19 26 22 12','M2 20 L8 3 L14 10 L19 10 L22 20','M4 4 L12 12 L20 4 M12 12 V22'];
function macroGuide(patch){return patch.macros.map((name,i)=>"M"+(i+1)+" "+name).join(" · ")}
function update(s,option,mapChoice=-1,liveNumber=-1,picker=-1,prompt){
 const liveText=option || (liveNumber<0?'Idle':String(liveNumber));
 const valueSpan=document.querySelector('[data-live-value]');
 if(valueSpan && valueSpan.textContent!==liveText)valueSpan.textContent=liveText;
 document.body.dataset.mapChoice=mapChoice;
 if(gridDemo===5){
  const buttons=document.querySelectorAll('[data-map-step]');
  for(const b of buttons)b.textContent=(b.dataset.mapStep==='1'?'Next ':'Previous ')+(mapChoice>=0?'source':'parameter');
 }
 snap=s;document.body.dataset.gates=s[7];document.body.dataset.edit=s[0];
 document.body.dataset.picker=picker;
 const stamp=picker+'|'+mapChoice+'|'+s.slice(0,7).join(',')+'|'+s.slice(8).join(',');if(stamp===lastGraph)return;lastGraph=stamp;
 const edit=s[0],sel=s[1],choice=s[2],field=s[3];
 $('mode').textContent=edit?'Routing mode':'Play mode';
 $('routing').textContent=edit?'Back to play':'Edit routing';
 labels.forEach((t,i)=>{
  const cmd=edit&&i<12;t.textContent=cmd?actions[i]:letters[i].toUpperCase();
  t.setAttribute('font-size',cmd?(i===2?9:12):16);
  P.keys[i].g.setAttribute('aria-label',cmd?actions[i]:'Play key '+i)
 });
 const nodes=Array.from({length:16},(_,id)=>{
 const a=18+id*22;return {id,kind:s[a],inputs:s.slice(a+2,a+2+s[a+1]),p:s.slice(a+6,a+22)}
 });
 const selected=nodes[sel],tree=$('tree'),hasAdd=nodes.some(n=>n.kind===9),layer=nodes.some(n=>n.kind===9&&n.inputs.length>1);
 $('count').textContent=nodes.filter(n=>n.kind).length+' / 16';
 let content='';
 function branch(id,indent=0,slot=''){
 const n=nodes[id],k=n.kind,group=k<6||k===13?0:k<9||k>=14?1:2;
 if(n.inputs.length>1)content+='<div class="branches">';
 n.inputs.forEach((child,i)=>{
   if(n.inputs.length>1)content+='<div class="arm">';
   branch(child,0,k===12?'Layer '+(i+1)+' · ':n.inputs.length>1?'ABCD'[i]+' · ':'');
   if(n.inputs.length>1)content+='</div>';
 });
 if(n.inputs.length>1)content+='</div><div class="link"></div>';
 const f=id===sel&&edit?field:0,prop=fields[k].split(' ')[f]||'';
 let attached='';
 for(let f=0;f<4;f++){let lane=n.p[f*4+1]%25,src=lane-9;if(lane&&lane<=8)attached+='<small>'+fields[k].split(' ')[f]+' ← Macro '+lane+'</small>';if(src>=0){
   const fieldName=fields[k].split(' ')[f];attached+='<small>'+fieldName+' ← '+names[nodes[src].kind]+'</small>';
   branch(src,indent+1,fieldName+' driver · ');
 }}
 const lane=n.p[f*4+1]%25,mode=n.p[f*4+1]>=25?' · relative':'';
 const desc=edit&&id===sel&&prop?prop+'  '+(lane?'<span data-live-value>'+liveText+'</span>':option||(k===2&&f===0?liveText:n.p[f*4]))+(lane>=9?' · driven':lane?' · M'+lane:'')+mode:['Create','Modify','Combine'][group];
 content+='<div style="margin-left:'+Math.min(indent*16,50)+'px"><div class="block '+(edit&&id===sel?'sel':'')+'"><span class="symbol '+['','modify','combine'][group]+'"><svg width="23" height="23" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linejoin="round"><path d="'+icons[group]+'"/></svg></span><div><strong>'+slot+names[k]+'</strong><small>'+desc+'</small>'+attached+'</div><span class="num">'+(s[5]===id+1?'MARK ':'')+'#'+id+'</span></div><div class="link"></div></div>'
 }
 branch(s[14]);tree.innerHTML=content+'<div class="output"><svg width="19" height="17" viewBox="0 0 20 16" fill="none" stroke="currentColor" stroke-width="1.6"><path d="M1 5H5L10 1V15L5 11H1Z M13 4Q17 8 13 12 M16 1Q22 8 16 15"/></svg>Audio output</div>';
 if(!edit && s[11]===1){
  const labels=['Delay','Chorus','Phaser','Drive','Filter','Reverb','Long Delay'];
  const count=s[372];$('count').textContent=count+' / 4 stages';
  tree.innerHTML='<div class="output">Track mix</div>'+Array.from({length:count},(_,i)=>{
   const offset=373+3*i;
   const name=labels[s[offset]],wet=s[offset+1];
   if(s[371]===i)return '<div class="branches"><div class="arm block">Dry</div><div class="arm block sel">'+name+'</div></div><div class="block sel">Mix · '+wet+'% wet</div>';
   return '<div class="block"><strong>'+name+'</strong><span>'+wet+'% mix</span></div>';
  }).join('')+'<div class="output">Master output</div>';
 }
 const step=layer?4:!edit?1:!hasAdd?2:3;
 $('progress').textContent='0'+step+' / 04';
 const guide=[
 [],['Open the routing editor','Press EDIT to open the stack. The first 12 keys become editing commands.'],
 ['Insert a mixer','Select FM6 with SELECT. Press Insert, turn ALGORITHM right to Combine and press Insert again for Add.'],
 ['Add a second source','Select Add. Press Input on the upper row, then press it again to accept Osc. The new source feeds the mixer.'],
 ['Listen to both branches','Play the keys on the right. Select Add and use KNOB1 to choose A or B, then KNOB2 to change its level. HOME restores all 27 notes.']
 ][step];
 if(timingBank){
  const entry=timingBank.find(item=>item.slot===s[8]+1);
  $('timing-patch').value=entry?String(entry.slot):'';
  $('tap-list').hidden=s[8]!==21;
  if(entry){
   guide[0]=entry.name;guide[1]=entry.gesture+' '+macroGuide(entry);
   $('progress').textContent='SLOT '+entry.slot;
  }
 }
 if(gridDemo===9&&s[8]===21){
  guide[0]='Ripple Triad';
  guide[1]='Play K. Drag the root past the octave to reverse their order. HOME gives you M1 shared decay, M2 root delay, M3 fifth delay and M4 octave delay. The sliders change those same macros.';
  $('progress').textContent='22 / SHARED ENVELOPE';
 }
 if(gridDemo===7 && s[11]===1){guide[1]+=' The example starts with Long Delay near 500 ms. In play mode, press SEQ and turn KNOB1 to set global tempo.';}
 if(gridDemo===10){guide[0]='Glide on one branch';guide[1]='Alternate K and P. The sine jumps to each note while the saw slides into tune. KNOB2 sets glide time. Turn KNOB1 to select Sync or Amount.';$('progress').textContent='GLIDE';}
 if(gridDemo===8){guide[0]='Orbit PWM · Osc Width';guide[1]='Hold K or a right-hand key. Watch Width on the oscillator card and the LIVE readout below. The amber tick marks the saved Width. The selected voice’s LFO moves the mint fill between 16 and 78.';$('progress').textContent='PRESET 11';}
 if(gridDemo===5){guide[0]='Two drivers on one pulse oscillator';guide[1]='Hold K to play. Choose Width or Level with KNOB1. Press Map to open the attached stack. Hold Map to choose a macro or driver stack for the selected property, even inside a driver. In L2, turn SELECT left from Driver stack to Layer Above. Map connects it and opens L1. SEL + PLAY goes up one driver level. Change LFO Rate with KNOB2. On the owning property, KNOB3 and KNOB4 set the range.';$('progress').textContent='PROPERTY DRIVERS';}
 if(!edit && s[11]===1){guide[0]='Edit the master chain';guide[1]='Select an effect on the grid or turn SELECT. Its dry and processed branches meet at Mix. ENV inserts after it, LFO deletes it, and KNOB4 moves it. KNOB1 sets mix, KNOB2 changes effect, and KNOB3 shapes it. Press PLAY to run a recorded sequence and turn PRESET to change the instrument. GLO shows resource ceilings.';$('progress').textContent='MASTER FX';}
 if(gridDemo===6){guide[0]='Audition an effect';guide[1]='Play K or a right-hand key. Select the output effect and use the buttons below to exchange it. KNOB1 selects a parameter and KNOB2 adjusts it. Set Mix to zero to hear the dry signal.';$('progress').textContent='EFFECTS';}
 if(gridDemo===3){guide[0]='Follow the Osc branch';guide[1]='Start with Move left. Watch Osc cross FM6 and dock at the first input on Add. Delete removes Osc and selects Add. Add input puts Osc back. Each button presses the matching panel key.';$('progress').textContent='BRANCH EDITS';}
 if(gridDemo===4){guide[0]='L1 drives L2';guide[1]='Hold a right-hand key. The silent L1 LFO drives Osc Level in L2 through Above. Hold SEL (]) and turn SELECT to inspect L1, L2 or MIX.';$('progress').textContent='LAYERS';}
 if(gridDemo===2){guide[0]='Move across the stack';guide[1]='Press SEQ three times to reach the fourth branch. PLAY follows its output down the stack. Drag KNOB2 to change the selected value and watch the ruler follow.';$('progress').textContent='MOTION';document.querySelector('.help .eyebrow').textContent='Try the controls';}
 if(presetLibrary){
  const patch=presetLibrary.entries.find(entry=>entry.slot===s[8]+1);
  $('library-slot').value=patch?String(patch.slot):'';
  if(patch){guide[0]=patch.name;guide[1]=patch.gesture+' '+macroGuide(patch);$('progress').textContent='SLOT '+patch.slot;}
 }
 if(gridDemo===12 && edit && (selected.kind===8 || selected.kind===7)){
  $('progress').textContent='FILTER ENVELOPE';
  guide[0]=sel===1?'Hold a note and watch Cutoff':'Shape the sweep';
  guide[1]=sel===1?'The saw brightens as Cutoff rises from 9 to 89, then settles near 28. Tap Map to edit the envelope.':'KNOB1 chooses Attack, Decay, Sustain or Release. Turn KNOB2 to adjust it. Tap Map to return to Cutoff.';
 }
 if(gridDemo===11){
  $('progress').textContent='SEVEN SAWS';
  guide[0]=edit?'Detune a single saw':'Spread the voices';
  guide[1]=edit?'Hold K to play. Hold ] (SEL) and turn KNOB2 for cents. KNOB3 and KNOB4 set the range of Macro 1. Press Map to see Relative and the pitch grid. HOME opens the four macros.':'Hold a note. Turn KNOB1 down to unison, then slowly bring the six outer saws apart. KNOB2 opens the filter. KNOB3 and KNOB4 set attack and release.';
 }
 if(edit && mapChoice>=0){
  guide[0]='Map '+fields[selected.kind].split(' ')[field];
  guide[1]='SELECT chooses the source. KNOB1 switches between absolute values and relative offsets. '+(selected.kind===2 && !field?'KNOB2 selects continuous, semitone or octave steps. Hold SEL to set cents. ':'')+'KNOB3 sets From and KNOB4 sets To. Map applies. EDIT cancels.';
 }
 if(!edit && s[11]===4){
  $('progress').textContent='MACROS';
  guide[0]='Follow a macro to its target';
  guide[1]='Turn K1 to K4 to play. All eight macros stay visible. SELECT switches the active four. ALGORITHM visits each target. An amber arrow marks a reversed range. EDIT jumps to the highlighted property. SEL returns to the grid.';
 }
 if(!edit && s[11]===3){
  $('progress').textContent='MIDI';
  guide[0]='Choose who sets the tempo';
  guide[1]='KNOB1 selects the note input and KNOB2 the channel. KNOB3 chooses a clock source. KNOB4 sends clock and switches to internal tempo. SEL returns to the pattern. SAVE remembers these settings.';
 }
 if(!edit && s[11]===2){
  $('progress').textContent='SEQUENCER';
  guide[0]=s[17]?(s[385]?'Record in real time':'Enter a note or a rest'):s[16]?'Shape the sound as it loops':'Record a loop';
  guide[1]=s[17]?(s[385]?'Play to start, or press ENV to start with silence. With MIDI clock, recording starts on the next pulse. The loop repeats automatically.':'Play a note or press ENV for a rest. LFO undoes the last step. REC ends recording and PLAY loops it.'):'K1 sets tempo. K2 picks a pattern. K3 chooses Step or Real for the next take. '+(s[385]?'K4 sets the length in sixteenths. REC arms up to 32 notes. ':'REC replaces the pattern. ')+'PLAY starts or stops. SEL opens MIDI settings. SAVE stores all patterns.';
 }
 if(picker>=0){
  $('progress').textContent='PREVIEW';
  guide[0]=actions[picker]+' · '+names[choice];
  guide[1]='Turn SELECT for blocks, ALGORITHM for categories or KNOB1 for groups. Play the right keys to listen. Press '+actions[picker]+' again to apply or EDIT to cancel.';
 }
 if(s[386]){
  $('progress').textContent='GUIDE';
  guide[0]='Explore the controls';
  guide[1]='Turn K1 to start hands-on practice. Turn SELECT for lessons or ALGORITHM for chapters. Tap SEL for the index. Press a left edit key to see what it does. GLO returns to your patch.';
 }
 document.querySelectorAll('.practice-target').forEach(el=>el.classList.remove('practice-target'));
 if(s[387]){
  const a=s[389],practice=s[388];
  const glow=el=>el?.classList.add('practice-target');
  const button=i=>glow(P.buttons.find(b=>b.bit===i)?.g);
  const knob=i=>glow(Object.values(P.knobs).find(k=>k.label.startsWith(['SELECT','ALGO','PRESET','KNOB1','KNOB2','KNOB3','KNOB4'][i]))?.g);
  $('progress').textContent=practice?'PRACTICE   /   '+practice:'PRACTICE';
  guide[0]=prompt||'Mix two oscillators';
  guide[1]=practice?'Follow the lit controls. The sound is temporary. Press GLO at any point to restore your patch.':'Turn SELECT to choose a lesson. ALGORITHM skips four. PLAY starts a temporary session with its own patterns and master FX.';
  if(!practice){knob(0);button(10)}
  else if(a<14)button(a);
  else if(a>=20&&a<32)glow(P.keys[a-20].g);
  else if(a>=40&&a<47)knob(a-40);
  else if(a===60)glow(P.keys[14].g);
  else if(a===64||a===65)[12,16,19].forEach(i=>glow(P.keys[i].g));
  else if(a===66){button(1);knob(4)}
  else if(a===67){button(1);glow(P.keys[10].g)}
  else if(a===61){
   $('progress').textContent='LESSON COMPLETE';
   guide[0]=edit?'Keep editing this sound':s[11]===1?'Explore the master chain':s[11]===2?'Record another loop':'Play your new patch';
   guide[1]=(edit?'Try another block, change a mapping or press HOME to play all 27 keys.':s[11]===1?'Use ENV to add a stage or LFO to remove it.':s[11]===2?'REC starts a new take. K3 changes mode.':'Try SEQ, FX or EDIT.')+' GLO restores your sound, patterns and FX.';
  }
  else if(a===62||a===63){button(1);if(a===62)button(9);else knob(0)}
 }
 $('step').textContent=guide[0];$('instruction').textContent=guide[1];
 
 previousSelection=s[1];
 if(s[388])status('Practice   ·   GLO restores your sound');
 else if(s[386])status('Guide   ·   GLO to return');
 else if(picker>=0)status(actions[picker]+' to apply   ·   EDIT to cancel');
 else if(edit)status(s[6]?'Edit refused. Check input capacity or choose a compatible block.':'Selected '+names[selected.kind]+' #'+sel+'   ·   ALGORITHM selects insertion point'+ (s[4]>=5?'   ·   Insert under '+names[nodes[selected.inputs[s[4]-5]].kind]+' (input '+(s[4]-4)+')':selected.inputs.length?'   ·   K3 / K4 mapping range':''),!!s[6]);
 else if(live)status('Preset '+(s[8]+1)+'   ·   Algorithm '+(s[9]+1)+'   ·   Octave '+(s[12]-4)+'   ·   '+(s[13]?'Mono':'Poly')+(s[15]?'   ·   ARP':'')+(s[16]?'   ·   Playing':'')+(s[17]?'   ·   Recording':''))
}
if(gridDemo){document.querySelector('footer span').textContent='Example patch   /   Session only   /   No device connection';}
if(gridDemo===7){
 const bar=document.createElement('div');bar.style.cssText='display:flex;gap:6px;flex-wrap:wrap';
 for(const [name,action] of [['Play / stop',()=>{hold('demo-play','buttons',1024);release('demo-play')}],['Switch sound',()=>send('turn',2,snap[8]===0?1:-snap[8])]]){
  const button=document.createElement('button');button.textContent=name;button.onclick=action;bar.append(button);
 }
 $('instruction').after(bar);
}
if(gridDemo===6){
 const bar=document.createElement('div');bar.style.cssText='display:flex;gap:6px;flex-wrap:wrap';
 for(let kind=14;kind<=21;kind++){
  const button=document.createElement('button');button.textContent=names[kind];
  button.onclick=()=>{if(!snap[0]||snap[1]!==0)return;
   send('auditionFX',kind);};
  bar.append(button);
 }$('instruction').after(bar);
}
if(gridDemo===5){
 const bar=document.createElement('div');bar.style.cssText='display:flex;gap:6px;flex-wrap:wrap';
 for(const [name,cmd] of [['Previous parameter',-1],['Next parameter',1],['Map',0]]){
  const b=document.createElement('button');b.textContent=name;
  if(cmd){
   b.dataset.mapStep=cmd;
   b.onclick=()=>{if(snap[0])send('turn',3,cmd)};
  }else{
   b.style.touchAction='none';
   b.onpointerdown=event=>{if(!snap[0])return;b.setPointerCapture(event.pointerId);hold('map-press','keys',1<<10)};
   b.onpointerup=b.onpointercancel=b.onlostpointercapture=()=>release('map-press');
   b.onkeydown=event=>{if(event.key===' '||event.key==='Enter'){event.preventDefault();if(!event.repeat&&snap[0])hold('map-press','keys',1<<10)}};
   b.onkeyup=event=>{if(event.key===' '||event.key==='Enter'){event.preventDefault();release('map-press')}};
   b.onblur=()=>release('map-press');
   b.onclick=event=>{if(!event.detail&&snap[0]){hold('map-activate','keys',1<<10);release('map-activate')}};
  }
  bar.append(b);
 }
 const remap=document.createElement('button');remap.textContent='SEL + Map';
 remap.onclick=()=>{if(!snap[0])return;hold('remap-sel','buttons',2);hold('remap-key','keys',1<<10);release('remap-key');release('remap-sel')};
 bar.append(remap);$('instruction').after(bar);
}
if(gridDemo===4){
 const bar=document.createElement('div');bar.style.cssText='display:flex;gap:6px';
 for(const [label,delta] of [['Previous stack',-1],['Next stack',1]]){
  const b=document.createElement('button');b.textContent=label;
  b.onclick=()=>{if(!snap[0])return;hold('layer-nav','buttons',2);send('turn',0,delta);release('layer-nav')};bar.append(b);
 }
 $('instruction').after(bar);
}
if(gridDemo===3){
 const bar=document.createElement('div');bar.style.cssText='display:flex;gap:6px;flex-wrap:wrap';
 for(const [label,op] of [['Move left',8],['Move right',9],['Delete',5],['Add input',1],['Undo',11]]){
  const btn=document.createElement('button');btn.textContent=label;
  btn.onclick=()=>{if(!snap[0])return;hold('demo-action','keys',1<<op);release('demo-action');if(op===1){hold('demo-confirm','keys',2);release('demo-confirm')}};bar.append(btn);
 }
 $('instruction').after(bar);
}
if(presetLibrary){
 const select=document.createElement('select');select.id='library-slot';select.setAttribute('aria-label','Sound preset');
 for(const entry of presetLibrary.entries)select.add(new Option(entry.slot+' · '+entry.name,entry.slot));
 select.onchange=()=>{send('turn',2,Number(select.value)-1-snap[8]);select.blur();};
 $('step').before(select);document.querySelector('.help .eyebrow').textContent='Performance presets';
}
const taps=[];
if(gridDemo===9){
 const choose=document.createElement('select');choose.id='timing-patch';choose.setAttribute('aria-label','Timing preset');
 for(const entry of timingBank)choose.add(new Option(entry.slot+' · '+entry.name,entry.slot));
 choose.onchange=()=>{send('turn',2,Number(choose.value)-1-snap[8]);choose.blur()};
 $('step').before(choose);document.querySelector('.help .eyebrow').textContent='Timing presets';
 const box=document.createElement('div');box.className='tap-list';box.id='tap-list';
 for(const [index,name] of ['Root','Fifth','Octave'].entries()){
  const row=document.createElement('label');
  row.innerHTML='<span>M'+(index+2)+' '+name+'</span><input aria-label="'+name+' delay" type="range" min="0" max="100"><output></output><i></i>';
  const slider=row.querySelector('input');
  slider.oninput=()=>send('ripple',index,+slider.value);
  box.append(row);taps.push({slider,out:row.querySelector('output'),bar:row.querySelector('i')});
 }
 $('instruction').before(box);
}
function showTaps(values){
 values.forEach((v,i)=>{
  const {slider,out,bar}=taps[i];
  slider.disabled=v<0||!!(v&(1<<28));
  if(!slider.matches(':active'))slider.value=v<0?0:v&255;
  const text=v<0?'—':((v>>8)&4095)+' ms';
  if(out.textContent!==text)out.textContent=text;
  bar.style.transform='scaleX('+(v<0?0:Math.min(1,((v>>20)&127)/[44,36,30][i]))+')';
 });
}
if(!panelOnly)preview();
