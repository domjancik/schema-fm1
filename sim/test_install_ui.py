"""Offline installer navigation with a stubbed Web MIDI permission boundary."""
from pathlib import Path
import os,json
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    ctx=b.new_context()
    ctx.add_init_script("window.requests=0; navigator.requestMIDIAccess=async()=>{window.requests++;throw Error('denied')};")
    p=ctx.new_page()
    version=json.loads(Path('outputs/release.json').read_bytes())['version']
    p.goto(os.getenv('SIM_URL',Path('outputs/Schema-FM1.html').resolve().as_uri()))
    assert p.locator('.meta').first.inner_text().strip().lower().endswith('v'+version)
    with ctx.expect_page() as opened:
        p.get_by_text('Install on USB FM-1').click()
    i=opened.value
    i.get_by_text('Firmware v'+version,exact=True).wait_for(timeout=6000)
    i.locator('#go').click(timeout=6000)
    assert i.locator('#confirmgo').is_disabled() and i.evaluate('requests')==0
    i.locator('#bakok').check()
    i.locator('#confirmgo').click()
    i.wait_for_function('requests===1')
    assert p.evaluate('requests')==0
    b.close()
    print('PASS: package loaded, confirmation gated, no MIDI access from simulator.')
