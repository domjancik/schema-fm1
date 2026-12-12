"""Drive the USB manager against a second running firmware instance, without opening system MIDI."""
import os,json
from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
 p=b.new_page()
 p.add_init_script("window.accessCount=0;navigator.requestMIDIAccess=async()=>{accessCount++;return window.fakeAccess}")
 p.goto(Path('outputs/Schema-FM1.html').resolve().as_uri())
 p.evaluate("""()=>{
 const h=new WebAssembly.Instance(mod,{wasi_snapshot_preview1:new Proxy({},{get:()=>()=>0})}).exports;
 h._initialize?.();h.web_boot();for(let i=0;i<32;i++)h.web_render(735);h.schema_grid_demo(2);
 const input={name:'Schema FM-1 1',state:'connected',open:async()=>{},close:async()=>{}};
 const out={...input,name:'Schema FM-1 3',send(a){const bytes=new Uint8Array(h.memory.buffer),at=h.schema_usb_buf();bytes.set(a.slice(1,-1),at);
 const n=h.schema_usb_call(a.length-2);queueMicrotask(()=>input.onmidimessage({data:[240,...bytes.slice(at,at+n),247]}))}};
 window.fakeAccess={inputs:new Map([[1,input]]),outputs:new Map([[3,out],[7,{...out,name:'Other instrument',send(){throw Error('Unexpected device access')}}]])};
 }""")
 p.locator('#patch-manager summary').click()
 assert p.evaluate('accessCount')==0
 p.locator('#pm-connect').click();p.wait_for_function("document.querySelector('#pm-device').textContent.includes('current slot')")
 def action(a):p.locator('[data-pm="'+a+'"]').click()
 action('live');p.wait_for_function("pmClip?.length===362")
 patch=p.evaluate('pmClip')
 p.once('dialog',lambda d:d.accept());action('applysim')
 p.wait_for_function("document.querySelector('#pm-status').textContent.includes('Verified simulator')")
 action('sim');p.wait_for_function("document.querySelector('#pm-clip').textContent.includes('Simulator live')")
 assert p.evaluate('pmClip')==patch
 p.locator('#pm-slot').fill('128')
 p.once('dialog',lambda d:d.dismiss());action('save')
 action('slot');p.wait_for_function("document.querySelector('#pm-clip').textContent.includes('slot 128')")
 assert p.evaluate('pmClip')!=patch
 action('live');p.wait_for_function("document.querySelector('#pm-clip').textContent.includes('FM-1 live')")
 p.once('dialog',lambda d:d.accept());action('save')
 p.wait_for_function("document.querySelector('#pm-status').textContent.includes('Verified FM-1 saved slot 128')")
 with p.expect_download() as dl:action('export')
 assert json.loads(Path(dl.value.path()).read_text())['data']==patch
 p.locator('#pm-connect').click();assert p.locator('[data-pm="live"]').is_disabled()
 print('PASS: opt-in USB, live patch to simulator, cancelled and verified slot write, export and disconnect')
 b.close()
