"""Open individual exercises via the public links and play through their first prompts."""
from pathlib import Path
import os
from playwright.sync_api import sync_playwright

url = os.getenv('SIM_URL', Path('outputs/Schema-FM1.html').resolve().as_uri())
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    for index, button in [(5,'SEQ'), (6,'SEQ'), (7,'PLAY'), (8,'EDIT'), (22,'EDIT'), (24,'PLAY')]:
        page = browser.new_page()
        page.set_default_timeout(8000)
        errors = []
        page.on('pageerror', lambda err: errors.append(str(err)))
        page.goto(url + f'#learn-{index}')
        page.wait_for_function("document.body.dataset.boot==='ready'")
        page.wait_for_function(f'snap[387]==={index}')
        for step, key in enumerate(['PLAY', button, 'GLO'], 1):
            page.locator(f'[data-button="{key}"]').click()
            page.wait_for_function(f'snap[388]==={step%3}')
            if step == 2 and key == 'PLAY':
                page.wait_for_function('+document.body.dataset.peak>.0001')
            page.wait_for_timeout(140)
        assert not errors, errors
        print('PASS', index)
        page.close()
    browser.close()
