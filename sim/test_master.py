from pathlib import Path
import os,base64
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    page=browser.new_page()
    errors=[]
    page.on('pageerror',lambda err:errors.append(str(err)))
    page.goto(os.getenv("MASTER_URL",Path("outputs/Schema-FM1-Master.html").resolve().as_uri()))
    page.wait_for_function("document.body.dataset.boot==='ready' && snap[372]===3")
    def capture(name):
        if os.getenv("MASTER_URL"):return
        data=page.locator('#native').evaluate("c=>c.toDataURL().split(',')[1]")
        Path('outputs',name).write_bytes(base64.b64decode(data))
    capture('Master-FX-grid.png')
    page.get_by_role('button',name='Play / stop',exact=True).click()
    page.wait_for_function("snap[16]===1 && +document.body.dataset.peak>.0001")
    def pick(y):
        bounds=page.locator('#native').bounding_box()
        page.mouse.click(bounds['x']+bounds['width']/2,bounds['y']+bounds['height']*y/240)
    # First and last cards move when a stage opens its two-input mix.
    pick(56)
    page.wait_for_function("snap[371]===0 && snap[16]===1")
    pick(132)
    page.wait_for_function("snap[371]===2 && snap[16]===1")
    # This coordinate targets the resting position of the middle card.
    page.wait_for_timeout(240)
    pick(78)
    page.wait_for_function("snap[371]===1 && snap[16]===1")
    page.get_by_role('button',name='Switch sound',exact=True).click()
    page.wait_for_function("snap[16]===1 && snap[8]===1 && +document.body.dataset.peak>.0001")
    page.locator('[data-button="ENV"]').click()
    page.wait_for_function("snap[372]===4")
    page.locator('[data-button="LFO"]').click()
    page.wait_for_function("snap[372]===3")
    page.locator('[data-button="GLO"]').click()
    page.wait_for_timeout(310)
    capture('Master-FX-stats.png')
    page.locator('[data-button="GLO"]').click()
    page.locator('[data-button="SEQ"]').click()
    page.wait_for_function("snap[11]===2")
    page.locator('[data-knob="KNOB1"]').hover()
    page.mouse.wheel(0,-100)
    page.wait_for_timeout(200)
    capture('Sequence-tempo.png')
    assert not errors,errors
    browser.close()
print('PASS: audible master demo, preset switch during playback, panel insert/delete, GLO')
