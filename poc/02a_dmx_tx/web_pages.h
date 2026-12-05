// ESP32-DMX-Deck — web pages (Stage 1c)
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>
#include "app_config.h"

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

// Shared <head>; pages use /touch.css and fetch JSON from /api/*
#define PAGE_HEAD(title) \
  "<!DOCTYPE html><html><head><meta charset='UTF-8'>" \
  "<meta name='viewport' content='width=device-width, initial-scale=1.0'>" \
  "<meta name='apple-mobile-web-app-capable' content='yes'>" \
  "<title>" title "</title><link rel='stylesheet' href='/touch.css?v=" FW_VERSION "'>" \
  "<link rel='stylesheet' href='/theme.css'>" \
  "<script>var quietLost=false;" \
  "function lostContact(on){let b=document.getElementById('lostBanner');if(!on&&!b)return;" \
  "if(!b){b=document.createElement('div');b.id='lostBanner';b.className='status error';" \
  "b.style.cssText='position:sticky;top:0;z-index:9';" \
  "b.textContent='Lost contact with the device. Retrying\u2026';document.body.prepend(b);}" \
  "b.style.display=on&&!quietLost?'block':'none';}" \
  "{const f=window.fetch;window.fetch=async(u,o={})=>{" \
  "if(!o.signal)o={...o,signal:AbortSignal.timeout(6000)};let r;" \
  "try{r=await f(u,o);}catch(e){lostContact(true);throw e;}lostContact(false);" \
  "if(r.status==401&&!location.pathname.startsWith('/login'))" \
  "location.href='/login?next='+encodeURIComponent(location.pathname);return r;};" \
  "document.addEventListener('keydown',e=>{const t=e.target;" \
  "if(e.key!='Enter'||t.tagName!='INPUT'||t.type=='checkbox'||t.type=='file')return;" \
  "const c=t.closest('.card');if(!c)return;e.preventDefault();" \
  "const f=[...c.querySelectorAll('input')].filter(i=>i.type!='checkbox'&&i.type!='file'),n=f.indexOf(t);" \
  "if(n<f.length-1){f[n+1].focus();f[n+1].select();return;}" \
  "const b=c.querySelector('button.touch-button:not(.secondary):not(.danger)');" \
  "if(b&&!b.disabled)b.click();});}" \
  "function steppers(){document.querySelectorAll('input[type=number]:not(.stepped)').forEach(inp=>{" \
  "inp.classList.add('stepped');const w=document.createElement('div');w.className='stepper';" \
  "inp.parentNode.insertBefore(w,inp);const dn=document.createElement('button'),up=document.createElement('button');" \
  "dn.type=up.type='button';dn.textContent='\u2212';up.textContent='+';w.append(dn,inp,up);" \
  "const step=d=>{const s=parseFloat(inp.dataset.bstep||inp.step)||1,mn=inp.min===''?-1e9:+inp.min,mx=inp.max===''?1e9:+inp.max;" \
  "let v=inp.value===''?(parseFloat(inp.placeholder)||0):parseFloat(inp.value);" \
  "v=Math.min(mx,Math.max(mn,Math.round((v+d*s)/s)*s));inp.value=+v.toFixed(3);" \
  "inp.dispatchEvent(new Event('input',{bubbles:true}));};" \
  "[[dn,-1],[up,1]].forEach(([b,d])=>{let t=null;const stop=()=>{clearTimeout(t);clearInterval(t);t=null;};" \
  "b.onpointerdown=e=>{e.preventDefault();step(d);t=setTimeout(()=>{t=setInterval(()=>step(d),80);},400);};" \
  "b.onpointerup=b.onpointerleave=b.onpointercancel=stop;});});}" \
  "document.addEventListener('DOMContentLoaded',steppers);" \
  "try{history.scrollRestoration='manual';}catch(e){}" \
  "addEventListener('pagehide',()=>{try{sessionStorage.setItem('y:'+location.pathname,scrollY);}catch(e){}});" \
  "addEventListener('load',()=>{let y=0,nav=performance.getEntriesByType('navigation')[0];" \
  "try{y=+sessionStorage.getItem('y:'+location.pathname)||0;}catch(e){}" \
  "if(!y||!nav||nav.type!=='back_forward')return;let n=0;" \
  "const f=()=>{if(document.documentElement.scrollHeight-innerHeight>=y||n++>90){scrollTo(0,y);return;}requestAnimationFrame(f);};f();});" \
  "function sigHtml(r){if(!r)return '—';" \
  "const L=r>=-55?['Excellent','#27ae60']:r>=-67?['Good','#7cb342']:r>=-75?['Weak','#f39c12']:['Poor','#e74c3c'];" \
  "const w=Math.max(5,Math.min(100,(r+90)*2));" \
  "return '<span class=\"sig\"><span class=\"sigbar\"><i style=\"width:'+w+'%;background:'+L[1]+'\"></i></span>'+L[0]+' · '+r+' dBm</span>';}" \
  "</script></head>"

const char HOME_PAGE[] PROGMEM = PAGE_HEAD(APP_NAME) R"rawliteral(
<body><div class="container">
  )rawliteral" "<h1>" APP_NAME "</h1>" R"rawliteral(

  <div class="card">
    <div class="tiles">
      <div class="status-item"><span>Wi-Fi</span><span id="mode">…</span></div>
      <div class="status-item"><span id="ssidLbl">Network</span><span id="ssid">…</span></div>
      <div class="status-item"><span>Address</span><span id="addr">…</span></div>
      <div class="status-item"><span>Signal</span><span id="rssi">…</span></div>
    </div>
  </div>

  <div class="card-cols">
  <div class="card nav-card" id="opNav" style="display:none">
  <h2 style="color:#2c3e50;border-color:#ecf0f1">Lights</h2>
  <nav class="nav-menu">
    <li><a href="/scenes">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white" style="margin-right:10px">
        <path d="M4 4h7v7H4V4m9 0h7v7h-7V4M4 13h7v7H4v-7m9 0h7v7h-7v-7Z"/>
      </svg>Scenes</a></li>
  </nav>
  </div>

  <div class="card nav-card wide" id="adminNav" style="display:none">
  <h2 style="color:#2c3e50;border-color:#ecf0f1">Configuration</h2>
  <nav class="nav-menu">
    <li><a href="/network">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white" style="margin-right:10px">
        <path d="M12 21l3.6-4.8A6 6 0 0 0 12 15a6 6 0 0 0-3.6 1.2L12 21m0-18C7.95 3 4.21 4.34 1.2 6.6L3 9c2.5-1.88 5.62-3 9-3s6.5 1.12 9 3l1.8-2.4C19.79 4.34 16.05 3 12 3m0 6c-2.7 0-5.19.89-7.2 2.4l1.8 2.4C8.1 12.67 9.97 12 12 12s3.9.67 5.4 1.8l1.8-2.4C17.19 9.89 14.7 9 12 9Z"/>
      </svg>Network Settings</a></li>
    <li><a href="/firmware">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white" style="margin-right:10px">
        <path d="M5 20h14v-2H5v2Zm7-18-5.5 5.5 1.41 1.41L11 5.83V16h2V5.83l3.09 3.08 1.41-1.41L12 2Z"/>
      </svg>Firmware / Backup</a></li>
    <li><a href="/users">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white" style="margin-right:10px">
        <path d="M12 1 3 5v6c0 5.55 3.84 10.74 9 12 5.16-1.26 9-6.45 9-12V5l-9-4Zm0 10.99h7c-.53 4.12-3.28 7.79-7 8.94V12H5V6.3l7-3.11v8.8Z"/>
      </svg>Users &amp; Sign-in</a></li>
    <li><a href="/dmx">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white" style="margin-right:10px">
        <path d="M12 2a7 7 0 0 0-4 12.74V17a1 1 0 0 0 1 1h6a1 1 0 0 0 1-1v-2.26A7 7 0 0 0 12 2ZM9 21a1 1 0 0 0 1 1h4a1 1 0 0 0 1-1v-1H9v1Z"/>
      </svg>DMX Test</a></li>
    <li><a href="/settings">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white" style="margin-right:10px">
        <path d="M3 17v2h6v-2H3M3 5v2h10V5H3m10 16v-2h8v-2h-8v-2h-2v6h2M7 9v2H3v2h4v2h2V9H7m14 4v-2H11v2h10m-6-4h2V7h4V5h-4V3h-2v6Z"/>
      </svg>Settings</a></li>
  </nav>
  </div>
  </div>

  <div class="card" id="whoCard">
    <div class="status-item"><span>Signed in as</span><span id="who">…</span></div>
    <button class="touch-button secondary" id="whoBtn" onclick="whoAction()">Sign out</button>
  </div>

  <div class="info">
    <p>Firmware: <span id="fw">…</span></p>
    <p>Uptime: <span id="up">…</span> · Free memory: <span id="heap">…</span></p>
  </div>
</div>
<script>
function fmtUp(s){const d=Math.floor(s/86400),h=Math.floor(s%86400/3600),m=Math.floor(s%3600/60);
  return (d?d+'d ':'')+(h?h+'h ':'')+m+'m';}
function addrLinks(s){
  if(!s.linked && s.mode=='hotspot') return '<a class="addr" href="http://'+s.ip+'/">'+s.ip+'</a>';
  return '<a class="addr" href="http://'+s.host+'.local/">'+s.host+'.local</a>'+
         '<a class="addr" href="http://'+s.ip+'/">'+s.ip+'</a>';
}
function badgeFor(s){
  if(s.mode=='connected') return '<span class="badge ok">Connected</span>';
  if(s.mode=='hotspot' && s.linked) return '<span class="badge ok">Joined '+esc(s.ssid)+'</span>';
  if(s.mode=='hotspot') return '<span class="badge ap">Setup hotspot</span>';
  return '<span class="badge warn">Connecting…</span>';
}
function esc(t){const d=document.createElement('div');d.textContent=t;return d.innerHTML;}

async function poll(){
  try{
    const s=await (await fetch('/api/status')).json();
    document.getElementById('mode').innerHTML=badgeFor(s);
    // Setup hotspot only: its own Wi-Fi name. Otherwise the network it joined.
    const ap=s.mode=='hotspot'&&!s.linked;
    document.getElementById('ssidLbl').textContent=ap?'Hotspot name':'Network';
    document.getElementById('ssid').textContent=ap?s.hotspot:(s.ssid||'—');
    document.getElementById('addr').innerHTML=addrLinks(s);
    document.getElementById('rssi').innerHTML=s.linked?sigHtml(s.rssi):'—';
    document.getElementById('fw').textContent=s.fw;
    document.getElementById('up').textContent=fmtUp(s.uptime);
    document.getElementById('heap').textContent=Math.round(s.heap/1024)+' KB';
  }catch(e){}
}
let me=null;
async function loadMe(){
  try{
    me=await (await fetch('/api/me')).json();
    document.getElementById('adminNav').style.display=me.role=='admin'?'':'none';
    document.getElementById('opNav').style.display=me.role!='none'?'':'none';
    document.getElementById('who').textContent=me.role=='none'?'Not signed in (status only)':
      me.role=='admin'?'Admin':'Operator';
    document.getElementById('whoBtn').textContent=me.role=='none'?'Sign in':'Sign out';
  }catch(e){}
}
async function whoAction(){
  if(me&&me.role!='none') await fetch('/api/logout',{method:'POST'});
  location.href='/login';
}
loadMe(); poll(); setInterval(poll,2000);
</script></body></html>)rawliteral";

