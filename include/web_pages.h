#pragma once

#include <Arduino.h>
#include "config.h"

#if REMOTEHID_LANG == LANG_EN

// ============================================================================
// Captive Portal Wi-Fi Setup Page — English (Served in SETUP_AP Mode)
// ============================================================================
static const char SETUP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>RemoteHID Wi-Fi Setup</title>
<style>
  *{box-sizing:border-box;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
  body{margin:0;background:#0f172a;color:#e2e8f0;display:flex;justify-content:center;padding:20px}
  .card{width:100%;max-width:440px;background:#1e293b;border:1px solid #334155;border-radius:14px;padding:22px;box-shadow:0 12px 30px rgba(0,0,0,.35)}
  h1{margin:0 0 6px;font-size:21px;color:#38bdf8}
  p.sub{margin:0 0 18px;font-size:13px;color:#94a3b8}
  label{display:block;font-size:13px;color:#cbd5e1;margin:12px 0 5px}
  input{width:100%;padding:10px 12px;border-radius:8px;border:1px solid #475569;background:#0f172a;color:#f8fafc;font-size:14px}
  input:focus{outline:none;border-color:#38bdf8}
  button{width:100%;padding:11px;border:none;border-radius:8px;font-size:14px;font-weight:600;cursor:pointer;margin-top:12px}
  .btn-scan{background:#334155;color:#e2e8f0;margin-top:0}
  .btn-scan:hover{background:#475569}
  .btn-save{background:#0284c7;color:#fff}
  .btn-save:hover{background:#0369a1}
  .btn-save:disabled{opacity:.6;cursor:not-allowed}
  .net-list{max-height:200px;overflow-y:auto;margin-top:10px;border:1px solid #334155;border-radius:8px;background:#0f172a}
  .net-item{display:flex;justify-content:space-between;align-items:center;padding:9px 12px;border-bottom:1px solid #1e293b;cursor:pointer;font-size:13px}
  .net-item:last-child{border-bottom:none}
  .net-item:hover{background:#1e293b}
  .badge{font-size:11px;color:#94a3b8}
  .msg{margin-top:14px;padding:12px;border-radius:8px;font-size:13px;display:none;word-break:break-word;line-height:1.5}
  .msg.ok{display:block;background:#064e3b;border:1px solid #10b981;color:#d1fae5}
  .msg.err{display:block;background:#7f1d1d;border:1px solid #ef4444;color:#fee2e2}
  .msg.info{display:block;background:#1e3a5f;border:1px solid #38bdf8;color:#e0f2fe}
  .row{display:flex;gap:8px;align-items:center}
  .row input{flex:1}
  .mini-btn{width:auto;margin:0;padding:10px 12px;background:#334155;color:#e2e8f0;font-size:12px}
</style>
</head>
<body>
<div class="card">
  <h1>RemoteHID Setup</h1>
  <p class="sub">Select a Wi-Fi network to switch the device into remote control (RUN) mode.</p>

  <button class="btn-scan" id="btnScan" onclick="scanWifi()">Scan Wi-Fi Networks</button>
  <div class="net-list" id="netList" style="display:none"></div>

  <label for="ssid">Wi-Fi Name (SSID)</label>
  <input id="ssid" placeholder="Select from list or type manually">

  <label for="pass">Wi-Fi Password</label>
  <div class="row">
    <input id="pass" type="password" placeholder="Leave blank for open networks">
    <button type="button" class="mini-btn" id="btnTogglePass" onclick="togglePass()">Show</button>
  </div>

  <label for="dname">Device Name (mDNS: &lt;name&gt;.local)</label>
  <input id="dname" placeholder="remotehid">

  <label for="apikey">Random API Key (can be rotated anytime)</label>
  <input id="apikey" placeholder="Auto-generated if left blank">
  <div style="font-size:11px;color:#94a3b8;margin-top:4px">The device always accepts both the fixed Static Key and this Random Key.</div>

  <button class="btn-save" id="btnSave" onclick="connectWifi()">Connect &amp; Save</button>
  <div class="msg" id="msg"></div>
</div>
<script>
function showMsg(type, html){
  const m=document.getElementById('msg');
  m.className='msg '+type;
  m.innerHTML=html;
}
function togglePass(){
  const p=document.getElementById('pass');
  const b=document.getElementById('btnTogglePass');
  const show=p.type==='password';
  p.type=show?'text':'password';
  b.textContent=show?'Hide':'Show';
}
async function loadInfo(){
  try{
    const r=await fetch('/setup/info');
    const d=await r.json();
    if(d.device_name) document.getElementById('dname').value=d.device_name;
    if(d.api_key) document.getElementById('apikey').value=d.api_key;
  }catch(e){}
}
async function scanWifi(){
  const btn=document.getElementById('btnScan');
  const list=document.getElementById('netList');
  btn.disabled=true; btn.textContent='Scanning Wi-Fi...';
  try{
    const r=await fetch('/setup/scan');
    const nets=await r.json();
    list.innerHTML='';
    if(!nets.length){
      list.innerHTML='<div class="net-item">No Wi-Fi networks found</div>';
    }else{
      nets.forEach(n=>{
        const div=document.createElement('div');
        div.className='net-item';
        div.innerHTML='<span>'+(n.secure?'[Lock] ':'[Open] ')+escapeHtml(n.ssid)+'</span><span class="badge">'+n.rssi+' dBm</span>';
        div.onclick=()=>{document.getElementById('ssid').value=n.ssid;document.getElementById('pass').focus();};
        list.appendChild(div);
      });
    }
    list.style.display='block';
  }catch(e){
    showMsg('err','Wi-Fi scan failed: '+e.message);
  }finally{
    btn.disabled=false; btn.textContent='Rescan Wi-Fi Networks';
  }
}
async function connectWifi(){
  const ssid=document.getElementById('ssid').value.trim();
  const password=document.getElementById('pass').value;
  const device_name=document.getElementById('dname').value.trim();
  const api_key=document.getElementById('apikey').value.trim();
  if(!ssid){showMsg('err','Please enter or select a Wi-Fi SSID.');return;}
  const btn=document.getElementById('btnSave');
  btn.disabled=true;
  showMsg('info','Testing Wi-Fi connection (up to 15 seconds)...');
  try{
    const r=await fetch('/setup/connect',{
      method:'POST',
      headers:{'Content-Type':'application/json'},
      body:JSON.stringify({ssid,password,device_name,api_key})
    });
    const d=await r.json();
    if(d.ok){
      showMsg('ok',
        '<b>Connected successfully!</b><br>'+
        'LAN IP: <b>'+d.ip+'</b><br>'+
        'Dashboard: <b>http://'+d.ip+'/</b> (or http://'+d.mdns+')<br>'+
        'Static Key: <code>'+d.static_api_key+'</code><br>'+
        'Random Key: <code>'+d.api_key+'</code><br><br>'+
        'Device will reboot into RUN mode in 3 seconds.'
      );
    }else{
      showMsg('err','Connection failed: '+(d.error||'Unknown error'));
      btn.disabled=false;
    }
  }catch(e){
    showMsg('err','Lost connection to device: '+e.message);
    btn.disabled=false;
  }
}
function escapeHtml(s){return s.replace(/[&<>"']/g,m=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]));}
loadInfo();
scanWifi();
</script>
</body>
</html>)rawliteral";

// ============================================================================
// Embedded Control Dashboard — English (Served in RUN Mode at /)
// ============================================================================
static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>RemoteHID Control Panel</title>
<style>
  *{box-sizing:border-box;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
  body{margin:0;background:#0f172a;color:#e2e8f0;padding:18px}
  .wrap{max-width:960px;margin:0 auto;display:grid;gap:16px}
  .grid2{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:16px}
  .card{background:#1e293b;border:1px solid #334155;border-radius:12px;padding:18px}
  h1{margin:0;font-size:22px;color:#38bdf8}
  h2{margin:0 0 12px;font-size:16px;color:#f8fafc}
  .topbar{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:12px}
  .row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
  input,textarea,select{width:100%;padding:9px 11px;border-radius:8px;border:1px solid #475569;background:#0f172a;color:#f8fafc;font-size:13px}
  textarea{font-family:Consolas,monospace;min-height:175px;resize:vertical}
  button{padding:9px 14px;border:none;border-radius:8px;font-size:13px;font-weight:600;cursor:pointer;background:#0284c7;color:#fff}
  button:hover{background:#0369a1}
  button:disabled{opacity:.5;cursor:not-allowed}
  .btn-sec{background:#334155}
  .btn-sec:hover{background:#475569}
  .btn-warn{background:#d97706}
  .btn-warn:hover{background:#b45309}
  .btn-danger{background:#dc2626}
  .btn-danger:hover{background:#b91c1c}
  .btn-ok{background:#059669}
  .btn-ok:hover{background:#047857}
  .pill{display:inline-block;padding:4px 10px;border-radius:999px;font-size:12px;font-weight:700}
  .pill.ok{background:#064e3b;color:#34d399}
  .pill.warn{background:#78350f;color:#fbbf24}
  .pill.err{background:#7f1d1d;color:#f87171}
  .pill.info{background:#1e3a5f;color:#38bdf8}
  .kv{display:grid;grid-template-columns:135px 1fr;gap:6px;font-size:13px;margin-top:8px}
  .kv div:nth-child(odd){color:#94a3b8}
  .log{font-family:Consolas,monospace;font-size:12px;background:#020617;border:1px solid #334155;border-radius:8px;padding:10px;max-height:140px;overflow-y:auto;color:#93c5fd;white-space:pre-wrap}
</style>
</head>
<body>
<div class="wrap">
  <div class="card topbar">
    <div>
      <h1>RemoteHID Control Panel</h1>
      <div style="font-size:12px;color:#94a3b8;margin-top:2px">ESP32-S3 Native USB HID Keyboard &amp; Power Controller</div>
    </div>
    <div class="row" style="min-width:280px">
      <input id="apiKey" type="password" placeholder="Enter X-API-Key..." style="width:210px">
      <button onclick="saveKey()">Save Key</button>
    </div>
  </div>

  <div class="grid2">
    <div class="card">
      <h2>Connection &amp; System Status</h2>
      <div class="row" style="margin-bottom:8px">
        <span id="usbPill" class="pill warn">PC USB: --</span>
        <span id="taskPill" class="pill info">Task: --</span>
      </div>
      <div class="kv">
        <div>Wi-Fi SSID</div><div id="stSsid">--</div>
        <div>IP / mDNS</div><div id="stIp">--</div>
        <div>Signal RSSI</div><div id="stRssi">--</div>
        <div>Uptime / Heap</div><div id="stSys">--</div>
        <div>Active Task</div><div id="stTask">--</div>
        <div>Progress</div><div id="stProg">--</div>
      </div>
    </div>

    <div class="card">
      <h2>Quick Control (One-Shot Immediate)</h2>
      <label style="font-size:12px;color:#94a3b8">Type text (with human-like random typing jitter):</label>
      <div class="row" style="margin:6px 0 10px">
        <input id="quickText" placeholder="Type text to send to PC..." style="flex:1">
        <button onclick="sendQuickText()">Send Text</button>
      </div>
      <div class="row" style="margin-bottom:10px">
        <button class="btn-sec" onclick="sendKeys(['ENTER'])">ENTER</button>
        <button class="btn-sec" onclick="sendKeys(['TAB'])">TAB</button>
        <button class="btn-sec" onclick="sendKeys(['ESC'])">ESC</button>
        <button class="btn-sec" onclick="sendKeys(['SPACE'])">SPACE</button>
        <button class="btn-sec" onclick="sendKeys(['CTRL','C'])">CTRL+C</button>
        <button class="btn-sec" onclick="sendKeys(['CTRL','V'])">CTRL+V</button>
        <button class="btn-sec" onclick="sendKeys(['CTRL','S'])">CTRL+S</button>
        <button class="btn-sec" onclick="sendKeys(['ALT','TAB'])">ALT+TAB</button>
      </div>
      <div class="row">
        <button class="btn-danger" onclick="apiPost('/api/v1/hid/release-all')">Release All Keys</button>
        <button class="btn-sec" id="btnWake" onclick="wakePc('/api/v1/hid/wakeup','btnWake','Wake PC')">Wake PC</button>
        <button class="btn-warn" id="btnSleep" onclick="sleepPc()">Sleep PC</button>
        <button class="btn-sec" id="btnReconn" onclick="wakePc('/api/v1/hid/reconnect','btnReconn','Reconnect USB')">Reconnect USB</button>
      </div>
    </div>
  </div>

  <div class="card">
    <h2>Periodic Automated Task (Scheduled Macro)</h2>
    <textarea id="taskJson">{
  "task_id": "typing-sim-01",
  "name": "Human-like periodic typing",
  "repeat_count": 0,
  "start_delay_ms": 1000,
  "loop_delay_min_ms": 8000,
  "loop_delay_max_ms": 15000,
  "pause_on_disconnect": true,
  "steps": [
    { "type": "text", "value": "Checking build status...", "char_delay_min_ms": 50, "char_delay_max_ms": 160 },
    { "type": "delay", "min_ms": 400, "max_ms": 1200 },
    { "type": "key", "keys": ["ENTER"], "hold_ms": 50 }
  ]
}</textarea>
    <div class="row" style="margin-top:10px">
      <button class="btn-ok" onclick="startTask()">Start Task</button>
      <button class="btn-warn" onclick="apiPost('/api/v1/task/pause')">Pause</button>
      <button onclick="apiPost('/api/v1/task/resume')">Resume</button>
      <button class="btn-danger" onclick="apiPost('/api/v1/task/stop')">Stop Task</button>
      <span style="flex:1"></span>
      <button class="btn-sec" onclick="confirmAction('Generate a new Random API Key? (Static Key stays unchanged)','/api/v1/system/rotate-key')">Rotate Random Key</button>
      <button class="btn-sec" onclick="confirmAction('Reboot the device?','/api/v1/system/reboot')">Reboot</button>
      <button class="btn-danger" onclick="confirmAction('Clear saved Wi-Fi and enter Setup AP mode?','/api/v1/system/reset-wifi')">Reset Wi-Fi</button>
    </div>
  </div>

  <div class="card">
    <h2>API Log</h2>
    <div class="log" id="logBox">Ready. Please enter your X-API-Key to connect.</div>
  </div>
</div>
<script>
const keyInput=document.getElementById('apiKey');
keyInput.value=localStorage.getItem('remotehid_key')||'';
const usbLabel={CONNECTED:'CONNECTED',SUSPENDED:'SLEEPING (SUSPENDED)',DISCONNECTED:'DISCONNECTED'};
const taskLabel={IDLE:'IDLE',RUNNING:'RUNNING',PAUSED:'PAUSED',EXECUTING_IMMEDIATE:'EXECUTING'};
function log(msg){
  const box=document.getElementById('logBox');
  const ts=new Date().toLocaleTimeString('en-US',{hour12:false});
  box.textContent='['+ts+'] '+msg+'\n'+box.textContent;
}
function saveKey(){
  localStorage.setItem('remotehid_key',keyInput.value.trim());
  log('Saved API Key.');
  refreshStatus();
}
function headers(){
  return {'Content-Type':'application/json','X-API-Key':keyInput.value.trim()};
}
async function apiPost(url,bodyObj){
  try{
    const r=await fetch(url,{method:'POST',headers:headers(),body:bodyObj?JSON.stringify(bodyObj):'{}'});
    const d=await r.json();
    log(url+' -> HTTP '+r.status+': '+JSON.stringify(d));
    refreshStatus();
  }catch(e){log('Error calling '+url+': '+e.message);}
}
function sendQuickText(){
  const val=document.getElementById('quickText').value;
  if(!val) return;
  apiPost('/api/v1/cmd/immediate',{
    conflict_policy:'pause_and_resume',
    steps:[{type:'text',value:val,char_delay_min_ms:45,char_delay_max_ms:120}]
  });
}
function sendKeys(keys){
  apiPost('/api/v1/cmd/immediate',{
    conflict_policy:'pause_and_resume',
    steps:[{type:'key',keys:keys,hold_ms:50}]
  });
}
function startTask(){
  try{
    const obj=JSON.parse(document.getElementById('taskJson').value);
    apiPost('/api/v1/task/start',obj);
  }catch(e){log('Invalid task JSON: '+e.message);}
}
async function wakePc(url,btnId,label){
  const btn=document.getElementById(btnId);
  btn.disabled=true;
  btn.textContent='Working (up to 5s)...';
  log('Calling '+url+' and polling USB state (up to 5s)...');
  try{
    const r=await fetch(url,{method:'POST',headers:headers(),body:'{}'});
    const d=await r.json();
    log(url+' -> HTTP '+r.status+': '+JSON.stringify(d));
    if(d.pc_connection){
      const u=d.pc_connection;
      const uPill=document.getElementById('usbPill');
      uPill.textContent='PC USB: '+(usbLabel[u.state]||u.state);
      uPill.className='pill '+(u.state==='CONNECTED'?'ok':(u.state==='SUSPENDED'?'warn':'err'));
    }
    refreshStatus();
  }catch(e){
    log('Error calling '+url+': '+e.message);
  }finally{
    btn.disabled=false;
    btn.textContent=label;
  }
}
async function sleepPc(){
  if(!confirm('Send USB HID Sleep request to put the host PC into Sleep mode?')) return;
  await wakePc('/api/v1/hid/sleep','btnSleep','Sleep PC');
}
function confirmAction(text,url){
  if(confirm(text)) apiPost(url);
}
async function refreshStatus(){
  if(!keyInput.value.trim()) return;
  try{
    const r=await fetch('/api/v1/status',{headers:headers()});
    if(r.status===401){
      document.getElementById('usbPill').className='pill err';
      document.getElementById('usbPill').textContent='INVALID API KEY';
      return;
    }
    const d=await r.json();
    const u=d.pc_connection;
    const uPill=document.getElementById('usbPill');
    uPill.textContent='PC USB: '+(usbLabel[u.state]||u.state);
    uPill.className='pill '+(u.state==='CONNECTED'?'ok':(u.state==='SUSPENDED'?'warn':'err'));
    const btnReconn=document.getElementById('btnReconn');
    if(btnReconn && btnReconn.textContent==='Reconnect USB'){
      btnReconn.disabled=(u.state==='SUSPENDED');
      btnReconn.title=(u.state==='SUSPENDED')?'PC is sleeping (SUSPENDED) — use Wake PC instead':'Reset USB controller if PC is awake but disconnected';
    }
    const btnSleep=document.getElementById('btnSleep');
    if(btnSleep && btnSleep.textContent==='Sleep PC'){
      btnSleep.disabled=(u.state!=='CONNECTED');
      btnSleep.title=(u.state==='CONNECTED')?'Send USB HID System Sleep (0x82)':'Available only when PC USB is connected';
    }

    const t=d.task;
    const tPill=document.getElementById('taskPill');
    tPill.textContent='Task: '+(taskLabel[t.state]||t.state)+(t.waiting_for_pc?' (WAITING PC)':'');
    tPill.className='pill '+(t.state==='RUNNING'?'ok':(t.state==='PAUSED'?'warn':'info'));

    document.getElementById('stSsid').textContent=d.network.ssid;
    document.getElementById('stIp').textContent=d.network.ip+' ('+d.network.mdns+')';
    document.getElementById('stRssi').textContent=d.network.rssi+' dBm';
    document.getElementById('stSys').textContent=d.device.uptime_sec+'s / '+Math.round(d.device.free_heap_bytes/1024)+' KB free';
    document.getElementById('stTask').textContent=t.task_id?(t.name+' ['+t.task_id+']'):'None';
    document.getElementById('stProg').textContent=t.total_steps?('Step '+t.current_step+'/'+t.total_steps+' | Loop '+t.iteration+(t.repeat_count?('/'+t.repeat_count):' (inf)')+' | Next: '+t.next_action_in_ms+' ms'):'--';
  }catch(e){}
}
setInterval(refreshStatus,2000);
refreshStatus();
</script>
</body>
</html>)rawliteral";

#else // LANG_VI (Default Vietnamese)

// ============================================================================
// Captive Portal Wi-Fi Setup Page — Vietnamese (Served in SETUP_AP Mode)
// ============================================================================
static const char SETUP_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Cấu hình Wi-Fi RemoteHID</title>
<style>
  *{box-sizing:border-box;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
  body{margin:0;background:#0f172a;color:#e2e8f0;display:flex;justify-content:center;padding:20px}
  .card{width:100%;max-width:440px;background:#1e293b;border:1px solid #334155;border-radius:14px;padding:22px;box-shadow:0 12px 30px rgba(0,0,0,.35)}
  h1{margin:0 0 6px;font-size:21px;color:#38bdf8}
  p.sub{margin:0 0 18px;font-size:13px;color:#94a3b8}
  label{display:block;font-size:13px;color:#cbd5e1;margin:12px 0 5px}
  input{width:100%;padding:10px 12px;border-radius:8px;border:1px solid #475569;background:#0f172a;color:#f8fafc;font-size:14px}
  input:focus{outline:none;border-color:#38bdf8}
  button{width:100%;padding:11px;border:none;border-radius:8px;font-size:14px;font-weight:600;cursor:pointer;margin-top:12px}
  .btn-scan{background:#334155;color:#e2e8f0;margin-top:0}
  .btn-scan:hover{background:#475569}
  .btn-save{background:#0284c7;color:#fff}
  .btn-save:hover{background:#0369a1}
  .btn-save:disabled{opacity:.6;cursor:not-allowed}
  .net-list{max-height:200px;overflow-y:auto;margin-top:10px;border:1px solid #334155;border-radius:8px;background:#0f172a}
  .net-item{display:flex;justify-content:space-between;align-items:center;padding:9px 12px;border-bottom:1px solid #1e293b;cursor:pointer;font-size:13px}
  .net-item:last-child{border-bottom:none}
  .net-item:hover{background:#1e293b}
  .badge{font-size:11px;color:#94a3b8}
  .msg{margin-top:14px;padding:12px;border-radius:8px;font-size:13px;display:none;word-break:break-word;line-height:1.5}
  .msg.ok{display:block;background:#064e3b;border:1px solid #10b981;color:#d1fae5}
  .msg.err{display:block;background:#7f1d1d;border:1px solid #ef4444;color:#fee2e2}
  .msg.info{display:block;background:#1e3a5f;border:1px solid #38bdf8;color:#e0f2fe}
  .row{display:flex;gap:8px;align-items:center}
  .row input{flex:1}
  .mini-btn{width:auto;margin:0;padding:10px 12px;background:#334155;color:#e2e8f0;font-size:12px}
</style>
</head>
<body>
<div class="card">
  <h1>Cấu hình RemoteHID</h1>
  <p class="sub">Chọn mạng Wi-Fi để thiết bị chuyển sang chế độ điều khiển từ xa qua mạng.</p>

  <button class="btn-scan" id="btnScan" onclick="scanWifi()">Quét mạng Wi-Fi</button>
  <div class="net-list" id="netList" style="display:none"></div>

  <label for="ssid">Tên mạng Wi-Fi (SSID)</label>
  <input id="ssid" placeholder="Chọn từ danh sách hoặc nhập tay">

  <label for="pass">Mật khẩu Wi-Fi</label>
  <div class="row">
    <input id="pass" type="password" placeholder="Để trống nếu mạng mở">
    <button type="button" class="mini-btn" id="btnTogglePass" onclick="togglePass()">Hiện</button>
  </div>

  <label for="dname">Tên thiết bị (mDNS: &lt;tên&gt;.local)</label>
  <input id="dname" placeholder="remotehid">

  <label for="apikey">Mã API Key ngẫu nhiên (có thể đổi lại bất cứ lúc nào)</label>
  <input id="apikey" placeholder="Tự sinh ngẫu nhiên nếu để trống">
  <div style="font-size:11px;color:#94a3b8;margin-top:4px">Thiết bị luôn chấp nhận song song 1 Key cố định và 1 Key ngẫu nhiên này.</div>

  <button class="btn-save" id="btnSave" onclick="connectWifi()">Kết nối &amp; Lưu cấu hình</button>
  <div class="msg" id="msg"></div>
</div>
<script>
function showMsg(type, html){
  const m=document.getElementById('msg');
  m.className='msg '+type;
  m.innerHTML=html;
}
function togglePass(){
  const p=document.getElementById('pass');
  const b=document.getElementById('btnTogglePass');
  const show=p.type==='password';
  p.type=show?'text':'password';
  b.textContent=show?'Ẩn':'Hiện';
}
async function loadInfo(){
  try{
    const r=await fetch('/setup/info');
    const d=await r.json();
    if(d.device_name) document.getElementById('dname').value=d.device_name;
    if(d.api_key) document.getElementById('apikey').value=d.api_key;
  }catch(e){}
}
async function scanWifi(){
  const btn=document.getElementById('btnScan');
  const list=document.getElementById('netList');
  btn.disabled=true; btn.textContent='Đang quét mạng Wi-Fi...';
  try{
    const r=await fetch('/setup/scan');
    const nets=await r.json();
    list.innerHTML='';
    if(!nets.length){
      list.innerHTML='<div class="net-item">Không tìm thấy mạng Wi-Fi nào</div>';
    }else{
      nets.forEach(n=>{
        const div=document.createElement('div');
        div.className='net-item';
        div.innerHTML='<span>'+(n.secure?'[Khóa] ':'[Mở] ')+escapeHtml(n.ssid)+'</span><span class="badge">'+n.rssi+' dBm</span>';
        div.onclick=()=>{document.getElementById('ssid').value=n.ssid;document.getElementById('pass').focus();};
        list.appendChild(div);
      });
    }
    list.style.display='block';
  }catch(e){
    showMsg('err','Lỗi khi quét Wi-Fi: '+e.message);
  }finally{
    btn.disabled=false; btn.textContent='Quét lại mạng Wi-Fi';
  }
}
async function connectWifi(){
  const ssid=document.getElementById('ssid').value.trim();
  const password=document.getElementById('pass').value;
  const device_name=document.getElementById('dname').value.trim();
  const api_key=document.getElementById('apikey').value.trim();
  if(!ssid){showMsg('err','Vui lòng nhập hoặc chọn tên mạng Wi-Fi (SSID).');return;}
  const btn=document.getElementById('btnSave');
  btn.disabled=true;
  showMsg('info','Đang thử kết nối Wi-Fi (tối đa 15 giây)...');
  try{
    const r=await fetch('/setup/connect',{
      method:'POST',
      headers:{'Content-Type':'application/json'},
      body:JSON.stringify({ssid,password,device_name,api_key})
    });
    const d=await r.json();
    if(d.ok){
      showMsg('ok',
        '<b>Kết nối thành công!</b><br>'+
        'Địa chỉ IP LAN: <b>'+d.ip+'</b><br>'+
        'Truy cập nhanh: <b>http://'+d.ip+'/</b> (hoặc http://'+d.mdns+')<br>'+
        'Key cố định: <code>'+d.static_api_key+'</code><br>'+
        'Key ngẫu nhiên: <code>'+d.api_key+'</code><br><br>'+
        'Thiết bị sẽ tự khởi động lại vào chế độ Chạy (RUN) sau 3 giây.'
      );
    }else{
      showMsg('err','Kết nối thất bại: '+(d.error||'Không rõ nguyên nhân'));
      btn.disabled=false;
    }
  }catch(e){
    showMsg('err','Mất kết nối tới thiết bị: '+e.message);
    btn.disabled=false;
  }
}
function escapeHtml(s){return s.replace(/[&<>"']/g,m=>({'&':'&amp;','<':'&lt;','>':'&gt;','"':'&quot;',"'":'&#39;'}[m]));}
loadInfo();
scanWifi();
</script>
</body>
</html>)rawliteral";

// ============================================================================
// Embedded Control Dashboard — Vietnamese (Served in RUN Mode at /)
// ============================================================================
static const char DASHBOARD_HTML[] PROGMEM = R"rawliteral(<!DOCTYPE html>
<html lang="vi">
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Bảng điều khiển RemoteHID</title>
<style>
  *{box-sizing:border-box;font-family:-apple-system,BlinkMacSystemFont,"Segoe UI",Roboto,sans-serif}
  body{margin:0;background:#0f172a;color:#e2e8f0;padding:18px}
  .wrap{max-width:960px;margin:0 auto;display:grid;gap:16px}
  .grid2{display:grid;grid-template-columns:repeat(auto-fit,minmax(300px,1fr));gap:16px}
  .card{background:#1e293b;border:1px solid #334155;border-radius:12px;padding:18px}
  h1{margin:0;font-size:22px;color:#38bdf8}
  h2{margin:0 0 12px;font-size:16px;color:#f8fafc}
  .topbar{display:flex;flex-wrap:wrap;justify-content:space-between;align-items:center;gap:12px}
  .row{display:flex;flex-wrap:wrap;gap:8px;align-items:center}
  input,textarea,select{width:100%;padding:9px 11px;border-radius:8px;border:1px solid #475569;background:#0f172a;color:#f8fafc;font-size:13px}
  textarea{font-family:Consolas,monospace;min-height:175px;resize:vertical}
  button{padding:9px 14px;border:none;border-radius:8px;font-size:13px;font-weight:600;cursor:pointer;background:#0284c7;color:#fff}
  button:hover{background:#0369a1}
  button:disabled{opacity:.5;cursor:not-allowed}
  .btn-sec{background:#334155}
  .btn-sec:hover{background:#475569}
  .btn-warn{background:#d97706}
  .btn-warn:hover{background:#b45309}
  .btn-danger{background:#dc2626}
  .btn-danger:hover{background:#b91c1c}
  .btn-ok{background:#059669}
  .btn-ok:hover{background:#047857}
  .pill{display:inline-block;padding:4px 10px;border-radius:999px;font-size:12px;font-weight:700}
  .pill.ok{background:#064e3b;color:#34d399}
  .pill.warn{background:#78350f;color:#fbbf24}
  .pill.err{background:#7f1d1d;color:#f87171}
  .pill.info{background:#1e3a5f;color:#38bdf8}
  .kv{display:grid;grid-template-columns:135px 1fr;gap:6px;font-size:13px;margin-top:8px}
  .kv div:nth-child(odd){color:#94a3b8}
  .log{font-family:Consolas,monospace;font-size:12px;background:#020617;border:1px solid #334155;border-radius:8px;padding:10px;max-height:140px;overflow-y:auto;color:#93c5fd;white-space:pre-wrap}
</style>
</head>
<body>
<div class="wrap">
  <div class="card topbar">
    <div>
      <h1>Bảng điều khiển RemoteHID</h1>
      <div style="font-size:12px;color:#94a3b8;margin-top:2px">Thiết bị giả lập bàn phím USB (ESP32-S3 Native HID)</div>
    </div>
    <div class="row" style="min-width:280px">
      <input id="apiKey" type="password" placeholder="Nhập mã X-API-Key..." style="width:210px">
      <button onclick="saveKey()">Lưu Key</button>
    </div>
  </div>

  <div class="grid2">
    <div class="card">
      <h2>Trạng thái Kết nối &amp; Hệ thống</h2>
      <div class="row" style="margin-bottom:8px">
        <span id="usbPill" class="pill warn">USB PC: --</span>
        <span id="taskPill" class="pill info">Tác vụ: --</span>
      </div>
      <div class="kv">
        <div>Mạng Wi-Fi</div><div id="stSsid">--</div>
        <div>Địa chỉ IP / mDNS</div><div id="stIp">--</div>
        <div>Cường độ sóng</div><div id="stRssi">--</div>
        <div>Hoạt động / RAM</div><div id="stSys">--</div>
        <div>Tác vụ đang chạy</div><div id="stTask">--</div>
        <div>Tiến độ thực thi</div><div id="stProg">--</div>
      </div>
    </div>

    <div class="card">
      <h2>Điều khiển Nhanh (Thực hiện 1 lần)</h2>
      <label style="font-size:12px;color:#94a3b8">Gõ chuỗi văn bản (có độ trễ ngẫu nhiên như người thật):</label>
      <div class="row" style="margin:6px 0 10px">
        <input id="quickText" placeholder="Nhập nội dung cần gõ lên máy tính..." style="flex:1">
        <button onclick="sendQuickText()">Gửi phím</button>
      </div>
      <div class="row" style="margin-bottom:10px">
        <button class="btn-sec" onclick="sendKeys(['ENTER'])">ENTER</button>
        <button class="btn-sec" onclick="sendKeys(['TAB'])">TAB</button>
        <button class="btn-sec" onclick="sendKeys(['ESC'])">ESC</button>
        <button class="btn-sec" onclick="sendKeys(['SPACE'])">SPACE</button>
        <button class="btn-sec" onclick="sendKeys(['CTRL','C'])">CTRL+C</button>
        <button class="btn-sec" onclick="sendKeys(['CTRL','V'])">CTRL+V</button>
        <button class="btn-sec" onclick="sendKeys(['CTRL','S'])">CTRL+S</button>
        <button class="btn-sec" onclick="sendKeys(['ALT','TAB'])">ALT+TAB</button>
      </div>
      <div class="row">
        <button class="btn-danger" onclick="apiPost('/api/v1/hid/release-all')">Nhả toàn bộ phím</button>
        <button class="btn-sec" id="btnWake" onclick="wakePc('/api/v1/hid/wakeup','btnWake','Đánh thức PC')">Đánh thức PC</button>
        <button class="btn-warn" id="btnSleep" onclick="sleepPc()">Ngủ PC (Sleep)</button>
        <button class="btn-sec" id="btnReconn" onclick="wakePc('/api/v1/hid/reconnect','btnReconn','Kết nối lại USB')">Kết nối lại USB</button>
      </div>
    </div>
  </div>

  <div class="card">
    <h2>Tác vụ Tự động Lặp theo Chu kỳ (Periodic Task)</h2>
    <textarea id="taskJson">{
  "task_id": "typing-sim-01",
  "name": "Giả lập gõ phím định kỳ",
  "repeat_count": 0,
  "start_delay_ms": 1000,
  "loop_delay_min_ms": 8000,
  "loop_delay_max_ms": 15000,
  "pause_on_disconnect": true,
  "steps": [
    { "type": "text", "value": "Checking build status...", "char_delay_min_ms": 50, "char_delay_max_ms": 160 },
    { "type": "delay", "min_ms": 400, "max_ms": 1200 },
    { "type": "key", "keys": ["ENTER"], "hold_ms": 50 }
  ]
}</textarea>
    <div class="row" style="margin-top:10px">
      <button class="btn-ok" onclick="startTask()">Chạy tác vụ</button>
      <button class="btn-warn" onclick="apiPost('/api/v1/task/pause')">Tạm dừng</button>
      <button onclick="apiPost('/api/v1/task/resume')">Tiếp tục</button>
      <button class="btn-danger" onclick="apiPost('/api/v1/task/stop')">Dừng hẳn</button>
      <span style="flex:1"></span>
      <button class="btn-sec" onclick="confirmAction('Tạo mới Random API Key? (Static Key vẫn giữ nguyên)','/api/v1/system/rotate-key')">Đổi Random Key</button>
      <button class="btn-sec" onclick="confirmAction('Khởi động lại thiết bị?','/api/v1/system/reboot')">Khởi động lại</button>
      <button class="btn-danger" onclick="confirmAction('Xóa cấu hình Wi-Fi và chuyển về chế độ Cài đặt (Setup AP)?','/api/v1/system/reset-wifi')">Đặt lại Wi-Fi</button>
    </div>
  </div>

  <div class="card">
    <h2>Nhật ký API</h2>
    <div class="log" id="logBox">Sẵn sàng. Vui lòng nhập X-API-Key để kết nối.</div>
  </div>
</div>
<script>
const keyInput=document.getElementById('apiKey');
keyInput.value=localStorage.getItem('remotehid_key')||'';
const usbLabel={CONNECTED:'ĐÃ KẾT NỐI',SUSPENDED:'ĐANG NGỦ (SLEEP)',DISCONNECTED:'CHƯA KẾT NỐI'};
const taskLabel={IDLE:'ĐANG RẢNH',RUNNING:'ĐANG CHẠY',PAUSED:'TẠM DỪNG',EXECUTING_IMMEDIATE:'ĐANG GỬI LỆNH'};
function log(msg){
  const box=document.getElementById('logBox');
  const ts=new Date().toLocaleTimeString('vi-VN');
  box.textContent='['+ts+'] '+msg+'\n'+box.textContent;
}
function saveKey(){
  localStorage.setItem('remotehid_key',keyInput.value.trim());
  log('Đã lưu mã API Key.');
  refreshStatus();
}
function headers(){
  return {'Content-Type':'application/json','X-API-Key':keyInput.value.trim()};
}
async function apiPost(url,bodyObj){
  try{
    const r=await fetch(url,{method:'POST',headers:headers(),body:bodyObj?JSON.stringify(bodyObj):'{}'});
    const d=await r.json();
    log(url+' -> HTTP '+r.status+': '+JSON.stringify(d));
    refreshStatus();
  }catch(e){log('Lỗi gọi '+url+': '+e.message);}
}
function sendQuickText(){
  const val=document.getElementById('quickText').value;
  if(!val) return;
  apiPost('/api/v1/cmd/immediate',{
    conflict_policy:'pause_and_resume',
    steps:[{type:'text',value:val,char_delay_min_ms:45,char_delay_max_ms:120}]
  });
}
function sendKeys(keys){
  apiPost('/api/v1/cmd/immediate',{
    conflict_policy:'pause_and_resume',
    steps:[{type:'key',keys:keys,hold_ms:50}]
  });
}
function startTask(){
  try{
    const obj=JSON.parse(document.getElementById('taskJson').value);
    apiPost('/api/v1/task/start',obj);
  }catch(e){log('Nội dung JSON tác vụ không hợp lệ: '+e.message);}
}
async function wakePc(url,btnId,label){
  const btn=document.getElementById(btnId);
  btn.disabled=true;
  btn.textContent='Đang xử lý (tối đa 5s)...';
  log('Đang gọi '+url+' và chờ cập nhật trạng thái USB (tối đa 5 giây)...');
  try{
    const r=await fetch(url,{method:'POST',headers:headers(),body:'{}'});
    const d=await r.json();
    log(url+' -> HTTP '+r.status+': '+JSON.stringify(d));
    if(d.pc_connection){
      const u=d.pc_connection;
      const uPill=document.getElementById('usbPill');
      uPill.textContent='USB PC: '+(usbLabel[u.state]||u.state);
      uPill.className='pill '+(u.state==='CONNECTED'?'ok':(u.state==='SUSPENDED'?'warn':'err'));
    }
    refreshStatus();
  }catch(e){
    log('Lỗi gọi '+url+': '+e.message);
  }finally{
    btn.disabled=false;
    btn.textContent=label;
  }
}
async function sleepPc(){
  if(!confirm('Gửi yêu cầu USB HID Sleep để đưa máy tính vào chế độ Ngủ (Sleep)?')) return;
  await wakePc('/api/v1/hid/sleep','btnSleep','Ngủ PC (Sleep)');
}
function confirmAction(text,url){
  if(confirm(text)) apiPost(url);
}
async function refreshStatus(){
  if(!keyInput.value.trim()) return;
  try{
    const r=await fetch('/api/v1/status',{headers:headers()});
    if(r.status===401){
      document.getElementById('usbPill').className='pill err';
      document.getElementById('usbPill').textContent='SAI MÃ API KEY';
      return;
    }
    const d=await r.json();
    const u=d.pc_connection;
    const uPill=document.getElementById('usbPill');
    uPill.textContent='USB PC: '+(usbLabel[u.state]||u.state);
    uPill.className='pill '+(u.state==='CONNECTED'?'ok':(u.state==='SUSPENDED'?'warn':'err'));
    const btnReconn=document.getElementById('btnReconn');
    if(btnReconn && btnReconn.textContent==='Kết nối lại USB'){
      btnReconn.disabled=(u.state==='SUSPENDED');
      btnReconn.title=(u.state==='SUSPENDED')?'PC đang ngủ (SUSPENDED) — hãy bấm Đánh thức PC':'Reset lõi USB khi PC đã thức nhưng mất kết nối';
    }
    const btnSleep=document.getElementById('btnSleep');
    if(btnSleep && btnSleep.textContent==='Ngủ PC (Sleep)'){
      btnSleep.disabled=(u.state!=='CONNECTED');
      btnSleep.title=(u.state==='CONNECTED')?'Gửi mã USB HID System Sleep (0x82)':'Chỉ dùng được khi USB PC đang kết nối';
    }

    const t=d.task;
    const tPill=document.getElementById('taskPill');
    tPill.textContent='Tác vụ: '+(taskLabel[t.state]||t.state)+(t.waiting_for_pc?' (CHỜ PC)':'');
    tPill.className='pill '+(t.state==='RUNNING'?'ok':(t.state==='PAUSED'?'warn':'info'));

    document.getElementById('stSsid').textContent=d.network.ssid;
    document.getElementById('stIp').textContent=d.network.ip+' ('+d.network.mdns+')';
    document.getElementById('stRssi').textContent=d.network.rssi+' dBm';
    document.getElementById('stSys').textContent=d.device.uptime_sec+' giây / trống '+Math.round(d.device.free_heap_bytes/1024)+' KB';
    document.getElementById('stTask').textContent=t.task_id?(t.name+' ['+t.task_id+']'):'Không có';
    document.getElementById('stProg').textContent=t.total_steps?('Bước '+t.current_step+'/'+t.total_steps+' | Vòng '+t.iteration+(t.repeat_count?('/'+t.repeat_count):' (vô hạn)')+' | Kế tiếp: '+t.next_action_in_ms+' ms'):'--';
  }catch(e){}
}
setInterval(refreshStatus,2000);
refreshStatus();
</script>
</body>
</html>)rawliteral";

#endif
