
// Shared by the Update / Backup page and the first-run Setup page.
// Restores a backup file by replaying it through the normal settings APIs.
// ui: {msg(text,ok), note(text), firstRun, setupPw} where setupPw() returns
// a new admin password (first run, backup without passwords) or null.
async function restoreBackup(f,ui){
  if(!f) return false;
  const msg=ui.msg, note=ui.note||(()=>{});
  const post=async(url,data)=>{const r=await fetch(url,{method:'POST',body:new URLSearchParams(data)});return {ok:r.ok,text:await r.text()};};
  let b; try{ b=JSON.parse(await f.text()); }catch(e){ msg('That file isn\'t a backup (not readable).',false); return false; }
  if(b.app!=="DMX Deck" || !Array.isArray(b.presets) || !b.settings){ msg('That file isn\'t a backup from this kind of device.',false); return false; }
  if(b.format>1){ msg('That backup is from newer firmware. Update this device first, then restore.',false); return false; }
  let pw=null;
  if(ui.firstRun && !b.secrets){
    pw=ui.setupPw();
    if(pw===null){ msg('This backup has no passwords in it. Fill in a new admin password above, then press Restore again.',false); return false; }
  }
  const what='presets, channel names and settings'+(b.secrets?', plus Wi-Fi ('+b.secrets.ssid+'), the device name ('+b.host+') and the sign-in passwords':'');
  if(!confirm('Restore '+what+' from '+f.name+'?'+(ui.firstRun?'':' This replaces what is on the device now.'))) return false;
  try{
    if(ui.firstRun){
      note('Signing in…');
      const r=b.secrets ? await post('/api/setup/restore',{admin:b.secrets.admin,oper:b.secrets.oper})
                        : await post('/api/setup',{pw});
      if(!r.ok) throw r.text;
    }
    if(b.house){                                          // house lights first: presets refer to them
      note('Restoring house lights…');
      const h=b.house, devs=(h.devices||[]).map(x=>[x.s,x.type,x.node,x.name].join('|')).join('\n');
      const r0=await post('/api/house/config',{on:h.on&&h.pass?'1':'0',user:h.user||'house',pass:h.pass||'',devs});
      if(!r0.ok) throw 'House lights: '+r0.text;
    }
    note('Restoring settings…');
    const s=b.settings, d={first:s.first,fade:s.fade,fast:s.fast,slow:s.slow,mstep:s.mstep,hback:s.hback,blinks:s.blinks}; if(s.pwron!=null) d.pwron=s.pwron;
    s.names.forEach((n,i)=>d['n'+i]=n);
    let r=await post('/api/settings/dmx',d); if(!r.ok) throw r.text;
    if(s.max){ const mx={}; s.max.forEach((m,i)=>mx['m'+i]=m); r=await post('/api/settings/limits',mx); if(!r.ok) throw r.text; }
    for(const sc of b.presets){
      if(sc.n<2) continue;                                  // preset 1 (Off) is fixed
      note('Restoring preset '+sc.n+'…');
      r=await post('/api/presets/save',{n:sc.n,name:sc.name,levels:sc.levels.join(','),fade:sc.fade==null?'':sc.fade,op:sc.op?'1':'0',
        ...(sc.house?{house:sc.house.map(x=>x[0]+':'+x[1]).join(',')}:{})});
      if(!r.ok) throw 'Preset '+sc.n+': '+r.text;
    }
    r=await post('/api/settings/ui',{accent:b.accent||''}); if(!r.ok) throw r.text;
    if(b.deckMaxBright){ const dk={maxBright:b.deckMaxBright}; if(b.deckCorner!=null) dk.corner=b.deckCorner;
      r=await post('/api/settings/deck',dk); if(!r.ok) throw r.text; }
    const sec={};
    if(b.secrets) Object.assign(sec,{admin:b.secrets.admin,oper:b.secrets.oper,host:b.host,ssid:b.secrets.ssid,pass:b.secrets.pass});
    r=await post('/api/restore/secrets',sec); if(!r.ok) throw r.text;
    note('');
    msg('Restored from '+f.name+'.'+(b.secrets&&b.secrets.ssid?' The device is joining the Wi-Fi network "'+b.secrets.ssid+'"'+(ui.firstRun?' and its hotspot will close. Reconnect your phone to that network, then':'. If the network or device name changed,')+' find it at http://'+b.host+'.local/ (sign in with the backup\'s admin password).':''),true);
    return true;
  }catch(e){ note(''); msg('Restore stopped: '+e,false); return false; }
}
