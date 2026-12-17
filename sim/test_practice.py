"""Drive the instrument's guide through the panel and AudioWorklet."""
from pathlib import Path
import os
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    page = browser.new_page()
    page.set_default_timeout(8000)
    errors = []
    page.on('pageerror', lambda err: errors.append(str(err)))
    page.goto(os.getenv('SIM_URL', Path('outputs/Schema-FM1.html').resolve().as_uri())+'#learn')
    page.wait_for_function("document.body.dataset.boot==='ready'")
    def press(sel,step):
        page.locator(sel).click()
        page.wait_for_function(f"snap[388]==={step}")
        page.wait_for_timeout(120)
    press('[data-button="PLAY"]',1)
    press('[data-note="14"]',2)
    press('[data-button="EDIT"]',3)
    press('[data-note="0"]',4)
    assert page.locator('[data-knob^="ALGO"]').evaluate("el=>el.classList.contains('practice-target')")
    page.locator('[data-knob^="ALGO"]').hover()
    page.mouse.wheel(0,-100)
    page.wait_for_function("snap[388]===5")
    press('[data-note="0"]',6)
    press('[data-note="1"]',7)
    press('[data-note="1"]',8)
    page.locator('[data-knob="KNOB2"]').hover()
    page.keyboard.down('Shift')
    for _ in range(3):
        page.mouse.wheel(0,-100)
        page.wait_for_timeout(100)
    page.keyboard.up('Shift')
    page.wait_for_function("snap[388]===9")
    press('[data-note="14"]',10)
    select=page.locator('[data-knob="SELECT"]')
    assert select.evaluate("el=>el.classList.contains('practice-target')")
    select.hover()
    page.mouse.wheel(0,-100)
    page.wait_for_function("snap[388]===11 && snap[18+22*snap[1]]===9")
    page.locator('[data-knob="KNOB1"]').hover()
    page.mouse.wheel(0,-100)
    page.wait_for_function("snap[388]===12")
    page.locator('[data-knob="KNOB2"]').hover()
    page.mouse.wheel(0,100)
    page.wait_for_function("snap[388]===12 && snap[18+22*snap[1]+10]===99")
    page.keyboard.down('Shift')
    for _ in range(12):
        page.mouse.wheel(0,100)
        page.wait_for_timeout(70)
    page.keyboard.up('Shift')
    page.wait_for_function("snap[388]===13 && snap[18+22*snap[1]+10]===40")
    press('[data-button="GLO"]',0)
    page.locator('[data-button="SEL"]').click()
    page.wait_for_function("snap[11]===4")
    assert not errors,errors
    browser.close()
    print('PASS practice and macro panel')
