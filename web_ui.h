#ifndef WEB_UI_H
#define WEB_UI_H

// Phone control page, served from flash at "/". Talks to /api/* with the device PIN.
const char WEB_PAGE[] PROGMEM = R"HTML(<!doctype html>
<html><head><meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1,viewport-fit=cover">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-title" content="Sleepy">
<meta name="theme-color" content="#05070c">
<link rel="manifest" href="/manifest.json">
<link rel="apple-touch-icon" href="/icon.png">
<title>Sleepy</title>
<style>
*{box-sizing:border-box}
body{margin:0;padding:16px;padding-bottom:40px;font:16px system-ui,sans-serif;background:#05070c;color:#e8f0f8}
h1{font-size:22px;margin:0 0 12px;display:flex;justify-content:space-between;align-items:baseline}
h1 small{font-size:14px;color:#6b7c8e;font-weight:400}
.g{display:grid;grid-template-columns:1fr 1fr;gap:10px;margin-bottom:12px}
.t,.c{background:#101822;border-radius:14px;padding:14px}
.t b{display:block;font-size:26px;margin-top:4px}
.t span,.c h2{font-size:12px;letter-spacing:.1em;text-transform:uppercase;color:#6b7c8e}
.c{margin-bottom:12px}.c h2{margin:0 0 10px;font-weight:600}
.r{display:flex;align-items:center;justify-content:space-between;gap:10px;margin:10px 0}
button,input[type=time],input[type=number],input[type=text],input[type=password]{font:inherit;color:#e8f0f8;background:#1b2836;border:0;border-radius:10px;padding:10px 14px}
input[type=text],input[type=password]{width:100%}
button.on{background:#5b9bd5;color:#05070c}
button.sel{outline:3px solid #fff}
input[type=range]{width:100%;height:28px;accent-color:#5b9bd5}
input[type=number]{width:70px}
#lh{-webkit-appearance:none;appearance:none;height:14px;border-radius:7px;background:linear-gradient(90deg,#f00,#ff0,#0f0,#0ff,#00f,#f0f,#f00)}
#lh::-webkit-slider-thumb{-webkit-appearance:none;width:26px;height:26px;border-radius:50%;background:#fff;border:2px solid #05070c}
#th{display:flex;flex-wrap:wrap;gap:8px}
#th button{width:38px;height:38px;border-radius:50%;padding:0}
.sc{display:flex;gap:18px;align-items:center}
.big{font-size:54px;font-weight:700;line-height:1}
.big{min-width:96px}
.big small{font-size:13px;font-weight:400;color:#6b7c8e;display:block;margin-top:6px;white-space:nowrap}
.bar{height:8px;border-radius:4px;background:#1b2836;margin:4px 0 10px;overflow:hidden}
.bar i{display:block;height:100%;border-radius:4px}
.sub{font-size:13px;color:#9fb0c2;display:flex;justify-content:space-between}
.rd{display:flex;justify-content:space-between;align-items:baseline}.rd b{font-size:24px}.rd em{font-style:normal;font-size:11px;color:#6b7c8e;margin-left:4px}
.tab{display:none}.tab.on{display:block}
select{font:inherit;color:#e8f0f8;background:#1b2836;border:0;border-radius:10px;padding:10px 14px}
.al{background:#e2445a;color:#fff;border-radius:12px;padding:12px 14px;margin-bottom:12px;font-weight:600}
.tip{margin-top:6px;color:#c9d6e3;font-size:15px}
.tabs{display:flex;gap:6px;margin-bottom:8px}.tabs button{flex:1;padding:8px 0;font-size:14px}
canvas{width:100%;height:150px;display:block}
pre{white-space:pre-wrap;font:15px/1.45 system-ui,sans-serif;margin:10px 0 0;color:#dbe6f1}
.m{font-size:13px;color:#6b7c8e;margin:8px 0 0}
.net{display:flex;justify-content:space-between;width:100%;margin:4px 0;text-align:left}
#pinbox{position:fixed;inset:0;background:#05070cf2;display:none;align-items:center;justify-content:center;padding:24px;z-index:9}
#pinbox div{background:#101822;border-radius:16px;padding:20px;width:100%;max-width:340px}
#pinbox input{font-size:26px;letter-spacing:.3em;text-align:center;margin:12px 0}
</style></head><body>
<h1>Sleepy <small><span id="clk">--:--</span> &middot; <span id="st">connecting</span></small></h1>

<div class="al" id="alb" style="display:none"></div>

<div class="tabs" id="nav" style="margin-bottom:12px"></div>

<div class="tab" id="tab0">
<div class="c"><h2>Live readings</h2>
 <div class="rd"><span>Temperature <em>0-40 &deg;C</em></span><b id="t">--</b></div><div class="bar"><i id="bt"></i></div>
 <div class="rd"><span>Humidity <em>0-100 %</em></span><b id="h">--</b></div><div class="bar"><i id="bh"></i></div>
 <div class="rd"><span>Air CO2 <em>400-2000 ppm</em></span><b id="ppm">--</b></div><div class="bar"><i id="bp"></i></div>
 <div class="rd"><span>Room light <em>0-100 %</em></span><b id="lgt">--</b></div><div class="bar"><i id="bl"></i></div>
 <div class="tip" id="tip"></div>
</div>

<div class="c"><h2>Sleep score</h2>
 <div class="sc"><div class="big" id="ss">--<small id="ssn">no data yet</small></div>
  <div class="m" style="margin:0">How well the room held up between bedtime and wake time (temperature, humidity, air, darkness). It rates the room, not your sleep.</div></div>
</div>

<div class="c"><h2>History</h2>
 <div class="tabs" id="rng"></div>
 <div class="tabs" id="tabs"></div>
 <canvas id="cv"></canvas>
</div>

<div class="c"><h2>AI analysis</h2>
 <button id="ai" class="on">Analyze my room</button>
 <pre id="aio"></pre><div class="m" id="aid"></div>
 <div class="m">Sends the readings above (no personal info) from this phone to Groq or Claude. Needs internet on the phone.</div>
</div>
</div>

<div class="tab" id="tab1">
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
</div>

<div class="tab" id="tab2">
<div class="c"><h2>Alerts</h2>
 <div class="r"><span>Air &amp; heat alerts</span><button id="ale">ON</button></div>
 <div class="r"><span>CO2 limit (ppm)</span><input type="number" id="ac" min="600" max="3000" step="50"></div>
 <div class="r"><span>Temperature limit (&deg;C)</span><input type="number" id="at" min="20" max="35"></div>
 <div class="r"><span>No beep in sleep hours</span><button id="aq">ON</button></div>
 <div class="m">A red banner shows here when a limit is passed. Sleepy also beeps softly; with the switch above on, it stays silent between bedtime and wake time.</div>
</div>

<div class="c"><h2>Wake light</h2>
 <div class="r"><span>Sunrise wake light</span><button id="wl">ON</button></div>
 <div class="r"><span>Fade-in (min)</span><input type="number" id="wr" min="5" max="60"></div>
 <div class="r"><span>Stay lit after (min)</span><input type="number" id="wk" min="0" max="60"></div>
 <div class="r"><span>Colour</span><select id="wc"><option value="0">Sunrise</option><option value="1">Warm white</option><option value="2">Soft pink</option><option value="3">Cool white</option></select></div>
 <div class="m">Needs the sleep schedule on. The strip fades up before wake time, then goes back to your own light setting.</div>
</div>

<div class="c"><h2>AI</h2>
 <div class="r"><input type="password" id="key" placeholder="Groq or Anthropic API key (stays on this phone)"><button id="keyb">Save</button></div>
 <div class="r"><input type="text" id="gmod" placeholder="Groq model (blank = automatic)"></div>
 <div class="r"><span>Analyze each morning</span><button id="aut">ON</button></div>
 <div class="r"><span class="m" id="keym" style="margin:0"></span><button id="keyx">Clear key</button></div>
 <div class="m">The morning run happens the first time you open this page after wake time.</div>
</div>

<div class="c"><h2>Display</h2>
 <div class="r"><span>Temperature unit</span><button id="unit">&deg;C</button></div>
 <div class="r"><span>Clock format</span><button id="hfmt">24 h</button></div>
 <div class="m">These only change this page, not the Sleepy screen.</div>
</div>

<div class="c"><h2>Security</h2>
 <div class="r"><input type="text" id="npin" inputmode="numeric" maxlength="6" placeholder="New 6-digit PIN"><button id="npb">Change</button></div>
 <div class="r"><input type="text" id="hpw" placeholder="New hotspot password (8+ characters)"><button id="hpb">Change</button></div>
 <div class="m" id="secm">The hotspot password applies the next time the hotspot opens.</div>
</div>

<div class="c"><h2>Clock</h2>
 <div class="r"><span id="dt">--</span><button id="sync">Sync from phone</button></div>
</div>

<div class="c"><h2>WiFi</h2>
 <div class="m" id="ws" style="margin:0 0 8px">--</div>
 <button id="scan">Scan networks</button>
 <div id="nets"></div>
 <input type="text" id="ssid" placeholder="Network name" style="margin-top:8px">
 <input type="password" id="pass" placeholder="Password" style="margin-top:8px">
 <div class="r"><span class="m" id="wm"></span><button id="join">Join</button></div>
</div>

<div class="c"><h2>Device</h2>
 <pre id="info" class="m" style="margin:0">loading...</pre>
</div>

<div class="c"><h2>Backup &amp; reset</h2>
 <div class="r"><button id="bk">Download backup</button><button id="rs">Restore backup</button></div>
 <input type="file" id="rsf" accept=".json" style="display:none">
 <div class="r"><span class="m" id="bkm" style="margin:0">Saves your settings as a file.</span><button id="rst" style="background:#e2445a;color:#fff">Reset device</button></div>
 <div class="m">Reset erases all settings, the WiFi login and the history, then restarts Sleepy.</div>
</div>
</div>

<div id="pinbox"><div>
 <b>Enter Sleepy PIN</b>
 <div class="m">The 6 digits on Sleepy: Settings &gt; MORE</div>
 <input type="text" id="pinin" inputmode="numeric" maxlength="6" autocomplete="off">
 <button class="on" id="pinok" style="width:100%">Unlock</button>
 <div class="m" id="pinmsg"></div>
</div></div>

<script>
const $=id=>document.getElementById(id);
const MODEL='claude-opus-5-5',GROQ_PREF=['openai/gpt-oss-120b','llama-3.3-70b-versatile','openai/gpt-oss-20b','llama-3.1-8b-instant'];   // gsk_ keys use Groq (first of these your key can use, else any chat model), others Anthropic
const COL=['5B9BD5','F0A830','E2445A','3FD98A','A77BF0','AEB9C4','00E5FF','FF6E5C','9BE564','FF7EB6','E8C66B','B8D8E8'];
let F=localStorage.sleepyF=='1',H12=localStorage.sleepyH12=='1',tab=+localStorage.sleepyTab||0,S={},H=null,range=0,lastAl='',aiBusy=0,autoTried='',metric='t',last=0,q={},tm,PIN=localStorage.sleepyPin||'',joining=0,joinSsid='';

// ---- api with PIN ----
async function api(path,opt){
  if(!PIN){showPin();throw 'pin'}
  const r=await fetch(path+(path.includes('?')?'&':'?')+'pin='+encodeURIComponent(PIN),opt);
  if(r.status==401){PIN='';localStorage.removeItem('sleepyPin');showPin('Wrong PIN');throw 'pin'}
  if(r.status==429){showPin('Too many tries, wait 30 s');throw 'lock'}
  return r.json();
}
function showPin(m){$('pinbox').style.display='flex';$('pinmsg').textContent=m||''}
$('pinok').onclick=()=>{PIN=$('pinin').value.trim();localStorage.sleepyPin=PIN;$('pinbox').style.display='none';poll()};

function send(o){
  last=Date.now();Object.assign(q,o);clearTimeout(tm);
  tm=setTimeout(()=>{const p=new URLSearchParams(q);q={};api('/api/set?'+p,{method:'POST'}).catch(()=>{})},120);
}
function tog(id,on){const b=$(id);b.className=on?'on':'';b.textContent=on?'ON':'OFF'}
function hm(v){const a=v.split(':');return {h:+a[0],m:+a[1]}}
function colr(v){return v>=80?'#3fd98a':v>=60?'#f0a830':'#e2445a'}
function rb(id,v,c){const e=$(id);e.style.width=Math.max(0,Math.min(100,v))+'%';e.style.background=c}

function fT(t){return F?(t*9/5+32).toFixed(1)+'°F':t.toFixed(1)+'°C'}
function ft(t){if(!H12)return t;const h=+t.slice(0,2);return ((h+11)%12+1)+t.slice(2)+(h<12?' am':' pm')}
function sv(id,v){const e=$(id);if(document.activeElement!==e)e.value=v}
function render(s){
  S=s;
  $('clk').textContent=ft(s.time);$('st').textContent=s.ap?'hotspot':'online';
  $('t').textContent=s.t==null?'--':fT(s.t);
  $('h').textContent=s.h==null?'--':Math.round(s.h)+'%';
  $('ppm').textContent=s.ppm+' ppm';$('lgt').textContent=s.lgt+'%';
  rb('bt',s.t==null?0:s.t/40*100,colr(s.rt));rb('bh',s.h==null?0:s.h,colr(s.rh));
  rb('bp',(s.ppm-400)/16,colr(s.rc));rb('bl',s.lgt,'#5b9bd5');
  $('dt').textContent=s.date;
  $('pl').textContent=s.pa?(s.pp?'Break ':'Work ')+Math.floor(s.left/60)+':'+String(s.left%60).padStart(2,'0'):'Stopped';
  $('pa').textContent=s.pa?'STOP':'START';$('pa').className=s.pa?'on':'';
  $('tip').textContent=s.tip;
  const ab=$('alb');ab.style.display=s.al?'block':'none';ab.textContent=s.al||'';
  if(s.al&&s.al!=lastAl&&window.Notification&&Notification.permission=='granted')try{new Notification('Sleepy',{body:s.al})}catch(e){}
  lastAl=s.al||'';
  const ss=$('ss');ss.firstChild.textContent=s.ss<0?'--':s.ss;ss.style.color=s.ss<0?'':colr(s.ss);
  $('ssn').textContent=s.ss<0?(s.sn?'need 2+ hours':'no data yet'):'last night, '+s.sn+' h';
  $('ws').textContent=s.sta?'Connected to '+s.ssid+' ('+s.ip+')':(s.ap?'Not connected. Hotspot "Sleepy" is on.':'Not connected');
  if(joining){
    if(s.sta&&s.ssid==joinSsid){joining=0;$('wm').textContent='Joined! Open http://sleepy.local'}
    else if(Date.now()-joining>25000){joining=0;$('wm').textContent="Couldn't join. Check the password."}
  }
  if(Date.now()-last<2500)return;           // don't fight the user's finger
  tog('lon',s.lon);tog('ale',s.ae);tog('wl',s.wl);tog('aq',s.aq);
  sv('ac',s.ac);sv('at',s.at);sv('wr',s.wr);sv('wk',s.wk);sv('wc',s.wc);tog('ab',s.ab);tog('so',s.so);tog('dk',s.dk);
  $('lh').value=s.lh;$('lb').value=s.lb;$('mb').value=s.mb;$('mb').disabled=!!s.ab;
  $('bed').value=s.bed;$('wake').value=s.wake;$('pw').value=s.pw;$('pb').value=s.pb;
  [...$('th').children].forEach((b,i)=>b.className=i==s.th?'sel':'');
}
async function poll(){
  if(!PIN)return showPin();
  try{render(await api('/api/state'));autoAI()}catch(e){
    if(e!=='pin'&&e!=='lock')$('st').textContent='offline';
    if(joining&&e!=='pin')$('wm').textContent='Hotspot closed: Sleepy probably joined. Reconnect your phone to your WiFi and open http://sleepy.local'}
}

// ---- chart ----
const M={t:['Temp','#e26a50',1/10,'°C'],h:['Humidity','#5f9fd7',1,'%'],p:['CO2','#78cd96',1,'ppm'],l:['Light','#ebcd5a',1,'%']};
['2 hours','7 days'].forEach((n,i)=>{const b=document.createElement('button');b.textContent=n;b.onclick=()=>{range=i;draw()};$('rng').appendChild(b)});
const IDX={t:1,h:2,p:3,l:4};
function series(){
  if(!H)return null;
  if(!range)return {d:H[metric],lab:'-'+Math.round(H.n*H.step/60)+' min'};
  const L=H.log;if(L.length<2)return null;
  const a=L[0][0],b=L[L.length-1][0],d=new Array(b-a+1).fill(null);
  L.forEach(r=>{d[r[0]-a]=r[IDX[metric]]});
  return {d,lab:'-'+(b-a>=48?Math.round((b-a)/2.4)/10+' d':(b-a)+' h')};
}
Object.keys(M).forEach(k=>{const b=document.createElement('button');b.textContent=M[k][0];b.onclick=()=>{metric=k;draw()};$('tabs').appendChild(b)});
async function loadHist(){try{H=await api('/api/history');draw()}catch(e){}}
function draw(){
  [...$('tabs').children].forEach((b,i)=>b.className=Object.keys(M)[i]==metric?'on':'');
  [...$('rng').children].forEach((b,i)=>b.className=i==range?'on':'');
  const cv=$('cv'),dpr=devicePixelRatio||1,w=cv.clientWidth,h=cv.clientHeight;cv.width=w*dpr;cv.height=h*dpr;
  const x=cv.getContext('2d');x.scale(dpr,dpr);x.clearRect(0,0,w,h);
  const sr=series();if(!sr||sr.d.length<2){x.fillStyle='#6b7c8e';x.font='14px system-ui';x.fillText('collecting data...',10,24);return}
  const cv2=a=>a==null?null:(metric=='t'&&F?a*M[metric][2]*9/5+32:a*M[metric][2]),d=sr.d.map(cv2),v=d.filter(a=>a!=null);
  let lo=Math.min(...v),hi=Math.max(...v);if(hi-lo<1){lo-=.5;hi+=.5}
  const pad=(hi-lo)*.1;lo-=pad;hi+=pad;
  x.strokeStyle=M[metric][1];x.lineWidth=2;x.lineJoin='round';x.beginPath();
  let pen=false;d.forEach((a,i)=>{if(a==null){pen=false;return}const X=i/(d.length-1)*(w-4)+2,Y=h-16-(a-lo)/(hi-lo)*(h-24);pen?x.lineTo(X,Y):x.moveTo(X,Y);pen=true});x.stroke();
  x.fillStyle='#6b7c8e';x.font='12px system-ui';
  x.fillText(hi.toFixed(metric=='t'?1:0)+(metric=='t'&&F?'°F':M[metric][3]),4,12);x.fillText(lo.toFixed(metric=='t'?1:0),4,h-18);
  x.fillText(sr.lab,4,h-2);x.textAlign='right';x.fillText('now',w-4,h-2);
}

// ---- AI analysis (phone -> api.groq.com or api.anthropic.com, key stays in this phone's localStorage) ----
$('key').value=localStorage.sleepyKey?'saved':'';
$('keyb').onclick=()=>{const k=$('key').value.trim();if(k&&k!='saved'){localStorage.sleepyKey=k;$('key').value='saved'}};
function stats(a,f){const v=a.filter(x=>x!=null).map(x=>x*f);if(!v.length)return null;const r=n=>Math.round(n*10)/10;
  return {min:r(Math.min(...v)),max:r(Math.max(...v)),avg:r(v.reduce((p,c)=>p+c,0)/v.length),start:r(v[0]),end:r(v[v.length-1])}}
const SYS='You are a sleep-environment coach inside the app of a bedside room monitor. You get JSON with current readings, scores, the sleep schedule, 2 hours of history and the last 48 hours as an hourly log. Facts: temp in C; humidity in %; CO2 is an approximate MQ135 estimate; light is the % of the light sensor range; scores are 0-100 and rate the ROOM, not the person\'s sleep; daily_summary covers up to 7 days (days_ago 0 = today). Reply in plain text, max 150 words: one line verdict, then up to 3 specific actions ordered by impact with target numbers, then one thing to watch. Use the hourly log to point out patterns (e.g. temperature drifting up at 3am). No medical advice or diagnoses, no markdown headings.';
async function runAI(auto){
  const o=$('aio'),key=localStorage.sleepyKey;
  if(aiBusy||!S.time)return;
  if(!key){if(!auto)o.textContent='Paste your Groq (gsk_...) or Anthropic API key below and tap Save first.';return}
  aiBusy=1;o.textContent=auto?'Good morning. Analyzing last night...':'Thinking...';$('ai').disabled=true;
  try{
    await loadHist();
    const data={now:{temp_c:S.t,humidity_pct:S.h,co2_ppm:S.ppm,light_pct:S.lgt,time:S.time},
      scores:{room:S.rs,temp:S.rt,humidity:S.rh,air:S.rc,last_night:S.ss,last_night_hours:S.sn},
      schedule:{bed:S.bed,wake:S.wake,chimes:!!S.so},
      last_2h:{temp_c:stats(H.t,.1),humidity_pct:stats(H.h,1),co2_ppm:stats(H.p,1),light_pct:stats(H.l,1)},
      daily_summary:daily(),
      hourly_log:H.log.slice(-48).map(r=>({hour:r[0]%24,temp_c:r[1]/10,humidity_pct:r[2],co2_ppm:r[3],light_pct:r[4]}))};
    const user=JSON.stringify(data);let txt;
    if(key.startsWith('gsk_')){
      const gh={'content-type':'application/json',authorization:'Bearer '+key};
      const ml=await(await fetch('https://api.groq.com/openai/v1/models',{headers:gh})).json();
      if(ml.error)throw new Error(ml.error.message);
      const ids=ml.data.map(m=>m.id),gm=(localStorage.sleepyModel||'').trim()||GROQ_PREF.find(m=>ids.includes(m))||ids.find(m=>!/whisper|guard|tts|orpheus|playai|embed|safeguard/i.test(m));
      if(!gm)throw new Error('No chat model available for this key.');
      const r=await fetch('https://api.groq.com/openai/v1/chat/completions',{method:'POST',
        headers:gh,
        body:JSON.stringify({model:gm,max_tokens:1500,temperature:.4,messages:[{role:'system',content:SYS},{role:'user',content:user}]})});
      const j=await r.json();
      if(j.error)throw new Error(j.error.message);
      txt=j.choices[0].message.content;
    }else{
      const r=await fetch('https://api.anthropic.com/v1/messages',{method:'POST',
        headers:{'content-type':'application/json','x-api-key':key,'anthropic-version':'2023-06-01','anthropic-dangerous-direct-browser-access':'true'},
        body:JSON.stringify({model:MODEL,max_tokens:1500,output_config:{effort:'low'},system:SYS,messages:[{role:'user',content:user}]})});
      const j=await r.json();
      if(j.error)throw new Error(j.error.message);
      if(j.stop_reason=='refusal')throw new Error('The model declined this request.');
      txt=j.content.filter(b=>b.type=='text').map(b=>b.text).join('');
    }
    txt=txt.trim()||'(empty answer)';o.textContent=txt;
    localStorage[AIK]=JSON.stringify({t:txt,d:S.date,h:S.time.slice(0,5)});showSaved();
  }catch(e){o.textContent='Could not analyze: '+(e.message||e)+'\n(Is this phone online, and is the key right?)'}
  $('ai').disabled=false;aiBusy=0;
}

function daily(){const D={},L=H.log;if(!L.length)return[];const last=Math.floor(L[L.length-1][0]/24);
  L.forEach(r=>{const k=Math.floor(r[0]/24),o=D[k]||(D[k]={n:0,t:0,h:0,p:0,l:0,tm:-99,pm:0});o.n++;o.t+=r[1]/10;o.h+=r[2];o.p+=r[3];o.l+=r[4];o.tm=Math.max(o.tm,r[1]/10);o.pm=Math.max(o.pm,r[3])});
  return Object.keys(D).sort().map(k=>{const o=D[k],f=x=>Math.round(x/o.n*10)/10;
    return {days_ago:last-k,hours_logged:o.n,temp_avg:f(o.t),temp_max:o.tm,humidity_avg:f(o.h),co2_avg:f(o.p),co2_max:o.pm,light_avg:f(o.l)}})}
const AIK='sleepyAi';
function showSaved(){try{const a=JSON.parse(localStorage[AIK]||'null');if(a){$('aio').textContent=a.t;$('aid').textContent='Saved '+a.d+' '+a.h}}catch(e){}}
showSaved();
$('ai').onclick=()=>runAI(0);
function tga(){const on=localStorage.sleepyAuto!='0';$('aut').className=on?'on':'';$('aut').textContent=on?'ON':'OFF'}
$('aut').onclick=()=>{localStorage.sleepyAuto=localStorage.sleepyAuto=='0'?'1':'0';tga()};tga();
// once a day, the first time the page is open after wake time
function autoAI(){
  if(localStorage.sleepyAuto=='0'||!localStorage.sleepyKey||!S.time||autoTried==S.date||S.time.slice(0,5)<S.wake)return;
  try{const a=JSON.parse(localStorage[AIK]||'null');if(a&&a.d==S.date){autoTried=S.date;return}}catch(e){}
  autoTried=S.date;runAI(1);
}

// ---- controls ----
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

// ---- WiFi setup ----
$('scan').onclick=async()=>{
  const n=$('nets');n.textContent='Scanning...';
  try{
    await api('/api/scan?go=1');
    for(let i=0;i<12;i++){
      await new Promise(r=>setTimeout(r,1000));
      const j=await api('/api/scan');if(j.busy)continue;
      n.textContent='';
      j.nets.sort((a,b)=>b.r-a.r).forEach(w=>{const b=document.createElement('button');b.className='net';
        b.textContent=w.s+(w.o?'':' \u{1F512}');const s=document.createElement('span');s.textContent=w.r+' dBm';s.style.color='#6b7c8e';b.appendChild(s);
        b.onclick=()=>{$('ssid').value=w.s;$('pass').focus()};n.appendChild(b)});
      if(!j.nets.length)n.textContent='No networks found';return}
    n.textContent='Scan timed out';
  }catch(e){n.textContent='Scan failed'}
};
$('join').onclick=async()=>{
  const ss=$('ssid').value;if(!ss)return;
  joinSsid=ss;joining=Date.now();$('wm').textContent='Joining...';
  try{await api('/api/wifi',{method:'POST',body:new URLSearchParams({ssid:ss,pass:$('pass').value})})}catch(e){joining=0;$('wm').textContent='Failed to send'}
};


// ---- tabs ----
['Dashboard','Controls','Settings'].forEach((n,i)=>{const b=document.createElement('button');b.textContent=n;b.onclick=()=>showTab(i);$('nav').appendChild(b)});
function showTab(i){tab=i;localStorage.sleepyTab=i;
  [0,1,2].forEach(j=>{$('tab'+j).className='tab'+(j==i?' on':'');$('nav').children[j].className=j==i?'on':''});
  if(i==0)draw();if(i==2)loadInfo()}
showTab(tab);

// ---- settings ----
const num=(id,k,lo,hi)=>$(id).onchange=e=>{const v=Math.max(lo,Math.min(hi,+e.target.value||lo));e.target.value=v;send({[k]:v})};
num('ac','ac',600,3000);num('at','at',20,35);num('wr','wr',5,60);num('wk','wk',0,60);
$('wc').onchange=e=>send({wc:e.target.value});
$('ale').onclick=()=>{S.ae=!S.ae;tog('ale',S.ae);send({alr:+S.ae});if(S.ae&&window.Notification&&Notification.permission=='default')Notification.requestPermission()};
$('aq').onclick=()=>{S.aq=!S.aq;tog('aq',S.aq);send({aq:+S.aq})};
$('unit').textContent=F?'°F':'°C';$('hfmt').textContent=H12?'12 h':'24 h';
$('unit').onclick=()=>{F=!F;localStorage.sleepyF=F?1:0;$('unit').textContent=F?'°F':'°C';render(S);draw()};
$('hfmt').onclick=()=>{H12=!H12;localStorage.sleepyH12=H12?1:0;$('hfmt').textContent=H12?'12 h':'24 h';render(S)};
$('gmod').value=localStorage.sleepyModel||'';$('gmod').onchange=e=>{localStorage.sleepyModel=e.target.value.trim()};
function keym(){$('keym').textContent=localStorage.sleepyKey?(localStorage.sleepyKey.startsWith('gsk_')?'Groq key saved':'Claude key saved'):'No key saved'}
keym();$('keyb').addEventListener('click',keym);
$('keyx').onclick=()=>{localStorage.removeItem('sleepyKey');$('key').value='';keym()};
$('npb').onclick=async()=>{const n=$('npin').value.trim();
  if(!/^\d{6}$/.test(n)){$('secm').textContent='The PIN must be exactly 6 digits.';return}
  try{await fetch('/api/set?np='+n+'&pin='+encodeURIComponent(PIN),{method:'POST'});PIN=n;localStorage.sleepyPin=n;$('npin').value='';$('secm').textContent='PIN changed. It is also shown on Sleepy under Settings > MORE.'}
  catch(e){$('secm').textContent='Could not change the PIN.'}};
$('hpb').onclick=()=>{const n=$('hpw').value;
  if(n.length<8||n.length>63){$('secm').textContent='Use 8 to 63 characters.';return}
  api('/api/set?apw='+encodeURIComponent(n),{method:'POST'}).then(()=>{$('hpw').value='';$('secm').textContent='Hotspot password changed. It applies the next time the hotspot opens.'}).catch(()=>{})};
async function loadInfo(){try{const i=await api('/api/info'),u=i.up,d=Math.floor(u/86400),h=Math.floor(u%86400/3600),m=Math.floor(u%3600/60);
  $('info').textContent=['Address   '+(S.ip||'hotspot'),'WiFi      '+(i.rssi?i.rssi+' dBm':'not connected'),'Uptime    '+(d?d+' d ':'')+h+' h '+m+' min',
   'Free RAM  '+Math.round(i.heap/1024)+' KB','History   '+i.logn+' h logged','CO2       '+(i.sim?'NO SENSOR SIGNAL: values are simulated':'real MQ135 reading'),'Firmware  '+i.fw].join('\n')}catch(e){}}
setInterval(()=>{if(tab==2)loadInfo()},10000);
const BK=['lon','lh','lb','ab','mb','so','pw','pb','th','dk','wl','ac','at','aq','wr','wk','wc'];
$('bk').onclick=()=>{const o={};BK.forEach(k=>o[k]=+S[k]);o.alr=+S.ae;o.bed=S.bed;o.wake=S.wake;
  const a=document.createElement('a');a.href=URL.createObjectURL(new Blob([JSON.stringify(o,null,1)],{type:'application/json'}));
  a.download='sleepy-backup-'+S.date+'.json';a.click();$('bkm').textContent='Backup downloaded.'};
$('rs').onclick=()=>$('rsf').click();
$('rsf').onchange=async e=>{const f=e.target.files[0];if(!f)return;
  try{const o=JSON.parse(await f.text()),q={};
    BK.concat(['alr']).forEach(k=>{if(k in o&&isFinite(o[k]))q[k]=+o[k]});
    if(/^\d\d:\d\d$/.test(o.bed)){const t=hm(o.bed);q.bh=t.h;q.bm=t.m}
    if(/^\d\d:\d\d$/.test(o.wake)){const t=hm(o.wake);q.wh=t.h;q.wm=t.m}
    send(q);$('bkm').textContent='Settings restored.'}catch(x){$('bkm').textContent='That file is not a Sleepy backup.'}
  e.target.value=''};
$('rst').onclick=async()=>{if(!confirm('Erase ALL settings, the WiFi login and the history, then restart Sleepy?'))return;
  try{await api('/api/reset?confirm=1',{method:'POST'});localStorage.removeItem('sleepyPin');$('bkm').textContent='Resetting. Sleepy will open its Sleepy hotspot; join it and open 192.168.4.1.'}catch(x){}};

poll();loadHist();setInterval(poll,2000);setInterval(loadHist,30000);addEventListener('resize',draw);
</script></body></html>)HTML";

#endif
