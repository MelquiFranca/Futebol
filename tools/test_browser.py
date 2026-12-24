"""Optional browser smoke test: pip install playwright; playwright install chromium."""
from pathlib import Path
from playwright.sync_api import sync_playwright
import argparse, os, re, time
parser=argparse.ArgumentParser()
parser.add_argument('--device', choices=('desktop','mobile','all'), default='all')
parser.add_argument('--full-mobile', action='store_true', help='Run the original exhaustive mobile suite')
args=parser.parse_args()
devices={'desktop':(False,), 'mobile':(True,), 'all':(False,True)}[args.device]
html=(Path(__file__).resolve().parents[1]/'dist/index.html').read_text(encoding='utf-8')
def limit_rendering(page):
    # CI-only wrapper: keep simulation and telemetry on every animation
    # frame, but limit software rasterization during functional checks.
    page.evaluate("""() => {
        const original=renderer.draw.bind(renderer);
        let last=-Infinity, previous='', elapsed=0;
        window.ciRenderErrors=[];
        renderer.draw=(...args)=>{
            const now=performance.now();
            elapsed+=args[6]||0;
            const signature=JSON.stringify([args[2],args[3],args[4],args[5],args[7],args[8]]);
            if(now-last<100 && signature===previous)return;
            args[6]=elapsed;elapsed=0;last=now;previous=signature;
            original(...args);
            const field=document.querySelector('#field');
            field.dataset.ciFrames=String(+(field.dataset.ciFrames||0)+1);
            if(field.dataset.glError!=='0')window.ciRenderErrors.push(field.dataset.glError);
        };
    }""")

def wait_for_pitch(page, errors):
    try:
        page.wait_for_function("document.querySelector('#field').dataset.renderer === 'WebGL2' && document.querySelector('#field').dataset.characterLab === 'false' && +document.querySelector('#field').dataset.vertices > 1000 && +document.querySelector('#field').dataset.matchSkinBatches > 0 && +document.querySelector('#field').dataset.matchResidentMeshes > 0")
    except Exception:
        print("Pitch initialization diagnostics:", page.evaluate("""() => ({field: {...document.querySelector('#field').dataset}, status: document.querySelector('#status').textContent, menu: document.querySelector('#mainMenu').hidden, characterLab, animationLab, menuOpen})"""), "page errors:", errors, flush=True)
        raise

