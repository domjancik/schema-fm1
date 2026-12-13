"""Audition the layered demo and export its exact native display and patch."""
import base64,json,os
from pathlib import Path
from playwright.sync_api import sync_playwright
out=Path("outputs")
with sync_playwright() as pw:
 b=pw.chromium.launch(executable_path=os.getenv("BROWSER_EXE"))
 p=b.new_page()
 p.goto((out/"Schema-FM1-Layers.html").resolve().as_uri())
 p.keyboard.down("k")
 p.wait_for_function("document.body.dataset.gates==='1' && +document.body.dataset.peak>.0001")
 p.wait_for_timeout(250)
 (out/"Layer-Above.png").write_bytes(base64.b64decode(p.locator("#lcd").evaluate("c=>c.toDataURL().split(',')[1]")))
 p.keyboard.up("k");p.wait_for_function("document.body.dataset.gates==='0'")
 # Hold the actual modifier across both encoder turns.
 p.keyboard.down(']');p.locator('[data-knob="SELECT"]').hover()
 for selected in [1,0]:
  p.mouse.wheel(0,100);p.wait_for_function(f'snap[1]==={selected}')
 p.wait_for_timeout(180)
 (out/"Layer-navigation.png").write_bytes(base64.b64decode(p.locator("#lcd").evaluate("c=>c.toDataURL().split(',')[1]")))
 p.keyboard.up(']');p.wait_for_timeout(120)
 p.get_by_role('button',name='Previous stack').click();p.wait_for_function('snap[1]===2')
 p.get_by_role('button',name='Previous stack').click();p.wait_for_function('snap[1]===1',timeout=4000)
 p.get_by_role('button',name='Next stack').click();p.wait_for_function('snap[1]===2',timeout=4000)
 p.locator('#patch-manager summary').click()
 p.locator('[data-pm="sim"]').click()
 p.wait_for_function("pmClip?.length===362 && !pmBusy")
 a=p.evaluate("pmClip")
 assert a[0]==12 and a[1]==2 and a[5*22]==13
 (out/"Layer-Above.json").write_text(json.dumps(dict(format="schema-sound-1.patch",version=1,data=a)))
 b.close()
 print("PASS: layered patch audible, released, exported with its Layer Above connection")
