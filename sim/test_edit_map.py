from pathlib import Path
import os,base64
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    p=b.new_page()
    p.goto(Path('outputs/Schema-FM1-Grid-Demo.html').resolve().as_uri())
    p.wait_for_function('snap?.[1]===3')
    patch=p.evaluate('Array.from(snap.slice(18))')
    p.keyboard.down('[')
    p.wait_for_timeout(800)
    p.keyboard.down('f') # sixth shortcut, Delete
    p.wait_for_timeout(240)
    data=p.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")
    Path('outputs/Edit-key-map.png').write_bytes(base64.b64decode(data))
    p.keyboard.up('[');p.wait_for_timeout(90);p.keyboard.up('f')
    p.wait_for_timeout(180)
    assert p.evaluate('snap[0]===1') and p.evaluate('Array.from(snap.slice(18))')==patch
    p.keyboard.press('f',delay=120)
    p.wait_for_function('snap[1]===2 && snap[63]===1')
    print('PASS: keyboard map preview, release order and fresh Delete in browser')
    b.close()
