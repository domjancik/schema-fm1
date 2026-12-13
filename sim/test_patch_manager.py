"""Drive the USB manager against a second running firmware instance, without opening system MIDI."""
import os,json
from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
 p=b.new_page()
 p.add_init_script("window.accessCount=0;navigator.requestMIDIAccess=async()=>{accessCount++;return window.fakeAccess}")
 p.set_default_timeout(7000)
 p.goto(os.getenv('SIM_URL',Path('outputs/Schema-FM1.html').resolve().as_uri()))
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
 action('live');p.wait_for_function("pmClip?.length===362 && !pmBusy")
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
 def ready():
  p.wait_for_function("!pmBusy")
  print(p.locator('#pm-status').inner_text())
 def scan(source):
  p.locator('[data-source="'+source+'"]').click();p.locator('#pm-refresh').click();ready()
  assert p.locator('.pm-entry').count()==128
 scan('sim');scan('usb')
 p.locator('#pm-all').check()
 with p.expect_download() as dl:p.locator('#pm-export').click()
 backup=json.loads(Path(dl.value.path()).read_text())
 assert len(backup['patches'])==128 and backup['patches'][-1]['data']==patch
 p.locator('[data-source="factory"]').click()
 p.locator('#pm-search').fill('Ripple')
 assert p.locator('.pm-entry').count()==1
 p.locator('.pm-entry button').click()
 assert 'Lag' in p.locator('#pm-route').inner_text()
 p.locator('#pm-play').click();p.wait_for_function('!!pmSound && pmSample.levels.some(v=>v>0)')
 p.locator('#pm-play').click()
 p.locator('#pm-search').fill('')
 boxes=p.locator('.pm-entry input')
 boxes.nth(0).click();boxes.nth(2).click(modifiers=['Shift'])
 assert p.evaluate('pmSelected.size')==3
 p.select_option('#pm-target','usb');p.select_option('#pm-mode','start')
 p.fill('#pm-start','127');p.click('#pm-review');ready()
 assert 'fit' in p.locator('#pm-status').inner_text()
 p.fill('#pm-start','126');p.click('#pm-review');ready()
 p.click('#pm-cancel')
 assert p.evaluate('pmRequest(true,2,127)')==patch
 p.click('#pm-review');ready()
 with p.expect_download() as dl:p.click('#pm-backup')
 originals=Path(dl.value.path()).read_bytes()
 p.click('#pm-write');ready()
 assert p.evaluate('pmRequest(true,2,127)')==p.evaluate('pmBanks.factory[2].data')
 p.set_input_files('#pm-file',dict(name='restore.json',mimeType='application/json',buffer=originals));ready()
 p.check('#pm-all');p.click('#pm-review');ready();p.click('#pm-write');ready()
 assert p.evaluate('pmRequest(true,2,127)')==patch
 assert p.evaluate('pmRequest(true,1)')==patch
 # A second client edits slot 127 after review. Stop there, retaining 126.
 p.click('[data-source="factory"]')
 boxes.nth(0).click();boxes.nth(2).click(modifiers=['Shift'])
 p.select_option('#pm-mode','start');p.fill('#pm-start','126')
 p.click('#pm-review');ready()
 p.evaluate('pmRequest(true,4,126,pmBanks.factory[5].data)')
 p.click('#pm-write');ready()
 assert '1 verified' in p.locator('#pm-status').inner_text()
 assert p.evaluate('pmRequest(true,2,126)')==p.evaluate('pmBanks.factory[5].data')
 assert p.evaluate('pmRequest(true,2,127)')==patch
 # Stop after the first acknowledged simulator write.
 p.select_option('#pm-target','sim')
 p.click('#pm-review');ready()
 p.evaluate("""()=>{const original=pmRequest;pmRequest=async(...args)=>{
  const data=await original(...args);
  if(args[1]===4){document.querySelector('#pm-stop').click();pmRequest=original}
  return data;
 }}""")
 p.click('#pm-write');ready()
 assert 'Verified 1 of 3' in p.locator('#pm-status').inner_text()
 assert p.evaluate('pmRequest(false,2,125)')==p.evaluate('pmBanks.factory[0].data')
 print('PASS: stale destination and partial cancellation')
 print('PASS: both banks, preview, range, bounds, cancel, transfer and restore')
 p.locator('#pm-connect').click();assert p.locator('[data-pm="live"]').is_disabled()
 print('PASS: opt-in USB, live patch to simulator, cancelled and verified slot write, export and disconnect')
 b.close()
