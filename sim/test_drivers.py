"""Test the offline two-property demo through its public controls."""
import base64,json,os
from pathlib import Path
from playwright.sync_api import sync_playwright
out=Path('outputs')
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
 p=b.new_page();errors=[];p.on('pageerror',lambda e:errors.append(str(e)))
 p.goto((out/'Schema-FM1-Drivers.html').resolve().as_uri())
 p.keyboard.down('k');p.wait_for_function("document.body.dataset.gates==='1' && +document.body.dataset.peak>.0001")
 assert 'Level ← Above' in p.locator('#tree').inner_text() and 'Width ← LFO' in p.locator('#tree').inner_text()
 # One full-width scale combines the moving live fill and stored-value notch.
 def ruler():
  return p.locator('#lcd').evaluate("""c=>{
   const ctx=c.getContext('2d'),rail=ctx.getImageData(7,216,226,1).data;
   let mint=0,amber=-1;
   for(let i=0;i<226;i++){const [r,g,b]=rail.slice(i*4,i*4+3);
    if(g>190&&r<150&&b>150)mint++;
    if(r>215&&g>140&&g<210&&b<140)amber=i;
   }
   return [amber,mint];
  }""")
 readings=[]
 for _ in range(8):
  p.wait_for_timeout(80);readings.append(ruler())
 assert all(167<=pos<=171 for pos,_ in readings),readings
 assert len({width for _,width in readings})>=2,readings
 (out/'Osc-Drivers.png').write_bytes(base64.b64decode(p.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")))
 p.keyboard.up('k');p.wait_for_function("document.body.dataset.gates==='0'")
 def press(label):
  if label=='Drive / Back':
   p.locator('button:text-is("Map")').click()
  else:p.get_by_role('button',name=label).click()
 press('Drive / Back');p.wait_for_function('snap[1]===4');press('Drive / Back');p.wait_for_function('snap[1]===3 && snap[3]===3')
 press('Previous parameter');p.wait_for_function('snap[3]===2');press('Drive / Back');p.wait_for_function('snap[1]===5')
 p.keyboard.down(']');p.wait_for_timeout(300)
 (out/'SEL-shortcuts.png').write_bytes(base64.b64decode(p.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")))
 p.keyboard.up(']');p.wait_for_timeout(150)
 p.get_by_role('button',name='SEL + Map',exact=True).click()
 p.wait_for_function("document.body.dataset.mapChoice==='0' && snap[1]===5")
 p.locator('button:text-is("Map")').click();p.wait_for_function("snap[1]===6")
 p.locator('button:text-is("Map")').click();p.wait_for_function("snap[1]===5")
 p.locator('[data-knob="KNOB2"]').hover();p.mouse.wheel(0,-100);p.wait_for_function('snap[18+5*22+6]!==36')
 p.keyboard.down(']');p.locator('[data-button="PLAY"]').click();p.wait_for_function('snap[1]===3 && snap[3]===2');p.keyboard.up(']')
 p.locator('button:text-is("Map")').hover();p.mouse.down()
 p.wait_for_function("document.body.dataset.mapChoice==='0' && snap[1]===3")
 p.mouse.up();p.wait_for_timeout(120)
 assert p.evaluate("document.body.dataset.mapChoice==='0'")
 p.get_by_role('button',name='Next source').click();p.wait_for_function("document.body.dataset.mapChoice==='1'")
 p.wait_for_timeout(160)
 (out/'Map-source.png').write_bytes(base64.b64decode(p.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")))
 p.locator('button:text-is("Map")').click();p.wait_for_function("document.querySelector('#tree').innerText.includes('Width ← Macro 1')")
 p.locator('#patch-manager summary').click();p.locator('[data-pm="sim"]').click();p.wait_for_function('pmClip?.length===362 && !pmBusy')
 assert p.evaluate('pmValidate(pmClip)')==5
 # Width now has Macro 1. Move left past Driver stack to the upper layer.
 p.locator('#patch-manager summary').click()
 p.locator('button:text-is("Map")').click();p.wait_for_function("snap[1]===3 && document.body.dataset.mapChoice==='1'")
 p.get_by_role('button',name='Previous source').click();p.wait_for_function("document.body.dataset.mapChoice==='0'")
 p.get_by_role('button',name='Previous source').click();p.wait_for_function("document.body.dataset.mapChoice==='10'")
 p.wait_for_timeout(150)
 (out/'Layer-Above-source.png').write_bytes(base64.b64decode(p.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")))
 p.locator('button:text-is("Map")').click();p.wait_for_function("snap[1]===1 && document.querySelector('#tree').innerText.includes('Width ← Above')")
 assert not errors,errors
 b.close()
 print('PASS: two visible connections, held audio, both driver scopes, source edit, patch manager')
