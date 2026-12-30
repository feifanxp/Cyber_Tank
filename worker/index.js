import { DurableObject } from 'cloudflare:workers';

const fail = status => new Response(null, {status});
const json = data => Response.json(data, {headers:{'Cache-Control':'no-store'}});
const hex = bytes => [...bytes].map(x=>x.toString(16).padStart(2,'0')).join('');
const random = n => hex(crypto.getRandomValues(new Uint8Array(n)));
const encode = value => new TextEncoder().encode(value);
function authorized(header,secret) {
  if (!secret || secret.length<12) return false;
  const expected=encode('Bearer '+secret), actual=encode(header);
  return actual.length===expected.length && crypto.subtle.timingSafeEqual(expected,actual);
}

export default {
  async fetch(request,env) {
    const url=new URL(request.url), path=url.pathname;
    const auth=request.headers.get('Authorization') || '';
    if (path.startsWith('/api/')) {
      const setup=path==='/api/setup';
      if (!authorized(auth,setup?env.TANK_SETUP_PASSWORD:env.TANK_ADMIN)) {
        const {success}=await env.LOGIN_LIMIT.limit({key:request.headers.get('CF-Connecting-IP')||'unknown'});
        return fail(success?401:429);
      }
      if (setup) return request.method==='POST'?json({remote:true}):fail(405);
      if (request.method==='PUT') {
        const size=Number(request.headers.get('Content-Length'));
        if (!size || size>8192) return fail(413);
      }
    } else if (path==='/device/ws') {
      if (request.headers.get('Upgrade')?.toLowerCase()!=='websocket') return fail(426);
      if (!/^Bearer [a-f0-9]{64}$/.test(auth)) return fail(401);
    } else {
      if (!['/','/setup','/setup.html','/index.html','/app.js','/style.css','/reef.png','/schemes.png'].includes(path)) return fail(404);
      if (path==='/') url.pathname='/index.html';
      if (path==='/setup') url.pathname='/setup.html';
      const asset=await env.ASSETS.fetch(new Request(url,request));
      const response=new Response(asset.body,asset);
      response.headers.set('Content-Security-Policy',"default-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'none'");
      response.headers.set('Cache-Control','no-cache');
      response.headers.set('X-Content-Type-Options','nosniff');
      return response;
    }
    return env.FLEET.getByName('tank').fetch(request);
  }
};

