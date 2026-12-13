from pathlib import Path
import os
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=os.environ["BROWSER_EXE"])
 p=b.new_page(viewport={'width':1280,'height':900})
 p.set_default_timeout(6500)
 p.on('pageerror',lambda e:print(e))
 p.goto(os.getenv('SIM_URL',Path('outputs/Schema-FM1.html').resolve().as_uri())+'#glide')
 p.wait_for_function("snap[18+22*snap[1]]===24 && snap[0]===1")
 assert 'Glide' in p.locator('#tree').inner_text()
 for key in ('k','p'):
  p.keyboard.down(key)
  p.wait_for_function("snap[7]>0 && +document.body.dataset.peak>0")
  p.wait_for_timeout(400)
  p.keyboard.up(key)
  p.wait_for_function("snap[7]===0")
 p.locator('[data-knob="KNOB2"]').press('ArrowUp')
 p.wait_for_function("snap[18+22*snap[1]+6]===61")
 b.close()
 print('PASS Glide demo, two notes, audio, release and Time control')
