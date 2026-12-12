"""Exercise preset 11 using the shipped browser audio and both LCD value regions."""
import base64, os, time
from pathlib import Path
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.environ.get('BROWSER_EXE'))
    page=browser.new_page()
    page.goto(Path('outputs/Schema-FM1-Orbit.html').resolve().as_uri())
    page.wait_for_function("snap?.[8]===10 && document.body.dataset.boot==='ready'")
    region="[data-live-value]"
    assert page.locator(region).inner_text()=='Idle'
    page.keyboard.down('k')
    page.wait_for_function("Number(document.querySelector('[data-live-value]').textContent)>=16")
    readings=[]
    for _ in range(15):
        readings.append(page.evaluate("""() => {
          const c=document.querySelector('#native').getContext('2d');
          function mint(x,y,w,h){
            const d=c.getImageData(x,y,w,h).data;let hash=0;
            for(let i=0;i<d.length;i+=4)hash=(hash*31+Number(d[i+1]>195 && d[i]<155 && d[i+2]>150))|0;
            return hash;
          }
          return [Number(document.querySelector('[data-live-value]').textContent),mint(136,28,95,144),mint(110,190,37,22)]
        }"""))
        time.sleep(.08)
    assert all(16<=r[0]<=78 for r in readings)
    assert all(len({r[i] for r in readings})>=3 for i in range(3)),readings
    data=page.locator('#native').evaluate("c=>c.toDataURL().split(',')[1]")
    Path('outputs/Orbit-PWM-live.png').write_bytes(base64.b64decode(data))
    page.keyboard.up('k')
    page.wait_for_function("document.querySelector('[data-live-value]').textContent==='Idle'")
    # The play overview also follows the oscillator while the editor is closed.
    page.locator('[data-button="HOME"]').click()
    page.wait_for_function("snap[0]===0")
    page.keyboard.down('k')
    page.wait_for_function("snap[7]===1")
    def overview_badge():
        return page.locator('#native').evaluate("""c=>Array.from(c.getContext('2d').getImageData(136,28,94,144).data)
            .reduce((hash,v,i)=>(i%4===1?Math.imul(hash,31)+v:hash)|0,0)""")
    samples=set()
    for _ in range(8):
        samples.add(overview_badge())
        time.sleep(.12)
    assert len(samples)>=3,samples
    page.keyboard.up('k')
    print('PASS: Orbit PWM live Width on native card, parameter footer and browser tree, then Idle',min(r[0] for r in readings),max(r[0] for r in readings))
    browser.close()
