class Firmware extends AudioWorkletProcessor {
  constructor(options){
    super();
    const {module,storage,master}=options.processorOptions;
    const wasi=new Proxy({clock_time_get:(id,p,out)=>{
      new DataView(this.ex.memory.buffer).setBigUint64(out,BigInt(Math.round(currentTime*1e9)),true);
      return 0;
    }},{get:(obj,k)=>obj[k]||(()=>0)});
    const e=this.ex=new WebAssembly.Instance(module,{wasi_snapshot_preview1:wasi}).exports;
    e._initialize?.();
    for(const [index,data] of Object.entries(storage)){
      if(+index>=0 && +index<e.web_nobj() && data.length<=e.web_store_max()){
        new Uint8Array(e.memory.buffer,e.web_store(+index),data.length).set(data);
        e.web_store_set_len(+index,data.length);
      }
    }
    e.web_master(master);
    e.web_boot();
    for(let i=0;i<30;i++)e.web_render(1024);
    if(options.processorOptions.orbit){
      new Uint8Array(e.memory.buffer,e.schema_usb_buf(),362).set(options.processorOptions.orbit);
      e.schema_orbit_demo();
    }else if(options.processorOptions.demo)e.schema_grid_demo(options.processorOptions.demo===13?10+options.processorOptions.lesson:options.processorOptions.demo===12?9:options.processorOptions.demo===11?8:options.processorOptions.demo===10?7:options.processorOptions.demo===9?6:options.processorOptions.demo===7?5:options.processorOptions.demo===6?4:options.processorOptions.demo===5?3:options.processorOptions.demo===4?2:options.processorOptions.demo===2?1:0);
    this.ripple=options.processorOptions.demo===9;
    this.pending=[]; this.wait=0;this.frames=0;this.peak=0;
    this.writes=e.web_store_writes();
    this.port.onmessage=({data})=>{
      if(data[0]==='midi'){e.web_midi_in(0,data[1]);return}
      if(data[0]==='stop'){
        this.pending.length=0;e.schema_stop();this.wait=2;
      }else this.pending.push(data);
    };
    this.port.postMessage({ready:true});
  }
  process(_,outputs){
    const e=this.ex, out=outputs[0],n=out[0].length;
    if(this.wait>0)this.wait--;
    while(!this.wait && this.pending.length){
      const [kind,a,b]=this.pending.shift();
      if(kind==='patch'){
        const addr=e.schema_usb_buf(), bytes=new Uint8Array(e.memory.buffer);
        if(a.length<=384){bytes.set(a,addr);const len=e.schema_usb_call(a.length);
          this.port.postMessage({patch:Array.from(bytes.slice(addr,addr+len))});}
      }
      if(kind==='buttons'){e.web_buttons(a);this.wait=3;}
      if(kind==='keys'){e.web_keys(a);this.wait=5;}
      if(kind==='turn'){e.web_enc(a,b);this.wait=3;}
      if(kind==='auditionFX')e.schema_audition_fx(a);
      if(kind==='pick')e.schema_pick_card(a,b);
      if(kind==='ripple'&&this.ripple)e.schema_ripple(a,b);
      if(kind==='volume')e.web_master(a);
    }
    e.web_render(n);
    const buf=e.memory.buffer;
    // Forward realtime bytes on the audio callback, independent of LCD frames.
    if(e.web_out_n()){
      for(const pkt of new Uint32Array(buf,e.web_out_pkts(),e.web_out_n())){
        const rt=(pkt>>>8)&255;
        if(rt===248 || rt===250 || rt===252)this.port.postMessage({rt});
      }
      e.web_out_clear();
    }
    const samples=new Float32Array(buf,e.web_out_l(),n);
    out[0].set(samples);out[1].set(new Float32Array(buf,e.web_out_r(),n));
    for(const value of samples)this.peak=Math.max(this.peak,Math.abs(value));
    this.frames+=n;
    if(this.frames>=1470){
      this.frames=0;
      const msg={peak:this.peak,b:e.web_lit_buttons(),k:e.web_lit_keys(),dim:e.web_dim_keys(),mid:e.schema_mid_keys(),
        snap:new Uint8Array(buf,e.schema_snapshot(),390).slice()};
      this.peak=0;
      if(this.blits!==e.web_blits()){
        this.blits=e.web_blits();msg.fb=new Uint16Array(buf,e.web_fb(),57600).slice();
      }
      if(this.writes!==e.web_store_writes()){
        this.writes=e.web_store_writes();msg.store={};
        for(let i=0;i<e.web_nobj();i++){
          const len=e.web_store_len(i);
          if(len>0)msg.store[i]=Array.from(new Uint8Array(buf,e.web_store(i),len));
        }
      }
      e.web_out_clear();e.web_said_clear();
      msg.mapChoice=e.schema_map_choice();msg.picker=e.schema_picker();
      if(this.ripple)msg.taps=[0,1,2].map(i=>e.schema_ripple(i,-1));
      msg.liveNumber=e.schema_live_number();
      const prompt=e.schema_prompt();
      if(prompt){const bytes=new Uint8Array(buf);msg.prompt=String.fromCharCode(...bytes.slice(prompt,bytes.indexOf(0,prompt)));}
      const addr=e.schema_live_label();
      if(addr){const bytes=new Uint8Array(buf);msg.option=String.fromCharCode(...bytes.slice(addr,bytes.indexOf(0,addr)));}
      this.port.postMessage(msg);
    }
    return true;
  }
}
registerProcessor('schema',Firmware);
