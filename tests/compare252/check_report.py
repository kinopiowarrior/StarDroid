"""Exercise the report offline in Chromium, including real audio playback."""
from playwright.sync_api import sync_playwright
from pathlib import Path
import sys,os,tempfile
assert __debug__
with tempfile.TemporaryDirectory() as td,sync_playwright()as pw:
    out=Path(os.getenv('REPORT_IMAGES',td))
    browser=pw.chromium.launch(executable_path=os.getenv('CHROME_BIN'),args=['--no-sandbox'])
    for w,h in [(360,805),(1220,872),(320,712)]:
        page=browser.new_page(viewport=dict(width=w,height=h),offline=True)
        errors=[]
        page.on('pageerror',lambda e:errors.append(str(e)))
        page.set_default_timeout(6500)
        page.goto(Path(sys.argv[1]).resolve().as_uri())
        def fits():
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'),(w,page.evaluate('document.documentElement.scrollWidth'))
        fits()
        assert page.locator(".hero p").bounding_box()["width"]>min(250,w-40)
        page.screenshot(path=str(out/f'check{w}.png'))
        assert page.locator('#plot rect').count()==30 and page.locator('#cohorts tr').count()==4
        for button,label in [('before','silent'),('after','180 ms')]:
            page.click('#'+button)
            assert label in page.inner_text('#state')
            page.wait_for_function("Math.abs(document.querySelector('audio').duration-.6)<.0001")
            page.click('#listen')
            page.wait_for_function("document.querySelector('audio').ended")
            page.wait_for_function("document.querySelector('#seconds').textContent==='600 / 600 ms'")
        for detail in page.locator('details summary').all():detail.click()
        fits()
        for group,count in [('duel',360),('spells',600),('boarding',432),('depletion',126)]:
            page.select_option('#group',group)
            page.click('#next')
            assert page.inner_text('#caseNum')==f'Case 2 of {count}'
            page.click('#prev')
            assert page.is_disabled('#prev')
            page.press('#scrub','End')
            assert page.is_disabled('#next') and page.inner_text('#caseNum')==f'Case {count} of {count}'
            assert page.inner_text('#native').split()[1]==page.inner_text('#reference').split()[1]
            fits()
        page.evaluate("""() => {
          for (const [k,list] of Object.entries(data.cases)){
            group.value=k;group.onchange();
            for(let j=1;j<=list.length;j++){
              range.value=j;show();
              if(get('caseText').innerText.includes('undefined')||get('native').innerText.slice(-12)!==get('reference').innerText.slice(-12))
                throw Error('Broken case '+k+' '+j)
            }
          }
        }""")
        assert not errors,errors
        page.screenshot(path=str(out/f'expanded{w}.png'),full_page=True)
        print('PASS',w,'px, 2 audio tracks, layout, details and all scenario labels')
        page.close()
    browser.close()
