
// ESP32-DMX-Deck fader strips. SPDX-License-Identifier: GPL-3.0-or-later
// Strips(box, layoutBar, onChange[, follow]) -> {build(labels), set(i,v), values(), held(), lock(i,on), mark(i,cls,on),
//   cols(), apply(), onLayout(fn)}. With follow (another Strips), rows/columns and size copy that one.
// Like a physical fader: grab the round handle and slide it; touches elsewhere
// scroll the page. Moving your finger away from the fader while dragging gives
// 1/2, 1/4, 1/8 speed. Layout: rows (phone) or columns as 1x16 / 2x8,
// Auto / Rows / Columns remembered per browser.
function Strips(box,bar,onChange,follow){
  const N=16, vals=new Array(N).fill(0), locked=new Array(N).fill(false), rows=[], faders=[], hooks=[];
  let held=-1, layout='auto';
  try{ layout=localStorage.getItem('faderLayout')||'auto'; }catch(e){}
  function apply(){
    const w=box.clientWidth, fit16=w>=16*50+15*4, fit8=w>=8*44+7*4;
    let k=40, g=52, cols;
    if(follow){                                   // same rows/columns and size as the main faders
      cols=follow.cols(); box.className='strips '+(cols?'cols':'rows');
      const st=getComputedStyle(follow.box); k=parseFloat(st.getPropertyValue('--k'))||40; g=parseFloat(st.getPropertyValue('--g'))||52;
    } else {
      cols=layout=='cols'||(layout=='auto'&&fit8);
      box.className='strips '+(cols?'cols'+(fit16?' c16':''):'rows');
      if(cols){ const n=fit16?16:8, pitch=(w-(n-1)*4)/n; k=Math.max(22,Math.min(40,pitch-8)); g=Math.min(1.5*k,pitch); }
      else { k=w<500?32:40; g=k+4; }
    }
    box.style.setProperty('--k',k+'px'); box.style.setProperty('--g',g+'px');
    if(bar) bar.querySelectorAll('button').forEach(b=>b.className=b.dataset.l==layout?'on':'');
    hooks.forEach(f=>f());
  }
  if(bar) bar.querySelectorAll('button').forEach(b=>b.onclick=()=>{
    layout=b.dataset.l; try{ localStorage.setItem('faderLayout',layout); }catch(e){} apply(); });
  window.addEventListener('resize',apply);
  const esc=t=>{const d=document.createElement('div');d.textContent=t;return d.innerHTML;};
  function build(labels){
    box.innerHTML=labels.map(l=>`<div class="strip"><div class="lbl"><span class="num">${l.name?l.ch:''}</span>`+
      `<span class="nm">${l.name?esc(l.name):'Ch '+l.ch}</span></div>`+
      `<div class="fader"><div class="fill"></div><div class="knob"></div></div><span class="v">0</span></div>`).join('');
    rows.length=0; faders.length=0;
    box.querySelectorAll('.strip').forEach((row,i)=>{ rows[i]=row; faders[i]=row.querySelector('.fader'); drag(i); set(i,vals[i]); });
    apply();
  }
  // Values past 255 (a preset brightened past full) show as more than 100; the fader
  // stays at the top and keeps its value until it is moved.
  function set(i,v){ vals[i]=v; if(!rows[i]) return; faders[i].style.setProperty('--f',Math.min(v,255)/255);
    // Shown as a percentage without the sign; above 100 = brighter than full (output stops at 100).
    const t=rows[i].querySelector('.v'); t.textContent=Math.round(v/2.55); t.title='DMX '+Math.min(v,255); }
  function drag(i){
    const el=faders[i], num=rows[i].querySelector('.num');
    let d=null, numText='';
    const gainFor=off=>{ off=Math.abs(off); return off<50?1:off<110?2:off<170?4:8; };
    el.onpointerdown=e=>{
      if(locked[i]||!e.target.closest('.knob')) return;
      const cols=box.classList.contains('cols'), r=el.getBoundingClientRect();
      d={id:e.pointerId,cols,x:e.clientX,y:e.clientY,v:Math.min(vals[i],255),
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
  return { build, set, values:()=>vals.slice(), held:()=>held, box, apply,
    cols:()=>box.classList.contains('cols'), onLayout:f=>hooks.push(f),
    lock:(i,on)=>{ locked[i]=on; if(rows[i]) rows[i].classList.toggle('locked',on); },
    mark:(i,cls,on)=>{ if(rows[i]) rows[i].classList.toggle(cls,on); } };
}
