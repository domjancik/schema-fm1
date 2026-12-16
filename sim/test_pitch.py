"""Exercise the isolated Seven Saws example through the panel and audio worklet."""
from playwright.sync_api import sync_playwright
from pathlib import Path
import os
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    p=b.new_page(viewport={'width':1440,'height':980})
    p.set_default_timeout(6000)
    errors=[]
    p.on('pageerror',lambda err:errors.append(str(err)))
    p.goto(os.getenv('SAW_URL',Path('outputs/Schema-FM1.html').resolve().as_uri())+'#supersaw')
    p.wait_for_function("document.body.dataset.boot==='ready' && snap[1]===9 && snap[0]===1")
    assert 'Detune' in p.locator('#step').inner_text()
    assert p.evaluate('''()=>{
        const data=[...snap.slice(18,371),53,79,6,32,0,0,0,0,0];
        return pmValidate(data)===12;
    }''')
    p.keyboard.down('k')
    p.wait_for_function('+document.body.dataset.peak>.001')
    p.keyboard.down(']')
    p.locator('[data-knob="KNOB2"]').hover()
    p.mouse.wheel(0,-100)
    p.wait_for_function('snap[18+9*22+6]===1')
    p.keyboard.up(']')
    p.keyboard.up('k')
    p.locator('[data-note="10"]').click()
    p.wait_for_function("document.body.dataset.mapChoice==='1'")
    p.locator('[data-button="EDIT"]').click()
    p.locator('[data-button="HOME"]').click()
    p.wait_for_function('!snap[0]')
    p.keyboard.down('a')
    p.wait_for_function('snap[7] && +document.body.dataset.peak>.001')
    p.locator('[data-knob="KNOB1"]').hover()
    p.mouse.wheel(0,100)
    p.wait_for_timeout(200)
    p.locator('[data-button="EDIT"]').click()
    p.wait_for_function('snap[0] && snap[1]===9')
    p.keyboard.up('a')
    p.wait_for_function('!snap[7]')
    assert not errors,errors
    print("PASS: seven saws, live audio, SEL fine adjustment, Map and spread")
    b.close()
