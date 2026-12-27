"""Compare offline builds at fixed resolution with Playwright and Chrome.

Usage: python3 tools/benchmark_match.py old.html dist/index.html
"""
from pathlib import Path
from statistics import median
import sys
from playwright.sync_api import sync_playwright

def measure(browser, path):
    page = browser.new_page(viewport={'width':1080,'height':820},device_scale_factor=1)
    page.add_init_script('window.requestAnimationFrame=()=>0')
    page.goto(path.resolve().as_uri())
    page.wait_for_function("typeof renderer==='object' && !!renderer", polling=100)
    samples = page.evaluate("""() => {
      selectMenu('match');
      const c=$('field'),gl=c.getContext('webgl2'),pixel=new Uint8Array(4);
      c.style.cssText='width:640px;height:384px;max-width:none';
      $('quality').value='auto';
      function frame(mode) {
        $('camera').value=mode;
        const start=performance.now();
        draw(1/60);
        // A synchronous pixel read measures completion, not just command submission.
        gl.readPixels(0,0,1,1,gl.RGBA,gl.UNSIGNED_BYTE,pixel);
        const time=performance.now()-start;
        let vertices=api.game_actors_count();
        for(let i=0;i<api.game_match_skin_count();i++)
          vertices+=new Uint32Array(api.memory.buffer,api.game_match_skin_batch(i),4)[1];
        if(gl.getError()||c.dataset.glError!=='0'||c.width!==640||c.height!==384)
          throw Error('Invalid frame');
        return [time,vertices];
      }
      for(const m of [3,5,6])frame(m);
      for(let i=0;i<120;i++)api.game_advance(1/120,0,0,0);
      frame(3);
      return Array.from({length:24},()=>{
        for(let i=0;i<4;i++)api.game_advance(1/120,1,0,0);
        return frame(3);
      });
    }""")
    page.close()
    times, vertices = zip(*samples)
    print(f'{path} | median {median(times):.2f} ms | max {max(times):.2f} ms | '
          f'moving vertices {min(vertices)}–{max(vertices)}', flush=True)

if __name__ == '__main__':
    with sync_playwright() as pw:
        browser = pw.chromium.launch(channel='chrome', headless=True,
            args=['--enable-unsafe-swiftshader','--use-angle=swiftshader'])
        for name in sys.argv[1:] or ['dist/index.html']:
            measure(browser, Path(name))
        browser.close()
