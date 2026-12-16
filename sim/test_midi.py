"""Run the Web MIDI bridge against mock ports only. No hardware or permissions."""
from pathlib import Path
import base64,os
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv("BROWSER_EXE"))
    page=browser.new_page()
    errors=[]
    page.on('pageerror',lambda error:errors.append(str(error)))
    page.set_default_timeout(6000)
    page.add_init_script("""window.received=[];
      const input=Object.assign(new EventTarget(),{id:'in',name:'Keyboard'});
      const out={id:'out',name:'Drum machine',send:([v])=>received.push(v)};
      window.inject=(...data)=>input.dispatchEvent(Object.assign(new Event('midimessage'),{data}));
      Object.defineProperty(navigator,'requestMIDIAccess',{value:async opts=>{
       if(opts.sysex)throw Error('Unexpected SysEx request');
       return {inputs:new Map([['in',input]]),outputs:new Map([['out',out]])}
      }});""")
    page.goto(os.getenv("MIDI_URL",Path("outputs/Schema-FM1.html").resolve().as_uri()))
    page.wait_for_function("document.body.dataset.boot==='ready'")
    page.locator('#midi-ports summary').click()
    page.locator('#midi-enable').click()
    page.select_option('#midi-in','in')
    page.select_option('#midi-out','out')
    page.evaluate("inject(144,60,100)")
    page.wait_for_function("snap[7] && +document.body.dataset.peak>0")
    page.evaluate("inject(128,60,0)")
    page.wait_for_function("!snap[7]")
    def tap(b):
        page.locator('[data-button="'+b+'"]').click()
        page.wait_for_timeout(145)
    tap('SEQ')
    tap('SEL')
    page.wait_for_function('snap[11]===3')
    page.locator('[data-knob="KNOB4"]').hover()
    page.mouse.wheel(0,-100)
    page.wait_for_timeout(220)
    tap('PLAY')
    page.wait_for_function("received.length>=12")
    shot=page.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")
    Path('work/midi-live.png').write_bytes(base64.b64decode(shot))
    tap('PLAY')
    page.wait_for_function("received.at(-1)===252")
    data=page.evaluate("received")
    assert data[0]==250 and set(data[1:-1])=={248},data
    page.locator('#midi-enable').click()
    assert not errors,errors
    browser.close()
    print('PASS: browser note input, audio, external clock destination and transport')
