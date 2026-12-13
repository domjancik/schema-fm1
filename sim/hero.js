/* A silent demonstration uses the same panel inputs and render loop as the playable synth. */
const heroDevice = document.querySelector('.device');
document.body.append(heroDevice);
const heroBar = document.createElement('div');
heroBar.className = 'hero-bar';
heroBar.innerHTML = '<span></span><button type="button">Pause demo</button>';
document.body.append(heroBar);
const heroControl = heroBar.querySelector('button');
function freshDemo(){
  const engine=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({}, {get:()=>()=>0})}).exports;
  engine._initialize();engine.web_boot();
  for(let i=0;i<45;i++)engine.web_render(735);
  return engine;
}
let hero=freshDemo();
const chord = (1<<12)|(1<<16)|(1<<19);
const demoEvents = new Map([
  [6, ['keys',1<<12]], [16,['keys',chord]], [46,['keys',0]],
  [54,['buttons',1<<PANEL_BTN.EDIT]], [58,['buttons',0]],
  [80,['keys',1]], [84,['keys',0]],
  [93,['turn',1,1]], // Modify to Combine.
  [105,['keys',1]], [109,['keys',0]],
  [125,['keys',2]], [129,['keys',0]],
  [146,['keys',2]], [150,['keys',0]],
  [165,['buttons',1<<PANEL_BTN.HOME]], [169,['buttons',0]],
  [181,['keys',chord]], [209,['keys',1<<19]], [222,['keys',0]]
]);
const stageLabels=new Map([[16,'Play a chord'],[54,'EDIT · Stack'],[80,'Insert'],[93,'Combine · Add'],[105,'Insert · Add'],
  [125,'Add input · Osc'],[165,'Home · Play'],[239,'Play the keys']]);
let demoFrame=0, nextFrame=0, visible=true, paused=matchMedia('(prefers-reduced-motion: reduce)').matches;
function demoButton(){
  heroControl.textContent = started ? (muted?'Unmute':'Mute') : demoFrame>=240?'Replay demo':paused?'Play demo':'Pause demo';
}
function paintDemo(){
  const bytes=new Uint8Array(hero.memory.buffer,hero.schema_snapshot(),385);
  update(bytes.slice(),'');
  draw(new Uint16Array(hero.memory.buffer,hero.web_fb(),57600));
  panelLights(hero.web_lit_buttons(),hero.web_lit_keys(),hero.web_dim_keys(),hero.schema_mid_keys());
}
function demoTick(now){
  if(started)return;
  if(!paused && visible && !document.hidden && demoFrame<240 && now>=nextFrame){
    nextFrame=now+1000/24;
    const stage=stageLabels.get(demoFrame);
    if(stage)heroBar.firstChild.textContent=stage;
    const event=demoEvents.get(demoFrame++);
    if(event){
      const [type,a,b]=event;
      if(type==='turn'){hero.web_enc(a,b);const k=Object.values(P.knobs).find(k=>k.role===a);if(k){k.angle+=12*b;spin(k)}}
      else {
        if(type==='keys')hero.web_keys(a);else hero.web_buttons(a);
        (type==='keys'?P.keys:P.buttons).forEach(({g},i)=>g.classList.toggle('held',!!(a&(1<<i))));
      }
    }
    hero.web_render(919);hero.web_render(919);
    paintDemo();
    if(demoFrame===240)demoButton();
  }
  if(!paused && visible && demoFrame<240 && !document.hidden)animation=requestAnimationFrame(demoTick);
}
let animation;
function resumeDemo(){cancelAnimationFrame(animation);if(!started)animation=requestAnimationFrame(demoTick)}
new IntersectionObserver(([entry])=>{visible=entry.isIntersecting;resumeDemo()}).observe(heroDevice);
document.addEventListener('visibilitychange',resumeDemo);
heroControl.onclick=()=>{
  if(started){$('sound').click();demoButton();return}
  if(demoFrame>=240){hero=freshDemo();
    for(const k of Object.values(P.knobs))if(k.role===1){k.angle=0;spin(k)}
    demoFrame=0;paused=false;
  }else paused=!paused;
  demoButton();resumeDemo();
};
// Carry the current demo patch into the normal AudioWorklet when a visitor plays.
function takePanel(){
  if(started)return;
  const buf=new Uint8Array(hero.memory.buffer),addr=hero.schema_usb_buf();
  const packet=[125,83,67,72,1,1,1,0];packet.push((-packet.reduce((a,b)=>a+b,0))&127);
  buf.set(packet,addr);
  if(hero.schema_usb_call(packet.length)===372){
    const load=[125,83,67,72,1,3,2,0,...buf.slice(addr+9,addr+371)];
    load.push((-load.reduce((a,b)=>a+b,0))&127);
    queue.push(['patch',load]);
  }
  heroDevice.querySelectorAll('.held').forEach(g=>g.classList.remove('held'));
  heroBar.firstChild.textContent='';
  heroControl.textContent='Mute';
}
for(const kind of ['pointerdown','keydown','wheel'])heroDevice.addEventListener(kind,e=>{if(e.target.closest('.ctl'))takePanel()},{capture:true});
window.addEventListener('keydown',e=>{if(!started && e.target!==heroControl && letters.includes(e.key.toLowerCase()) && e.key.length===1)takePanel()},{capture:true});
paintDemo();demoButton();resumeDemo();
parent.postMessage('schema-panel-ready','*');