with sync_playwright() as p:
    browser=p.chromium.launch(executable_path=os.environ.get('CHROMIUM') or None,args=['--no-sandbox','--enable-webgl','--use-angle=swiftshader','--enable-unsafe-swiftshader'])
    for mobile in devices:
        started=time.monotonic()
        print(f"Starting {'mobile' if mobile else 'desktop'} browser suite",flush=True)
        context=browser.new_context(**(p.devices['iPhone 13'] if mobile else {'viewport':{'width':1200,'height':850}}))
        page=context.new_page(); errors=[];page.on('pageerror',lambda e: errors.append(str(e)))
        # Same-origin navigation enables localStorage verification without external network.
        page.route('https://futebol.test/**',lambda route: route.fulfill(status=200,content_type='text/html; charset=utf-8',body=html))
        page.goto('https://futebol.test/');page.wait_for_function("!document.querySelector('#menuLab').disabled")
        assert page.locator('#mainMenu').is_visible()
        assert not page.locator('#gamePanel').is_visible()
        page.locator('#prefQuality').select_option('low')
        if mobile and not args.full_mobile:
            page.locator('#menuCharacter').click()
            page.wait_for_function("document.querySelector('#field').dataset.characterLab==='true'")
            assert page.locator('#field').get_attribute('data-gl-error')=='0'
            page.locator('#labExit').click()
            page.locator('#menuLab').click()
            wait_for_pitch(page,errors)
            assert page.locator('#field').get_attribute('data-gl-error')=='0'
            page.locator('#quality').select_option('low')
            page.wait_for_function("document.querySelector('#field').dataset.quality === 'low'")
            limit_rendering(page)
            functional_started=time.monotonic()
            page.locator('#practiceMode').click()
            page.wait_for_function("document.querySelector('#practiceState').dataset.state === '1'")
            page.locator('#focusToggle').click()
            page.locator('#joystick').scroll_into_view_if_needed()
            stick=page.locator('#joystick').bounding_box()
            action=page.locator('#practicePass').bounding_box()
            points=[{'x':stick['x']+stick['width']*.85,'y':stick['y']+stick['height']*.5,'id':1}]
            second={'x':action['x']+action['width']*.5,'y':action['y']+action['height']*.5,'id':2}
            assert 0 <= second['y'] < page.evaluate('innerHeight')
            cdp=context.new_cdp_session(page)
            cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':points})
            page.wait_for_function("+document.querySelector('#playerDetail').dataset.speed > 1")
            cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':points+[second]})
            page.wait_for_function("document.querySelector('#practiceStats').dataset.passes === '1'")
            assert page.evaluate('joy.id !== null')
            cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]})
            page.wait_for_function("joy.id === null")
            page.locator('#focusToggle').click()
            assert page.evaluate('document.documentElement.scrollWidth <= innerWidth')
            assert page.locator('#field').get_attribute('data-gl-error')=='0'
            screenshots=Path('artifacts/varzea');screenshots.mkdir(parents=True,exist_ok=True)
            before=page.locator('#field').get_attribute('data-ci-frames') or '0'
            page.wait_for_function("previous => +document.querySelector('#field').dataset.ciFrames > +previous",arg=before)
            page.locator('#field').screenshot(path=str(screenshots/'mobile.png'))
            assert not page.evaluate('window.ciRenderErrors'), 'WebGL errors during mobile functional checks'
            print(f"Mobile functional checks elapsed: {time.monotonic()-functional_started:.1f}s",flush=True)
            assert not errors,errors
            print(f"Mobile smoke PASS: WASM, WebGL2, Character Lab, touch movement and simultaneous pass; elapsed {time.monotonic()-started:.1f}s",flush=True)
            context.close()
            continue
        page.locator('#prefDuration').select_option('60')
        page.reload();page.wait_for_function("!document.querySelector('#menuLab').disabled")
        assert page.locator('#prefQuality').input_value()=='low'
        assert page.locator('#prefDuration').input_value()=='60'
        page.locator('#restorePrefs').click()
        assert page.locator('#prefQuality').input_value()=='auto'
        page.locator('#menuCharacter').click()
        page.wait_for_function("document.querySelector('#field').dataset.characterLab==='true'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        ticks=page.locator('#ticks').inner_text();page.wait_for_timeout(150)
        assert page.locator('#ticks').inner_text()==ticks
        page.locator('#labSide').click()
        page.locator('#labExit').click()
        page.locator('#menuLab').click()
        page.wait_for_function("document.querySelector('#status').textContent.includes('ativo')")
        page.locator('#openMenu').click()
        assert page.locator('#mainMenu').is_visible()
        ticks=page.locator('#ticks').inner_text();page.wait_for_timeout(150)
        assert page.locator('#ticks').inner_text()==ticks
        page.locator('#menuContinue').click()
        assert page.locator('#gamePanel').is_visible()
        wait_for_pitch(page,errors)
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#camera').select_option('1');page.locator('#zoom').fill('1.2');page.wait_for_function("document.querySelector('#field').dataset.camera === '1'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#camera').select_option('2');page.wait_for_function("document.querySelector('#field').dataset.camera === '2'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#camera').select_option('4')
        page.locator('#zoom').fill('1')
        page.wait_for_function("+document.querySelector('#field').dataset.environmentVertices > 30000 && document.querySelector('#field').dataset.camera === '4'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        assert page.locator('#field').get_attribute('data-material-layers')=='14'
        assert page.locator('#field').get_attribute('data-material-size')=='128'
        vertices=page.locator('#field').get_attribute('data-environment-vertices')
        page.wait_for_timeout(150)
        assert page.locator('#field').get_attribute('data-environment-vertices')==vertices
        screenshots=Path('artifacts/varzea');screenshots.mkdir(parents=True,exist_ok=True)
        page.locator('#field').screenshot(path=str(screenshots/('mobile.png' if mobile else 'desktop.png')))
        page.locator('#materialToggle').click()
        page.wait_for_function("document.querySelector('#field').dataset.textured === 'false'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#field').screenshot(path=str(screenshots/('mobile-flat.png' if mobile else 'desktop-flat.png')))
        page.locator('#materialToggle').click()
        page.wait_for_function("document.querySelector('#field').dataset.textured === 'true'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#surfaceKind').select_option('1')
        page.wait_for_function("document.querySelector('#field').dataset.surface === '1'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#surfaceKind').select_option('0')
        page.wait_for_function("document.querySelector('#field').dataset.surface === '0'")
        page.locator('#camera').select_option('3')
        page.wait_for_function("document.querySelector('#field').dataset.camera === '3'")
        page.locator('#field').screenshot(path=str(screenshots/('mobile-gameplay.png' if mobile else 'desktop-gameplay.png')))
        page.locator('#quality').select_option('high')
        page.wait_for_function("document.querySelector('#field').dataset.quality === 'high'")
        assert page.locator('#field').get_attribute('data-postprocess') in ('hdr-bloom','direct')
        assert page.locator('#field').get_attribute('data-volumetric') in ('raymarch','off')
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#quality').select_option('low')
        page.wait_for_function("document.querySelector('#field').dataset.quality === 'low'")
        assert float(page.locator('#field').get_attribute('data-pixel-ratio')) <= .81
        page.locator('#focusToggle').click()
        assert page.locator('main').evaluate("e => e.classList.contains('focus-mode')")
        page.locator('#focusToggle').click()
        # Visual checks above retain their original quality and screenshots.
        print(f"Visual checks elapsed: {time.monotonic()-started:.1f}s",flush=True)
        page.locator('#quality').select_option('auto')
        page.wait_for_function("document.querySelector('#field').dataset.quality === 'auto'")
        if not mobile:
            page.locator('#quality').select_option('low')
            page.wait_for_function("document.querySelector('#field').dataset.quality === 'low'")
            limit_rendering(page)
        functional_started=time.monotonic()
        page.locator('#camera').select_option('0');page.locator('#tests').click();page.wait_for_function("document.querySelector('#results').dataset.passed !== undefined")
        assert page.locator('#results').get_attribute('data-passed')=='true', page.locator('#results').inner_text()
        assert '12/12' in page.locator('#results').inner_text()
        page.locator('#balltests').click();page.wait_for_function("document.querySelector('#ballResults').dataset.passed !== undefined")
        assert page.locator('#ballResults').get_attribute('data-passed')=='true', page.locator('#ballResults').inner_text()
        assert '12/12' in page.locator('#ballResults').inner_text()
        page.locator('#playertests').click();page.wait_for_function("document.querySelector('#playerResults').dataset.passed !== undefined")
        assert page.locator('#playerResults').get_attribute('data-passed')=='true', page.locator('#playerResults').inner_text()
        assert '12/12' in page.locator('#playerResults').inner_text()
        before=page.locator('#field').get_attribute('data-ci-frames')
        page.locator('#playerDebug').check()
        if before is not None: page.wait_for_function("previous => +document.querySelector('#field').dataset.ciFrames > +previous",arg=before)
        else: page.wait_for_timeout(100)
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#playerDebug').uncheck()
        page.locator('#gameplaytests').click()
        page.wait_for_function("document.querySelector('#gameplayResults').dataset.passed !== undefined")
        assert page.locator('#gameplayResults').get_attribute('data-passed')=='true', page.locator('#gameplayResults').inner_text()
        assert '6/6' in page.locator('#gameplayResults').inner_text()
        page.locator('#footballtests').click();page.wait_for_function("document.querySelector('#footballResults').dataset.passed !== undefined")
        assert page.locator('#footballResults').get_attribute('data-passed')=='true', page.locator('#footballResults').inner_text()
        assert '12/12' in page.locator('#footballResults').inner_text()
        page.locator('#matchtests').click();page.wait_for_function("document.querySelector('#matchResults').dataset.passed !== undefined")
        assert page.locator('#matchResults').get_attribute('data-passed')=='true', page.locator('#matchResults').inner_text()
        assert '12/12' in page.locator('#matchResults').inner_text()
        page.locator('#matchMode').click()
        page.locator('#matchDuration').select_option('30')
        page.locator('#matchBegin').click()
        page.wait_for_function("document.querySelector('#matchPhase').dataset.phase === '2'")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#teamtests').click();page.wait_for_function("document.querySelector('#teamResults').dataset.passed !== undefined")
        assert page.locator('#teamResults').get_attribute('data-passed')=='true', page.locator('#teamResults').inner_text()
        assert '12/12' in page.locator('#teamResults').inner_text()
        page.locator('#teamMode').click()
        page.wait_for_function("document.querySelector('#duelStats').dataset.active !== undefined")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#autoSelect').uncheck()
        page.locator('#teamSwitch').click()
        page.locator('#autoSelect').check()
        page.locator('#dueltests').click();page.wait_for_function("document.querySelector('#duelResults').dataset.passed !== undefined")
        assert page.locator('#duelResults').get_attribute('data-passed')=='true', page.locator('#duelResults').inner_text()
        assert '10/10' in page.locator('#duelResults').inner_text()
        page.locator('#duelMode').click()
        page.wait_for_function("+document.querySelector('#duelInfo').dataset.x < 4")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#practiceRestart').click()
        page.locator('#tackleButton').click()
        page.wait_for_function("+document.querySelector('#duelStats').dataset.attempts >= 1")
        page.locator('#practiceMode').click()
        page.wait_for_function("document.querySelector('#practiceState').dataset.state === '1'")
        if mobile: page.locator('#practicePass').tap()
        else: page.locator('#practicePass').click()
        page.wait_for_function("document.querySelector('#practiceStats').dataset.passes === '1'")
        page.locator('#practiceRestart').click()
        page.wait_for_function("document.querySelector('#practiceState').dataset.state === '1'")
        page.keyboard.down('KeyK')
        page.wait_for_function("+document.querySelector('#chargeMeter').value > .1")
        page.keyboard.up('KeyK')
        page.wait_for_function("document.querySelector('#practiceStats').dataset.shots === '1'")
        # Regression: one finger keeps the analog engaged while a second finger
        # presses a pass/lob. Test pointerdown before lifting either finger.
        for action_id in ('practicePass','practiceLob'):
            page.locator('#reset').click()
            page.wait_for_function("document.querySelector('#practiceState').dataset.state === '1'")
            if mobile:
                page.locator('#focusToggle').click()
                page.locator('#joystick').scroll_into_view_if_needed()
                stick=page.locator('#joystick').bounding_box()
                action=page.locator('#'+action_id).bounding_box()
                points=[{'x':stick['x']+stick['width']*.85,'y':stick['y']+stick['height']*.5,'id':1}]
                second={'x':action['x']+action['width']*.5,'y':action['y']+action['height']*.5,'id':2}
                assert 0 <= second['y'] < page.evaluate('innerHeight'), 'action must be visible with joystick'
                multi=context.new_cdp_session(page)
                multi.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':points})
                page.wait_for_function("+document.querySelector('#playerDetail').dataset.speed > 1")
                multi.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':points+[second]})
                page.wait_for_function("document.querySelector('#practiceStats').dataset.passes === '1'")
                assert page.evaluate('joy.id !== null'), 'joystick released by second finger'
                assert float(page.locator('#playerDetail').get_attribute('data-speed'))>1
                multi.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]})
                page.wait_for_function("joy.id === null")
                page.locator('#focusToggle').click()
            else:
                page.keyboard.down('KeyD')
                page.wait_for_function("+document.querySelector('#playerDetail').dataset.speed > 1")
                page.keyboard.press('KeyJ' if action_id=='practicePass' else 'KeyL')
                page.wait_for_function("document.querySelector('#practiceStats').dataset.passes === '1'")
                assert page.evaluate("keys.has('KeyD')")
                page.keyboard.up('KeyD')
        page.locator('#lob').click()
        assert page.locator('#labMode').get_attribute('aria-pressed')=='true'
        page.wait_for_function("+document.querySelector('#ballDetail').dataset.height > 0.15")
        assert page.locator('#field').get_attribute('data-gl-error')=='0'
        page.locator('#reset').click()
        if mobile:
            # Real Chromium touch events through CDP, emulating a phone.
            cdp=context.new_cdp_session(page);button=page.locator('[data-dir=right]');button.scroll_into_view_if_needed();r=button.bounding_box();x=r['x']+r['width']/2;y=r['y']+r['height']/2
            cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':[{'x':x,'y':y}]});page.wait_for_function("parseFloat(document.querySelector('#detail').textContent.split('X: ')[1]) > 0.4", timeout=10000);cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]})
        else:
            page.keyboard.down('KeyD');page.wait_for_function("parseFloat(document.querySelector('#detail').textContent.split('X: ')[1]) > 0.4", timeout=10000);page.keyboard.up('KeyD')
        pos=float(re.search(r'X: ([\d.-]+)',page.locator('#detail').inner_text())[1]);assert pos>0.3, pos
        page.wait_for_function("+document.querySelector('#playerDetail').dataset.speed < 0.01", timeout=10000)
        if mobile:
            page.locator('#reset').click()
            stick=page.locator('#joystick');stick.scroll_into_view_if_needed();r=stick.bounding_box()
            x=r['x']+r['width']*.85;y=r['y']+r['height']*.5
            cdp.send('Input.dispatchTouchEvent',{'type':'touchStart','touchPoints':[{'x':x,'y':y}]})
            page.wait_for_function("parseFloat(document.querySelector('#detail').textContent.split('X: ')[1]) > 0.4",timeout=10000)
            cdp.send('Input.dispatchTouchEvent',{'type':'touchEnd','touchPoints':[]})
        page.locator('#pause').click();ticks=page.locator('#ticks').inner_text();page.wait_for_timeout(200);assert page.locator('#ticks').inner_text()==ticks
        assert page.evaluate('document.documentElement.scrollWidth <= innerWidth'), 'horizontal overflow'
        assert not errors,errors
        if not mobile: assert not page.evaluate('window.ciRenderErrors'), 'WebGL errors during functional checks'
        print(f"Functional checks elapsed: {time.monotonic()-functional_started:.1f}s",flush=True)
        print(('Mobile touch' if mobile else 'Desktop keyboard')+': PASS; WASM foundation 12/12, ball 12/12, player 12/12, football 12/12, duel 10/10, team 12/12, match 12/12; live pass, charged shot, lob and analog; pause; no JS errors; no horizontal overflow')
        print(f"Browser suite elapsed: {time.monotonic()-started:.1f}s",flush=True)
        context.close()
    browser.close()
