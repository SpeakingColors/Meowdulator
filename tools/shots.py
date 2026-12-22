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
                for m,x in (('fx_motion',100),('fx_eq',220),('fx_dyn',340),('fx_space',720)):
                    await click(x,81); await g.mouse.move(700,850); await g.wait_for_timeout(700); await g.screenshot(path=f'/tmp/s_{m}.png')
            else: await g.mouse.move(700,850); await g.screenshot(path=f'/tmp/s_{n}.png')
        print('errors',errs); await b.close()
asyncio.run(main())
