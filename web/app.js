const $ = selector => document.querySelector(selector);
const local = location.protocol === 'file:';
const setup = !!$('#connect');
const notice = message => $('#notice').textContent = message;
const wait = ms => new Promise(resolve => setTimeout(resolve, ms));
let key = local ? '' : sessionStorage.getItem('tank-admin');

async function api(path = '', method = 'GET', body) {
  const response = await fetch('/api/devices' + path, {
    method, headers: {Authorization: 'Bearer ' + key, 'Content-Type': 'application/json'},
    body: JSON.stringify(body), signal: AbortSignal.timeout(8000)
  });
  if (response.status === 401) {
    sessionStorage.removeItem('tank-admin');
    key = '';
    $('#login').hidden = false;
    if (setup) $('#wifi').hidden = true;
    else $('#welcome').hidden = false;
    throw Error('请检查管理员密钥后重新登录。');
  }
  if (response.status === 503) throw Error('管理服务暂不可用，请确认已配置 WSS 地址，或取消绑定选项仅更新 Wi-Fi。');
  if (response.status === 409) throw Error('配置已变更，请刷新后再修改。');
  if (!response.ok) throw Error(`服务器请求失败 (${response.status})`);
  return response.json();
}

$('#login').onsubmit = async event => {
  event.preventDefault();
  key = event.target.elements.key.value.trim();
  try {
    const devices = await api();
    sessionStorage.setItem('tank-admin', key);
    event.target.reset();
    event.target.hidden = true;
    notice('');
    if (setup) {
      $('#wifi').hidden = false;
      notice('管理员验证通过，请点击「写入并联网」完成绑定。');
    } else render(devices);
  } catch (error) { notice(error.message); }
};

const themes = ['ASCII Classic','Neon Matrix','Tropical Reef','Deep Abyss','Pixel Bay · 像素湾'];
// Indices match the firmware's background cycle and TankArt palettes.
const schemes = [
  ['纯黑','点阵渐变','柔和渐变','像素花园'],
  ['霓虹蓝','电光紫','萤光绿'],
  ['碧海','落日','晴蓝'],
  ['幽蓝','紫霞','青绿'],
  ['珊瑚红','葡萄紫','冰川蓝','圣诞雪夜']
];
function themeRows(d) {
  return themes.map((name,i)=>{
    const enabled=!!(d.themes & (1<<i));
    const chosen=d.presets?.[i] ?? '-';
    const option=(value,label,art='')=>`<label><input type="radio" name="preset-${d.id}-${i}" value="${value}" ${chosen===String(value)?'checked':''}><span>${art}${label}</span></label>`;
    return `<section class="theme theme-${i}">
      <label class="row">${name}<input type="checkbox" name="themes" value="${1<<i}" ${enabled?'checked':''}></label>
      <div class="scheme" role="radiogroup" aria-label="${name}背景方案" ${enabled?'':'hidden'}>
        <div class="scheme-title">背景方案${option('-','沿用设备')}</div>
        <div class="choices">${schemes[i].map((label,j)=>option(j,label,`<i class="art-${j}" aria-hidden="true"></i>`)).join('')}</div>
      </div></section>`;
  }).join('');
}
const inputs = ['直立或倾斜双击 · 投食','直立或倾斜三击 · 加鱼','倒立五击 · 声音测试','后躺平放双击 · 切换主题',
  '倒立 · 反向重力与清空鱼群','口哨 · 加鱼（非经典主题）','吹气 · 切换配色','实体按键'];
