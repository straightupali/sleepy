/* PROPOSED everyday layer: plain words, one clear answer on Home, quick actions instead of raw sliders,
   and every technical setting moved under Settings > Advanced. Cards are reused, so the page's own script keeps working. */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
function all(sel) { return [].slice.call(document.querySelectorAll(sel)); }
function light() { return document.documentElement.dataset.theme === 'light'; }
function colr(v) { var L = light(); return v >= 80 ? (L ? '#157a45' : '#3fd98a') : v >= 60 ? (L ? '#a86a00' : '#f0a830') : (L ? '#cf2f45' : '#e2445a'); }

var css = '.c h2{font-size:16px;letter-spacing:0;text-transform:none;color:#e8f0f8;font-weight:600}' +
  'button,input[type=time],input[type=number],input[type=text],input[type=password]{min-height:44px}' +
  '#hero{display:flex;align-items:center;gap:24px}' +
  '#hero svg{width:112px;height:112px;flex:none}#hero .rg{fill:none;stroke-width:10;stroke-linecap:round}' +
  '#hero .hn{font:700 34px system-ui,sans-serif;fill:#e8f0f8;text-anchor:middle}' +
  '#hero .hk{font-size:13px;color:#9fb0c2}#hero .hw{font-size:24px;font-weight:700;margin:4px 0 8px}' +
  '#hero .ht{font-size:15px;color:#c9d6e3;line-height:1.4}#hero .hl{font-size:13px;color:#9fb0c2;margin-top:8px}' +
  '#hero .hl b{font-weight:600}' +
  '.rd{align-items:center}.rd>span{display:flex;align-items:center;white-space:nowrap}#tip{display:none}' +
  '.rd em.chip{font-size:12px;padding:4px 8px;border-radius:999px;margin-inline-start:8px;display:inline-block;background:#1b2836;color:#9fb0c2;white-space:nowrap}' +
  '.rd em.g{background:#12392a;color:#3fd98a}.rd em.a{background:#3b2d10;color:#f0b13a}.rd em.r{background:#3d1820;color:#ff7b8c}' +
  '.sl{font-size:13px;color:#9fb0c2;margin:16px 0 4px}' +
  '.pre{display:flex;flex-wrap:wrap;gap:8px}.pre button{width:44px;height:44px;padding:0;border-radius:50%;border:2px solid #05070c}' +
  '.pre button:active{outline:3px solid #fff}' +
  '.stp{display:flex;align-items:center;gap:8px}.stp button{width:44px;padding:0;font-size:20px;line-height:1}.stp input{width:56px;text-align:center;padding:8px 0}' +
  '#aid{margin-top:8px}input[type=number]{width:88px}.stp input{width:56px}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

function card(t) { return all('.c').filter(function (c) { var h = c.querySelector(':scope > h2'); return h && h.textContent.trim() === t; })[0]; }
function firstText(el) { for (var n = el.firstChild; n; n = n.nextSibling) if (n.nodeType === 3 && n.nodeValue.trim()) return n; return null; }
function ren(els, map) {
  els.forEach(function (e) { var n = firstText(e); if (!n) return; var t = n.nodeValue.trim(); if (map[t]) n.nodeValue = n.nodeValue.replace(t, map[t]); });
}

/* ---------- hero: one answer on Home ---------- */
var home = $('pane-home'), R = 52, CIRC = 2 * Math.PI * R;
var hero = document.createElement('div'); hero.className = 'c'; hero.id = 'hero';
hero.innerHTML = '<svg viewBox="0 0 120 120" role="img" aria-label="Room score"><circle class="rg" cx="60" cy="60" r="' + R + '" stroke="#1b2836"/>' +
  '<circle class="rg" id="hring" cx="60" cy="60" r="' + R + '" stroke="#3fd98a" stroke-dasharray="0 ' + CIRC + '" transform="rotate(-90 60 60)"/>' +
  '<text class="hn" id="hnum" x="60" y="72">--</text></svg>' +
  '<div><div class="hk">Your room right now</div><div class="hw" id="hw">Checking…</div><div class="ht" id="htip"></div><div class="hl" id="hl"></div></div>';
