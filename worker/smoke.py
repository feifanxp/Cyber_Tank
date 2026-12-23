"""Run against local Wrangler with the test-only credentials below."""
import asyncio
from aiohttp import ClientSession

async def main():
    admin = {'Authorization':'Bearer local-simulated-admin-only'}
    setup = {'Authorization':'Bearer local-simulated-setup-only'}
    async with ClientSession('http://127.0.0.1:8799') as c:
        for path in ['/', '/setup','/app.js','/style.css','/reef.png']:
            assert (await c.get(path)).status == 200, path
        assert (await c.post('/api/setup',headers=setup)).status == 200
        assert (await c.get('/api/devices',headers=setup)).status == 401
        url='/api/devices/12345678abcd'
        await c.delete(url,headers=admin)
        binding=await (await c.post(url+'/issue',headers=admin)).json()
        assert binding['host']=='fishtank.jie4ma.xyz'
        async with c.ws_connect('/device/ws',headers={'Authorization':'Bearer '+binding['token']}) as ws:
            assert (await ws.receive_json(timeout=3))['revision']==1
            config={'themes':3,'inputs':0,'revision':1}
            response=await c.put(url,headers=admin,json=config)
            assert response.status==200, await response.text()
            assert (await ws.receive_json(timeout=3))['revision']==2
            await ws.send_json({'type':'ack','revision':2})
            await asyncio.sleep(.15)
            rows=await (await c.get('/api/devices',headers=admin)).json()
            row=next(x for x in rows if x['id']=='12345678abcd')
            assert row['online'] and row['applied']==2 and row['generation']==binding['ticket']
            assert (await c.delete(url,headers=admin)).status==200
    print('OK: pages, permissions, binding, WebSocket config + ACK, revoke')

asyncio.run(main())
