"""Verify the first browser LCD paint and its transition to the interactive grid."""
import base64,os
from pathlib import Path
from playwright.sync_api import sync_playwright
with sync_playwright() as pw:
    b=pw.chromium.launch(executable_path=os.getenv('BROWSER_EXE'))
    p=b.new_page()
    p.add_init_script("""const original=CanvasRenderingContext2D.prototype.putImageData;
    CanvasRenderingContext2D.prototype.putImageData=function(...args){original.apply(this,args);
    if(this.canvas.id==='lcd' && !window.bootPaint)window.bootPaint=this.canvas.toDataURL()};""")
    p.goto(Path('outputs/Schema-FM1.html').resolve().as_uri())
    p.wait_for_function("document.body.dataset.boot==='ready'")
    assert p.evaluate('window.bootPaint && document.querySelector("#lcd").toDataURL()!==window.bootPaint')
    Path('outputs/Schema-startup.png').write_bytes(base64.b64decode(p.evaluate('bootPaint').split(',')[1]))
    assert p.locator('.logo img').evaluate('el=>el.complete && el.naturalWidth===96')
    brand='Sch\u00e9ma Sound-1'
    assert brand in p.title() and brand in p.locator('.logo').inner_text()
    p.reload()
    p.wait_for_function("!!window.bootPaint")
    p.keyboard.down("a")
    p.wait_for_function("document.body.dataset.boot==='ready' && document.body.dataset.gates==='1' && +document.body.dataset.peak>0",timeout=1100)
    p.keyboard.up("a")
    p.wait_for_function("document.body.dataset.gates==='0'")
    p.set_viewport_size({'width':390,'height':844})
    assert p.evaluate("document.documentElement.scrollWidth<=innerWidth")
    p.goto(Path('outputs/Install-Schema-FM1.html').resolve().as_uri())
    assert brand in p.locator('h1').inner_text()
    b.close()
    print('PASS: embedded brand mark, firmware splash, automatic transition to grid')