home.insertBefore(hero, home.firstChild);
var old = card('Sleep score'); if (old) old.hidden = true;

function word(v) { return v >= 90 ? 'Great' : v >= 75 ? 'Good' : v >= 60 ? 'Fair' : 'Needs attention'; }
function heroUpdate() {
  if (typeof S === 'undefined' || !S || S.rs === undefined) return;
  var ok = S.rs >= 0, c = ok ? colr(S.rs) : '#6b7c8e';
  $('hnum').textContent = ok ? S.rs : '--'; $('hnum').style.fill = ok ? c : '#9fb0c2';
  $('hring').setAttribute('stroke', c); $('hring').setAttribute('stroke-dasharray', (ok ? CIRC * S.rs / 100 : 0) + ' ' + CIRC);
  $('hw').textContent = ok ? word(S.rs) : 'No reading'; $('hw').style.color = ok ? c : '';
  $('htip').textContent = S.tip || '';
  var T = function (s, a) { return window.PVT ? PVT(s, a) : s.replace('{0}', a[0]).replace('{1}', a[1]); };
  $('hl').innerHTML = S.ss >= 0 ? T('Last night {0} out of 100 · {1} h tracked', ['<b style="color:' + colr(S.ss) + '">' + S.ss + '</b>', S.sn]) : T('Last night: not enough data yet', []);
}

/* ---------- readings: words instead of ranges ---------- */
var ROWS = [
  ['t', function (s) { return s.t == null ? ['No reading', ''] : s.rt >= 90 ? ['Comfortable', 'g'] : [s.t > 18 ? 'Too warm' : 'Too cold', s.rt >= 60 ? 'a' : 'r']; }],
  ['h', function (s) { return s.h == null ? ['No reading', ''] : s.rh >= 90 ? ['Comfortable', 'g'] : [s.h > 50 ? 'Humid' : 'Dry', s.rh >= 60 ? 'a' : 'r']; }],
  ['ppm', function (s) { return s.rc >= 90 ? ['Fresh', 'g'] : s.rc >= 60 ? ['Getting stuffy', 'a'] : ['Stuffy', 'r']; }],
  ['lgt', function (s) { return [s.lgt < 5 ? 'Dark' : s.lgt < 30 ? 'Dim' : 'Bright', '']; }]
];
var rows = ROWS.map(function (r) { var row = $(r[0]).closest('.rd'), em = row.querySelector('em'); em.className = 'chip'; em.textContent = ''; return em; });
ren(all('.rd>span'), { 'Air CO2': 'Air quality', 'Room light': 'Light' });
function rowsUpdate() {
  if (typeof S === 'undefined' || !S || S.rs === undefined) return;
  ROWS.forEach(function (r, i) { var w = r[1](S); rows[i].textContent = w[0]; rows[i].className = 'chip ' + w[1]; });
}
ren(all('.rd>span'), {});

/* ---------- plain names ---------- */
ren(all('h2'), { 'Live readings': 'Readings', 'History': 'Trends', 'AI analysis': 'Sleep advice', 'Light strip': 'Night light',
  'Sleep schedule': 'Bedtime and wake-up', 'Pomodoro': 'Focus timer', 'Theme': 'Sleepy screen colour', 'Clock': 'Date and time', 'Alerts': 'Warnings',
  'Wake light': 'Wake-up light', 'AI': 'Sleep advice setup', 'Display': 'Units and clock', 'Security': 'PIN and hotspot', 'Device': 'About this device',
  'Backup & reset': 'Backup and reset' });