const char NETWORK_PAGE[] PROGMEM = PAGE_HEAD("Network - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div class="topbar">
    <a class="touch-button secondary home-btn" href="/" title="Home" aria-label="Home">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg></a>
    <h1>Network</h1>
  </div>
  <div id="msg" class="status"></div>

  <div class="card">
    <div class="tiles">
      <div class="status-item"><span>Status</span><span id="mode">…</span></div>
      <div class="status-item"><span>Saved network</span><span id="saved">…</span></div>
      <div class="status-item"><span>Signal</span><span id="rssi">…</span></div>
      <div class="status-item"><span>Access point</span><span id="ap">…</span></div>
      <div class="status-item"><span>Address</span><span id="addr">…</span></div>
    </div>
  </div>

  <div class="card-cols">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Join a network</h2>
    <button class="touch-button secondary" id="scanBtn" onclick="scan()">Scan for networks</button>
    <ul class="net-list" id="nets"></ul>
    <div class="form-group">
      <label for="ssid">Network name (SSID)</label>
      <input type="text" id="ssid" autocapitalize="none" autocorrect="off" maxlength="32">
    </div>
    <div class="form-group">
      <label for="pass">Password</label>
      <div class="row">
        <input type="password" id="pass" maxlength="63">
        <button class="touch-button secondary" style="min-height:52px;padding:10px 16px"
                onclick="togglePw()" id="pwBtn">Show</button>
      </div>
      <p class="hint">Leave blank to keep the saved password for the same network.</p>
    </div>
    <button class="touch-button" onclick="join()">Save &amp; connect</button>
  </div>

  <div class="col">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Device name</h2>
    <div class="form-group">
      <label for="host">Name on the network</label>
      <div class="row"><input type="text" id="host" autocapitalize="none" maxlength="32"><span>.local</span></div>
      <p class="hint">Letters, numbers and dashes.</p>
    </div>
    <button class="touch-button" onclick="saveHost()">Save name</button>
  </div>

  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Saved network</h2>
    <button class="touch-button danger" onclick="forget()">Forget saved network</button>
    <p class="hint">The device will start its setup hotspot.</p>
  </div>
  </div>
  </div>
</div>
<script>
const $=id=>document.getElementById(id);
let joining=null;
function addrLinks(s){
  if(!s.linked && s.mode=='hotspot') return '<a class="addr" href="http://'+s.ip+'/">'+s.ip+'</a>';
  return '<a class="addr" href="http://'+s.host+'.local/">'+s.host+'.local</a>'+
         '<a class="addr" href="http://'+s.ip+'/">'+s.ip+'</a>';
}
function badgeFor(s){
  if(s.mode=='connected') return '<span class="badge ok">Connected</span>';
  if(s.mode=='hotspot' && s.linked) return '<span class="badge ok">Joined '+esc(s.ssid)+'</span>';
  if(s.mode=='hotspot') return '<span class="badge ap">Setup hotspot</span>';
  return '<span class="badge warn">Connecting…</span>';
}
function esc(t){const d=document.createElement('div');d.textContent=t;return d.innerHTML;}

function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';
  window.scrollTo(0,0);}
function togglePw(){const p=$('pass');p.type=p.type=='password'?'text':'password';$('pwBtn').textContent=p.type=='password'?'Show':'Hide';}
async function post(url,data){
  const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});
  return {ok:r.ok,text:await r.text()};
}
async function load(){
  try{
    const s=await (await fetch('/api/status')).json();
    $('mode').innerHTML=badgeFor(s);
    $('saved').textContent=s.ssid||'none';
    $('rssi').innerHTML=s.linked?sigHtml(s.rssi):'—';
    $('ap').textContent=s.bssid?s.bssid+' · channel '+s.channel:'—';
    $('addr').innerHTML=addrLinks(s);
    if(joining && s.linked && s.ssid==joining && s.mode=='hotspot'){
      const m=$('msg');m.className='status success';m.style.display='block';
      m.innerHTML='Joined "'+esc(s.ssid)+'". '+
        (s.closesIn>0?'This hotspot closes in '+s.closesIn+' s and your phone will return to your normal Wi-Fi. ':'')+
        'Then open <a href="http://'+s.host+'.local/">'+s.host+'.local</a> '+
        '(or <a href="http://'+s.ip+'/">'+s.ip+'</a> once you\'re back on "'+esc(s.ssid)+'").';
    } else if(joining && s.mode=='connected'){ joining=null; }
    if(!$('host').value)$('host').value=s.host;
    if(!$('ssid').value&&s.ssid)$('ssid').value=s.ssid;
  }catch(e){}
}
async function scan(){
  $('scanBtn').disabled=true;$('scanBtn').textContent='Scanning…';$('nets').innerHTML='';
  for(let i=0;i<20;i++){
    const r=await (await fetch('/api/scan')).json();
    if(r.networks){
      r.networks.sort((a,b)=>b.rssi-a.rssi);
      $('nets').innerHTML=r.networks.map(n=>
        `<li data-ssid="${esc(n.ssid)}"><span>${esc(n.ssid)}${n.open?'':' 🔒'}${n.aps>1?` <small>(${n.aps} access points, best on ch ${n.ch})</small>`:` <small>(ch ${n.ch})</small>`}</span><span class="rssi">${sigHtml(n.rssi)}</span></li>`).join('')
        ||'<li>No networks found</li>';
      document.querySelectorAll('#nets li[data-ssid]').forEach(li=>li.onclick=()=>{
        $('ssid').value=li.dataset.ssid;$('pass').value='';$('pass').focus();});
      break;
    }
    await new Promise(r=>setTimeout(r,700));
  }
  $('scanBtn').disabled=false;$('scanBtn').textContent='Scan for networks';
}
async function join(){
  const ssid=$('ssid').value.trim();
  if(!ssid){msg('Enter or pick a network name first.',false);return;}
  const r=await post('/api/wifi',{ssid,pass:$('pass').value});
  if(r.ok){joining=ssid;msg('Saved. Joining "'+ssid+'"… the address will appear here once it connects.',true);}
  else msg(r.text,false);
}
async function saveHost(){
  const name=$('host').value.trim().toLowerCase();
  const r=await post('/api/hostname',{name});
  if(!r.ok){msg(r.text,false);return;}
  // If this page was opened by its .local name, follow the device to its new
  // name. Sign-ins belong to an address, so the new name asks for sign-in again.
  if(location.hostname.endsWith('.local') && location.hostname!==name+'.local'){
    msg('Saved. Moving to http://'+name+'.local … you\'ll need to sign in again there.',true);
    setTimeout(()=>{location.href='http://'+name+'.local/';},2500);
  } else {
    msg('Saved. The device is now '+name+'.local',true);
    load();
  }
}
async function forget(){
  if(!confirm('Forget the saved network and start the setup hotspot?'))return;
  const r=await post('/api/forget',{});
  msg(r.ok?'Forgotten. Connect to the )rawliteral" APP_HOTSPOT_PREFIX R"rawliteral(… hotspot to set it up again.':r.text,r.ok);
}
load(); setInterval(load,2000);
</script></body></html>)rawliteral";


