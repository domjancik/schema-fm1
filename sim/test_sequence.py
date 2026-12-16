"""Check sequencer controls with the real browser audio worklet."""
from pathlib import Path
import os, base64
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv("BROWSER_EXE"))
    page=browser.new_page()
    page.set_default_timeout(6000)
    errors=[]
    page.on('pageerror',lambda err:errors.append(str(err)))
    page.goto(os.getenv("SEQ_URL",Path("outputs/Schema-FM1.html").resolve().as_uri()))
    page.wait_for_function("document.body.dataset.boot==='ready'")
    def tap(name):
        page.locator(f'[data-button="{name}"]').click()
        page.wait_for_timeout(95)
    def lcd():
        return page.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")
    tap('REC')
    page.wait_for_function("snap[17] && snap[11]===2")
    for k in (7,11,14,19,15,14,11,8,7,10,13,17):
        page.locator(f'[data-note="{k}"]').click()
        page.wait_for_timeout(85)
    tap('PLAY')
    page.wait_for_function("snap[16] && !snap[17] && +document.body.dataset.peak>.0001")
    page.locator('[data-knob="KNOB1"]').hover()
    page.mouse.wheel(0,-100)
    page.wait_for_timeout(150)
    shot=lcd()
    page.wait_for_timeout(180)
    assert shot!=lcd()
    Path('work/sequence-live.png').write_bytes(base64.b64decode(shot))
    tap('EDIT')
    page.wait_for_function("snap[0] && snap[16]")
    page.locator('[data-knob="KNOB2"]').hover()
    for i in range(8):
        page.mouse.wheel(0,100 if i%2 else -100)
        page.wait_for_timeout(70)
        assert page.evaluate("snap[16] && +document.body.dataset.peak>0")
    tap('HOME')
    page.wait_for_function("!snap[0] && !snap[11] && snap[16] && snap[7]")
    tap('PLAY')
    page.wait_for_function("!snap[16] && !snap[7]")
    assert not errors,errors
    browser.close()
    print('PASS browser recording, animated playhead, edit during playback, HOME and stop')
