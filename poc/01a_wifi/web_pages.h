// ESP32-DMX-Deck — web pages (Stage 1a)
// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include <Arduino.h>

#ifndef FW_VERSION
#define FW_VERSION "dev"
#endif

// Shared <head>; pages use /touch.css and fetch JSON from /api/*
#define PAGE_HEAD(title) \
  "<!DOCTYPE html><html><head><meta charset='UTF-8'>" \
  "<meta name='viewport' content='width=device-width, initial-scale=1.0'>" \
  "<meta name='apple-mobile-web-app-capable' content='yes'>" \
  "<title>" title "</title><link rel='stylesheet' href='/touch.css?v=" FW_VERSION "'></head>"

const char HOME_PAGE[] PROGMEM = PAGE_HEAD("DMX Deck") R"rawliteral(
<body><div class="container">
  <h1>DMX Deck</h1>

  <div class="card">
    <div class="status-item"><span>Wi-Fi</span><span id="mode">…</span></div>
    <div class="status-item"><span>Network</span><span id="ssid">…</span></div>
    <div class="status-item"><span>Address</span><span id="addr">…</span></div>
    <div class="status-item"><span>Signal</span><span id="rssi">…</span></div>
  </div>

  <h2>Configuration</h2>
  <nav class="nav-menu">
    <li><a href="/network">
      <svg width="24" height="24" viewBox="0 0 24 24" fill="white" style="margin-right:10px">
        <path d="M12 21l3.6-4.8A6 6 0 0 0 12 15a6 6 0 0 0-3.6 1.2L12 21m0-18C7.95 3 4.21 4.34 1.2 6.6L3 9c2.5-1.88 5.62-3 9-3s6.5 1.12 9 3l1.8-2.4C19.79 4.34 16.05 3 12 3m0 6c-2.7 0-5.19.89-7.2 2.4l1.8 2.4C8.1 12.67 9.97 12 12 12s3.9.67 5.4 1.8l1.8-2.4C17.19 9.89 14.7 9 12 9Z"/>
      </svg>Network Settings</a></li>
  </nav>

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
    document.getElementById('ssid').textContent=s.mode=='hotspot'?s.hotspot:(s.ssid||'—');
    document.getElementById('addr').innerHTML=addrLinks(s);
    document.getElementById('rssi').textContent=s.rssi?s.rssi+' dBm':'—';
    document.getElementById('fw').textContent=s.fw;
    document.getElementById('up').textContent=fmtUp(s.uptime);
    document.getElementById('heap').textContent=Math.round(s.heap/1024)+' KB';
  }catch(e){}
}
poll(); setInterval(poll,2000);
</script></body></html>)rawliteral";

const char NETWORK_PAGE[] PROGMEM = PAGE_HEAD("Network - DMX Deck") R"rawliteral(
<body><div class="container">
  <a class="touch-button secondary home-btn" href="/">
    <svg width="22" height="22" viewBox="0 0 24 24" fill="white" style="margin-right:8px">
      <path d="M10 20v-6h4v6h5v-8h3L12 3 2 12h3v8z"/></svg>Home</a>
  <h1>Network</h1>
  <div id="msg" class="status"></div>

  <div class="card">
    <div class="status-item"><span>Status</span><span id="mode">…</span></div>
    <div class="status-item"><span>Saved network</span><span id="saved">…</span></div>
    <div class="status-item"><span>Address</span><span id="addr">…</span></div>
  </div>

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
    <button class="touch-button danger" onclick="forget()">Forget saved network</button>
    <p class="hint">The device will start its setup hotspot.</p>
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
function bars(r){return r>=-55?'▂▄▆█':r>=-67?'▂▄▆':r>=-75?'▂▄':'▂';}
async function post(url,data){
  const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});
  return {ok:r.ok,text:await r.text()};
}
async function load(){
  try{
    const s=await (await fetch('/api/status')).json();
    $('mode').innerHTML=badgeFor(s);
    $('saved').textContent=s.ssid||'none';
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
        `<li data-ssid="${esc(n.ssid)}"><span>${esc(n.ssid)}${n.open?'':' 🔒'}</span><span class="rssi">${bars(n.rssi)} ${n.rssi} dBm</span></li>`).join('')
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
  const r=await post('/api/hostname',{name:$('host').value.trim()});
  msg(r.ok?'Saved. The device is now '+$('host').value.trim().toLowerCase()+'.local':r.text,r.ok);
  load();
}
async function forget(){
  if(!confirm('Forget the saved network and start the setup hotspot?'))return;
  const r=await post('/api/forget',{});
  msg(r.ok?'Forgotten. Connect to the DMX-Deck hotspot to set it up again.':r.text,r.ok);
}
load(); setInterval(load,2000);
</script></body></html>)rawliteral";
