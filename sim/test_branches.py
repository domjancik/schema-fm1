from pathlib import Path
import os
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    p=b.new_page()
    p.goto(Path('outputs/Schema-FM1-Branches.html').resolve().as_uri())
    p.wait_for_function('snap && snap[0]===1 && snap[1]===3')
    for label,test in [('Move left','snap[64]===3'),('Delete','snap[63]===1 && snap[1]===2'),('Add input','snap[63]===2 && snap[1]===3')]:
        p.locator('.help').get_by_role('button',name=label,exact=True).click()
        p.wait_for_function(test,timeout=4000)
    print('PASS: branch demo buttons edit live patch in Chrome')
    b.close()