// Single fleet coordinator: durable desired state, hibernatable device sockets.
export class Fleet extends DurableObject {
  constructor(ctx,env) {
    super(ctx,env);
    this.sql=ctx.storage.sql;
    this.sql.exec(`CREATE TABLE IF NOT EXISTS devices(
      id TEXT PRIMARY KEY, token TEXT UNIQUE, pending TEXT UNIQUE, expires INTEGER,
      generation TEXT, ticket TEXT, themes INTEGER DEFAULT 31, inputs INTEGER DEFAULT 255,
      revision INTEGER DEFAULT 1, applied INTEGER DEFAULT 0, seen INTEGER)`);
    const columns=this.sql.exec('PRAGMA table_info(devices)').toArray().map(c=>c.name);
    if (!columns.includes('presetSupport'))
      this.sql.exec('ALTER TABLE devices ADD COLUMN presetSupport INTEGER');
    if (!columns.includes('presets'))
      this.sql.exec("ALTER TABLE devices ADD COLUMN presets TEXT NOT NULL DEFAULT '-----'");
    if (!columns.includes('background'))
      this.sql.exec("ALTER TABLE devices ADD COLUMN background TEXT NOT NULL DEFAULT ''");
  }
  sockets(id) { return this.ctx.getWebSockets(id).filter(ws=>ws.readyState===1); }
  close(id) { for (const ws of this.sockets(id)) ws.close(1000,'Disconnected'); }
  push(id) {
    const [row]=this.sql.exec('SELECT revision,themes,inputs,background,presets FROM devices WHERE id=?',id);
    if (!row) return;
    for (const ws of this.sockets(id)) ws.send(JSON.stringify({type:'config',...row}));
    if (row && this.sockets(id).length) this.ctx.storage.setAlarm(Date.now()+12000);
  }
  alarm() {
    for (const {id} of this.sql.exec('SELECT id FROM devices WHERE revision!=applied AND token IS NOT NULL').toArray()) {
      if (this.sockets(id).length) this.push(id);
    }
  }
  async fetch(request) {
    const path=new URL(request.url).pathname, method=request.method;
    const now=Math.floor(Date.now()/1000);
    if (path==='/device/ws') {
      const digest=hex(new Uint8Array(await crypto.subtle.digest('SHA-256',encode(request.headers.get('Authorization').slice(7)))));
      const [row]=this.sql.exec(`UPDATE devices SET token=?,seen=?,
        generation=CASE WHEN pending=? THEN ticket ELSE generation END,
        applied=CASE WHEN pending=? THEN 0 ELSE applied END,
        pending=CASE WHEN pending=? THEN NULL ELSE pending END
        WHERE token=? OR (pending=? AND expires>=?) RETURNING id`,digest,now,digest,digest,digest,digest,digest,now);
      if (!row) return fail(401);
      this.close(row.id);
      const [client,server]=Object.values(new WebSocketPair());
      this.ctx.acceptWebSocket(server,[row.id]);
      server.serializeAttachment({id:row.id,generation:this.sql.exec('SELECT generation FROM devices WHERE id=?',row.id).one().generation});
      this.push(row.id);
      return new Response(null,{status:101,webSocket:client});
    }
    if (path==='/api/devices' && method==='GET') {
      const rows=this.sql.exec(`SELECT id,generation,themes,inputs,background,presets,presetSupport,revision,applied,seen,
        CASE WHEN pending IS NOT NULL THEN expires END AS bindingExpires
        FROM devices ORDER BY id`).toArray();
      return json(rows.map(row=>({...row,online:!!this.sockets(row.id).length,
        binding:!row.bindingExpires ? null : row.bindingExpires>=now ? 'pending' : 'expired'})));
    }
    const match=path.match(/^\/api\/devices\/([a-f0-9]{12})(\/issue)?$/);
    if (!match) return fail(404);
    const [,id,issue]=match;
    if (issue) {
      if (method!=='POST') return fail(405);
      const token=random(32), ticket=random(12);
      const digest=hex(new Uint8Array(await crypto.subtle.digest('SHA-256',encode(token))));
      this.sql.exec('DELETE FROM devices WHERE token IS NULL AND expires<?',now-86400);
      this.sql.exec(`INSERT INTO devices(id,pending,expires,ticket,themes) VALUES(?,?,?,?,31)
        ON CONFLICT(id) DO UPDATE SET pending=excluded.pending,expires=excluded.expires,ticket=excluded.ticket`,id,digest,now+600,ticket);
      return json({host:'fishtank.jie4ma.xyz',port:443,token,ticket});
    }
    if (method==='DELETE') {
      this.sql.exec('DELETE FROM devices WHERE id=?',id);
      this.close(id);
      return json({});
    }
    if (method!=='PUT') return fail(405);
    const {themes,inputs,revision,background,presets}=await request.json().catch(()=>null)||{};
    if (presets!==undefined && (typeof presets!=='string' || !/^[0-3-][0-2-]{3}[0-3-]$/.test(presets))) return fail(400);
    if (background!==undefined && (typeof background!=='string' || !/^(?:[0-9a-f]{6400})?$/.test(background))) return fail(400);
    if (![themes,inputs,revision].every(Number.isInteger) || themes<1 || themes>31 || inputs<0 || inputs>255 || revision<1 || revision>=2147483647) return fail(400);
    const [changed]=this.sql.exec(`UPDATE devices SET themes=?,inputs=?,background=COALESCE(?,background),presets=COALESCE(?,presets),revision=revision+1
      WHERE id=? AND token IS NOT NULL AND revision=? RETURNING revision`,themes,inputs,background??null,presets??null,id,revision);
    if (!changed) return fail(409);
    this.push(id);
    return json(changed);
  }
  webSocketMessage(ws,message) {
    if (typeof message!=='string' || message.length>512) return ws.close(1009,'Invalid message');
    let ack;
    try { ack=JSON.parse(message); } catch { return ws.close(1007,'Invalid JSON'); }
    if (ack?.type!=='ack' || !Number.isInteger(ack.revision)) return ws.close(1008,'Invalid ACK');
    const {id,generation}=ws.deserializeAttachment();
    this.sql.exec('UPDATE devices SET applied=revision,presetSupport=? WHERE id=? AND generation=? AND revision=?',ack.presetSupport===true?1:0,id,generation,ack.revision);
  }
}
