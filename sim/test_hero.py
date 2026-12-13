"""Check the landing panel demo, manual audio takeover, and reduced-motion mode."""
import os
from pathlib import Path
from playwright.sync_api import sync_playwright

url = os.getenv("LANDING_URL", Path("outputs/index.html").resolve().as_uri())
with sync_playwright() as pw:
    browser = pw.chromium.launch(executable_path=os.getenv("BROWSER_EXE"))
    for width, motion in [(1440, "no-preference"), (390, "reduce")]:
        page = browser.new_page(viewport={"width": width, "height": 900}, reduced_motion=motion)
        page.goto(url)
        page.wait_for_selector(".hero-instrument.loaded")
        panel = page.frame_locator(".hero-instrument iframe")
        frame = panel.locator("body").element_handle().owner_frame()
        page.locator(".hero-instrument").scroll_into_view_if_needed()
        assert page.evaluate("document.documentElement.scrollWidth===innerWidth")
        # The header builds the SVG while hidden. All key lights must still
        # be inside their own keycaps when the iframe becomes visible.
        assert frame.evaluate("""() => {
          const keys = [...document.querySelectorAll('[data-note]')];
          return keys.length === 27 && keys.every(key => {
            const face = key.querySelector('.keyface').getBBox();
            const led = key.querySelector('.key-led').getBBox();
            return led.height > 0 && led.y > face.y && led.y+led.height < face.y+face.height
              && Math.abs(led.x+led.width/2-face.x-face.width/2) < .1;
          });
        }""")
        if motion == "reduce":
            assert frame.evaluate("paused && demoFrame===0")
            panel.get_by_role("button", name="Play demo", exact=True).click()
        for tick, count, edit, notes in [(25,2,0,3),(94,3,1,0),(143,4,1,0),(194,4,0,3)]:
            frame.wait_for_function(f"demoFrame>={tick}")
            assert frame.evaluate("[snap[0],snap[7],Array.from({length:16},(_,i)=>snap[18+22*i]).filter(Boolean).length]")==[edit,notes,count]
        key = panel.locator('[data-note="15"] rect').first
        key.click(delay=80)
        frame.wait_for_function("live")
        key.hover()
        page.mouse.down()
        frame.wait_for_function("snap[7]>0 && +document.body.dataset.peak>0")
        page.mouse.up()
        frame.wait_for_function("snap[7]===0")
        assert frame.evaluate("Array.from({length:16},(_,i)=>snap[18+22*i]).filter(Boolean).length")==4
        page.close()
    browser.close()
print("PASS desktop and mobile stack edits, reduced motion, playable patch and note release")