const char FIRMWARE_PAGE[] PROGMEM = PAGE_HEAD("Firmware / Backup - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div class="topbar">
    <a class="touch-button secondary home-btn" href="/" title="Home" aria-label="Home">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg></a>
    <h1>Firmware / Backup</h1>
  </div>
  <div id="msg" class="status"></div>

  <div class="card">
    <div class="tiles">
      <div class="status-item"><span>Running</span><span id="ver">…</span></div>
      <div class="status-item"><span>Built</span><span id="built">…</span></div>
      <div class="status-item"><span>Board</span><span id="chip">…</span></div>
      <div class="status-item"><span>State</span><span id="state">…</span></div>
    </div>
  </div>

  <div class="card-cols">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Install an update</h2>
    <div class="form-group">
      <label>Firmware file (.bin)</label>
      <input type="file" id="file" accept=".bin,application/octet-stream" style="display:none"
             onchange="$('fileName').textContent=this.files[0]?this.files[0].name:'No file chosen'">
      <button class="touch-button secondary" onclick="$('file').click()">
        <svg width="22" height="22" viewBox="0 0 24 24" fill="white" style="margin-right:8px">
          <path d="M14 2H6a2 2 0 0 0-2 2v16a2 2 0 0 0 2 2h12a2 2 0 0 0 2-2V8l-6-6m4 18H6V4h7v5h5v11Z"/></svg>Choose file</button>
      <p class="file-name" id="fileName">No file chosen</p>
      <p class="hint">Use the <b>-ota.bin</b> file. The -usb.bin file is for USB flashing only.</p>
    </div>
    <div class="progress" id="progWrap" style="display:none"><div class="bar" id="bar"></div></div>
    <p class="hint" id="progText"></p>
    <button class="touch-button" id="upBtn" onclick="upload()">Upload &amp; install</button>
  </div>

  <div class="card" id="slotCard" style="display:none">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Previous version</h2>
    <div class="status-item"><span>Stored version</span><span id="otherVer">…</span></div>
    <button class="touch-button secondary" id="rbBtn" onclick="rollback()">Switch back</button>
    <p class="hint" id="rbHint">Restarts into the previous firmware. Your settings are kept.</p>
  </div>
  </div>
  <div class="card" id="backup">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Backup &amp; restore</h2>
    <p class="hint">One file with the scenes, channel names, fade, console and appearance settings. Keep it somewhere safe; restoring it brings them back, on this device or a replacement.</p>
    <label class="row" style="justify-content:space-between;cursor:pointer;margin:10px 0">
      <span>Include Wi-Fi, device name and sign-in passwords</span>
      <input type="checkbox" id="bkSecrets" style="width:28px;height:28px;flex:none">
    </label>
    <p class="hint">Passwords are stored scrambled (never readable), but the Wi-Fi password is in plain text: treat that file like a password.</p>
    <div class="btn-row" style="margin-top:10px">
      <button class="touch-button" onclick="downloadBackup()">Download</button>
      <button class="touch-button secondary" onclick="$('rsFile').click()">Restore…</button>
    </div>
    <input type="file" id="rsFile" accept=".json,application/json" style="display:none" onchange="restoreFile(this.files[0]);this.value=''">
    <p class="ed-note" id="rsNote"></p>
  </div>
</div>
<script src="/restore.js?v=)rawliteral" FW_VERSION R"rawliteral("></script>
<script>
const $=id=>document.getElementById(id);
function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';window.scrollTo(0,0);}
let info=null, busy=false;
async function load(){
  try{
    const f=await (await fetch('/api/fw',{cache:'no-store'})).json();
    render(f);
    return f;
  }catch(e){return null;}
}
function render(f){
    info=f;
    $('ver').textContent=f.version; $('built').textContent=f.built; $('chip').textContent=f.chip;
    $('state').innerHTML=f.pendingVerify?'<span class="badge warn">New: confirming…</span>':'<span class="badge ok">Confirmed</span>';
    const o=f.other;
    if(o&&o.hasImage){
      $('slotCard').style.display='block';
      const bad=o.state=='invalid'||o.state=='aborted';
      $('otherVer').innerHTML=(o.version||'unknown')+(bad?' <span class="badge warn">not confirmed</span>':'');
      $('rbBtn').style.display=bad?'none':'';
      $('rbBtn').textContent='Switch back to '+(o.version||'previous');
      $('rbHint').textContent=bad?'That version was never confirmed (it crashed, hung, or was switched away from within 30 s). Upload it again to use it.':
        'Restarts into the previous firmware. Your settings are kept.';
    } else $('slotCard').style.display='none';
}
function done(text,ok){
  msg(text,ok); busy=false; quietLost=false;
  $('progWrap').style.display='none'; $('progText').textContent=''; $('upBtn').disabled=false; load();
}
// Follow an update or switch-back through the restart and, for a new
// install, through the 30 s confirmation (or the automatic rollback).
// Compares firmware slots, not version names, so re-installing the same
// version (or a build with an unchanged name) is followed correctly.
function follow(prevVer,prevSlot){
  busy=true; quietLost=true;
  const t0=Date.now(); let wentDown=false, phase='restart', newVer=null;
  const tick=async()=>{
    const secs=Math.round((Date.now()-t0)/1000);
    let f=null;
    try{const r=await fetch('/api/fw',{cache:'no-store'}); if(r.ok) f=await r.json();}catch(e){}
    if(!f) wentDown=true;
    if(phase=='restart'){
      $('progText').textContent='Restarting… '+secs+' s';
      if(f && (wentDown||secs>8)){
        if(f.running.label===prevSlot){ done('Still running '+prevVer+'. The new firmware did not start and was rolled back.',false); return; }
        newVer=f.version; render(f);
        if(!f.pendingVerify){ done('Now running '+newVer+'.',true); return; }
        phase='confirm';
      }
    } else {
      $('progText').textContent='Started '+newVer+', confirming it runs properly… '+secs+' s';
      if(f) render(f);
      if(f && f.running.label===prevSlot){ done(newVer+' failed to start and was rolled back to '+prevVer+'.',false); return; }
      if(f && !f.pendingVerify){ done(newVer+' installed and confirmed.',true); return; }
    }
    if(secs>150){ done('The device hasn\'t settled after 150 s. Check its power and Wi-Fi, then reload this page.',false); return; }
    setTimeout(tick,1500);
  };
  setTimeout(tick,2500);
}
async function upload(){
  const f=$('file').files[0];
  if(!f){msg('Choose a .bin file first.',false);return;}
  if(/(\.merged|-usb)\.bin$/i.test(f.name)){msg('That\'s the USB image (-usb.bin). Choose the -ota.bin file.',false);return;}
  if(info && info.other && info.other.size && f.size>info.other.size){
    msg('File is too big for this board ('+Math.round(f.size/1024)+' KB; the limit is '+Math.round(info.other.size/1024)+' KB).',false);return;}
  const first=new Uint8Array(await f.slice(0,1).arrayBuffer());
  if(first[0]!==0xE9){msg('This isn\'t ESP32 firmware.',false);return;}
  const fd=new FormData(); fd.append('firmware',f,f.name);
  const x=new XMLHttpRequest();
  x.open('POST','/api/fw/upload');
  $('upBtn').disabled=true; busy=true; $('progWrap').style.display='block'; $('bar').style.width='0%';
  $('msg').style.display='none';
  x.upload.onprogress=e=>{ if(e.lengthComputable){const p=Math.round(e.loaded*100/e.total);
    $('bar').style.width=p+'%'; $('progText').textContent='Uploading… '+p+'%';}};
  x.onload=()=>{
    if(x.status==200){ $('bar').style.width='100%'; follow(info.version,info.running.label); }
    else done(x.responseText||('Upload failed ('+x.status+')'),false);
  };
  x.onerror=()=>done('Upload interrupted. Check the Wi-Fi connection and try again.',false);
  x.send(fd);
}
async function rollback(){
  if(!confirm('Restart into the previous firmware?'))return;
  const prev=info.version, prevSlot=info.running.label;
  const r=await fetch('/api/fw/rollback',{method:'POST'});
  if(r.ok){ $('upBtn').disabled=true; $('progWrap').style.display='none'; follow(prev,prevSlot); } else msg(await r.text(),false);
}
load(); setInterval(()=>{ if(!busy) load(); },5000);
async function post(url,data){const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};}
// ---- backup / restore ----
function downloadBackup(){ location.href='/api/backup'+($('bkSecrets').checked?'?secrets=1':''); }
function restoreFile(f){ restoreBackup(f,{msg,note:t=>$('rsNote').textContent=t}); }
</script></body></html>)rawliteral";


const char SETUP_PAGE[] PROGMEM = PAGE_HEAD("Setup - " APP_NAME) R"rawliteral(
<body><div class="container">
  <h1>Welcome</h1>
  <div id="msg" class="status"></div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Create the admin password</h2>
    <p class="hint">The admin manages Wi-Fi, firmware and who can sign in. Keep this password somewhere safe.</p>
    <div class="form-group">
      <label for="pw">Admin password (at least 8 characters)</label>
      <input type="password" id="pw" maxlength="64" autocomplete="new-password">
    </div>
    <div class="form-group">
      <label for="pw2">Type it again</label>
      <input type="password" id="pw2" maxlength="64" autocomplete="new-password">
    </div>
    <button class="touch-button" id="go" onclick="create()">Create &amp; continue</button>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Replacing a device?</h2>
    <p class="hint">Restore a backup file instead. If the backup includes the passwords, they become this device's passwords: no need to create one above. If it doesn't, fill in a new admin password above first.</p>
    <button class="touch-button secondary" onclick="$('rsFile').click()">Restore a backup…</button>
    <input type="file" id="rsFile" accept=".json,application/json" style="display:none" onchange="restore(this.files[0]);this.value=''">
    <p class="ed-note" id="rsNote"></p>
  </div>
  <div class="info"><p>Keep it safe. A forgotten admin password means re-flashing the device over USB and restoring a backup, unless an admin allows a reset from the deck (Settings &gt; Stream Deck).</p></div>
</div>
<script>
const $=id=>document.getElementById(id);
function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';window.scrollTo(0,0);}
async function create(){
  const pw=$('pw').value;
  if(pw.length<8){msg('Use at least 8 characters.',false);return;}
  if(pw!==$('pw2').value){msg('The two passwords don\'t match.',false);return;}
  $('go').disabled=true; msg('Saving…',true);
  let r;
  try{ r=await fetch('/api/setup',{method:'POST',body:new URLSearchParams({pw}),signal:AbortSignal.timeout(10000)}); }
  catch(e){ $('go').disabled=false; msg('Lost contact with the device. If it restarted with its setup hotspot, join ")rawliteral" APP_HOTSPOT_PREFIX R"rawliteral(…" and open http://192.168.4.1/',false); return; }
  if(!r.ok){$('go').disabled=false;msg(await r.text(),false);return;}
  next();
}
async function next(){
  let s=null; try{s=await (await fetch('/api/status')).json();}catch(e){}
  location.href=(s&&!s.ssid)?'/network':'/';
}
function newPw(){
  const pw=$('pw').value;
  if(pw.length<8 || pw!==$('pw2').value) return null;
  return pw;
}
async function restore(f){
  const ok=await restoreBackup(f,{msg,note:t=>$('rsNote').textContent=t,firstRun:true,setupPw:newPw});
  if(ok){ $('go').disabled=true; if(!/Wi-Fi/.test($('msg').textContent)) setTimeout(next,2500); }
}
</script>
<script src="/restore.js?v=)rawliteral" FW_VERSION R"rawliteral("></script></body></html>)rawliteral";


const char LOGIN_PAGE[] PROGMEM = PAGE_HEAD("Sign in - " APP_NAME) R"rawliteral(
<body><div class="container">
  )rawliteral" "<h1>" APP_NAME "</h1>" R"rawliteral(
  <div id="msg" class="status"></div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Sign in</h2>
    <div class="form-group">
      <label for="pw">Password</label>
      <input type="password" id="pw" maxlength="64" autocomplete="current-password">
      <p class="hint">Admin or operator password.</p>
    </div>
    <button class="touch-button" id="go" onclick="login()">Sign in</button>
  </div>
  <div class="card" id="apprCard">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">No password?</h2>
    <p class="hint" id="apprHint">Ask at the booth: press this, then press the flashing <b>Auth sign-in</b> key on the deck within 20 seconds. Signs this device in as operator.</p>
    <button class="touch-button secondary" id="apprBtn" onclick="ask()">Ask for approval</button>
  </div>
  <div class="card" id="viewCard" style="display:none">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Just looking?</h2>
    <a class="touch-button secondary" href="/">View status without signing in</a>
    <p class="hint">Read-only. Nothing can be changed.</p>
  </div>
</div>
<script>
const $=id=>document.getElementById(id);
const q=new URLSearchParams(location.search);
const next=(q.get('next')||'/').startsWith('/')?(q.get('next')||'/'):'/';
function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';window.scrollTo(0,0);}
if(q.get('admin')) msg('That page needs the admin password.',false);
fetch('/api/me').then(r=>r.json()).then(m=>{ if(m.statusPublic) $('viewCard').style.display=''; }).catch(()=>{});
const ADMIN_PAGES=['/network','/firmware','/users'];
async function login(){
  $('go').disabled=true;
  const r=await fetch('/api/login',{method:'POST',body:new URLSearchParams({pw:$('pw').value})});
  $('go').disabled=false;
  if(!r.ok){msg(await r.text(),false);$('pw').select();return;}
  const role=r.headers.get('X-Role');
  // Operators go straight to the scenes; admins to where they were heading.
  location.href=(role!='admin'&&(next=='/'||ADMIN_PAGES.includes(next)))?'/scenes':next;
}
let waiting=false;
async function ask(){
  if(waiting)return;
  const r=await fetch('/api/login/approve',{method:'POST'});
  if(!r.ok){msg(await r.text(),false);return;}
  const {id}=await r.json();
  waiting=true; $('apprBtn').disabled=true;
  const t0=Date.now();
  const tick=async()=>{
    const left=20-Math.round((Date.now()-t0)/1000);
    $('apprBtn').textContent='Waiting for Auth sign-in on the deck… '+Math.max(left,0)+' s';
    let st='pending';
    try{st=await (await fetch('/api/login/approve?id='+id,{cache:'no-store'})).text();}catch(e){}
    if(st=='approved'){ location.href=(next=='/'||ADMIN_PAGES.includes(next))?'/scenes':next; return; }
    if(st=='expired'||left<=0){
      waiting=false; $('apprBtn').disabled=false; $('apprBtn').textContent='Ask for approval';
      msg('Not approved in time (or another device asked after you). Try again.',false); return;
    }
    setTimeout(tick,1000);
  };
  tick();
}
</script></body></html>)rawliteral";


