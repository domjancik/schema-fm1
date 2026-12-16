"""End-to-end tests. Only local file URLs, synthesized events and a headless browser."""
from pathlib import Path
import os
from playwright.sync_api import sync_playwright

root = Path(__file__).resolve().parents[1]
page_file = root / "outputs/Schema-FM1.html"
assert page_file.is_file(), "build the standalone simulator first"
with sync_playwright() as pw:
    b = pw.chromium.launch(headless=True, executable_path=os.getenv("BROWSER_EXE"))
    p = b.new_page(viewport={"width":1400,"height":900})
    errors,remote = [],[]
    p.on("pageerror", lambda e: errors.append(str(e)))
    p.on("request", lambda r: remote.append(r.url) if r.url.startswith("http") else None)
    p.goto(page_file.as_uri())
    p.wait_for_load_state("networkidle")
    assert p.locator("[data-note]").count()==27
    assert p.locator("[data-knob]").count()==8
    assert p.locator("[data-button]").count()==14
    p.screenshot(path=str(root/"work/desktop.png"))
    def until(expr):
        p.wait_for_function(expr, timeout=5000)
    def click(selector):
        p.locator(selector).click()
        p.wait_for_timeout(140)
    def wheel(name,dy):
        p.locator(f'[data-knob="{name}"]').hover()
        p.mouse.wheel(0,dy)
        p.wait_for_timeout(120)
    p.keyboard.down("a")
    until("document.body.dataset.gates==='1' && +document.body.dataset.peak>0.0001")
    click("#routing")
    until("document.body.dataset.gates==='0' && document.body.dataset.edit==='1'")
    p.keyboard.up("a")
    click("[data-note='0']")
    until("document.body.dataset.picker==='0'")
    wheel('ALGORITHM',-100)
    until("document.querySelector('#tree').innerText.includes('Add')")
    click("[data-note='0']")
    click("[data-note='1']")
    click("[data-note='1']")
    until("document.querySelector('#tree').innerText.includes('Osc')")
    # Firmware framebuffer, independent of browser panel scaling and the graph inspector.
    def lcd():
        return p.locator('#lcd').evaluate("c=>Array.from(c.getContext('2d').getImageData(0,0,240,240).data)")
    def colored(frame):
        return sum(1 for r,g,b in zip(frame[::4],frame[1::4],frame[2::4]) if g>195 and 80<r<140 and b>145)
    p.wait_for_timeout(1200)
    before=lcd()
    assert colored(before)>140,"a visible mint outline should enclose the selected card"
    for _ in range(3):wheel("KNOB1",-100)
    wheel("KNOB2",-100)
    p.wait_for_timeout(250)
    after=lcd()
    assert before[32*240*4:173*240*4]==after[32*240*4:173*240*4],"property edit moved or obscured the grid"
    assert before[178*240*4:]!=after[178*240*4:],"property readout did not update"
    import base64
    (root/"work/grid-240.png").write_bytes(base64.b64decode(p.locator("#lcd").evaluate("c=>c.toDataURL().split(',')[1]")))
    p.screenshot(path=str(root/"work/routed.png"))
    click("[data-button='HOME']")
    until("document.body.dataset.edit==='0'")
    click("[data-button='SAVE']")
    until("localStorage.length>0")
    p.reload()
    click("#sound")
    until("document.querySelector('#tree').innerText.includes('Osc')")
    p.locator('[data-note="17"]').hover()
    p.mouse.down()
    until("+document.body.dataset.peak>0.0001")
    p.evaluate("window.dispatchEvent(new Event('blur'))")
    p.mouse.up()
    until("document.body.dataset.gates==='0' && +document.body.dataset.peak===0")
    knob=p.locator('[data-knob="ALGORITHM"]').bounding_box()
    x,y=knob['x']+knob['width']/2,knob['y']+knob['height']/2
    p.mouse.move(x,y)
    p.mouse.down()
    p.mouse.move(x,y-30,steps=5)
    p.mouse.up()
    until("document.querySelector('#status').innerText.includes('Algorithm 6')")
    click("#lcd")
    assert p.locator('#lcd').evaluate("el=>el.classList.contains('big')")
    click("#lcd")
    click("[data-button='EDIT']")
    until("document.body.dataset.edit==='1'")
    click("#routing")
    until("document.body.dataset.edit==='0'")
    p.set_viewport_size({"width":390,"height":844})
    p.screenshot(path=str(root/"work/mobile.png"),full_page=True)
    assert p.evaluate("document.documentElement.scrollWidth<=innerWidth")
    p.set_viewport_size({"width":1400,"height":900})
    p.goto((root/"outputs/Schema-FM1-Grid-Demo.html").as_uri())
    until("document.body.dataset.edit==='1' && snap[3]===3 && snap[1]===3")
    until("document.body.dataset.boot==='ready'")
    assert lcd()==after
    def glow():
        raw=lcd()
        def amber(x,y):
            r,g,b=raw[(240*y+x)*4:(240*y+x)*4+3]
            return r>235 and 160<g<205 and b<120
        return (sum(amber(x,y) for y in range(30,165) for x in range(5,235)),
                len({y for y in range(189,213) for x in range(153,232) if amber(x,y)}))
    p.keyboard.down('k')
    until("document.body.dataset.gates==='1'")
    p.wait_for_timeout(240)
    assert glow()[0]>10 and glow()[1]>3,glow()
    (root/'work/grid-live.png').write_bytes(base64.b64decode(p.locator('#lcd').evaluate("c=>c.toDataURL().split(',')[1]")))
    click("[data-button='FX']")
    assert glow()[0]>0 and glow()[1]==0,glow()
    click("[data-button='FX']")
    assert glow()==(0,0),glow()
    click("[data-button='FX']")
    p.wait_for_timeout(220)
    assert glow()[0]>0 and glow()[1]>3
    p.keyboard.up('k')
    p.locator("#native").click(position={"x":55,"y":66})
    until("snap[1]===0")
    click("[data-button='SEQ']")
    until("snap[1]===3")
    click("[data-button='PLAY']")
    until("snap[1]===2")
    click("[data-button='REC']")
    until("snap[1]===3")
    click("[data-button='HOME']")
    until("document.body.dataset.edit==='0'")
    p.goto((root/'outputs/Schema-FM1-Motion.html').as_uri())
    until("snap[0]===1 && snap[1]===0 && document.querySelector('#count').textContent.startsWith('8 ')")
    for _ in range(3): click("[data-button='SEQ']")
    until("snap[1]===5")
    p.wait_for_timeout(250)
    p.locator('#native').click(position={'x':115,'y':50})
    until("snap[1]===4")
    assert not errors and not remote,(errors,remote)
    print("PASS: offline, 49 controls, audio, routing, save/reload, all notes off, mobile fit")
    b.close()
