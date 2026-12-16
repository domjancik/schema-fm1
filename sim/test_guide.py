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
    page.goto(os.getenv('SIM_URL', Path('outputs/Schema-FM1.html').resolve().as_uri()))
    page.wait_for_function("document.body.dataset.boot==='ready'")
    glo = page.locator('[data-button="GLO"]')
    glo.hover()
    page.mouse.down()
    page.wait_for_function("snap[386]===1")
    page.mouse.up()
    page.locator('[data-note="1"]').click()
    page.wait_for_function("snap[386]===11 && !snap[7]")
    page.locator('[data-button="ENV"]').click()
    page.wait_for_function("snap[386]===25")
    page.locator('[data-button="SEL"]').click()
    page.locator('[data-knob="SELECT"]').hover()
    page.mouse.wheel(0,-100)
    page.wait_for_function("snap[386]>25")
    glo.click()
    page.wait_for_function("!snap[386] && !snap[0]")
    page.locator('[data-note="1"]').hover()
    page.mouse.down()
    page.wait_for_function("snap[7] && +document.body.dataset.peak>.0001")
    page.mouse.up()
    page.wait_for_function("!snap[7]")
    assert not errors, errors
    browser.close()
    print("PASS guide gesture, shortcut lookup, index, exit and return to playing")