const char USERS_PAGE[] PROGMEM = PAGE_HEAD("Users - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div class="topbar">
    <a class="touch-button secondary home-btn" href="/" title="Home" aria-label="Home">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg></a>
    <h1>Users &amp; Sign-in</h1>
  </div>
  <div id="msg" class="status"></div>

  <div class="card-cols">
  <div class="col">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Status without sign-in</h2>
    <label class="row" style="justify-content:space-between;cursor:pointer">
      <span>Show the status page to anyone on the network (read-only)</span>
      <input type="checkbox" id="pub" onchange="setPub()" style="width:28px;height:28px;flex:none">
    </label>
  </div>


  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Signed-in devices</h2>
    <div class="status-item"><span>Devices signed in</span><span id="sess">…</span></div>
    <button class="touch-button danger" onclick="signOutAll()">Sign out all devices</button>
    <p class="hint">Includes this one. Sign-ins otherwise last 30 days from last use.</p>
  </div>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Operator access</h2>
    <p class="hint">Operators can sign in with approval at the device, or with this password if one is set.</p>
    <div class="status-item"><span>Operator password</span><span id="opState">…</span></div>
    <div class="form-group">
      <label for="op">New operator password (at least 4 characters)</label>
      <input type="password" id="op" maxlength="64" autocomplete="new-password">
    </div>
    <button class="touch-button" onclick="setOp()">Save operator password</button>
    <button class="touch-button secondary" id="opClear" onclick="clearOp()" style="margin-top:10px">Remove operator password</button>
  </div>
  </div>



  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Change admin password</h2>
    <div class="form-group"><label for="cur">Current admin password</label>
      <input type="password" id="cur" maxlength="64" autocomplete="current-password"></div>
    <div class="form-group"><label for="nw">New admin password (at least 8 characters)</label>
      <input type="password" id="nw" maxlength="64" autocomplete="new-password"></div>
    <div class="form-group"><label for="nw2">Type it again</label>
      <input type="password" id="nw2" maxlength="64" autocomplete="new-password"></div>
    <button class="touch-button" onclick="setAdmin()">Change admin password</button>
  </div>
  <div class="info"><p>Forgot the admin password? If <a href="/settings#deckcard" style="color:inherit;text-decoration:underline">Settings &gt; Stream Deck</a> allows it, hold <b>Lock</b> and <b>Status</b> on the deck while switching the device on, for about 15 seconds. Otherwise: re-flash over USB and restore a backup.</p></div>
</div>
<script>
const $=id=>document.getElementById(id);
function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';window.scrollTo(0,0);}
async function post(url,data){const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};}
async function load(){
  try{
    const m=await (await fetch('/api/me')).json();
    $('opState').innerHTML=m.operatorPassword?'<span class="badge ok">Set</span>':'<span class="badge warn">None (approval only)</span>';
    $('opClear').style.display=m.operatorPassword?'':'none';
    $('pub').checked=m.statusPublic;
    $('sess').textContent=m.sessions;
  }catch(e){}
}
async function setOp(){
  const pw=$('op').value;
  if(pw.length<4){msg('Use at least 4 characters.',false);return;}
  const r=await post('/api/users/operator',{pw}); msg(r.ok?'Operator password saved.':r.text,r.ok);
  if(r.ok)$('op').value=''; load();
}
async function clearOp(){
  if(!confirm('Remove the operator password? Operators will need approval at the device.'))return;
  const r=await post('/api/users/operator',{pw:''}); msg(r.ok?'Operator password removed.':r.text,r.ok); load();
}
async function setPub(){
  const r=await post('/api/users/statuspublic',{on:$('pub').checked?'1':'0'});
  msg(r.ok?($('pub').checked?'Status is now visible without sign-in.':'Status now needs sign-in.'):r.text,r.ok);
}
async function signOutAll(){
  if(!confirm('Sign out every device, including this one?'))return;
  await post('/api/users/signoutall',{}); location.href='/login';
}
async function setAdmin(){
  const next=$('nw').value;
  if(next.length<8){msg('Use at least 8 characters.',false);return;}
  if(next!==$('nw2').value){msg('The new passwords don\'t match.',false);return;}
  const r=await post('/api/users/admin',{current:$('cur').value,next});
  msg(r.ok?'Admin password changed.':r.text,r.ok);
  if(r.ok){$('cur').value='';$('nw').value='';$('nw2').value='';}
}
load(); setInterval(load,3000);
</script></body></html>)rawliteral";