function switches(names, mask, group) {
  return names.map((name,i) => `<label class="row">${name}<input type="checkbox" name="${group}" value="${1<<i}" ${mask & (1<<i) ? 'checked' : ''}></label>`).join('');
}
function updateStatus(card,d) {
  const badge=card.querySelector('.tag');
  badge.classList.toggle('online',d.online);
  badge.textContent = d.online ? '云端在线' : d.generation ? '云端离线' : d.binding==='expired' ? '绑定已过期' : '等待首次上线';
  const needsUpdate=d.presetSupport===0 && /[0-3]/.test(d.presets||'');
  const state=d.applied!==d.revision?'等待设备确认':needsUpdate?'背景方案需升级固件，其他设置已应用':'已应用';
  const config=d.generation ? `版本 ${d.revision} · ${state}` : '';
  const binding=d.binding==='expired' ? '未在 10 分钟内激活，请重新配网并绑定。' :
    d.binding==='pending' ? `已签发绑定凭证，等待鱼缸连接。${new Date(d.bindingExpires*1000).toLocaleTimeString()} 前有效。` : '';
  card.querySelector('p').textContent=[config,binding].filter(Boolean).join(' · ');
}
// Quantize locally so CJK fonts and photo decoders are not needed on the ESP32.
const bayColors = [0,0x10152e,0x223764,0x3466a4,0x48b8da,0xa2f7ef,0xfff5d6,0xffd25e,
  0xf58a45,0xe44958,0x923961,0x995adb,0xf69bd6,0x15766e,0x39cd88,0x9beb60];
