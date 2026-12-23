import asyncio,sys
from playwright.async_api import async_playwright
async def main():
    async with async_playwright() as p:
        b=await p.chromium.launch(args=['--autoplay-policy=no-user-gesture-required']); g=await b.new_page(viewport={'width':1400,'height':860}); errs=[]
        g.on('pageerror',lambda e:errs.append(str(e))); g.on('console',lambda m:errs.append(m.text) if m.type=='error' else None)
        await g.goto('file:///home/claude/md/docs/play.html'); await g.wait_for_function('window.READY||document.getElementById("m").textContent',timeout=30000); print(await g.evaluate('document.getElementById("m").textContent'))
        for i,x in enumerate([700,700,700]): 
            pass
        await g.evaluate('U.ui_load(U.ui_find(0))'); await g.mouse.move(700,820)
        for k in 'adg': await g.keyboard.down(k)
        await g.wait_for_timeout(1200)
        async def click(x,y,b='left'):
            await g.mouse.move(x,y); await g.mouse.down(button=b); await g.mouse.up(button=b); await g.wait_for_timeout(60)
        for i,n in enumerate(['ops','shape','matrix','steps','fx','sounds']):
            await g.evaluate(f'U.ui_page({i})')
            if n=='steps':
                await g.evaluate('U.ui_load(U.ui_find(1))'); await g.wait_for_timeout(500)
            await g.wait_for_timeout(700)
            if n=='fx':
                for m,x in (('fx_motion',120),('fx_eq',490),('fx_dyn',625),('fx_space',1120)):
                    await click(x,81); await g.mouse.move(700,850); await g.wait_for_timeout(700); await g.screenshot(path=f'/tmp/s_{m}.png')
            else: await g.mouse.move(700,850); await g.screenshot(path=f'/tmp/s_{n}.png')
        await g.evaluate('U.ui_page(0)'); await click(1150,339); await g.mouse.move(700,850); await g.wait_for_timeout(500); await g.screenshot(path='/tmp/s_keys.png'); await click(1068,339)
        await click(950,84); await g.mouse.move(700,850); await g.wait_for_timeout(600); await g.screenshot(path='/tmp/s_algos.png'); 
        async def shot(n): await g.wait_for_timeout(350); await g.screenshot(path=f'/tmp/s_{n}.png')
        for _ in range(12): await g.mouse.move(700,300); await g.mouse.wheel(0,-100)
        await shot('algos'); await click(160+20+130*3,175,'right'); await g.mouse.move(600,205); await shot('algomenu'); await click(600,196); await g.mouse.move(700,850); await shot('algoedit')
        await click(945,84); await click(290+130*4+20,85); await g.mouse.move(700,850); await shot('yours'); await click(480,20)
        await click(1310,84); await g.wait_for_timeout(100)
        await g.evaluate('U.ui_page(0)'); await click(1192,89); await click(1325,32); await g.wait_for_timeout(200); await click(700,460); await g.wait_for_timeout(300); await g.mouse.move(700,850); await g.screenshot(path='/tmp/s_tune.png'); await g.keyboard.press('Escape'); await click(20,400)
        await g.set_input_files('#f',['/tmp/ref/tx2.syx']); await g.wait_for_timeout(2500); await g.screenshot(path='/tmp/s_import.png'); await click(530,470); await g.wait_for_timeout(200); await g.evaluate('U.ui_page(0)'); await g.mouse.move(700,850); await g.wait_for_timeout(500); await g.screenshot(path='/tmp/s_dxsound.png')
        await g.evaluate('U.ui_page(0)')
        await click(326,30,'right'); await g.wait_for_timeout(300); await g.screenshot(path='/tmp/s_play.png'); await click(700,850)
        print('errors',errs); await b.close()
asyncio.run(main())