const char DMX_PAGE[] PROGMEM = PAGE_HEAD("DMX Test - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div class="topbar">
    <a class="touch-button secondary home-btn" href="/" title="Home" aria-label="Home">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg></a>
    <h1>DMX Test</h1>
  </div>
  <div id="msg" class="status"></div>

  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Output</h2>
    <div class="tiles">
      <div class="status-item"><span>Mode</span><span id="mode">…</span></div>
      <div class="status-item"><span>Send DMX (automatic)</span>
        <label class="toggle-switch"><input type="checkbox" id="on" onchange="setOut()"><span class="toggle-slider"></span></label></div>
      <div class="status-item"><span>Frames per second</span><span id="fps">…</span></div>
      <div class="status-item"><span>Channels per frame</span><span id="slots">…</span></div>
      <div class="status-item"><span>Console signal</span><span id="inSig">…</span></div>
      <div class="status-item"><span>Console frames/s · channels</span><span id="inFps">…</span></div>
      <div class="status-item"><span>Other frames / errors</span><span id="inErr">…</span></div>
    </div>
    <p class="hint">Sends automatically, and stops by itself whenever a console is sending on the same line (Console mode). Switching this off forces sending off for troubleshooting, until it's switched back on or the device restarts.</p>
  </div>

  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Faders</h2>
    <div class="form-group">
      <label for="start" style="text-align:center">Faders start at channel</label>
      <div class="row" id="start-row"><input type="number" id="start" min="1" max="497" inputmode="numeric">
        <button class="touch-button" style="min-height:52px;padding:10px 16px" onclick="setStart()">Set</button></div>
      <p class="hint" id="consHint" style="display:none;color:#f0c27b">The console is in control: the faders show what it's sending and can't be moved.</p>
      <p class="hint">Opens at the scenes' first channel. Changing it here moves only these faders, until you leave the page. Drag a fader by its round handle; touches elsewhere scroll the page. While dragging, move your finger away from the fader for finer control.</p>
    </div>
    <div class="seg" id="layout" style="margin-bottom:14px">
      <button data-l="auto">Auto</button><button data-l="rows">Rows</button><button data-l="cols">Columns</button>
    </div>
    <div id="sliders" class="strips rows"></div>
  </div>

  <div class="card-cols">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Quick tests</h2>
    <div class="btn-row">
      <button class="touch-button secondary" onclick="all_(0)">All off</button>
      <button class="touch-button secondary" onclick="all_(255)">All full</button>
    </div>
    <div class="btn-row" style="margin-top:10px">
      <button class="touch-button secondary" id="walkBtn" onclick="walk()">Channel walk</button>
    </div>
    <p class="hint">Walk: each of the 16 channels goes to full for 2 s in turn, on top of the slider levels. Raise a light's master/dimmer channel first so you can see the colours.</p>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Frame shape (test)</h2>
    <div class="row" style="gap:12px;flex-wrap:wrap">
      <div class="form-group" style="flex:1;min-width:200px;margin:0">
        <label for="tslots">Channels per frame</label>
        <select id="tslots" onchange="setFrame()">
          <option value="0">Automatic (48, like most consoles)</option><option value="24">24</option>
          <option value="128">128</option><option value="512">512 (full)</option></select>
      </div>
      <div class="form-group" style="flex:1;min-width:200px;margin:0">
        <label for="tper">Frame every</label>
        <select id="tper" onchange="setFrame()">
          <option value="0">30 ms (automatic)</option><option value="35">35 ms (~29 per second)</option>
          <option value="25">25 ms</option><option value="40">40 ms</option></select>
      </div>
    </div>
    <p class="hint">For fixtures that act differently with another frame shape (e.g. strobe timing). Back to automatic after a restart.</p>
  </div>
  </div>

  <div class="card" id="deckCard" style="display:none">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Stream Deck</h2>
    <div class="tiles">
      <div class="status-item"><span>Deck</span><span id="dkState">…</span></div>
      <div class="status-item"><span>Model</span><span id="dkModel">—</span></div>
      <div class="status-item"><span>Serial · firmware</span><span id="dkSerial">—</span></div>
      <div class="status-item"><span>Brightness</span><span id="dkBr">—</span></div>
      <div class="status-item"><span>Keys held</span><span id="dkKeys">—</span></div>
      <div class="status-item"><span>Presses · last key</span><span id="dkPress">—</span></div>
      <div class="status-item"><span>One key image</span><span id="dkKey">—</span></div>
      <div class="status-item"><span>All 15 keys</span><span id="dkFull">—</span></div>
      <div class="status-item"><span>USB errors</span><span id="dkErr">—</span></div>
    </div>
    <p class="hint" id="dkMsg"></p>
    <pre id="dkLog" style="font-size:12px;line-height:1.4;white-space:pre-wrap;word-break:break-word;background:#1b222c;border-radius:8px;padding:8px 10px;margin:10px 0;color:#b8c2cc"></pre>
    <p class="hint">Keys are numbered 1-15, left to right from the top row. The deck plugs into this board's USB-C port, powered from the shield's 5 V terminal.</p>
  </div>


</div>
<script src="/faders.js?v=)rawliteral" FW_VERSION R"rawliteral("></script>
<script>
const $=id=>document.getElementById(id);
function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';window.scrollTo(0,0);}
async function post(url,data){return fetch(url,{method:'POST',body:new URLSearchParams(data)});}
let st=null, pending={}, ws=null, names=null;
const strips=Strips($('sliders'),$('layout'),(i,v)=>{ pending[st.start+i]=v; });
// Channel names from Settings show for channels inside the scene range.
// Each visit starts the test faders at the scenes' first channel.
fetch('/api/settings/dmx').then(r=>r.json()).then(s=>{ names=s; if(st&&st.start==s.first) build(st.start); act('/api/dmx/start',{ch:s.first}); }).catch(()=>{});
function build(start){
  const lbl=[...Array(16)].map((_,i)=>{ const ch=start+i, k=names?ch-names.first:-1;
    return {ch, name:(names&&k>=0&&k<16)?names.names[k]:''}; });
  strips.build(lbl);
}
// Slider moves go out over the live connection, newest value per channel, every 40 ms.
setInterval(()=>{
  if(!ws||ws.readyState!==1) return;
  for(const ch in pending){ ws.send(ch+'='+pending[ch]); delete pending[ch]; }
},40);
function setFrame(){ act('/api/dmx/frame',{slots:$('tslots').value,period:$('tper').value}); }
function show(s){
  if(!st||st.start!=s.start){ build(s.start); if(document.activeElement!==$('start')) $('start').value=s.start; }
  st=s;
  $('on').checked=!s.forced;
  $('mode').innerHTML=s.mode=='console'?'<span class="badge">Console in control</span>':
    s.mode=='off'?'<span class="badge warn">Forced off</span>':'<span class="badge ok">Presets</span>';
  $('fps').textContent=s.on?s.fps.toFixed(1):'—';
  $('slots').textContent=s.slots;
  if(document.activeElement!==$('tslots')) $('tslots').value=String(s.tslots||0);
  if(document.activeElement!==$('tper')) $('tper').value=String(s.tper||0);
  // In Console mode the faders show the console's levels, read-only.
  const con=s.mode=='console';
  $('consHint').style.display=con?'':'none';
  for(let i=0;i<16;i++){
    // The walk channel shows what is actually sent (full); its own level comes back after.
    const w=s.walk===s.start+i&&!con;
    if(strips.held()!==i && !((s.start+i) in pending)) strips.set(i,con?s.in.levels[i]:w?255:s.levels[i]);
    strips.mark(i,'walk',w); strips.lock(i,w||con);
  }
  $('walkBtn').textContent=s.walk?'Stop walk (now Ch '+s.walk+')':'Channel walk';
  const n=s.in, live=n.age>=0&&n.age<1000;
  $('inSig').innerHTML=live?'<span class="badge ok">receiving</span>':n.age<0?'<span class="badge warn">none yet</span>':
    '<span class="badge warn">lost '+Math.round(n.age/1000)+' s ago</span>';
  $('inFps').textContent=live?n.fps.toFixed(1)+' / '+n.slots:'—';
  $('inErr').textContent=n.bad+' / '+n.err;
  showDeck(s.deck);
}
function showDeck(d){
  $('deckCard').style.display=d&&d.sup?'':'none';
  if(!d||!d.sup) return;
  const ST={starting:'<span class="badge warn">starting</span>',waiting:'<span class="badge warn">not connected</span>',
    ready:'<span class="badge ok">connected</span>',other:'<span class="badge warn">other device</span>',error:'<span class="badge warn">error</span>'};
  $('dkState').innerHTML=ST[d.st]||d.st;
  $('dkModel').textContent=d.on?d.model+' ('+d.pid+')':'—';
  $('dkSerial').textContent=d.on?(d.serial||'?')+' · '+(d.fw||'?'):'—';
  $('dkBr').textContent=d.br+'%';
  const held=[]; for(let k=0;k<15;k++) if(d.keys&(1<<k)) held.push(k+1);
  $('dkKeys').textContent=held.length?held.join(', '):'none';
  $('dkPress').textContent=d.presses+(d.last>=0?' · key '+(d.last+1):'')+(d.on&&d.poll?' (polling)':'');
  $('dkKey').textContent=d.keyMs?d.keyMs+' ms ('+(d.jpg/1024).toFixed(1)+' KB)':'—';
  $('dkFull').textContent=d.fullMs?d.fullMs+' ms':'—';
  $('dkErr').textContent=d.err;
  $('dkMsg').textContent=d.msg||'';
  $('dkLog').textContent=(d.log||[]).join('\n')||'(no USB messages yet)';
}
// Live connection: the device pushes every change. Reconnects on its own.
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>lostContact(false);
  ws.onmessage=e=>{ try{ show(JSON.parse(e.data)); }catch(x){} };
  ws.onclose=()=>{
    // If signed out, this request takes you to the sign-in page.
    fetch('/api/dmx').catch(()=>{}).finally(()=>{ if(ws.readyState!==1) lostContact(true); });
    setTimeout(connect,1500);
  };
}
async function act(url,data){ const r=await post(url,data); if(r.ok) show(await r.json()); }
function setOut(){ act('/api/dmx/output',{on:$('on').checked?'1':'0'}); }
function setStart(){ const v=parseInt($('start').value); if(!(v>=1&&v<=497)){msg('Use a channel from 1 to 497.',false);return;} act('/api/dmx/start',{ch:v}); }
function all_(v){ act('/api/dmx/all',{v}); }
function walk(){ act('/api/dmx/walk',{on:st&&st.walk?'0':'1',ms:2000}); }
connect();
</script></body></html>)rawliteral";


const char RESTORE_JS[] PROGMEM = R"rawliteral(
// Shared by the Firmware / Backup page and the first-run Setup page.
// Restores a backup file by replaying it through the normal settings APIs.
// ui: {msg(text,ok), note(text), firstRun, setupPw} where setupPw() returns
// a new admin password (first run, backup without passwords) or null.
async function restoreBackup(f,ui){
  if(!f) return false;
  const msg=ui.msg, note=ui.note||(()=>{});
  const post=async(url,data)=>{const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};};
  let b; try{ b=JSON.parse(await f.text()); }catch(e){ msg('That file isn\'t a backup (not readable).',false); return false; }
  if(b.app!==")rawliteral" APP_NAME R"rawliteral(" || !Array.isArray(b.scenes) || !b.settings){ msg('That file isn\'t a backup from this kind of device.',false); return false; }
  if(b.format>1){ msg('That backup is from newer firmware. Update this device first, then restore.',false); return false; }
  let pw=null;
  if(ui.firstRun && !b.secrets){
    pw=ui.setupPw();
    if(pw===null){ msg('This backup has no passwords in it. Fill in a new admin password above, then press Restore again.',false); return false; }
  }
  const what='scenes, channel names and settings'+(b.secrets?', plus Wi-Fi ('+b.secrets.ssid+'), the device name ('+b.host+') and the sign-in passwords':'');
  if(!confirm('Restore '+what+' from '+f.name+'?'+(ui.firstRun?'':' This replaces what is on the device now.'))) return false;
  try{
    if(ui.firstRun){
      note('Signing in…');
      const r=b.secrets ? await post('/api/setup/restore',{admin:b.secrets.admin,oper:b.secrets.oper})
                        : await post('/api/setup',{pw});
      if(!r.ok) throw r.text;
    }
    note('Restoring settings…');
    const s=b.settings, d={first:s.first,fade:s.fade,fast:s.fast,slow:s.slow,mstep:s.mstep,hback:s.hback,blinks:s.blinks,bgrey:s.bgrey}; if(s.pwron!=null) d.pwron=s.pwron;
    s.names.forEach((n,i)=>d['n'+i]=n);
    let r=await post('/api/settings/dmx',d); if(!r.ok) throw r.text;
    for(const sc of b.scenes){
      if(sc.n<2) continue;                                  // scene 1 (Off) is fixed
      note('Restoring scene '+sc.n+'…');
      r=await post('/api/scenes/save',{n:sc.n,name:sc.name,levels:sc.levels.join(','),fade:sc.fade==null?'':sc.fade,op:sc.op?'1':'0'});
      if(!r.ok) throw 'Scene '+sc.n+': '+r.text;
    }
    r=await post('/api/settings/ui',{accent:b.accent||''}); if(!r.ok) throw r.text;
    if(b.deckMaxBright){ const dk={maxBright:b.deckMaxBright}; if(b.deckCorner!=null) dk.corner=b.deckCorner;
      r=await post('/api/settings/deck',dk); if(!r.ok) throw r.text; }
    const sec={statpub:b.statusPublic?'1':'0'};
    if(b.secrets) Object.assign(sec,{admin:b.secrets.admin,oper:b.secrets.oper,host:b.host,ssid:b.secrets.ssid,pass:b.secrets.pass});
    r=await post('/api/restore/secrets',sec); if(!r.ok) throw r.text;
    note('');
    msg('Restored from '+f.name+'.'+(b.secrets&&b.secrets.ssid?' The device is joining the Wi-Fi network "'+b.secrets.ssid+'"'+(ui.firstRun?' and its hotspot will close. Reconnect your phone to that network, then':'. If the network or device name changed,')+' find it at http://'+b.host+'.local/ (sign in with the backup\'s admin password).':''),true);
    return true;
  }catch(e){ note(''); msg('Restore stopped: '+e,false); return false; }
}
)rawliteral";


