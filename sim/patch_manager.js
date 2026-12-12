/* Sound-1 patch librarian. MIDI access is requested only by Connect USB. */
const pmTag=[125,83,67,72,1], pm=$('patch-manager');
let pmPort=null,pmClip=null,pmSeq=0,pmWaiting=null,pmBusy=false,pmAccess=null;
const pmSay=s=>$('pm-status').textContent=s;
const pmSum=a=>a.reduce((s,x)=>(s+x)&127,0);
const pmSlot=()=>{let n=$('pm-slot').valueAsNumber;if(!Number.isInteger(n)||n<1||n>128)throw Error('Choose a slot between 1 and 128.');return n-1};
function pmControls(){
 for(const b of pm.querySelectorAll('[data-pm]')){
  let a=b.dataset.pm;b.disabled=pmBusy||(['apply','save','slot','live'].includes(a)&&!pmPort)||(['export','applysim','apply','save'].includes(a)&&!pmClip);
 }
 $('pm-connect').disabled=pmBusy;$('pm-file').disabled=pmBusy;$('pm-slot').disabled=pmBusy;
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
 pmSay('Connected. No patch has been changed.');
 pmAccess.onstatechange=()=>{if(pmPort && (input.state==='disconnected'||out.state==='disconnected')){pmWaiting?.reject(Error('USB disconnected. Read back any pending write.'));pmDisconnect();pmSay('USB disconnected.');}};
 }catch(e){await pmDisconnect();throw e}
}
function pmValidate(a){
 if(!Array.isArray(a)||a.length!==362||!a.every(v=>Number.isInteger(v)&&v>=0&&v<=127))throw Error('Invalid Sound-1 patch data.');
 const seen=new Set(),cap=[0,1,0,0,0,0,1,1,1,4,4,2,4,0,1,1,1,1,1,1,1,1];let buffered=0;
 function walk(i){let k=a[i*22],n=a[i*22+1];
 if(i>15||seen.has(i)||!k||k>21||(k>=18&&++buffered>2)||(k===12&&(i!==a[352]||!n))||n>cap[k])throw Error('Invalid routing graph.');
 seen.add(i);for(let f=0;f<4;f++){let lane=a[i*22+7+4*f];if(lane>=9){
 if(k===12||f>=(k===9?n:[0,4,4,4,4,3,1,4,3,0,0,3,0,1,3,3,3,3,3,3,3,3][k]))throw Error('Invalid property driver.');walk(lane-9);}}
for(let j=0;j<n;j++)walk(a[i*22+2+j]);
 for(let j=0;j<16;j++)if(a[i*22+6+j]>(j%4===1?24:100))throw Error('Invalid parameter.');
 }
 walk(a[352]);for(let i=0;i<16;i++)if(!seen.has(i)&&(a[22*i]||a[22*i+1]))throw Error('Invalid detached block.');
 if(a[361]>31||a.slice(353,361).some(v=>v>100))throw Error('Invalid macro or algorithm.');
 return seen.size;
}
function pmSet(a,source){
 pmValidate(a);
 if(a.some((v,i)=>i<352&&i%22===0&&v===11)){
  const local=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
  local._initialize?.();const buf=new Uint8Array(local.memory.buffer,local.schema_usb_buf(),362);
  buf.set(a);if(!local.schema_upgrade_patch())throw Error('Legacy Drive routing cannot be converted exactly.');
  a=Array.from(buf);
 }
 const n=pmValidate(a);pmClip=[...a];$('pm-clip').textContent=source+' · '+n+' blocks · FM algorithm '+(a[361]+1)}
async function pmRun(fn){if(pmBusy)return;pmBusy=true;pmControls();try{await fn()}catch(e){pmSay(e.message||String(e))}finally{pmBusy=false;pmControls()}}
$('pm-connect').onclick=()=>pmRun(pmConnect);
$('pm-file').onchange=e=>pmRun(async()=>{
 const f=e.target.files[0];if(!f)return;
 try{if(f.size>16384)throw Error('Patch file is too large.');const d=JSON.parse(await f.text());
 if(d.format!=='schema-sound-1.patch'||d.version!==1)throw Error('Unsupported patch file.');
 pmSet(d.data,f.name);pmSay('Imported into clipboard only.');}finally{e.target.value=''}
});
for(const b of pm.querySelectorAll('[data-pm]'))b.onclick=()=>pmRun(async()=>{
 const a=b.dataset.pm,slot=['slot','save'].includes(a)?pmSlot():0;
 if(['live','slot','sim'].includes(a)){pmSet(await pmRequest(a!=='sim',a==='slot'?2:1,slot),a==='slot'?'FM-1 slot '+(slot+1):a==='live'?'FM-1 live':'Simulator live');pmSay('Read complete. Choose a destination below.');return}
 if(a==='export'){
 const blob=new Blob([JSON.stringify({format:'schema-sound-1.patch',version:1,data:pmClip})],{type:'application/json'});
 const link=document.createElement('a');link.href=URL.createObjectURL(blob);link.download='sound-1-patch.json';link.click();setTimeout(()=>URL.revokeObjectURL(link.href),1000);pmSay('Exported clipboard to a patch file.');return}
 const usb=a!=='applysim',saved=a==='save',dest=saved?'FM-1 saved slot '+(slot+1):usb?'FM-1 live edit buffer':'simulator live edit buffer';
 if(!confirm('Replace '+dest+'? '+(saved?'This overwrites the saved preset.':'Unsaved edits in that buffer will be lost. Saved slots stay unchanged.')))return;
 await pmRequest(usb,saved?4:3,slot,pmClip);
 const verify=await pmRequest(usb,saved?2:1,slot);
 if(!pmClip.every((x,i)=>x===verify[i]))throw Error('Readback differs. Inspect the destination before continuing.');
 pmSay('Verified '+dest+'.');
});pmControls();
