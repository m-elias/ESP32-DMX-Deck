
// ESP32-DMX-Deck tab bar. SPDX-License-Identifier: GPL-3.0-or-later
(function(){
  const TABS=[['/','Lights','Lights'],['/settings','Settings','Settings'],['/network','Network','Net'],
              ['/update','Update<span class="xl"> / Backup</span>','Update'],['/users','Users','Users'],['/diagnostics','Diagnostics','Diag']];
  const here=location.pathname=='/lights'?'/':location.pathname;
  if(here=='/login'||here=='/setup') return;
  const bar=document.createElement('nav'); bar.className='tabbar'; bar.id='tabbar';
  document.body.prepend(bar);
  let pinT=null;
  const esc=t=>{const d=document.createElement('div');d.textContent=t;return d.innerHTML;};
  window.navSignOut=async()=>{ try{ await fetch('/api/logout',{method:'POST'}); }catch(e){} location.href='/login'; };
  window.navPinned=()=>{ try{ return localStorage.getItem('pinWifi')=='1'; }catch(e){ return false; } };
  window.navSetPin=on=>{ try{ localStorage.setItem('pinWifi',on?'1':'0'); }catch(e){} pin(); };
  async function tick(){
    const l=document.getElementById('pinLine'); if(!l) return;
    try{
      const s=await (await fetch('/api/status')).json();
      const ap=s.mode=='hotspot'&&!s.linked;
      const q=s.rssi>=-67?'ok':s.rssi>=-75?'mid':'bad';
      const fw=s.fw?` · ${esc(s.fw)}`:'';
      l.innerHTML=(ap?`<b>Hotspot</b> ${esc(s.hotspot)} · ${esc(s.ip)}`:
        s.linked?`<span class="dot ${q}"></span><b>${esc(s.ssid)}</b> · ${s.rssi} dBm · ${esc(s.ip)}`:
        '<span class="dot bad"></span>Connecting…')+fw;
    }catch(e){ l.innerHTML='<span class="dot bad"></span>No answer'; }
  }
  function pin(){
    const l=document.getElementById('pinLine');
    clearInterval(pinT);
    if(l){ const on=navPinned(); l.style.display=on?'':'none'; if(on){ if(!l.innerHTML) l.innerHTML='&nbsp;'; tick(); pinT=setInterval(tick,3000); } }
    document.dispatchEvent(new Event('pinchange'));
  }
  function draw(role){
    if(role=='admin'){
      bar.innerHTML='<div class="tabs">'+TABS.map(t=>`<a href="${t[0]}"${t[0]==here?' class="on"':''}>`+
        `<span class="lg">${t[1]}</span><span class="sm">${t[2]}</span></a>`).join('')+'</div>'+
        '<div class="pinline" id="pinLine" style="display:none"></div>';
    } else if(role=='operator'){
      bar.innerHTML='<div class="tabs op"><span>Signed in as operator</span><a href="#" class="on" onclick="navSignOut();return false">Sign out</a></div>';
    } else { bar.innerHTML=''; bar.style.display='none'; return; }
    bar.style.display='';
    pin();
  }
  let last=null; try{ last=localStorage.getItem('navRole'); }catch(e){}
  if(last) draw(last);
  fetch('/api/me').then(r=>r.json()).then(m=>{
    try{ localStorage.setItem('navRole',m.role); }catch(e){}
    if(m.role!==last) draw(m.role);
  }).catch(()=>{});
})();