// Shared fader strips: DMX Test page and scene editor.
const char FADERS_JS[] PROGMEM = R"rawliteral(
// ESP32-DMX-Deck fader strips. SPDX-License-Identifier: GPL-3.0-or-later
// Strips(box, layoutBar, onChange) -> {build(labels), set(i,v), values(), held(), lock(i,on), mark(i,cls,on)}
// Like a physical fader: grab the round handle and slide it; touches elsewhere
// scroll the page. Moving your finger away from the fader while dragging gives
// 1/2, 1/4, 1/8 speed. Layout: rows (phone) or columns as 1x16 / 2x8,
// Auto / Rows / Columns remembered per browser.
function Strips(box,bar,onChange){
  const N=16, vals=new Array(N).fill(0), locked=new Array(N).fill(false), rows=[], faders=[];
  let held=-1, layout='auto';
  try{ layout=localStorage.getItem('faderLayout')||'auto'; }catch(e){}
  function apply(){
    const w=box.clientWidth, fit16=w>=16*50+15*4, fit8=w>=8*44+7*4;
    const cols=layout=='cols'||(layout=='auto'&&fit8);
    box.className='strips '+(cols?'cols'+(fit16?' c16':''):'rows');
    let k=40, g=52;
    if(cols){ const n=fit16?16:8, pitch=(w-(n-1)*4)/n; k=Math.max(22,Math.min(40,pitch-8)); g=Math.min(1.5*k,pitch); }
    else { k=w<500?32:40; g=k+4; }
    box.style.setProperty('--k',k+'px'); box.style.setProperty('--g',g+'px');
    if(bar) bar.querySelectorAll('button').forEach(b=>b.className=b.dataset.l==layout?'on':'');
  }
  if(bar) bar.querySelectorAll('button').forEach(b=>b.onclick=()=>{
    layout=b.dataset.l; try{ localStorage.setItem('faderLayout',layout); }catch(e){} apply(); });
  window.addEventListener('resize',apply);
  const esc=t=>{const d=document.createElement('div');d.textContent=t;return d.innerHTML;};
  function build(labels){
    box.innerHTML=labels.map(l=>`<div class="strip"><div class="lbl"><span class="num">${l.name?l.ch:''}</span>`+
      `<span class="nm">${l.name?esc(l.name):'Ch '+l.ch}</span></div>`+
      `<div class="fader"><div class="fill"></div><div class="knob"></div></div><span class="v">0</span></div>`).join('');
    box.querySelectorAll('.strip').forEach((row,i)=>{ rows[i]=row; faders[i]=row.querySelector('.fader'); drag(i); set(i,vals[i]); });
    apply();
  }
  function set(i,v){ vals[i]=v; if(!rows[i]) return; faders[i].style.setProperty('--f',v/255); rows[i].querySelector('.v').textContent=v; }
  function drag(i){
    const el=faders[i], num=rows[i].querySelector('.num');
    let d=null, numText='';
    const gainFor=off=>{ off=Math.abs(off); return off<50?1:off<110?2:off<170?4:8; };
    el.onpointerdown=e=>{
      if(locked[i]||!e.target.closest('.knob')) return;
      const cols=box.classList.contains('cols'), r=el.getBoundingClientRect();
      d={id:e.pointerId,cols,x:e.clientX,y:e.clientY,v:vals[i],
         mid:cols?r.left+r.width/2:r.top+r.height/2, len:(cols?r.height:r.width)-el.querySelector('.knob').offsetWidth};
      numText=num.textContent; held=i; el.setPointerCapture(e.pointerId);
    };
    el.onpointermove=e=>{
      if(!d||e.pointerId!==d.id) return;
      const along=d.cols?d.y-e.clientY:e.clientX-d.x, g=gainFor((d.cols?e.clientX:e.clientY)-d.mid);
      d.v=Math.max(0,Math.min(255,d.v+along*255/d.len/g)); d.x=e.clientX; d.y=e.clientY;
      num.textContent=g>1?'1/'+g+'×':numText;
      const v=Math.round(d.v);
      if(v!=vals[i]){ set(i,v); onChange(i,v); }
    };
    el.onpointerup=el.onpointercancel=()=>{ if(d) num.textContent=numText; d=null; if(held===i) held=-1; };
  }
  return { build, set, values:()=>vals.slice(), held:()=>held,
    lock:(i,on)=>{ locked[i]=on; if(rows[i]) rows[i].classList.toggle('locked',on); },
    mark:(i,cls,on)=>{ if(rows[i]) rows[i].classList.toggle(cls,on); } };
}
)rawliteral";


const char SETTINGS_PAGE[] PROGMEM = PAGE_HEAD("Settings - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div class="topbar">
    <a class="touch-button secondary home-btn" href="/" title="Home" aria-label="Home">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg></a>
    <h1>Settings</h1>
  </div>
  <div id="msg" class="status"></div>
  <div class="card-cols">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Scenes</h2>
    <div class="form-group">
      <label for="first">First DMX channel for scenes</label>
      <input type="number" id="first" min="1" max="497" inputmode="numeric">
      <p class="hint" id="firstHint">Scenes use this channel and the 15 after it.</p>
    </div>
    <div class="form-group">
      <label for="mstep">Master step (%)</label>
      <input type="number" id="mstep" min="1" max="50" step="1" inputmode="numeric">
      <p class="hint">How much Master − / + changes the whole stage per press.</p>
    </div>
    <p class="ed-note autonote"></p>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Fades</h2>
    <div class="form-group">
      <label for="fade">Default fade time (seconds)</label>
      <input type="number" id="fade" min="0" max="60" step="0.1" data-bstep="0.5" inputmode="decimal">
      <p class="hint">Used by scenes without their own fade time, when the Fade key is on Normal. 0 = instant.</p>
    </div>
    <div class="form-group">
      <label for="fast">Fast fade (seconds)</label>
      <input type="number" id="fast" min="0" max="60" step="0.1" data-bstep="0.5" inputmode="decimal">
    </div>
    <div class="form-group">
      <label for="slow">Slow fade (seconds)</label>
      <input type="number" id="slow" min="0" max="60" step="0.1" data-bstep="0.5" inputmode="decimal">
      <p class="hint">The Fade key cycles Fast / Normal / Slow for every scene recall.</p>
    </div>
    <p class="ed-note autonote"></p>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Power-up and console hand-off</h2>
    <div class="form-group">
      <label for="pwron">At power-up</label>
      <select id="pwron">
        <option value="1">Fade back to the last scene</option>
        <option value="0">Start at scene 1 (Off)</option>
      </select>
      <p class="hint">After a power cut the lights come back to the last scene and master level. If the console is sending, it stays in control.</p>
    </div>
    <div class="form-group">
      <label for="hback">When the console stops sending</label>
      <select id="hback">
        <option value="0">Hold the console's last look</option>
        <option value="1">Fade to scene 1 (Off)</option>
        <option value="2">Go back to the last scene</option>
      </select>
      <p class="hint">The device takes over sending 1 s after the console stops (switched off or unplugged).</p>
    </div>
    <div class="form-group">
      <label for="blinks">Deck blinks when it takes over again</label>
      <input type="number" id="blinks" min="0" max="3" step="1" inputmode="numeric">
      <p class="hint">The whole deck goes dark and back. 0 turns it off.</p>
    </div>
    <p class="ed-note autonote"></p>
  </div>
  </div>
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Channel names</h2>
    <p class="hint">Shown on the faders instead of channel numbers, e.g. "Choir L". Up to 12 characters; long names wrap to two lines. Leave blank to show the number.</p>
    <div class="names" id="names"></div>
    <button class="touch-button" onclick="save()">Save channel names</button>
  </div>
  <div class="card-cols">
  <div class="card">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Appearance</h2>
    <div class="status-item"><span>Accent colour</span>
      <input type="color" id="accent" style="width:72px;height:44px;border:0;background:none;padding:0" oninput="pickAccent()"></div>
    <div class="form-group">
      <label for="accentHex">Hex code</label>
      <input type="text" id="accentHex" maxlength="7" autocapitalize="none" autocomplete="off" placeholder="#4a8fcc" oninput="typeAccent()">
      <p class="hint">Buttons, faders and highlights. Pick a colour, or type a hex code like #4395d1. Default is #4a8fcc.</p>
    </div>
    <div class="btn-row" style="margin-top:10px">
      <button class="touch-button" onclick="saveAccent()">Save colour</button>
      <button class="touch-button secondary" onclick="resetAccent()">Default</button>
    </div>
  </div>
  <div class="card" id="deckcard">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Stream Deck</h2>
    <div class="form-group">
      <label for="maxBright">Maximum brightness (%)</label>
      <input type="number" id="maxBright" min="10" max="100" step="10" inputmode="numeric">
      <p class="hint">The brightest the Deck + key goes. Above about 50 % the deck gets glaring in a dark room and hardly looks brighter.</p>
    </div>
    <div class="form-group">
      <label for="corner">Rounded corners on coloured keys (px)</label>
      <input type="number" id="corner" min="0" max="20" step="2" inputmode="numeric">
      <p class="hint">Draws coloured keys as a rounded tile so the colour follows the rounded keycap. 0 = square. Default 10.</p>
    </div>
    <p class="ed-note" id="deckNote"></p>
    <div class="status-item" style="margin-top:14px"><span>Allow password reset from the deck</span>
      <label class="toggle-switch"><input type="checkbox" id="deckReset" onchange="setDeckReset()"><span class="toggle-slider"></span></label></div>
    <p class="hint">For a forgotten admin password: hold <b>Lock</b> and <b>Status</b> on the deck while switching the device on, and keep holding about 15 seconds. Clears the passwords and signs everyone out; Wi-Fi, scenes and settings stay. Off (the default): re-flash over USB and restore a backup instead.</p>
  </div>
  <div class="card" id="device">
    <h2 style="color:#2c3e50;border-color:#ecf0f1">Device</h2>
    <p class="hint">Factory reset erases every setting: Wi-Fi, device name, passwords, sign-ins, scenes and channel names. The firmware stays. The device restarts with its open setup hotspot.</p>
    <button class="touch-button danger" onclick="factoryReset()">Factory reset…</button>
  </div>
  </div>
  </div>
</div>
<script>
const $=id=>document.getElementById(id);
function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';window.scrollTo(0,0);}
let saved=null;          // settings as last saved on the device
function show(s){
  saved=s;
  $('first').value=s.first; $('fade').value=s.fade;
  $('fast').value=s.fast; $('slow').value=s.slow; $('mstep').value=s.mstep;
  $('hback').value=s.hback; $('blinks').value=s.blinks; $('pwron').value=s.pwron;
  $('names').innerHTML=s.names.map((n,i)=>`<div class="form-group"><label for="n${i}">Ch ${i+1} <small>(DMX ${s.first+i})</small></label>`+
    `<input type="text" id="n${i}" maxlength="12" autocomplete="off"></div>`).join('');
  s.names.forEach((n,i)=>$('n'+i).value=n);
}
async function load(){ try{ show(await (await fetch('/api/settings/dmx')).json()); }catch(e){} }
// Scenes, Fades and Console hand-off save themselves a moment after a change.
// Channel names keep their own Save button (several fields, typed together).
const AUTO=['first','mstep','fade','fast','slow','hback','blinks','pwron'];
let autoT=null;
function autoNote(t,ok){
  document.querySelectorAll('.autonote').forEach(n=>{ n.textContent=t; n.style.color=ok?'':'#ff8a80'; });
  if(ok) setTimeout(()=>document.querySelectorAll('.autonote').forEach(n=>{ if(n.textContent==t) n.textContent=''; }),2500);
}
function autoSave(){
  clearTimeout(autoT);
  autoT=setTimeout(async()=>{
    if(!saved||AUTO.some(id=>$(id).value==='')) return;
    const d={first:$('first').value,fade:$('fade').value,fast:$('fast').value,slow:$('slow').value,mstep:$('mstep').value,
             hback:$('hback').value,blinks:$('blinks').value,pwron:$('pwron').value};
    saved.names.forEach((n,i)=>d['n'+i]=n);          // names: as saved, not unsaved edits
    try{
      const r=await fetch('/api/settings/dmx',{method:'POST',body:new URLSearchParams(d)});
      if(!r.ok){ autoNote(await r.text(),false); return; }
      saved=await r.json();
      saved.names.forEach((n,i)=>{ const l=document.querySelector('label[for=n'+i+'] small'); if(l) l.textContent='(DMX '+(saved.first+i)+')'; });
      autoNote('Saved.',true);
    }catch(e){ autoNote('Not saved: no answer from the device.',false); }
  },700);
}
AUTO.forEach(id=>{ $(id).addEventListener('change',autoSave); $(id).addEventListener('input',autoSave); });
async function save(){
  const d={first:$('first').value,fade:$('fade').value,fast:$('fast').value,slow:$('slow').value,mstep:$('mstep').value,
           hback:$('hback').value,blinks:$('blinks').value,pwron:$('pwron').value};
  for(let i=0;i<16;i++) d['n'+i]=$('n'+i).value;
  const r=await fetch('/api/settings/dmx',{method:'POST',body:new URLSearchParams(d)});
  if(!r.ok){ msg(await r.text(),false); return; }
  show(await r.json()); msg('Channel names saved.',true);
}
async function post(url,data){const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};}
async function factoryReset(){
  const c=prompt('This erases ALL settings, including Wi-Fi. Type RESET to confirm.');
  if(c===null)return;
  const r=await post('/api/users/factoryreset',{confirm:c.trim().toUpperCase()});
  if(!r.ok){msg(r.text,false);return;}
  msg('Erasing and restarting. Join the )rawliteral" APP_HOTSPOT_PREFIX R"rawliteral(… hotspot and open http://192.168.4.1/ to set it up again.',true);
}
load();
let accentDefault='#4a8fcc';
function previewAccent(){ document.documentElement.style.setProperty('--accent',$('accent').value); }
function pickAccent(){ $('accentHex').value=$('accent').value; previewAccent(); }
function typeAccent(){
  let v=$('accentHex').value.trim(); if(v&&v[0]!='#') v='#'+v;
  if(/^#[0-9a-f]{6}$/i.test(v)){ $('accent').value=v.toLowerCase(); previewAccent(); }
}
async function loadDeck(){ try{ const d=await (await fetch('/api/settings/deck')).json(); $('maxBright').value=d.maxBright; $('corner').value=d.corner; }catch(e){} }
let deckT=null;
function saveDeck(){
  clearTimeout(deckT);
  deckT=setTimeout(async()=>{
    if($('maxBright').value===''||$('corner').value==='') return;
    try{ const r=await fetch('/api/settings/deck',{method:'POST',body:new URLSearchParams({maxBright:$('maxBright').value,corner:$('corner').value})});
      const d=await r.json(); $('maxBright').value=d.maxBright; $('corner').value=d.corner; $('deckNote').textContent='Saved.'; setTimeout(()=>$('deckNote').textContent='',2500);
    }catch(e){ $('deckNote').textContent='Not saved: no answer from the device.'; }
  },700);
}
loadDeck();
['maxBright','corner'].forEach(id=>{ $(id).addEventListener('change',saveDeck); $(id).addEventListener('input',saveDeck); });
async function loadRecovery(){ try{ $('deckReset').checked=(await (await fetch('/api/settings/recovery')).json()).deckReset; }catch(e){} }
async function setDeckReset(){
  const on=$('deckReset').checked;
  if(on&&!confirm('Anyone at the deck who switches the device off and on while holding Lock + Status could then clear the passwords. Allow it?')){ $('deckReset').checked=false; return; }
  try{ $('deckReset').checked=(await (await fetch('/api/settings/recovery',{method:'POST',body:new URLSearchParams({deckReset:on?'1':'0'})})).json()).deckReset; }catch(e){}
}
loadRecovery();
async function loadAccent(){ try{ const u=await (await fetch('/api/settings/ui')).json(); accentDefault=u.default; $('accent').value=u.accent; $('accentHex').value=u.accent; }catch(e){} }
async function saveAccent(){
  const r=await fetch('/api/settings/ui',{method:'POST',body:new URLSearchParams({accent:$('accent').value})});
  msg(r.ok?'Accent colour saved.':await r.text(),r.ok);
}
function resetAccent(){ $('accent').value=accentDefault; $('accentHex').value=accentDefault; previewAccent(); saveAccent(); }
loadAccent();
</script></body></html>)rawliteral";