// Five bits per row, with two extra rows for descenders. Draw on the final
// pixel grid: browser text antialiasing otherwise closes the counters in a/e.
const bayGlyphs={
  A:[14,17,17,31,17,17,17], B:[30,17,17,30,17,17,30], C:[14,17,16,16,16,17,14],
  D:[30,17,17,17,17,17,30], E:[31,16,16,30,16,16,31], F:[31,16,16,30,16,16,16],
  G:[14,17,16,23,17,17,14], H:[17,17,17,31,17,17,17], I:[14,4,4,4,4,4,14],
  J:[7,2,2,2,2,18,12], K:[17,18,20,24,20,18,17], L:[16,16,16,16,16,16,31],
  M:[17,27,21,21,17,17,17], N:[17,25,25,21,19,19,17], O:[14,17,17,17,17,17,14],
  P:[30,17,17,30,16,16,16], Q:[14,17,17,17,21,18,13], R:[30,17,17,30,20,18,17],
  S:[15,16,16,14,1,1,30], T:[31,4,4,4,4,4,4], U:[17,17,17,17,17,17,14],
  V:[17,17,17,17,17,10,4], W:[17,17,17,21,21,21,10], X:[17,17,10,4,10,17,17],
  Y:[17,17,10,4,4,4,4], Z:[31,1,2,4,8,16,31],
  a:[0,0,14,1,15,17,15], b:[16,16,22,25,17,17,30], c:[0,0,14,17,16,17,14],
  d:[1,1,13,19,17,17,15], e:[0,0,14,17,31,16,14], f:[6,9,8,28,8,8,8],
  g:[0,0,15,17,17,17,15,1,14], h:[16,16,22,25,17,17,17], i:[4,0,12,4,4,4,14],
  j:[2,0,6,2,2,2,2,18,12], k:[16,16,18,20,24,20,18], l:[12,4,4,4,4,4,14],
  m:[0,0,26,21,21,21,21], n:[0,0,22,25,17,17,17], o:[0,0,14,17,17,17,14],
  p:[0,0,30,17,17,17,30,16,16], q:[0,0,15,17,17,17,15,1,1], r:[0,0,22,25,16,16,16],
  s:[0,0,15,16,14,1,30], t:[8,8,30,8,8,9,6], u:[0,0,17,17,17,19,13],
  v:[0,0,17,17,17,10,4], w:[0,0,17,17,21,21,10], x:[0,0,17,10,4,10,17],
  y:[0,0,17,17,17,17,15,1,14], z:[0,0,31,2,4,8,31],
  0:[14,17,19,21,25,17,14],1:[4,12,4,4,4,4,14],2:[14,17,1,2,4,8,31],
  3:[30,1,1,14,1,1,30],4:[2,6,10,18,31,2,2],5:[31,16,16,30,1,1,30],
  6:[14,16,16,30,17,17,14],7:[31,1,2,4,8,8,8],8:[14,17,17,14,17,17,14],9:[14,17,17,15,1,1,14],
  "'":[6,6,4,8], ' ':[0], '!':[4,4,4,4,4,0,4], '?':[14,17,1,2,4,0,4],
  '.':[0,0,0,0,0,0,4], ',':[0,0,0,0,0,0,4,8], '-':[0,0,0,31], ':':[0,0,4,0,0,4],
  '&':[12,18,20,8,21,18,13], '+':[0,4,4,31,4,4], '/':[1,1,2,4,8,16,16]
};
function bayText(ctx,letters) {
  const lines=[letters];
  if(letters.length>6) {
    const cut=letters.findIndex((c,i)=>c===' ' && i<=6 && letters.length-i-1<=6);
    lines.splice(0,1,letters.slice(0,cut<0?6:cut),letters.slice(cut<0?6:cut+1));
  }
  const latin=letters.every(c=>bayGlyphs[c]);
  ctx.fillStyle='#a2f7ef';
  lines.forEach((line,i)=>{
    const cy=lines.length===1?31:21+i*20;
    if(!latin) {
      const size=Math.min(17,Math.floor(76/line.length));
      ctx.font=`500 ${size}px "PingFang SC","Microsoft YaHei",sans-serif`;
      ctx.textAlign='center'; ctx.textBaseline='middle';
      ctx.fillText(line.join(''),40,cy,76);
      return;
    }
    const glyphs=line.map(c=>{
      const rows=bayGlyphs[c], bits=rows.reduce((a,b)=>a|b,0)||14;
      const left=Math.clz32(bits)-27, width=5-left-Math.log2(bits & -bits);
      return {rows,left,width};
    });
    let x=41-glyphs.reduce((total,g)=>total+g.width+1,0);
    for(const {rows,left,width} of glyphs) {
      rows.forEach((bits,y)=>{
        for(let k=0;k<width;k++) if(bits & (16>>(left+k))) ctx.fillRect(x+k*2,cy-7+y*2,2,2);
      });
      x+=2*(width+1);
    }
  });
  // A one-pixel outline keeps strokes legible over snow and bright artwork.
  const mask=ctx.getImageData(0,0,80,80).data;
  ctx.fillStyle='#10152e';
  for(let y=1;y<79;y++) for(let x=1;x<79;x++) {
    const a=(y*80+x)*4+3;
    if(mask[a]<90 && (mask[a-4]>=90 || mask[a+4]>=90 || mask[a-320]>=90 || mask[a+320]>=90)) ctx.fillRect(x,y,1,1);
  }
}
function backgroundEditor(card,d) {
  const panel=card.querySelector('.bay');
  for(const row of card.querySelectorAll('.theme')) {
    const toggle=row.querySelector('[name=themes]');
    toggle.onchange=()=>{
      row.querySelector('.scheme').hidden=!toggle.checked;
      if(toggle.value==='16') panel.hidden=!toggle.checked;
    };
    toggle.onchange();
  }
  const mode=panel.querySelector('select'), text=panel.querySelector('[type=text]'), file=panel.querySelector('[type=file]');
  const ctx=panel.querySelector('canvas').getContext('2d',{willReadFrequently:true});
  const status=panel.querySelector('p');
  let value=d.background||'', generation=0;
  function preview(hex) {
    value=hex;
    ctx.clearRect(0,0,80,80);
    for(let i=0;i<hex.length;i++) {
      const index=parseInt(hex[i],16);
      if(!index) continue;
      ctx.fillStyle='#'+bayColors[index].toString(16).padStart(6,'0');
      ctx.fillRect(i%80,Math.floor(i/80),1,1);
    }
    status.textContent=hex?'背景预览 · 80 × 80':'不叠加文字或图片，显示所选方案';
  }
  function quantize() {
    const {data}=ctx.getImageData(0,0,80,80);
    let hex='';
    for(let j=0;j<data.length;j+=4) {
      let best=0, distance=Infinity;
      if(data[j+3]>=90) for(let i=1;i<16;i++) {
        const c=bayColors[i];
        const delta=(data[j]-(c>>16))**2+(data[j+1]-((c>>8)&255))**2+(data[j+2]-(c&255))**2;
        if(delta<distance) { best=i; distance=delta; }
      }
      hex+=best.toString(16);
    }
    preview(hex);
  }
  async function edit() {
    const seq=++generation;
    panel.dataset.dirty='yes';
    text.hidden=mode.value!=='text'; file.hidden=mode.value!=='image';
    if(mode.value==='keep') return preview(d.background||'');
    preview('');
    if(mode.value==='clear') return;
    value=null;
    if(mode.value==='text') {
      const letters=Array.from(text.value.trim().replace(/[‘’]/g,"'").replace(/\s+/g,' '));
      if(!letters.length) return status.textContent='请输入背景文字。';
      bayText(ctx,letters);
    } else {
      const image=file.files[0];
      if(!image || image.size>10*1024*1024) return status.textContent='请选择不超过 10 MB 的图片。';
      status.textContent='正在处理图片…';
      try {
        const bitmap=await createImageBitmap(image);
        try {
          if(seq!==generation) return;
          const {width:w,height:h}=bitmap, size=Math.min(w,h);
          ctx.drawImage(bitmap,(w-size)/2,(h-size)/2,size,size,0,0,80,80);
        } finally { bitmap.close(); }
      } catch { if(seq===generation) status.textContent='图片读取失败，请换一张。'; return; }
    }
    quantize();
  }
  mode.onchange=text.oninput=file.onchange=edit;
  preview(value);
  return ()=>value;
}
function render(devices) {
  $('#welcome').hidden = devices.length > 0;
  $('#intro').textContent = '还没有绑定的鱼缸';
  $('#description').textContent = '仅写入 Wi-Fi 不会添加设备。请在本站蓝牙配网时勾选「绑定远程管理」，验证管理员密钥后再次点击「写入并联网」。';
  $('#add').hidden = $('#refresh').hidden = false;
  $('#devices').replaceChildren();
  for (const d of devices) {
    const card = document.createElement('article');
    card.innerHTML = `<div class="actions"><h2></h2><span class="tag ${d.online?'online':''}">${d.online?'在线':'离线'}</span></div>
      <p>版本 ${d.revision} · ${d.applied===d.revision?'已应用':'等待设备确认'}</p>
      <h3>主题与背景</h3><p class="theme-tip">启用后可选择背景。只启用一个主题，鱼缸就会切换到它。</p>${themeRows(d)}
      <section class="bay" hidden><h3>像素湾 · 叠加内容</h3>
        <select aria-label="像素湾叠加内容"><option value="keep">保留原背景</option><option value="clear">透明留空</option><option value="text">文字</option><option value="image">图片 · 居中裁切</option></select>
        <input hidden type="text" maxlength="12" aria-label="背景文字" placeholder="最多 12 个字，每行 6 个字">
        <input hidden type="file" aria-label="背景图片" accept="image/png,image/jpeg,image/webp">
        <canvas width="80" height="80" aria-label="背景预览"></canvas><p></p></section>
      <h3>交互方式</h3>${switches(inputs,d.inputs,'inputs')}
      <div class="actions"><button class="save">保存配置</button><button class="danger">解绑</button></div><p role="status"></p>`;
    card.dataset.id=d.id;
    card.dataset.bound=d.generation?'yes':'no';
    card.querySelector('h2').textContent = `CyberTank-${d.id.slice(0,4)}`;
    card.querySelector('h2').title=d.id;
    const feedback = card.querySelector('[role=status]');
    updateStatus(card,d);
    if (!d.generation) {
      card.querySelectorAll('h3,.row,.save,.bay,.theme,.theme-tip').forEach(el=>el.remove());
      const retry=document.createElement('a');
      retry.href='setup.html'; retry.className='button'; retry.textContent='重新配网';
      card.querySelector('.danger').before(retry);
      card.querySelector('.danger').textContent='取消绑定';
    } else {
      const background=backgroundEditor(card,d);
      const mask = name => [...card.querySelectorAll(`input[name=${name}]:checked`)].reduce((a,b)=>a|Number(b.value),0);
      card.querySelector('.save').onclick = async event => {
        if (!mask('themes')) return feedback.textContent = '请至少保留一个主题。';
        event.target.disabled = true;
        try {
          const presets=[...card.querySelectorAll('.scheme input:checked')].map(x=>x.value).join('');
          const bitmap=background() ?? (mask('themes')&16 ? null : d.background);
          if(bitmap===null) throw Error('请先完成背景设置或选择保留原背景。');
          const {revision} = await api('/'+d.id,'PUT',{presets,themes:mask('themes'),inputs:mask('inputs'),background:bitmap,revision:d.revision});
          d.revision = revision;
          d.presets = presets;
          d.background=bitmap;
          if (background()===bitmap) delete card.querySelector('.bay').dataset.dirty;
          card.querySelectorAll('input').forEach(x=>x.defaultChecked=x.checked);
          card.querySelector('p').textContent = `版本 ${revision} · 等待设备确认`;
          feedback.textContent = d.online ? '配置已保存。' : '已保存，设备上线后自动同步。';
        } catch(error) { feedback.textContent = error.message; }
        finally { event.target.disabled = false; }
      };
    }
    card.querySelector('.danger').onclick = async () => {
      if (!confirm(`确认解绑 ${d.id}？再次使用需要重新配网。`)) return;
      try {
        await api('/'+d.id,'DELETE');
        card.remove();
        if (!$('#devices').childElementCount) render([]);
      } catch(error) { feedback.textContent = error.message; }
    };
    $('#devices').append(card);
  }
}

