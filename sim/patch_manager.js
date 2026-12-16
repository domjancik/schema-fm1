/* Sound-1 patch librarian. MIDI access is requested only by Connect USB. */
const pmTag=[125,83,67,72,1], pm=$('patch-manager');
let pmPort=null,pmClip=null,pmSeq=0,pmWaiting=null,pmBusy=false,pmAccess=null;
function pmSay(s,error=false){$('pm-status').textContent=s;$('pm-status').dataset.error=error}
const pmSum=a=>a.reduce((s,x)=>(s+x)&127,0);
const pmSlot=()=>{let n=$('pm-slot').valueAsNumber;if(!Number.isInteger(n)||n<1||n>128)throw Error('Choose a slot between 1 and 128.');return n-1};
function pmControls(){
 for(const b of pm.querySelectorAll('input,select,button'))b.disabled=pmBusy||!!pmPlan;
 $('pm-stop').disabled=$('pm-backup').disabled=false;
 $('pm-write').disabled=$('pm-cancel').disabled=pmBusy;
 if(pmPlan)return;
 for(const b of pm.querySelectorAll('[data-pm]')){
  let a=b.dataset.pm;b.disabled=pmBusy||(['apply','save','slot','live'].includes(a)&&!pmPort)||(['export','applysim','apply','save'].includes(a)&&!pmClip);
 }
 $('pm-review').disabled=pmBusy||!pmSelected.size||($('pm-target').value==='usb'&&!pmPort);
 $('pm-export').disabled=$('pm-clear').disabled=pmBusy||!pmSelected.size;
 $('pm-all').disabled=pmBusy||!pmVisible.length;
 $('pm-play').disabled=pmBusy&&!pmSound;
 $('pm-target').options[1].disabled=!pmPort;
 $('pm-refresh').hidden=!['usb','sim'].includes(pmSource);
 $('pm-refresh').disabled=pmBusy||(pmSource==='usb'&&!pmPort);
 $('pm-device').classList.toggle('connected',!!pmPort);
}
function patchReply(a,usb){
 const w=pmWaiting;if(!w||usb!==w.usb||a.length<10||!pmTag.every((v,i)=>a[i]===v)||a[5]!==w.op+32||a[6]!==w.seq||a[7]!==w.slot)return;
 const err=['','Invalid frame','Invalid patch','Device busy','Could not save the bank'][a[8]];
 if(pmSum(a)||a.some(v=>v>127))w.reject(Error('Damaged response.'));
 else if(a[8])w.reject(Error(err||'Device refused request.'));
 else if(a.length!==10+(w.op===0?1:w.op<=2?362:0))w.reject(Error('Unexpected response length.'));
 else w.resolve(a.slice(9,-1));
}
async function pmRequest(usb,op,slot=0,data=[]){
 if(pmWaiting)throw Error('A request is still pending.');
 const seq=pmSeq=(pmSeq+1)%128, a=[...pmTag,op,seq,slot,...data];a.push((-pmSum(a))&127);
 let timer;try{return await new Promise((resolve,reject)=>{
  pmWaiting={usb,op,slot,seq,resolve,reject};
  timer=setTimeout(()=>reject(Error(op>=3?'No acknowledgement. Read the destination before trying another write.':'No reply. Check USB access and install Sound-1 v0.2.0 or newer.')),4000);
  if(usb){if(!pmPort)throw Error('Connect the FM-1 first.');pmPort.out.send([240,...a,247]);}
  else send('patch',a);
 })}finally{clearTimeout(timer);pmWaiting=null}
}
async function pmDisconnect(){
 const ports=pmPort;pmPort=null;
 pmResetPlan();$('pm-target').value='sim';
 pmBanks.usb=[];if(pmSource==='usb')pmChange('usb');
 if(ports){ports.input.onmidimessage=null;await Promise.allSettled([ports.input.close(),ports.out.close()]);}
 $('pm-device').textContent='Disconnected';$('pm-connect').textContent='Connect USB';pmControls();
}
async function pmConnect(){
 if(pmPort){await pmDisconnect();return}
 if(!navigator.requestMIDIAccess)throw Error('Open this file in Chrome or Edge with Web MIDI support.');
 pmAccess=await navigator.requestMIDIAccess({sysex:true});
 const ports=m=>[...m.values()].filter(p=>p.state==='connected' && /sch[eé]ma.*(?:fm[ -]?1|sound[ -]?1)/i.test(p.name||'') && !/bluetooth/i.test(p.name));
 const ins=ports(pmAccess.inputs),outs=ports(pmAccess.outputs),bare=n=>n.replace(/\s+\d+$/,'').toLowerCase();
 if(ins.length!==1||outs.length!==1||bare(ins[0].name)!==bare(outs[0].name))throw Error('Connect exactly one Schéma USB MIDI input/output pair.');
 const input=ins[0],out=outs[0];pmPort={input,out};
 try{await Promise.all([input.open(),out.open()]);input.onmidimessage=e=>{const a=Array.from(e.data);if(a[0]===240&&a.at(-1)===247)patchReply(a.slice(1,-1),true)};
 const [current]=await pmRequest(true,0);
 $('pm-device').textContent=input.name+' · current slot '+(current+1);$('pm-connect').textContent='Disconnect USB';
 pmSay('Connected. Choose FM-1 and Read bank to browse saved sounds.');
 pmAccess.onstatechange=()=>{if(pmPort && (input.state==='disconnected'||out.state==='disconnected')){pmWaiting?.reject(Error('USB disconnected. Read back any pending write.'));pmDisconnect();pmSay('USB disconnected.');}};
 }catch(e){await pmDisconnect();throw e}
}
function pmValidate(a){
 if(!Array.isArray(a)||a.length!==362||!a.every(v=>Number.isInteger(v)&&v>=0&&v<=127))throw Error('Invalid Sound-1 patch data.');
 const seen=new Set(),cap=[0,1,0,0,0,0,1,1,1,4,4,2,4,0,1,1,1,1,1,1,1,1,1,1,1];let buffered=0,lags=0;
 function walk(i){let k=a[i*22],n=a[i*22+1];
 if(i>15||seen.has(i)||!k||k>24||(k===22&&++lags>4)||(k>=18&&k<=21&&++buffered>2)||(k===12&&(i!==a[352]||!n))||n>cap[k])throw Error('Invalid routing graph.');
 const base=i*22;
 if(k===2 && a[base+5]>=96){
  if(a[base+5]>98 || a[base+7]>=50 || [6,8,9].some((j,t)=>a[base+j]>99 || a[base+j]+100*a[base+2+t]>9600))throw Error('Invalid Tune range.');
 }else if(k===2 && a[base+7]>=25)throw Error('Invalid Tune mapping.');
 seen.add(i);for(let f=0;f<4;f++){let raw=a[base+7+4*f],lane=raw%25;
 if(raw>124 || (raw&&!lane))throw Error('Invalid source.');
 if(lane>=9){
 if(k===12||f>=(k===9?n:[0,4,4,4,4,3,1,4,3,0,0,3,0,1,3,3,3,3,3,3,3,3,4,4,3][k]))throw Error('Invalid property driver.');walk(lane-9);}}
for(let j=0;j<n;j++)walk(a[i*22+2+j]);
 for(let j=0;j<16;j++)if(a[i*22+6+j]>(j%4===1?124:100))throw Error('Invalid parameter.');
 }
 walk(a[352]);for(let i=0;i<16;i++)if(!seen.has(i)&&(a[22*i]||a[22*i+1]))throw Error('Invalid detached block.');
 if(a[361]>31||a.slice(353,361).some(v=>v>100))throw Error('Invalid macro or algorithm.');
 return seen.size;
}
function pmNormal(a){
 pmValidate(a);
 if(a.some((v,i)=>i<352&&i%22===0&&v===11)){
  const local=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
  local._initialize?.();const buf=new Uint8Array(local.memory.buffer,local.schema_usb_buf(),362);
  buf.set(a);if(!local.schema_upgrade_patch())throw Error('Legacy Drive routing cannot be converted exactly.');
  a=Array.from(buf);
 }
 pmValidate(a);return a;
}
const pmBanks={factory:@@FACTORY@@,sim:[],usb:[],files:[]};
const pmLabels={factory:'Factory',sim:'Simulator',usb:'FM-1',files:'Imported'};
const pmSelected=new Set();
let pmSource='factory',pmVisible=[],pmFocus=null,pmAnchor=null,pmPlan=null,pmRecovery=null,pmAbort=false,pmSound=null,pmAudio=null;
function pmEl(tag,text,cls){
 const el=document.createElement(tag);if(text!=null)el.textContent=text;if(cls)el.className=cls;return el;
}
const pmNumber=n=>String(n).padStart(3,'0');
const pmEqual=(a,b)=>a.length===b.length&&a.every((v,i)=>v===b[i]);
const pmKinds=a=>Array.from({length:16},(_,i)=>names[a[i*22]]).filter(Boolean);
function pmItem(slot,data,name){
 const a=pmNormal(data),known=pmBanks.factory.find(p=>pmEqual(p.data,a));
 return {slot,data:a,name:name||known?.name||pmKinds(a).slice(0,3).join(' · ')};
}
function pmRoute(a,id){
 const k=a[id*22],wrap=pmEl('div',null,'pm-branch'),fork=pmEl('div',null,'pm-fork');
 for(let j=0;j<a[id*22+1];j++)fork.append(pmRoute(a,a[id*22+2+j]));
 const card=pmEl('div',names[k],'pm-node '+(k<6||k===13?'':k<9||k>=14?'pm-mod':'pm-sum'));
 for(let j=0;j<4;j++){
  const lane=a[id*22+7+4*j]%25;if(!lane)continue;
  const label=fields[k].split(' ')[j]||String(j+1);
  card.append(pmEl('small',label+' ← '+(lane<=8?'M'+lane:names[a[(lane-9)*22]])));
 }
 if(fork.children.length)wrap.append(fork);wrap.append(card);return wrap;
}
function pmInspect(item,source){
 pmStopSound();pmFocus=item;pmClip=[...item.data];
 const a=pmClip,n=pmValidate(a);
 const labels=pmBanks.factory.find(p=>p.data.slice(0,353).every((v,i)=>v===a[i]))?.macros;
 $('pm-name').textContent=item.name;
 $('pm-clip').textContent=source+' · '+n+' blocks'+(pmKinds(a).includes('FM6')?' · FM algorithm '+(a[361]+1):'');
 const graph=pmRoute(a,a[352]);graph.classList.add('pm-root');$('pm-route').replaceChildren(graph);
 $('pm-macros').classList.toggle('named',!!labels);
 $('pm-macros').replaceChildren(...a.slice(353,labels?357:361).map((v,i)=>{
  const label=pmEl('span','M'+(i+1)+' '+v),bar=pmEl('i');bar.style.setProperty('--v',v+'%');label.append(bar);if(labels)label.append(pmEl('small',labels[i]));return label;
 }));
 pmWave();pmHighlight();pmPrepareWave();
}
function pmHighlight(){
 for(const el of $('pm-list').children)if(el.item){
  el.querySelector('button').setAttribute('aria-current',el.item===pmFocus);
  el.querySelector('input').checked=pmSelected.has(el.item);
 }
 const count=pmVisible.filter(x=>pmSelected.has(x)).length;
 $('pm-selected').textContent=pmSelected.size+' selected'+(pmSelected.size>count?' ('+(pmSelected.size-count)+' hidden)':'');
 $('pm-all').checked=!!count&&count===pmVisible.length;$('pm-all').indeterminate=!!count&&count!==pmVisible.length;
 pmControls();
}
function pmList(){
 const items=pmBanks[pmSource],q=$('pm-search').value.trim().toLowerCase();
 pmVisible=items.filter(p=>[pmNumber(p.slot),p.name,...pmKinds(p.data)].join(' ').toLowerCase().includes(q));
 $('pm-count').textContent=pmVisible.length+' / '+items.length;
 const list=$('pm-list');list.replaceChildren();list.scrollTop=0;
 if(!pmVisible.length)list.append(pmEl('p',items.length?'No matching patches.':pmSource==='files'?'Import patch files or a bank JSON to get started.':pmSource==='usb'&&!pmPort?'Connect one Schéma FM-1 by USB in Chrome or Edge.':'Choose Read bank to scan all 128 saved slots.'));
 for(const item of pmVisible){
  const row=pmEl('div',null,'pm-entry'),box=pmEl('input'),button=pmEl('button'),text=pmEl('span'),k=pmKinds(item.data);
  row.item=item;box.type='checkbox';box.setAttribute('aria-label','Select '+item.slot+' '+item.name);
  box.onclick=e=>{
   const from=pmVisible.indexOf(pmAnchor),to=pmVisible.indexOf(item);
   const range=e.shiftKey&&from>=0?pmVisible.slice(Math.min(from,to),Math.max(from,to)+1):[item];
   for(const p of range)box.checked?pmSelected.add(p):pmSelected.delete(p);
   pmAnchor=item;pmHighlight();
  };
  text.style.minWidth='0';text.append(pmEl('b',item.name),pmEl('small',[...new Set(k)].join(' · ')));
  button.append(pmEl('code',pmNumber(item.slot)),text,pmEl('em',k.length+' blocks'));
  button.onclick=()=>{pmInspect(item,pmLabels[pmSource]+' slot '+item.slot);if(pmSource==='usb')$('pm-slot').value=item.slot};
  row.append(box,button);list.append(row);
 }
 pmHighlight();
}
function pmChange(source){
 pmSource=source;pmSelected.clear();pmAnchor=null;$('pm-search').value='';
 for(const b of pm.querySelectorAll('[data-source]'))b.setAttribute('aria-pressed',b.dataset.source===source);
 pmList();$('pm-list').scrollTop=0;
}
function pmWave(data,played=0){
 const c=$('pm-wave'),ctx=c.getContext('2d');ctx.clearRect(0,0,c.width,c.height);
 for(let i=0;i<185;i++){
  const h=data?Math.min(36,data[i]*35):1;
  ctx.fillStyle=i<185*played?'#98dfcf':'#45665e';ctx.fillRect(i*4,37-h,3,2*h);
 }
}
function pmStopSound(){
 if(pmSound){pmSound.onended=null;pmSound.stop();pmSound=null}
 $('pm-play').textContent='▶ Play';
}
let pmSample=null;
function pmPrepareWave(){
 pmSample=null;
 if(!pm.open)return;
 const patch=pmClip;
 setTimeout(()=>{
  if(patch!==pmClip||pmSample||!pm.open)return;
  try{pmSample=pmRender(patch);pmWave(pmSample.levels)}catch(e){pmSay(e.message,true)}
 },70);
}
function pmRender(patch){
  const e=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
  e._initialize?.();e.web_boot();e.web_master(2650);for(let i=0;i<32;i++)e.web_render(1024);
  const a=[...pmTag,3,1,0,...patch];a.push((-pmSum(a))&127);
  const ptr=e.schema_usb_buf(),mem=new Uint8Array(e.memory.buffer);mem.set(a,ptr);
  if(e.schema_usb_call(a.length)!==10||mem[ptr+8])throw Error('Cannot preview this patch.');
  const out=new Float32Array(185*512),bars=[];
  let peak=0;
  for(let i=0;i<185;i++){
   if(i===0||i===57)e.web_keys(1<<(i?19:12));
   if(i===44||i===138)e.web_keys(0);
   e.web_render(512);const samples=new Float32Array(e.memory.buffer,e.web_out_l(),512);
   let max=0;
   for(let j=0;j<512;j++){
    const t=i*512+j;out[t]=samples[j]*Math.min(1,(out.length-t)/1300);
    max=Math.max(max,Math.abs(out[t]));
   }
   peak=Math.max(peak,max);bars.push(max);
  }
  const levels=bars.map(x=>x/(peak||1));
  return {levels,out};
}
$('pm-play').onclick=async()=>{
 if(pmSound){pmStopSound();return}
 try{
  const patch=pmClip;
  pmAudio??=new AudioContext();await pmAudio.resume();
  if(patch!==pmClip||pmSound)return;
  const {levels,out}=pmSample??=pmRender(patch);
  const buf=pmAudio.createBuffer(1,out.length,44100);buf.copyToChannel(out,0);
  const voice=pmSound=pmAudio.createBufferSource();voice.buffer=buf;voice.connect(pmAudio.destination);
  const start=pmAudio.currentTime;
  voice.onended=()=>{pmSound=null;$('pm-play').textContent='▶ Play';pmWave(levels)};
  voice.start();$('pm-play').textContent='■ Stop';
  function paint(){if(voice!==pmSound)return;pmWave(levels,(pmAudio.currentTime-start)/buf.duration);requestAnimationFrame(paint)}
  paint();
 }catch(e){pmSay(e.message,true)}
};
pm.ontoggle=()=>{if(!pm.open)pmStopSound();else pmPrepareWave()};
$('panic').addEventListener('click',pmStopSound);
addEventListener('keydown',e=>{if(e.key==='Escape')pmStopSound()});
function pmOpen(){if(location.hash==='#patches'){pm.open=true;requestAnimationFrame(()=>pm.scrollIntoView())}}
addEventListener('hashchange',pmOpen);$('pm-link').onclick=()=>{pm.open=true;pm.scrollIntoView()};pmOpen();
async function pmRun(fn){
 if(pmBusy)return;
 pmBusy=true;pmAbort=false;pmControls();
 try{await fn()}catch(e){pmSay(e.message||String(e),true)}
 finally{pmBusy=false;$('pm-progress').hidden=$('pm-stop').hidden=true;pmControls()}
}
function pmProgress(message,i,n){
 pmSay(message+' · '+i+' / '+n);
 const bar=$('pm-progress');bar.hidden=$('pm-stop').hidden=false;bar.max=n;bar.value=i;
}
$('pm-stop').onclick=()=>{pmAbort=true;pmSay('Stopping after this slot…')};
function pmDownload(obj,name){
 const link=document.createElement('a');link.href=URL.createObjectURL(new Blob([JSON.stringify(obj)],{type:'application/json'}));
 link.download='sound-1-'+name+'.json';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),5000);
}
function pmBankFile(patches,name){
 pmDownload({format:'schema-sound-1.bank',version:1,patches},name+'-'+new Date().toISOString().slice(0,10));
}
const pmPicked=()=>pmBanks[pmSource].filter(x=>pmSelected.has(x));
$('pm-export').onclick=()=>{pmBankFile(pmPicked(),pmSource);pmSay('Exported '+pmSelected.size+' patches with slot numbers.')};
$('pm-backup').onclick=()=>pmBankFile(pmPlan?pmPlan.changes.map(p=>p.before):pmRecovery,'originals');
$('pm-import').onclick=()=>$('pm-file').click();
$('pm-file').onchange=e=>pmRun(async()=>{
 const files=[...e.target.files];e.target.value='';if(!files.length)return;
 const items=[];
 for(const f of files){
  if(f.size>524288)throw Error('File exceeds 512 KiB.');
  const d=JSON.parse(await f.text()),single=d.format==='schema-sound-1.patch';
  if(d.version!==1||(!single&&d.format!=='schema-sound-1.bank'))throw Error('Unsupported patch file.');
  const records=single?[{...d,name:d.name||f.name.replace(/\.json$/i,''),slot:d.slot||Number(f.name.match(/^([0-9]{1,3})[-_ ]/)?.[1])||items.length+1}]:d.patches;
  if(!Array.isArray(records)||!records.length||items.length+records.length>128)throw Error('Import 1–128 patches at a time.');
  for(const r of records){
   if(!Number.isInteger(r.slot)||r.slot<1||r.slot>128)throw Error('Invalid bank slot.');
   items.push(pmItem(r.slot,r.data,String(r.name||'').slice(0,72)));
  }
 }
 pmBanks.files=items;pmChange('files');pmInspect(items[0],'Imported · slot '+items[0].slot);
 $('pm-mode').value=files.length>1?'start':'match';$('pm-mode').onchange();
 pmSay('Imported '+items.length+' patches. No slots changed.');
});
$('pm-connect').onclick=()=>pmRun(pmConnect);
for(const b of pm.querySelectorAll('[data-source]'))b.onclick=()=>pmChange(b.dataset.source);
$('pm-search').oninput=pmList;
$('pm-all').onchange=e=>{for(const x of pmVisible)e.target.checked?pmSelected.add(x):pmSelected.delete(x);pmHighlight()};
$('pm-clear').onclick=()=>{pmSelected.clear();pmAnchor=null;pmHighlight()};
$('pm-mode').onchange=()=>{$('pm-start').hidden=$('pm-mode').value!=='start'};
$('pm-target').onchange=pmControls;
$('pm-refresh').onclick=()=>pmRun(async()=>{
 const key=pmSource,items=[];
 for(let i=0;i<128;i++){
  pmProgress('Reading '+pmLabels[key]+' slot '+(i+1),i,128);
  items.push(pmItem(i+1,await pmRequest(key==='usb',2,i)));
  if(pmAbort){pmSay('Scan stopped. Previous list unchanged.');return}
 }
 pmBanks[key]=items;pmChange(key);pmSay('Read all 128 saved slots. Select visible to back up the bank.');
});
function pmResetPlan(){pmPlan=null;$('pm-backup').hidden=!pmRecovery;$('pm-plan').hidden=true;pmControls()}
$('pm-cancel').onclick=()=>{pmResetPlan();pmSay('Cancelled. No slots changed.')};
$('pm-review').onclick=()=>pmRun(async()=>{
 const key=$('pm-target').value,usb=key==='usb',items=pmPicked(),first=$('pm-start').valueAsNumber;
 const plan=items.map((item,i)=>({item,slot:$('pm-mode').value==='match'?item.slot:first+i}));
 if(plan.some(p=>!Number.isInteger(p.slot)||p.slot<1||p.slot>128))throw Error('The selection must fit within slots 1–128. Choose an earlier start.');
 if(new Set(plan.map(p=>p.slot)).size!==plan.length)throw Error('Duplicate destination slots. Choose Starting at instead.');
 for(const [i,p] of plan.entries()){
  pmProgress('Checking '+pmLabels[key]+' slot '+p.slot,i,plan.length);
  p.before=pmItem(p.slot,await pmRequest(usb,2,p.slot-1));
  p.same=pmEqual(p.before.data,p.item.data);
  if(pmAbort){pmSay('Review cancelled. No slots changed.');return}
 }
 const changes=plan.filter(p=>!p.same);
 if(!changes.length){pmSay('All '+plan.length+' destinations already match. Nothing to write.');return}
 $('pm-heading').textContent=pmLabels[key]+' · '+changes.length+' to overwrite · '+(plan.length-changes.length)+' unchanged';
 $('pm-pairs').replaceChildren(...plan.map(p=>pmEl('div',pmNumber(p.slot)+'   '+p.before.name+(p.same?' · unchanged':' → '+p.item.name))));
 $('pm-warning').textContent=(usb?'This replaces saved sounds on the connected FM-1. ':gridDemo?'Demo slots last only for this session. ':'This replaces saved sounds in this browser. ')+'Download the originals before writing. Your live sound stays unchanged.';
 pmPlan={key,changes};
 $('pm-backup').hidden=false;$('pm-plan').hidden=false;$('pm-write').textContent='Overwrite '+changes.length+' on '+pmLabels[key];
 pmSay('Review the destination slots before writing.');$('pm-backup').scrollIntoView({block:'nearest'});
});
$('pm-write').onclick=()=>pmRun(async()=>{
 const {key,changes}=pmPlan,usb=key==='usb';let done=0,slot=0;
 pmRecovery=changes.map(p=>p.before);pmResetPlan();
 try{
  for(const p of changes){
   slot=p.slot;pmProgress('Writing '+pmLabels[key]+' slot '+slot,done,changes.length);
   const current=await pmRequest(usb,2,slot-1);
   if(!pmEqual(current,p.before.data))throw Error('Destination changed since review. Read the bank again.');
   if(pmAbort)break;
   await pmRequest(usb,4,slot-1,p.item.data);
   if(!pmEqual(await pmRequest(usb,2,slot-1),p.item.data))throw Error('Readback differs. Check the destination.');
   done++;
   if(pmAbort)break;
  }
  pmSay((done<changes.length?'Stopped. ':'')+'Verified '+done+' of '+changes.length+' saved slots on '+pmLabels[key]+'.'+(!usb&&gridDemo?' Demo changes last for this session.':''));
 }catch(e){pmSay('Stopped at slot '+slot+'. '+done+' verified. '+e.message,true)}
 finally{pmBanks[key]=[];if(pmSource===key)pmChange(key)}
});
for(const b of pm.querySelectorAll('[data-pm]'))b.onclick=()=>pmRun(async()=>{
 const a=b.dataset.pm,slot=['slot','save'].includes(a)?pmSlot():0;
 if(['live','slot','sim'].includes(a)){
  const text=a==='slot'?'FM-1 slot '+(slot+1):a==='live'?'FM-1 live':'Simulator live';
  pmInspect(pmItem(a==='slot'?slot+1:null,await pmRequest(a!=='sim',a==='slot'?2:1,slot)),text);
  pmSay('Read complete. Play to preview or choose a destination.');return
 }
 if(a==='export'){pmDownload({format:'schema-sound-1.patch',version:1,name:pmFocus.name,slot:pmFocus.slot||undefined,data:pmClip},'patch');pmSay('Exported '+pmFocus.name+'.');return}
 const usb=a!=='applysim',saved=a==='save',dest=saved?'FM-1 saved slot '+(slot+1):usb?'FM-1 live edit buffer':'simulator live edit buffer';
 if(!confirm('Replace '+dest+' with '+pmFocus.name+'? '+(saved?'This overwrites the saved preset.':'Unsaved edits in that buffer will be lost. Saved slots stay unchanged.')))return;
 pmStopSound();
 await pmRequest(usb,saved?4:3,slot,pmClip);
 const verify=await pmRequest(usb,saved?2:1,slot);
 if(!pmEqual(pmClip,verify))throw Error('Readback differs. Inspect the destination before continuing.');
 if(saved){pmBanks.usb=[];if(pmSource==='usb')pmChange('usb')}
 pmSay('Verified '+dest+'.');
});
pmChange('factory');pmInspect(pmBanks.factory[0],'Factory slot '+pmBanks.factory[0].slot);
