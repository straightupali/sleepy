#ifndef WEB_UI_H
#define WEB_UI_H

// Phone control page, served from flash at "/". Talks to /api/state and /api/set.
const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="theme-color" content="#05070c">
<title>Sleepy</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:16px;font:16px system-ui,sans-serif;background:#05070c;color:#e8f0f8}
h1{font-size:22px;margin:0 0 12px;display:flex;justify-content:space-between;align-items:baseline}
h1 small{font-size:14px;color:#6b7c8e;font-weight:400}
.g{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px}
.t,.c{background:#101822;border-radius:14px;padding:14px}
.t b{display:block;font-size:26px;margin-top:4px}
.t span,.c h2{font-size:12px;letter-spacing:.1em;text-transform:uppercase;color:#6b7c8e}
.c{margin-bottom:12px}.c h2{margin:0 0 10px;font-weight:600}
.r{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:10px 0}
button,input[type=time],input[type=number]{font:inherit;color:#e8f0f8;background:#1b2836;border:0;border-radius:10px;padding:10px 14px}
button.on{background:#5b9bd5;color:#05070c}
button.sel{outline:3px solid #fff}
input[type=range]{width:100%;height:28px;accent-color:#5b9bd5}
input[type=number]{width:70px}
#lh{-webkit-appearance:none;appearance:none;height:14px;border-radius:7px;background:linear-gradient(90deg,#f00,#ff0,#0f0,#0ff,#00f,#f0f,#f00)}
#lh::-webkit-slider-thumb{-webkit-appearance:none;width:26px;height:26px;border-radius:50%;background:#fff;border:2px solid #05070c}
#th{display:flex;flex-wrap:wrap;gap:8px}
#th button{width:38px;height:38px;border-radius:50%;padding:0}
</style></head><body>
<h1>Sleepy <small><span id="clk">--:--</span> &middot; <span id="st">connecting</span></small></h1>

<div class="g">
 <div class="t"><span>Temp</span><b id="t">--</b></div>
 <div class="t"><span>Humidity</span><b id="h">--</b></div>
 <div class="t"><span>CO2 ppm</span><b id="ppm">--</b></div>
 <div class="t"><span>Room light</span><b id="lgt">--</b></div>
</div>

<div class="c"><h2>Light strip</h2>
 <div class="r"><span>Power</span><button id="lon">OFF</button></div>
 <input type="range" id="lh" min="0" max="255">
 <input type="range" id="lb" min="0" max="255">
</div>

<div class="c"><h2>Screen brightness</h2>
 <div class="r"><span>Auto (room light)</span><button id="ab">OFF</button></div>
 <input type="range" id="mb" min="0" max="255">
</div>

<div class="c"><h2>Sleep schedule</h2>
 <div class="r"><span>Bedtime</span><input type="time" id="bed"></div>
 <div class="r"><span>Wake up</span><input type="time" id="wake"></div>
 <div class="r"><span>Chimes</span><button id="so">OFF</button></div>
</div>

<div class="c"><h2>Pomodoro</h2>
 <div class="r"><span>Work min</span><input type="number" id="pw" min="1" max="60"></div>
 <div class="r"><span>Break min</span><input type="number" id="pb" min="1" max="30"></div>
 <div class="r"><span id="pl">Stopped</span><button id="pa">START</button></div>
</div>

<div class="c"><h2>Theme</h2>
 <div id="th"></div>
 <div class="r"><span>Dark background</span><button id="dk">OFF</button></div>
</div>

<div class="c"><h2>Clock</h2>
 <div class="r"><span id="dt">--</span><button id="sync">Sync from phone</button></div>
</div>

<script>
const $=id=>document.getElementById(id);
const COL=['5B9BD5','F0A830','E2445A','3FD98A','A77BF0','AEB9C4','00E5FF','FF6E5C','9BE564','FF7EB6','E8C66B','B8D8E8'];
let S={},last=0,q={},tm;

function send(o){
  last=Date.now();Object.assign(q,o);clearTimeout(tm);
  tm=setTimeout(()=>{const p=new URLSearchParams(q);q={};fetch('/api/set?'+p,{method:'POST'}).catch(()=>{})},120);
}
function tog(id,on){const b=$(id);b.className=on?'on':'';b.textContent=on?'ON':'OFF'}
function hm(v){const a=v.split(':');return {h:+a[0],m:+a[1]}}

function render(s){
  S=s;
  $('clk').textContent=s.time;$('st').textContent=s.ap?'hotspot':'online';
  $('t').textContent=s.t==null?'--':s.t.toFixed(1)+'°C';
  $('h').textContent=s.h==null?'--':Math.round(s.h)+'%';
  $('ppm').textContent=s.ppm;$('lgt').textContent=s.lgt+'%';
  $('dt').textContent=s.date;
  $('pl').textContent=s.pa?(s.pp?'Break ':'Work ')+Math.floor(s.left/60)+':'+String(s.left%60).padStart(2,'0'):'Stopped';
  $('pa').textContent=s.pa?'STOP':'START';$('pa').className=s.pa?'on':'';
  if(Date.now()-last<2500)return;           // don't fight the user's finger
  tog('lon',s.lon);tog('ab',s.ab);tog('so',s.so);tog('dk',s.dk);
  $('lh').value=s.lh;$('lb').value=s.lb;$('mb').value=s.mb;$('mb').disabled=!!s.ab;
  $('bed').value=s.bed;$('wake').value=s.wake;$('pw').value=s.pw;$('pb').value=s.pb;
  [...$('th').children].forEach((b,i)=>b.className=i==s.th?'sel':'');
}
async function poll(){
  try{render(await (await fetch('/api/state')).json())}catch(e){$('st').textContent='offline'}
}

COL.forEach((c,i)=>{const b=document.createElement('button');b.style.background='#'+c;
  b.onclick=()=>{send({th:i});[...$('th').children].forEach((x,j)=>x.className=i==j?'sel':'')};$('th').appendChild(b)});

$('lon').onclick=()=>{S.lon=!S.lon;tog('lon',S.lon);send({lon:+S.lon})};
$('ab').onclick=()=>{S.ab=!S.ab;tog('ab',S.ab);$('mb').disabled=!!S.ab;send({ab:+S.ab})};
$('so').onclick=()=>{S.so=!S.so;tog('so',S.so);send({so:+S.so})};
$('dk').onclick=()=>{S.dk=!S.dk;tog('dk',S.dk);send({dk:+S.dk})};
$('lh').oninput=e=>send({lh:e.target.value});
$('lb').oninput=e=>send({lb:e.target.value});
$('mb').oninput=e=>send({mb:e.target.value});
$('bed').onchange=e=>{const t=hm(e.target.value);send({bh:t.h,bm:t.m})};
$('wake').onchange=e=>{const t=hm(e.target.value);send({wh:t.h,wm:t.m})};
$('pw').onchange=e=>send({pw:e.target.value});
$('pb').onchange=e=>send({pb:e.target.value});
$('pa').onclick=()=>{S.pa=!S.pa;send({pa:+S.pa})};
$('sync').onclick=()=>{const d=new Date();
  send({y:d.getFullYear(),mo:d.getMonth()+1,d:d.getDate(),h:d.getHours(),mi:d.getMinutes(),s:d.getSeconds()})};

poll();setInterval(poll,2000);
</script></body></html>)HTML";

#endif
