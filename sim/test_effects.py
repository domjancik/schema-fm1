"""Exercise the effect selector through the firmware panel and patch manager."""
from pathlib import Path
import os
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'));p=b.new_page()
 errors=[];p.on('pageerror',lambda e:errors.append(str(e)))
 p.goto(Path('outputs/Schema-FM1-Effects.html').resolve().as_uri())
 p.keyboard.down('k');p.wait_for_function("document.body.dataset.gates==='1' && +document.body.dataset.peak>.0001")
 for k,name in enumerate(['Saturate','Comp','Tremolo','Phaser','Chorus','Flanger','Delay','Reverb'],14):
  p.get_by_role('button',name=name,exact=True).click()
  p.wait_for_function(f'snap[18]==={k} && !snap[6]')
 p.keyboard.up('k');p.wait_for_function("document.body.dataset.gates==='0'")
 p.locator('#patch-manager summary').click()
 p.locator('[data-pm="sim"]').click();p.wait_for_function('pmClip?.length===362 && !pmBusy')
 assert p.evaluate('pmValidate(pmClip)')==3 and p.evaluate('pmClip[0]')==21
 assert not errors,errors
 b.close()
 print('PASS: all eight effect exchanges while playing, note release, patch-manager export')