const uuid = n => `f29c000${n}-6148-42a7-a3a1-4f6b6274b630`;
let device, deviceId, statusChar, writeChar;
function closeBluetooth() {
  const previous = device;
  device = statusChar = writeChar = null;
  previous?.gatt?.disconnect();
}
function lostConnection() {
  closeBluetooth();
  $('#wifi').reset();
  resetNetworks();
  $('#login').reset();
  $('#wifi').hidden = $('#login').hidden = true;
  $('#initial').hidden = false;
  step(0,'未连接');
  notice('蓝牙连接已断开。请靠近鱼缸后重新连接。');
}
async function readStatus() {
  return new TextDecoder().decode(await statusChar.readValue());
}
async function writeConfig(data) {
  const encode = text => new TextEncoder().encode(text);
  const bytes = encode(JSON.stringify(data));
  if (bytes.length > 1024) throw Error('配置信息过长。');
  const send = bytes => writeChar.writeValueWithResponse(bytes);
  await send(encode('START'));
  if (await readStatus() !== 'READY') throw Error('设备未就绪，请重新连接。');
  // ATT MTU 23: 20 bytes per acknowledged write, including the '+' prefix.
  for (let i=0;i<bytes.length;i+=19) {
    await send(Uint8Array.of(43,...bytes.subarray(i,i+19)));
  }
  await send(encode('END'));
  for (let i=0;i<20;i++) {
    const state = await readStatus();
    if (state==='SAVED') return;
    if (state!=='BUSY') break;
    await wait(60);
  }
  throw Error('设备未确认写入，请检查网络信息。');
}
function step(index,label) {
  document.querySelectorAll('li').forEach((el,i)=>{
    if (i===index) el.setAttribute('aria-current','step');
    else el.removeAttribute('aria-current');
  });
  $('#status').textContent = label;
  $('#status').classList.toggle('online',index===1 || label==='已上线');
}
function updateMode() {
  $('#mode').textContent = $('#remote').checked ? '同时绑定本管理服务，等待设备通过 WSS 上线。' : '仅更新 Wi-Fi，保留已有绑定。';
}
async function connect() {
  if (!navigator.bluetooth) return notice('此浏览器不支持 Web Bluetooth。请在 Chrome 或 Edge 中通过 HTTPS 或本机地址打开。');
  $('#connect').disabled = true;
  notice('');
  try {
    device = await navigator.bluetooth.requestDevice({filters:[{services:[uuid(1)]}]});
    notice('请按系统提示输入鱼缸屏幕上的配对码。');
    const server = await device.gatt.connect();
    const service = await server.getPrimaryService(uuid(1));
    statusChar = await service.getCharacteristic(uuid(2));
    writeChar = await service.getCharacteristic(uuid(3));
    deviceId = await readStatus();
    if (!/^[0-9a-f]{12}$/.test(deviceId)) throw Error('无法识别鱼缸，请断开后重新连接。');
    device.addEventListener('gattserverdisconnected', event => {
      if (event.target === device) lostConnection();
    }, {once:true});
    step(1,deviceId);
    $('#initial').hidden = true;
    $('#wifi').hidden = false;
    $('#remote').checked = !$('#remote').disabled;
    updateMode();
    notice('');
  } catch (error) {
    closeBluetooth();
    notice(error.name==='NotFoundError'?'未选择设备，请确认鱼缸已通电并打开电脑或手机的蓝牙。':'连接失败，请确认配对码并重试。'+error.message);
  } finally { $('#connect').disabled = false; }
}
function refreshNetworks() {
  const rows = [...$('#networks').children];
  rows.forEach((row,i) => {
    const title = i ? `备用网络 ${i}` : '首选网络';
    row.setAttribute('aria-label',title);
    row.querySelector('strong').textContent = title;
    row.querySelector('[data-action=up]').hidden = !i;
    row.querySelector('[data-action=down]').hidden = i===rows.length-1;
    row.querySelector('[data-action=remove]').hidden = rows.length===1;
  });
  $('#add-network').hidden = rows.length>=3;
}
function addNetwork() {
  const list = $('#networks');
  if (list.children.length>=3) return;
  list.append($('#network-template').content.cloneNode(true));
  refreshNetworks();
  list.lastElementChild.querySelector('input').focus();
}
function resetNetworks() {
  $('#networks').replaceChildren();
  addNetwork();
}
function editNetwork(event) {
  const action = event.target.dataset.action;
  if (!action) return;
  const row = event.target.closest('.network');
  if (action==='up') row.previousElementSibling.before(row);
  if (action==='down') row.nextElementSibling.after(row);
  if (action==='remove') row.remove();
  refreshNetworks();
  notice('');
}
async function provision(event) {
  event.preventDefault();
  const form = event.target;
  const networks = [...$('#networks').children].map(row => ({
    ssid: row.querySelector('[name=ssid]').value,
    pass: row.querySelector('[name=pass]').value
  }));
  const bytes = s => new TextEncoder().encode(s).length;
  for (const [i,{ssid,pass}] of networks.entries()) {
    if (!ssid || bytes(ssid)>32 || bytes(pass)>63 || (pass && bytes(pass)<8) || (ssid+pass).includes('\0'))
      return notice(`网络 ${i+1}：名称需 1–32 字节，密码需 8–63 字节或留空。`);
    if (networks.findIndex(n=>n.ssid===ssid)!==i) return notice(`网络 ${i+1} 与前面的名称重复，请修改或删除。`);
  }
  const remote = $('#remote').checked;
  if (remote && !key) {
    form.hidden = true;
    $('#login').hidden = false;
    return;
  }
  const controls = [...form.querySelectorAll('button,input:enabled')];
  controls.forEach(el=>el.disabled=true);
  try {
    notice('正在写入设备…');
    // Check before issuing a new binding. Older firmware accepts one network only.
    if (networks.length>1) {
      await writeChar.writeValueWithResponse(new TextEncoder().encode('CAPS'));
      if (await readStatus()!=='WIFI3') throw Error('当前固件只支持一个网络，请升级固件或删除备用网络。');
    }
    const binding = remote ? await api('/'+deviceId+'/issue','POST') : {};
    const {host,port,token,ticket} = binding;
    const wifi = networks.length===1 ? networks[0] : {networks};
    await writeConfig({id:deviceId,...wifi,...(remote ? {host,port,token} : {wifiOnly:true})});
    form.reset();
    resetNetworks();
    form.hidden = true;
    closeBluetooth();
    notice('');
    $('#result').hidden = false;
    if (!remote) {
      step(2,'已写入');
      $('#outcome').textContent = 'Wi-Fi 设置已保存';
      $('#detail').textContent = `已保存 ${networks.length} 个网络，鱼缸重启后会按顺序连接。管理绑定未更改，本次未验证联网结果。`;
      return;
    }
    step(2,'等待上线');
    $('#outcome').textContent = '设备正在联网';
    $('#detail').textContent = '配置已写入，请保持供电，等待设备重启并连接服务器。';
    for (let i=0;i<30+10*(networks.length-1);i++) {
      await wait(2000);
      if ((await api()).some(d=>d.id===deviceId && d.online && d.generation===ticket)) {
        step(2,'已上线');
        $('#outcome').textContent = '配网完成';
        $('#detail').textContent = `鱼缸 ${deviceId} 已上线，可以设置主题与交互方式了。`;
        return;
      }
    }
    $('#outcome').textContent = '暂未确认上线';
    $('#detail').textContent = '请检查 Wi-Fi 密码和网络，或稍后在设备管理中查看。';
  } catch(error) { notice(error.message); }
  finally { controls.forEach(el=>el.disabled=false); }
}
if (local) {
  const link = document.createElement('a');
  link.className = 'button';
  link.href = 'http://127.0.0.1:8787/' + (setup?'setup':'');
  link.textContent = setup?'打开本地服务连接蓝牙 →':'打开本地管理服务 →';
  if (setup) {
    $('#unlock').hidden = true;
    $('#initial').hidden = false;
    $('#connect').replaceWith(link);
  }
  else $('#add').replaceWith(link);
  notice('当前为文件预览。请先启动管理服务，或打开已部署的网站。');
} else if (setup) {
  $('#unlock').onsubmit = async event => {
    event.preventDefault();
    const form = event.target;
    const button = form.querySelector('button');
    button.disabled = true;
    try {
      const response = await fetch('/api/setup', {
        method:'POST', headers:{Authorization:'Bearer '+form.elements.password.value},
        signal:AbortSignal.timeout(8000)
      });
      if (response.status===401) throw Error('配网密码不正确，请重试。');
      if (!response.ok) throw Error('配网服务暂不可用。');
      const {remote} = await response.json();
      $('#remote').disabled = !remote;
      $('#remote').parentElement.hidden = !remote;
      form.reset();
      form.hidden = true;
      $('#initial').hidden = false;
      notice('');
    } catch(error) { notice(error.message); }
    finally { button.disabled = false; }
  };
  $('#remote').onchange = updateMode;
  $('#back').onclick = () => {
    $('#login').hidden = true;
    $('#wifi').hidden = false;
    notice('');
  };
  $('#connect').onclick = connect;
  resetNetworks();
  $('#networks').onclick = editNetwork;
  $('#add-network').onclick = addNetwork;
  $('#wifi').onsubmit = provision;
  window.addEventListener('pagehide',closeBluetooth);
} else {
  $('#refresh').onclick = async () => {
    notice('');
    try { render(await api()); } catch(error) { notice(error.message); }
  };
  // Update connection state without resetting unsaved switches on other cards.
  let polling=false;
  setInterval(async()=>{
    if (document.hidden || !key || polling || !$('#login').hidden) return;
    polling=true;
    try {
      const list=await api();
      const cards=[...document.querySelectorAll('#devices article')];
      const current=new Map(list.map(d=>[d.id,d]));
      const dirty=cards.some(c=>c.querySelector('.bay[data-dirty]') || [...c.querySelectorAll('input')].some(x=>x.checked!==x.defaultChecked));
      const changed=list.length!==cards.length || cards.some(c=>!current.has(c.dataset.id) ||
        c.dataset.bound!==(current.get(c.dataset.id).generation?'yes':'no'));
      if (changed && !dirty) render(list);
      else {
        if (changed) notice('设备列表有变化，保存当前编辑后请刷新。');
        for (const card of cards) {
          const state=current.get(card.dataset.id);
          if (state) updateStatus(card,state);
        }
      }
    } catch(error) { notice(error.message); }
    finally { polling=false; }
  },5000);
  if (key) $('#refresh').click();
  else $('#login').hidden = false;
}