const char SCENES_PAGE[] PROGMEM = PAGE_HEAD("Scenes - " APP_NAME) R"rawliteral(
<body><div class="container">
  <div class="topbar">
    <a class="touch-button secondary home-btn" href="/" title="Home" aria-label="Home">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white"><path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg></a>
    <h1>Scenes</h1>
  </div>
  <div class="banner-slot">
  <div id="msg" class="status"></div>
  <div class="status warn-box" id="outWarn" style="display:none">DMX output is forced off on the DMX Test page, so nothing reaches the lights.
    <button class="touch-button" id="outOnBtn" style="display:none;margin-top:10px" onclick="outputOn()">Turn output on</button>
    <span id="outOnHint"> Ask an admin to switch it on.</span></div>
  <div class="status console-box" id="conBox" style="display:none">The console is in control. The deck is paused until it stops sending.</div>
  <div class="status held-box" id="heldBox" style="display:none">The console was disconnected. Holding its last look; tap a scene to change.</div>
  <div class="status warn-box" id="lockBox" style="display:none">Locked. <span id="lockHint">Hold Lock on the deck 2 s to unlock.</span></div>
  <div class="status console-box" id="ghost" style="visibility:hidden" aria-hidden="true">The console is in control. The deck is paused until it stops sending.</div>
  </div>

  <div class="card-cols scene-cols">
  <div class="card deck-card">
  <div id="list" class="deck"></div>
  <div class="deck-bar">
    <span class="hint" style="color:#cfd5dd">Tap a scene to recall it, like on the deck.</span>
    <div class="row" id="editSw" style="display:none;gap:8px;color:#fff;flex:none">
      <span>Edit scenes</span>
      <label class="toggle-switch"><input type="checkbox" id="editMode" onchange="editModeChanged()"><span class="toggle-slider"></span></label>
    </div>
  </div>
  </div>

  <div class="card" id="editor" style="display:none">
    <h2 style="color:#2c3e50;border-color:#ecf0f1"><span id="edTitle"></span> <span id="dirty" class="dirty" title="Unsaved changes" style="display:none">●</span></h2>
    <div class="row" style="align-items:flex-start;gap:14px">
      <div class="key" id="keyPrev"></div>
      <div class="form-group" style="flex:1">
        <label for="name">Name (shown on the deck key)</label>
        <input type="text" id="name" maxlength="14" autocomplete="off">
        <p class="hint">Up to 14 characters; wraps to two lines on the key.</p>
      </div>
    </div>
    <div class="status-item"><span>Preview on stage</span>
      <label class="toggle-switch"><input type="checkbox" id="prev" onchange="setPreview()"><span class="toggle-slider"></span></label></div>
    <p class="hint" id="prevHint">Off: you're editing blind and the stage doesn't change. On: the lights follow the faders; switching it off or cancelling puts the stage back.</p>
    <div class="seg" id="layout" style="margin:10px 0 14px">
      <button data-l="auto">Auto</button><button data-l="rows">Rows</button><button data-l="cols">Columns</button>
    </div>
    <div id="faders" class="strips rows"></div>
    <div class="btn-row" style="margin-top:14px">
      <button class="touch-button secondary" onclick="capture()">Capture Ext Mixer</button>
      <select id="copyFrom" onchange="copyFrom()" style="flex:1;min-width:140px"></select>
    </div>
    <p class="ed-note" id="edNote"></p>
    <div class="form-group" style="margin-top:8px">
      <label for="fadeT">Fade time (seconds)</label>
      <input type="number" id="fadeT" min="0" max="60" step="0.1" data-bstep="0.5" inputmode="decimal">
      <p class="hint" id="fadeHint"></p>
    </div>
    <label class="row" id="opRow" style="justify-content:space-between;cursor:pointer;margin-bottom:14px">
      <span>Operators can edit this scene</span>
      <input type="checkbox" id="opEdit" onchange="markDirty()" style="width:28px;height:28px;flex:none">
    </label>
    <div class="btn-row">
      <button class="touch-button" onclick="save()">Save</button>
      <button class="touch-button secondary" onclick="closeEditor(true)">Cancel</button>
    </div>
  </div>
  </div>
</div>
<script src="/faders.js?v=)rawliteral" FW_VERSION R"rawliteral("></script>
<script>
const $=id=>document.getElementById(id);
const esc=t=>{const d=document.createElement('div');d.textContent=t;return d.innerHTML;};
function msg(t,ok){const m=$('msg');m.textContent=t;m.className='status '+(ok?'success':'error');m.style.display='block';$('ghost').style.display='none';window.scrollTo(0,0);}
async function post(url,data){return fetch(url,{method:'POST',body:new URLSearchParams(data)});}
let data=null, ed=null, ws=null, pending={}, snapshot=null;
const strips=Strips($('faders'),$('layout'),(i,v)=>{ markDirty(); if($('prev').checked) pending[data.settings.first+i]=v; });

