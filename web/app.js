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

const themes = ['ASCII Classic','Neon Matrix','Tropical Reef','Deep Abyss'];
const inputs = ['轻敲两下 · 投食','轻敲三下 · 加鱼','轻敲五下 · 声音测试','平放摇动 · 切换主题',
  '倒置 · 反向重力与清空鱼群','口哨 · 加鱼（非经典主题）','吹气 · 切换配色','实体按键'];
function switches(names, mask, group) {
  return names.map((name,i) => `<label class="row">${name}<input type="checkbox" name="${group}" value="${1<<i}" ${mask & (1<<i) ? 'checked' : ''}></label>`).join('');
}
function updateStatus(card,d) {
  const badge=card.querySelector('.tag');
  badge.classList.toggle('online',d.online);
  badge.textContent = d.online ? '云端在线' : d.generation ? '云端离线' : d.binding==='expired' ? '绑定已过期' : '等待首次上线';
  const config=d.generation ? `版本 ${d.revision} · ${d.applied===d.revision?'已应用':'等待设备确认'}` : '';
  const binding=d.binding==='expired' ? '未在 10 分钟内激活，请重新配网并绑定。' :
    d.binding==='pending' ? `已签发绑定凭证，等待鱼缸连接。${new Date(d.bindingExpires*1000).toLocaleTimeString()} 前有效。` : '';
  card.querySelector('p').textContent=[config,binding].filter(Boolean).join(' · ');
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
      <h3>启用主题</h3>${switches(themes,d.themes,'themes')}
      <h3>交互方式</h3>${switches(inputs,d.inputs,'inputs')}
      <div class="actions"><button class="save">保存配置</button><button class="danger">解绑</button></div><p role="status"></p>`;
    card.dataset.id=d.id;
    card.dataset.bound=d.generation?'yes':'no';
    card.querySelector('h2').textContent = `CyberTank-${d.id.slice(0,4)}`;
    card.querySelector('h2').title=d.id;
    const feedback = card.querySelector('[role=status]');
    updateStatus(card,d);
    if (!d.generation) {
      card.querySelectorAll('h3,.row,.save').forEach(el=>el.remove());
      const retry=document.createElement('a');
      retry.href='setup.html'; retry.className='button'; retry.textContent='重新配网';
      card.querySelector('.danger').before(retry);
      card.querySelector('.danger').textContent='取消绑定';
    } else {
      const mask = name => [...card.querySelectorAll(`input[name=${name}]:checked`)].reduce((a,b)=>a|Number(b.value),0);
      card.querySelector('.save').onclick = async event => {
        if (!mask('themes')) return feedback.textContent = '请至少保留一个主题。';
        event.target.disabled = true;
        try {
          const {revision} = await api('/'+d.id,'PUT',{themes:mask('themes'),inputs:mask('inputs'),revision:d.revision});
          d.revision = revision;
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
async function provision(event) {
  event.preventDefault();
  const form = event.target;
  const {ssid,pass} = Object.fromEntries(new FormData(form));
  const bytes = s => new TextEncoder().encode(s).length;
  if (bytes(ssid)>32 || bytes(pass)>63 || (pass && bytes(pass)<8)) return notice('网络名称最多 32 字节，密码需 8–63 字节或留空。');
  const remote = $('#remote').checked;
  if (remote && !key) {
    form.hidden = true;
    $('#login').hidden = false;
    return;
  }
  form.querySelector('button').disabled = true;
  try {
    notice('正在写入设备…');
    const binding = remote ? await api('/'+deviceId+'/issue','POST') : {};
    const {host,port,token,ticket} = binding;
    await writeConfig(remote ? {id:deviceId,ssid,pass,host,port,token} : {id:deviceId,ssid,pass,wifiOnly:true});
    form.reset();
    form.hidden = true;
    closeBluetooth();
    notice('');
    $('#result').hidden = false;
    if (!remote) {
      step(2,'已写入');
      $('#outcome').textContent = 'Wi-Fi 设置已保存';
      $('#detail').textContent = '鱼缸将重启并尝试联网。本次没有更改管理绑定，也未验证联网结果。';
      return;
    }
    step(2,'等待上线');
    $('#outcome').textContent = '设备正在联网';
    $('#detail').textContent = '配置已写入，请保持供电，等待设备重启并连接服务器。';
    for (let i=0;i<30;i++) {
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
  finally { form.querySelector('button').disabled = false; }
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
      const dirty=cards.some(c=>[...c.querySelectorAll('input')].some(x=>x.checked!==x.defaultChecked));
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
