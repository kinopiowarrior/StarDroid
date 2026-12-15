"""Smoke test the standalone audit with Playwright. No network needed."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import os,sys,tempfile
assert __debug__
target=Path(sys.argv[1]).resolve()
with tempfile.TemporaryDirectory() as td,sync_playwright()as pw:
    out=Path(os.getenv('REPORT_IMAGES',td))
    browser=pw.chromium.launch(executable_path=os.getenv('CHROME_BIN'),args=['--no-sandbox'])
    for w,h in [(360,805),(1220,872),(320,712)]:
        page=browser.new_page(viewport=dict(width=w,height=h))
        errors=[]
        page.on('pageerror',lambda e:errors.append(str(e)))
        page.goto(target.as_uri())
        page.set_default_timeout(12000)
        def fits():
            assert page.evaluate('document.documentElement.scrollWidth<=innerWidth'),(w,page.evaluate('document.documentElement.scrollWidth'))
        page.screenshot(path=str(out/f'check{w}.png'))
        fits()
        assert page.inner_text('#caseCount')=='22,884' and page.inner_text('#frameCount')=='4,957,332'
        assert page.inner_text('#gaps')=='0' and page.locator('#sample option').count()==13
        assert page.inner_text('#old')=='2' and page.inner_text('#pc')=='4'
        for idx in range(13):
            page.select_option('#sample',index=idx)
            assert page.inner_text('#old')!=page.inner_text('#pc')==page.inner_text('#fresh')
            f=page.inner_text('#frame')
            page.click('#next')
            assert page.inner_text('#frame')!=f
            page.click('#back')
            assert page.inner_text('#frame')==f
            page.click('#event')
            fits()
        page.locator('#field').screenshot(path=str(out/f'spells{w}.png'))
        page.locator('#results').screenshot(path=str(out/f'counts{w}.png'))
        page.click('#inspectReplay')
        assert page.inner_text('#count')=='2 replay files'
        page.locator('#entries summary').first.click()
        fits()
        assert 'SC4J-SCR' in page.locator('#entries details p').first.inner_text()
        page.select_option('#filter','partial')
        assert page.inner_text('#count')=='10 replay files'
        page.select_option('#filter','capture')
        assert page.inner_text('#count')=='66 replay files'
        page.click('#reset')
        assert page.inner_text('#count')=='422 replay files'
        page.click('#games')
        page.select_option('#filter','old')
        assert page.inner_text('#count')=='5,808 sequences'
        page.click('#reset')
        page.fill('#query','2 91 175 2 83 0')
        assert page.locator('#entries summary').count()>=1
        page.click('#reset')
        page.click('#nextPage')
        assert page.inner_text('#page').startswith('2 /')
        page.click('#prevPage')
        assert not errors,errors
        page.close()
        print('PASS',w,'pixels',flush=True)
    browser.close()
