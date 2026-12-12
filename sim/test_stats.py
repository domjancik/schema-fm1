from pathlib import Path
import os,base64
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    p=browser.new_page()
    p.goto(Path('outputs/Schema-FM1.html').resolve().as_uri())
    p.wait_for_function('snap?.[0]===0')
    mono=p.evaluate('snap[13]')
    for k in ['a','d','g']:p.keyboard.down(k)
    p.wait_for_function('snap[7]===3')
    p.locator('[data-button="GLO"]').click()
    p.wait_for_timeout(480)
    assert p.evaluate('snap[7]===3 && snap[13]')==mono and p.evaluate('snap[7]')==3
    data=p.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")
    Path('outputs/Audio-stats.png').write_bytes(base64.b64decode(data))
    for k in ['a','d','g']:p.keyboard.up(k)
    p.wait_for_function('snap[7]===0')
    p.locator('[data-button="GLO"]').click()
    p.keyboard.down(']');p.locator('[data-button="GLO"]').click();p.keyboard.up(']')
    p.wait_for_function('snap[13]!=='+str(mono))
    print('PASS: GLO preserves sounding chord, keys release, SEL + GLO toggles mono')
    browser.close()
