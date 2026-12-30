# /// script
# requires-python = ">=3.11"
# dependencies = ["aiohttp==3.14.5"]
# ///
import asyncio
import hashlib
import json
import os
from pathlib import Path
import re
import secrets
import sqlite3
import time
from urllib.parse import urlsplit

from aiohttp import web, WSMsgType

ROOT = Path(__file__).parent


def digest(value):
    return hashlib.sha256(value.encode()).hexdigest()


def create_app(admin, endpoint, database, setup_password=None):
    setup_password = setup_password or admin
    if len(setup_password) < 12 or not setup_password.isascii() or not setup_password.isprintable():
        raise ValueError('配网密码至少需要 12 个可打印 ASCII 字符')
    url = urlsplit(endpoint)
    if len(admin) < 24 or not admin.isascii():
        raise ValueError('需要强管理员密钥')
    if endpoint and (url.scheme != 'wss' or not url.hostname
            or not re.fullmatch('[a-z0-9.-]{1,253}', url.hostname) or url.port == 0
            or url.username is not None or url.path != '/device/ws' or url.query or url.fragment):
        raise ValueError('需要强管理员密钥和 wss://域名[:端口]/device/ws')
    db = sqlite3.connect(database)
    db.row_factory = sqlite3.Row
    db.execute('''CREATE TABLE IF NOT EXISTS devices(
        id TEXT PRIMARY KEY, token TEXT UNIQUE, pending TEXT UNIQUE, expires INTEGER,
        generation TEXT, ticket TEXT, themes INTEGER DEFAULT 31, inputs INTEGER DEFAULT 255,
        revision INTEGER DEFAULT 1, applied INTEGER DEFAULT 0, seen INTEGER)''')
    columns = {row['name'] for row in db.execute('PRAGMA table_info(devices)')}
    if 'presetSupport' not in columns:
        db.execute('ALTER TABLE devices ADD COLUMN presetSupport INTEGER')
    if 'background' not in columns:
        db.execute("ALTER TABLE devices ADD COLUMN background TEXT NOT NULL DEFAULT ''")
    if 'presets' not in columns:
        db.execute("ALTER TABLE devices ADD COLUMN presets TEXT NOT NULL DEFAULT '-----'")
    sockets = {}

    @web.middleware
    async def protect(request, handler):
        if request.path.startswith('/api/'):
            required = setup_password if request.path == '/api/setup' else admin
            if not secrets.compare_digest(request.headers.get('Authorization', '').encode(),
                                          f'Bearer {required}'.encode()):
                raise web.HTTPUnauthorized()
        response = await handler(request)
        response.headers['Cache-Control'] = 'no-store'
        response.headers['Content-Security-Policy'] = "default-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'"
        return response

    app = web.Application(middlewares=[protect], client_max_size=8192)

    async def page(request):
        return web.FileResponse(ROOT / {'/': 'index.html', '/setup': 'setup.html', '/setup.html': 'setup.html', '/index.html': 'index.html', '/reef.png': 'reef.png', '/schemes.png': 'schemes.png',
                                        '/app.js': 'app.js', '/style.css': 'style.css'}[request.path])

    def device(request):
        key = request.match_info['id']
        if not re.fullmatch('[0-9a-f]{12}', key):
            raise web.HTTPBadRequest()
        return key

    async def devices(request):
        rows = db.execute('SELECT id,generation,themes,inputs,background,presets,presetSupport,revision,applied,seen FROM devices WHERE token IS NOT NULL ORDER BY id')
        return web.json_response([dict(row, online=row['id'] in sockets) for row in rows])

    async def unlock(request):
        return web.json_response({'remote': bool(endpoint)})

    async def issue(request):
        if not endpoint:
            raise web.HTTPServiceUnavailable()
        key = device(request)
        token, ticket = secrets.token_hex(32), secrets.token_hex(12)
        with db:
            db.execute('DELETE FROM devices WHERE token IS NULL AND expires<?', (time.time(),))
            db.execute('''INSERT INTO devices(id,pending,expires,ticket,themes) VALUES(?,?,?,?,31)
                ON CONFLICT(id) DO UPDATE SET pending=excluded.pending,expires=excluded.expires,ticket=excluded.ticket''',
                       (key, digest(token), int(time.time())+600, ticket))
        return web.json_response(dict(host=url.hostname, port=url.port or 443, token=token, ticket=ticket))

    async def push(key, ws):
        row = db.execute('SELECT revision,themes,inputs,background,presets FROM devices WHERE id=?', (key,)).fetchone()
        if row and sockets.get(key) is ws:
            try:
                await ws.send_json(dict(row, type='config'))
            except ConnectionError:
                await ws.close()

    async def configure(request):
        key = device(request)
        try:
            data = await request.json()
        except (ValueError, web.HTTPBadRequest):
            raise web.HTTPBadRequest()
        if not isinstance(data, dict) or any(type(data.get(k)) is not int for k in ('themes','inputs','revision')):
            raise web.HTTPBadRequest()
        presets = data.get('presets')
        if 'presets' in data and (not isinstance(presets,str) or not re.fullmatch(r'[0-3-][0-2-]{3}[0-3-]',presets)):
            raise web.HTTPBadRequest()
        background = data.get('background')
        if 'background' in data and (not isinstance(background,str) or not re.fullmatch(r'(?:[0-9a-f]{6400})?',background)):
            raise web.HTTPBadRequest()
        if not (1 <= data['themes'] <= 31 and 0 <= data['inputs'] <= 255 and 1 <= data['revision'] < 2**31):
            raise web.HTTPBadRequest()
        with db:
            changed = db.execute('''UPDATE devices SET themes=?,inputs=?,background=COALESCE(?,background),presets=COALESCE(?,presets),revision=revision+1
                WHERE id=? AND token IS NOT NULL AND revision=?''',
                                 (data['themes'],data['inputs'],background,presets,key,data['revision'])).rowcount
        if not changed:
            raise web.HTTPConflict()
        if key in sockets:
            await push(key, sockets[key])
        return web.json_response({'revision': data['revision']+1})

    async def revoke(request):
        key = device(request)
        with db:
            db.execute('DELETE FROM devices WHERE id=?', (key,))
        old = sockets.pop(key, None)
        if old is not None:
            await old.close()
        return web.json_response({})

    async def channel(request):
        auth = request.headers.get('Authorization', '')
        if not re.fullmatch('Bearer [0-9a-f]{64}', auth):
            raise web.HTTPUnauthorized()
        value = digest(auth[7:])
        ws = web.WebSocketResponse(heartbeat=25, max_msg_size=512, compress=False, timeout=2)
        if not ws.can_prepare(request).ok:
            raise web.HTTPBadRequest()
        with db:
            db.execute('''UPDATE devices SET token=pending,pending=NULL,generation=ticket,applied=0
                          WHERE pending=? AND expires>=?''', (value,time.time()))
            row = db.execute('SELECT id FROM devices WHERE token=?', (value,)).fetchone()
            if not row:
                raise web.HTTPUnauthorized()
            key = row['id']
            db.execute('UPDATE devices SET seen=? WHERE id=?', (int(time.time()),key))
        await ws.prepare(request)
        if not db.execute('SELECT 1 FROM devices WHERE id=? AND token=?', (key,value)).fetchone():
            return ws
        old = sockets.get(key)
        sockets[key] = ws
        try:
            if old is not None:
                await old.close()
            await push(key, ws)
            while sockets.get(key) is ws:
                try:
                    msg = await ws.receive(timeout=12)
                except asyncio.TimeoutError:
                    state = db.execute('SELECT revision,applied FROM devices WHERE id=?',(key,)).fetchone()
                    if state and state['revision'] != state['applied']:
                        await push(key, ws)
                    continue
                if msg.type != WSMsgType.TEXT or sockets.get(key) is not ws:
                    break
                try:
                    ack = json.loads(msg.data)
                except ValueError:
                    break
                if not isinstance(ack,dict) or ack.get('type') != 'ack' or type(ack.get('revision')) is not int or not 0 < ack['revision'] < 2**31:
                    break
                with db:
                    db.execute('UPDATE devices SET applied=revision,presetSupport=? WHERE id=? AND revision=?',
                               (ack.get('presetSupport') is True,key,ack['revision']))
        finally:
            if sockets.get(key) is ws:
                del sockets[key]
        return ws

    async def shutdown(app):
        await asyncio.gather(*(ws.close() for ws in list(sockets.values())))

    async def cleanup(app):
        db.close()

    app.on_shutdown.append(shutdown)
    app.on_cleanup.append(cleanup)
    for path in ('/', '/setup', '/setup.html', '/index.html', '/reef.png', '/schemes.png', '/style.css', '/app.js'):
        app.router.add_get(path, page)
    app.router.add_post('/api/setup', unlock)
    app.router.add_get('/api/devices', devices)
    app.router.add_post('/api/devices/{id}/issue', issue)
    app.router.add_put('/api/devices/{id}', configure)
    app.router.add_delete('/api/devices/{id}', revoke)
    app.router.add_get('/device/ws', channel)
    return app


if __name__ == '__main__':
    os.umask(0o077)
    web.run_app(create_app(os.environ['TANK_ADMIN'], os.getenv('TANK_WSS', ''), ROOT/'tank.sqlite',
                           os.getenv('TANK_SETUP_PASSWORD')),
                host='127.0.0.1', port=8787)
