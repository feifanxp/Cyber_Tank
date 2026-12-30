"""Run against local Wrangler with the test-only credentials below."""
import asyncio
from aiohttp import ClientSession

async def main():
    admin = {'Authorization':'Bearer local-simulated-admin-only'}
    setup = {'Authorization':'Bearer local-simulated-setup-only'}
    async with ClientSession('http://127.0.0.1:8799') as c:
        for path in ['/', '/setup','/app.js','/style.css','/reef.png','/schemes.png']:
            assert (await c.get(path)).status == 200, path
        assert (await c.post('/api/setup',headers=setup)).status == 200
        assert (await c.get('/api/devices',headers=setup)).status == 401
        url='/api/devices/12345678abcd'
        await c.delete(url,headers=admin)
        binding=await (await c.post(url+'/issue',headers=admin)).json()
        assert binding['host']=='fishtank.jie4ma.xyz'
        async with c.ws_connect('/device/ws',headers={'Authorization':'Bearer '+binding['token']}) as ws:
            initial=await ws.receive_json(timeout=3)
            assert initial['revision']==1 and initial['themes']==31 and initial['background']=='' and initial['presets']=='-----'
            config={'themes':31,'inputs':0,'revision':1,'presets':'32103'}
            for invalid in ('40000','03000','00300','00030','00004','12',None,12345):
                assert (await c.put(url,headers=admin,json=dict(config,presets=invalid))).status==400
            response=await c.put(url,headers=admin,json=config)
            assert response.status==200, await response.text()
            update=await ws.receive_json(timeout=3)
            assert update['revision']==2 and update['presets']==config.pop('presets')
            await ws.send_json({'type':'ack','revision':2})
            await asyncio.sleep(.15)
            rows=await (await c.get('/api/devices',headers=admin)).json()
            row=next(x for x in rows if x['id']=='12345678abcd')
            assert row['presetSupport']==0 and row['presets']=='32103' and row['online'] and row['applied']==2 and row['generation']==binding['ticket']
            bitmap='0123456789abcdef'*400
            config.update(themes=16,revision=2,background=bitmap[:-1])
            assert (await c.put(url,headers=admin,json=config)).status==400
            for revision,background in [(2,bitmap),(3,None),(4,'')]:
                config['revision']=revision
                if background is None:
                    del config['background']  # legacy clients preserve the bitmap
                else:
                    config['background']=background
                assert (await c.put(url,headers=admin,json=config)).status==200
                msg=await ws.receive_json(timeout=3)
                assert msg['themes']==16 and msg['presets']=='32103' and msg['background']==('' if revision==4 else bitmap)
                await ws.send_json({'type':'ack','revision':revision+1,'presetSupport':True})
            await asyncio.sleep(.15)
            rows=await (await c.get('/api/devices',headers=admin)).json()
            assert next(x for x in rows if x['id']=='12345678abcd')['presetSupport']==1
            assert (await c.delete(url,headers=admin)).status==200
    print('OK: pages, permissions, binding, WebSocket config + ACK, revoke')

asyncio.run(main())