function keyHtml(name,active){ return `<div class="key${active?' active':''}">${esc(name)}</div>`; }
function fadeText(f){ return f==null?'default fade ('+data.settings.fade.toFixed(1)+' s)':'fade '+f.toFixed(1)+' s'; }
// The page mirrors the 15-key deck (5x3, same order). Deck brightness works with a deck connected;
// Lock: admins tap it here; on the deck it's held 2 s.
const LAYOUT=['s1','s2','s3','s4','s5','s6','s7','s8','m-','m+','b-','b+','fade','lock','ip'];
const OTHER={'m-':'Master −','m+':'Master +','b-':'Deck −','b+':'Deck +','fade':'Fade','lock':'Lock','ip':'Status'};
// Every key shows exactly what the deck shows: the device sends each key's
// text and colours (data.faces), the same ones it draws on the real keys.
function face(i,k){
  const f=data.faces&&data.faces[i];
  if(!f) return {html:esc(OTHER[k]||''),style:''};
  const lines=f[0].replace(/ -(\n|$)/,' −$1').replace(/ \+(\n|$)/,' +$1').split('\n');
  return {html:esc(lines[0])+(lines.length>1?'<small>'+lines.slice(1).map(esc).join(' ')+'</small>':''),
          style:`background:${f[1]};color:${f[2]};border-color:${f[1]=='#000000'?'#2a2f36':f[1]}`};
}
function render(){
  const con=data.mode=='console';
  $('outWarn').style.display=data.forced&&!con?'block':'none';
  $('conBox').style.display=con?'block':'none';
  $('heldBox').style.display=data.held&&!con?'block':'none';
  // An invisible banner holds the space when none is showing, so the deck never moves.
  const locked=data.locked, lockedOut=locked&&data.role!='admin';
  $('lockBox').style.display=locked&&!con?'block':'none';
  $('lockHint').textContent=data.role=='admin'?'Operators can\'t change the lights. Tap Locked to unlock.':'Hold Lock on the deck 2 s to unlock, or ask an admin.';
  $('ghost').style.display=['outWarn','conBox','heldBox','lockBox','msg'].some(id=>getComputedStyle($(id)).display!='none')?'none':'block';
  $('outOnBtn').style.display=data.role=='admin'?'':'none';   // temporary until automatic switching (2d)
  $('outOnHint').style.display=data.role=='admin'?'none':'';
  const editable=data.scenes.some(s=>s.edit)&&!lockedOut;
  if(!editable&&$('editMode').checked){ $('editMode').checked=false; if(ed) closeEditor(true); }
  $('editSw').style.display=editable?'':'none';
  const editing=editable&&$('editMode').checked;
  $('list').className='deck'+(editing?' editing':'')+(con&&!editing?' console':'');
  $('list').innerHTML=LAYOUT.map((k,i)=>{
    const fc=face(i,k);
    // Locked: the device's key faces stay normal for admins; operators see them greyed.
    if(lockedOut&&(k[0]=='s'||k=='m-'||k=='m+'||k=='fade'))
      fc.style=k[0]=='s'?'background:#101010;color:#5a5a5a;border-color:#2a2f36':'background:#1f2a38;color:#4a4f57;border-color:#1f2a38';
    if(k[0]=='s'){
      const s=data.scenes[+k.slice(1)-1];
      const cls=['dkey',editing?(s.edit?'can':'no'):'',ed&&ed.n==s.n?'cur':''].join(' ');
      const title=editing?(s.edit?'Edit':s.n==1?'Fixed':'Admin only'):'Recall';
      return `<button class="${cls}" style="${editing?'':fc.style}" onclick="keyTap(${s.n})" title="${title}">${esc(s.name)}</button>`;
    }
    if(k=='ip') return `<a class="dkey other stkey" style="${fc.style}" href="/" title="Status">${fc.html}</a>`;
    if(k=='m-'||k=='m+') return `<button class="dkey fn" style="${fc.style}" onclick="fnKey('m=${k=='m+'?1:-1}')">${fc.html}</button>`;
    if(k=='b-'||k=='b+'){                 // deck brightness: works whenever a deck is connected
      if(!data.dk||!data.dk.on) return `<button class="dkey other" disabled title="No deck connected">${OTHER[k]}</button>`;
      return `<button class="dkey fn" style="${fc.style}" onclick="deckKey('b=${k=='b+'?1:-1}')">${fc.html}</button>`;
    }
    if(k=='fade') return `<button class="dkey fn" style="${fc.style}" onclick="fnKey('f=1')" title="${data.fmode}">${fc.html}</button>`;
    if(k=='lock'){                       // admins can lock / unlock here; on the deck: hold 2 s
      if(data.role=='admin') return `<button class="dkey fn" style="${fc.style}" onclick="lockKey()" title="${locked?'Unlock':'Lock'}">${fc.html}</button>`;
      return `<button class="dkey other" style="${fc.style}" disabled title="Hold Lock on the deck for 2 s">${fc.html}</button>`;
    }
    return `<button class="dkey other" style="${fc.style}" disabled>${fc.html}</button>`;
  }).join('');
}
// Switching Edit scenes off closes the editor (asking first if there are unsaved changes).
function editModeChanged(){
  if(!$('editMode').checked && ed){
    if($('dirty').style.display!='none' && !confirm('Discard your unsaved changes to this scene?')){ $('editMode').checked=true; return; }
    closeEditor(true);
  }
  render();
}
async function outputOn(){ const r=await post('/api/dmx/output',{on:'1'}); if(r.ok){ data.forced=false; render(); } }
// Hand-back from the console: the whole deck goes dark and back, like the real one.
function blinkKeys(){
  const n=data.settings.blinks, el=$('list');
  if(!n) return;
  let i=0;
  const step=()=>{
    el.style.opacity=i%2==0?'0.08':'';
    if(++i<n*2) setTimeout(step,200);
  };
  step();
}
function deckKey(cmd){ if($('editMode').checked) return; if(ws&&ws.readyState===1) ws.send(cmd); }
function fnKey(cmd){ if($('editMode').checked||data.mode=='console'||(data.locked&&data.role!='admin')) return; if(ws&&ws.readyState===1) ws.send(cmd); }
function lockKey(){
  if(!data.locked&&!confirm('Lock the deck? Scenes, Master and Fade stop responding on the deck and for operators here, until it is unlocked.')) return;
  if(ws&&ws.readyState===1) ws.send('l='+(data.locked?0:1));
}
function keyTap(n){
  if($('editMode').checked){ if(data.scenes[n-1].edit) openEditor(n); return; }   // editing works in Console mode too
  if(data.mode=='console'||(data.locked&&data.role!='admin')) return;
  recall(n);
}
async function load(){ try{ data=await (await fetch('/api/scenes')).json(); render(); }catch(e){} }
async function recall(n){
  if(ed&&$('prev').checked&&$('dirty').style.display!='none'&&!confirm('Recalling a scene replaces the preview of your unsaved edits. Continue?')) return;
  if(ed&&$('prev').checked){ $('prev').checked=false; snapshot=null; }
  if(ws&&ws.readyState===1){ ws.send('r='+n); return; }      // instant; the device pushes the new state
  const r=await post('/api/scenes/recall',{n}); if(r.ok){ data=await r.json(); render(); }
}
// Messages about the editor show inside it, so the page doesn't jump to the top.
let noteT=null;
function note(t){ $('edNote').textContent=t; clearTimeout(noteT); noteT=setTimeout(()=>$('edNote').textContent='',3000); }

// ---- editor ----
function labels(){ return data.settings.names.map((nm,i)=>({ch:data.settings.first+i,name:nm})); }
function openEditor(n){
  if(ed) closeEditor(true);
  const s=data.scenes[n-1]; ed={n};
  $('edTitle').textContent='Edit scene '+n;
  $('name').value=s.name; $('fadeT').value=s.fade==null?'':s.fade;
  $('fadeHint').textContent='Blank = default ('+data.settings.fade.toFixed(1)+' s).';
  $('fadeT').placeholder=data.settings.fade.toFixed(1);
  $('opRow').style.display=data.role=='admin'?'':'none'; $('opEdit').checked=s.op;
  $('copyFrom').innerHTML='<option value="">Copy levels from…</option>'+
    data.scenes.filter(x=>x.n!=n).map(x=>`<option value="${x.n}">${x.n}. ${esc(x.name)}</option>`).join('');
  $('prev').checked=false; snapshot=null; pending={};
  $('editor').style.display='block';
  render();
  strips.build(labels()); s.levels.forEach((v,i)=>strips.set(i,v));
  updateKey(); $('dirty').style.display='none';
  $('editor').scrollIntoView({behavior:'smooth'});
}
function closeEditor(restore){
  if(restore && snapshot) sendLevels(snapshot);     // put the stage back after a preview
  ed=null; snapshot=null; $('prev').checked=false; $('editor').style.display='none'; if(data) render();
}
function markDirty(){ if(ed) $('dirty').style.display=''; }
function updateKey(){ $('keyPrev').textContent=$('name').value||' '; }
$('name').oninput=()=>{ updateKey(); markDirty(); };
$('fadeT').oninput=markDirty;
function setLevels(lv){ lv.forEach((v,i)=>strips.set(i,v)); markDirty(); if($('prev').checked) sendLevels(lv); }
function sendLevels(lv){ lv.forEach((v,i)=>pending[data.settings.first+i]=v); }
function capture(){ setLevels(data.stage); note('Captured the levels on stage now.'); }
function copyFrom(){ const n=+$('copyFrom').value; if(!n) return; setLevels(data.scenes[n-1].levels); $('copyFrom').value=''; }
async function setPreview(){
  if($('prev').checked){
    if(data.forced||data.mode=='console') note('DMX isn\'t being sent right now, so the preview won\'t reach the lights.');
    snapshot=data.stage.slice(); sendLevels(strips.values());
  } else if(snapshot){ sendLevels(snapshot); snapshot=null; }
}
async function save(){
  const d={n:ed.n,name:$('name').value,levels:strips.values().join(','),fade:$('fadeT').value};
  if($('prev').checked) d.activate='1';      // previewed on stage: it becomes the active scene
  if(data.role=='admin') d.op=$('opEdit').checked?'1':'0';
  const r=await post('/api/scenes/save',d);
  if(!r.ok){ note(await r.text()); return; }
  data=await r.json(); render(); snapshot=null; closeEditor(false);
  msg('Scene '+d.n+' saved.',true);
}

// Preview levels go out over the live connection every 40 ms.
setInterval(()=>{
  if(!ws||ws.readyState!==1) return;
  for(const ch in pending){ ws.send(ch+'='+pending[ch]); delete pending[ch]; }
},40);
// Live connection: recalls from any device (and later the deck) show at once.
function connect(){
  ws=new WebSocket('ws://'+location.host+'/ws');
  ws.onopen=()=>lostContact(false);
  ws.onmessage=e=>{
    let s; try{ s=JSON.parse(e.data); }catch(x){ return; }
    if(!data) return;
    data.stage=s.stage;
    if(s.sv!==data.sv){ load(); return; }                  // a scene or setting was saved somewhere
    const blink=s.hb>data.hb;
    const dk=s.deck&&{on:s.deck.on,br:s.deck.br};
    if(JSON.stringify(dk)!==JSON.stringify(data.dk)){ data.dk=dk; render(); }
    if(JSON.stringify(s.faces)!==JSON.stringify(data.faces)){ data.faces=s.faces; render(); }
    if(s.locked!==data.locked){ data.locked=s.locked; render(); }
    if(s.active!==data.active||s.forced!==data.forced||s.mode!==data.mode||s.held!==data.held||
       s.master!==data.master||s.fmode!==data.fmode||s.hb!==data.hb){
      Object.assign(data,{active:s.active,forced:s.forced,mode:s.mode,held:s.held,master:s.master,fmode:s.fmode,hb:s.hb});
      render();
      if(blink) blinkKeys();
    }
  };
  ws.onclose=()=>{
    fetch('/api/scenes').catch(()=>{}).finally(()=>{ if(ws.readyState!==1) lostContact(true); });
    setTimeout(connect,1500);
  };
}
load().then(connect);
</script></body></html>)rawliteral";
