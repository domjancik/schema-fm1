from pathlib import Path
import os
from playwright.sync_api import sync_playwright

with sync_playwright() as pw:
    browser=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    page=browser.new_page()
    errors=[]
    page.on('pageerror',lambda error: errors.append(str(error)))
    page.goto(Path('outputs/Schema-FM1-Presets.html').resolve().as_uri())
    page.wait_for_function("snap?.[8]===13")
    picker=page.get_by_role('combobox',name='Sound preset')
    assert picker.locator('option').count()==13
    for slot in range(14,27):
        picker.select_option(str(slot))
        page.wait_for_function(f"snap[8]==={slot-1}")
        assert str(slot) in page.locator('#progress').inner_text()
        page.keyboard.down('k')
        page.wait_for_function("snap[7]===1 && +document.body.dataset.peak>.0001")
        page.keyboard.up('k')
        page.wait_for_function("snap[7]===0")
    assert not errors,errors
    browser.close()
print('PASS: browser boots on Folded Brass and plays and releases all thirteen selectable patches')