ren(all('.r>span'), { 'Air & heat alerts': 'Warn me about stuffy or hot air', 'Sunrise wake light': 'Wake-up light', 'Power': 'On', 'Auto (room light)': 'Adjust automatically',
  'Chimes': 'Play chimes', 'Work min': 'Focus (minutes)', 'Break min': 'Break (minutes)', 'Dark background': 'Dark screen', 'Analyze each morning': 'Get advice every morning',
  'CO2 limit (ppm)': 'Air alert level (ppm CO2)', 'Temperature limit (\u00b0C)': 'Heat alert level (\u00b0C)', 'No beep in sleep hours': 'Stay quiet during sleep hours',
  'Fade-in (min)': 'Fade in (minutes)', 'Stay lit after (min)': 'Stay on after (minutes)' });
[['ai', 'Get advice'], ['scan', 'Find networks'], ['join', 'Connect'], ['sync', 'Set from this phone']].forEach(function (x) {
  var b = $(x[0]); if (b) { var n = firstText(b); if (n) n.nodeValue = x[1]; }
});

/* ---------- night light: quick colours, labelled sliders ---------- */
function lab(t, before) { var d = document.createElement('div'); d.className = 'sl'; d.textContent = t; before.before(d); return d; }
function fire(el, type) { el.dispatchEvent(new Event(type, { bubbles: true })); }
var PRE = [['Amber', 20, 110], ['Sunset', 8, 180], ['Forest', 85, 120], ['Ocean', 150, 140], ['Lavender', 205, 130], ['Rose', 235, 150]];
var pre = document.createElement('div'); pre.className = 'pre'; pre.setAttribute('role', 'group'); pre.setAttribute('aria-label', 'Quick colours');
PRE.forEach(function (p) {
  var b = document.createElement('button'); b.title = p[0]; b.setAttribute('aria-label', p[0]); b.style.background = 'hsl(' + Math.round(p[1] * 360 / 255) + ',100%,50%)';
  b.onclick = function () { if (!$('lon').classList.contains('on')) $('lon').click(); $('lh').value = p[1]; fire($('lh'), 'input'); $('lb').value = p[2]; fire($('lb'), 'input'); };
  pre.appendChild(b);
});
lab('Quick colours', $('lh')); $('lh').previousSibling.after(pre);
lab('Colour', $('lh')); lab('Brightness', $('lb')); lab('Brightness', $('mb'));

/* ---------- focus timer: steppers instead of typing ---------- */
['pw', 'pb'].forEach(function (id) {
  var inp = $(id), w = document.createElement('div'); w.className = 'stp';
  var mk = function (t, label, dir) { var b = document.createElement('button'); b.textContent = t; b.setAttribute('aria-label', label); b.onclick = function () { dir > 0 ? inp.stepUp() : inp.stepDown(); fire(inp, 'change'); }; return b; };
  inp.before(w); w.appendChild(mk('\u2212', 'Less', -1)); w.appendChild(inp); w.appendChild(mk('+', 'More', 1));
});

/* ---------- header in plain words ---------- */
var clk = $('clk'), stt = $('st');
function fmtClk() { var m = /^(\d+):(\d\d):\d\d(?: ([ap]m))?$/i.exec(clk.textContent); if (!m) return; clk.textContent = m[3] ? m[1] + ':' + m[2] + ' ' + m[3].toUpperCase() : m[1] + ':' + m[2]; }
function fmtSt() { var t = stt.textContent, map = { online: 'Connected', hotspot: 'Setup mode', offline: 'Not connected', connecting: 'Connecting…' }; if (map[t]) stt.textContent = map[t]; }
new MutationObserver(fmtClk).observe(clk, { childList: true, characterData: true, subtree: true });
new MutationObserver(fmtSt).observe(stt, { childList: true, characterData: true, subtree: true });
fmtClk(); fmtSt();

var adv = all('details.grp').filter(function (d) { return d.querySelector('summary b').textContent === 'Advanced'; })[0];

/* hint above Advanced */
all('details.grp').forEach(function (d) { if (d === adv) { var m = d.querySelector('summary span'); if (m) m.textContent = 'Most people never need these'; } });

setInterval(function () { heroUpdate(); rowsUpdate(); }, 500); heroUpdate(); rowsUpdate();
})();
