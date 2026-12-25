/* PROPOSED icons: small drawn line icons instead of emoji / bare text.
   Icons are CSS masks on ::before, so the page's own script can keep rewriting text without removing them. */
(function () {
'use strict';
var S = {
  gauge: '<path d="M4 16a8 8 0 1 1 16 0"/><path d="M12 16l4-5"/>',
  moon: '<path d="M20 14.5A8 8 0 0 1 9.5 4a8 8 0 1 0 10.5 10.5z"/>',
  chart: '<path d="M4 20h16"/><path d="M7 16v-5M12 16V6M17 16v-8"/>',
  bolt: '<path d="M13 3L5 14h6l-1 7 8-11h-6z"/>',
  sparkle: '<path d="M12 3l1.8 5.2L19 10l-5.2 1.8L12 17l-1.8-5.2L5 10l5.2-1.8z"/><path d="M19 17v4M17 19h4"/>',
  bulb: '<path d="M9 18h6M10 21h4"/><path d="M12 3a6 6 0 0 0-3.5 10.9c.6.5 1 1.2 1 2.1h5c0-.9.4-1.6 1-2.1A6 6 0 0 0 12 3z"/>',
  monitor: '<rect x="3" y="4" width="18" height="12" rx="2"/><path d="M8 20h8M12 16v4"/>',
  bed: '<path d="M3 18V7M3 14h18v4M21 14v-2a3 3 0 0 0-3-3h-7v5"/><circle cx="7" cy="11" r="1.5"/>',
  timer: '<circle cx="12" cy="13" r="8"/><path d="M12 9v4l2.5 2M9 2h6"/>',
  palette: '<path d="M12 3a9 9 0 1 0 0 18c1.2 0 1.8-.8 1.8-1.7 0-1.3-1-1.5-1-2.6 0-.9.7-1.6 1.6-1.6H17a4 4 0 0 0 4-4C21 6.8 17 3 12 3z"/><circle cx="7.5" cy="11" r="1"/><circle cx="10" cy="7.5" r="1"/><circle cx="14.5" cy="7.5" r="1"/>',
  clock: '<circle cx="12" cy="12" r="9"/><path d="M12 7v5l3 2"/>',
  wifi: '<path d="M2 9a15 15 0 0 1 20 0M5 12.5a10.5 10.5 0 0 1 14 0M8.5 16a5.5 5.5 0 0 1 7 0"/><circle cx="12" cy="19.5" r="1"/>',
  bell: '<path d="M6 17V11a6 6 0 0 1 12 0v6l2 2H4z"/><path d="M10 21h4"/>',
  thermo: '<path d="M14 14.8V5a2 2 0 0 0-4 0v9.8a4 4 0 1 0 4 0z"/>',
  drop: '<path d="M12 3s6 6.5 6 11a6 6 0 0 1-12 0c0-4.5 6-11 6-11z"/>',
  wind: '<path d="M3 9h11a3 3 0 1 0-3-3M3 15h14a3 3 0 1 1-3 3M3 12h7"/>',
  sun: '<circle cx="12" cy="12" r="4"/><path d="M12 2v2M12 20v2M2 12h2M20 12h2M4.9 4.9l1.4 1.4M17.7 17.7l1.4 1.4M19.1 4.9l-1.4 1.4M6.3 17.7l-1.4 1.4"/>',
  sunrise: '<path d="M3 18h18M7 18a5 5 0 0 1 10 0M12 4v5M8.5 7.5L12 4l3.5 3.5"/>',
  key: '<circle cx="8" cy="15" r="4"/><path d="M11 12l9-9M16 7l3 3"/>',
  shield: '<path d="M12 3l8 3v6c0 5-3.5 8-8 9-4.5-1-8-4-8-9V6z"/>',
  info: '<circle cx="12" cy="12" r="9"/><path d="M12 11v6M12 7.5v.5"/>',
  tool: '<path d="M14.7 6.3a4 4 0 0 0-5 5L3 18l3 3 6.7-6.7a4 4 0 0 0 5-5l-2.7 2.7-2.3-.7-.7-2.3z"/>',
  power: '<path d="M12 3v9"/><path d="M6.3 6.3a8 8 0 1 0 11.4 0"/>',
  coffee: '<path d="M4 8h12v6a5 5 0 0 1-5 5H9a5 5 0 0 1-5-5zM16 10h2a2 2 0 0 1 0 4h-2M7 3v2M11 3v2"/>',
  chip: '<rect x="6" y="6" width="12" height="12" rx="2"/><path d="M9 2v4M15 2v4M9 18v4M15 18v4M2 9h4M2 15h4M18 9h4M18 15h4"/>',
  lock: '<rect x="5" y="11" width="14" height="10" rx="2"/><path d="M8 11V8a4 4 0 0 1 8 0v3"/>',
  alert: '<path d="M12 3l10 18H2z"/><path d="M12 10v5M12 18v.5"/>',
  refresh: '<path d="M20 11a8 8 0 0 0-14-4M4 4v4h4M4 13a8 8 0 0 0 14 4M20 20v-4h-4"/>',
  globe: '<circle cx="12" cy="12" r="9"/><path d="M3 12h18M12 3c3 3.2 3 14.8 0 18M12 3c-3 3.2-3 14.8 0 18"/>',
  cal: '<rect x="3" y="5" width="18" height="16" rx="2"/><path d="M3 10h18M8 3v4M16 3v4"/>',
  note: '<path d="M9 18V5l12-2v13"/><circle cx="6" cy="18" r="3"/><circle cx="18" cy="16" r="3"/>',
  grid: '<rect x="3" y="4" width="7" height="7" rx="2"/><rect x="14" y="4" width="7" height="7" rx="2"/><rect x="3" y="14" width="7" height="7" rx="2"/><rect x="14" y="14" width="7" height="7" rx="2"/>',
  target: '<circle cx="12" cy="12" r="8"/><circle cx="12" cy="12" r="3"/><path d="M12 2v3M12 19v3M2 12h3M19 12h3"/>'
};
function url(n) {
  var svg = '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 24 24" fill="none" stroke="#000" stroke-width="2" stroke-linecap="round" stroke-linejoin="round">' + S[n] + '</svg>';
  return 'url("data:image/svg+xml,' + encodeURIComponent(svg) + '")';
}
function mark(el, n) { if (!el || !S[n]) return; el.classList.add('ico'); el.style.setProperty('--i', url(n)); }
window.PVIcon = mark;

var css = '.ico::before{content:"";display:inline-block;width:1.2em;height:1.2em;margin-inline-end:8px;vertical-align:-.22em;background:currentColor;-webkit-mask:var(--i) center/contain no-repeat;mask:var(--i) center/contain no-repeat}' +
  'h2.ico::before{width:20px;height:20px;margin-inline-end:8px;vertical-align:-4px;background:#5b9bd5}' +
  '.rd>span.ico::before,.r>span.ico::before{color:#6b7c8e;width:18px;height:18px;margin-inline-end:8px;vertical-align:-4px}' +
  'details.grp>summary b.ico::before{width:20px;height:20px;margin-inline-end:16px;vertical-align:-4px;background:#5b9bd5}' +
  'button.ico::before{width:16px;height:16px;margin-inline-end:8px;vertical-align:-3px}' +
  '#alb::before{content:"";display:inline-block;width:20px;height:20px;margin-inline-end:8px;vertical-align:-4px;background:currentColor;-webkit-mask:' + url('alert') + ' center/contain no-repeat;mask:' + url('alert') + ' center/contain no-repeat}' +
  /* drawn switches instead of ON / OFF words */
  '#lon,#ab,#so,#dk,#ale,#wl,#aut,#aq,#ma,#wy{font-size:0!important;width:56px;height:32px;min-height:0!important;padding:0!important;border-radius:15px;background:#2a3a4c;position:relative;flex:none;transition:background .15s}' +
  '#lon::after,#ab::after,#so::after,#dk::after,#ale::after,#wl::after,#aut::after,#aq::after,#ma::after,#wy::after{content:"";position:absolute;top:4px;inset-inline-start:4px;width:24px;height:24px;border-radius:50%;background:#8a9bad;transition:transform .15s,background .15s}' +
  '#lon.on,#ab.on,#so.on,#dk.on,#ale.on,#wl.on,#aut.on,#aq.on,#ma.on,#wy.on{background:#5b9bd5}' +
  '#lon.on::after,#ab.on::after,#so.on::after,#dk.on::after,#ale.on::after,#wl.on::after,#aut.on::after,#aq.on::after,#ma.on::after,#wy.on::after{transform:translateX(24px);background:#fff}' +
  /* connection dot and signal bars */
  '#st::before{content:"";display:inline-block;width:8px;height:8px;border-radius:50%;margin-inline-end:8px;background:#6b7c8e;vertical-align:1px}' +
  '#st[data-s=online]::before{background:#3ecf8e}#st[data-s=hotspot]::before{background:#f0b429}#st[data-s=offline]::before{background:#e2445a}' +
  '.net svg{width:16px;height:16px;vertical-align:-3px;margin-inline-start:8px}.net .sig{display:inline-flex;align-items:flex-end;gap:4px;height:14px;margin-inline-end:8px;vertical-align:-2px}.net .sig i{width:4px;background:#2a3a4c;border-radius:1px}.net .sig i.f{background:#5b9bd5}' +
  '@media (prefers-reduced-motion:reduce){#lon,#ab,#so,#dk,#ale,#wl,#aut,#aq,#ma,#wy,#ma::after,#wy::after,#lon::after,#ab::after,#so::after,#dk::after,#ale::after,#wl::after,#aut::after,#aq::after{transition:none}}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var H2 = { 'Live readings': 'gauge', 'Sleep score': 'moon', 'History': 'chart', 'Automations': 'bolt', 'AI analysis': 'sparkle', 'Light strip': 'bulb', 'Screen brightness': 'monitor',
  'Sleep schedule': 'bed', 'Wake light': 'sunrise', 'AI': 'sparkle', 'Display': 'monitor', 'Security': 'shield', 'Device': 'info', 'Backup & reset': 'tool', 'Pomodoro': 'timer', 'Reminders': 'cal', 'Sleepy': 'moon', 'Light schedule': 'clock', 'Theme': 'palette', 'Clock': 'clock', 'WiFi': 'wifi', 'Alerts': 'bell', 'Your PC': 'monitor', 'Macro deck': 'grid', 'PC screen': 'gauge', 'Comfort ranges': 'thermo', 'Sunrise wake light': 'sunrise',
  'Sensors': 'chip', 'Change PIN': 'key', 'Hotspot password': 'shield', 'About': 'info', 'Maintenance': 'tool' };
var ROW = { 'Open Now playing when music starts': 'note', 'Show Windy when I call her': 'wind', 'Temperature': 'thermo', 'Humidity': 'drop', 'Air CO2': 'wind', 'Room light': 'sun', 'Power': 'power', 'Auto (room light)': 'sun', 'Bedtime': 'moon', 'Wake up': 'sunrise',
  'Chimes': 'bell', 'Work min': 'timer', 'Break min': 'coffee', 'Dark background': 'moon', 'Air & heat alerts': 'bell', 'Sunrise wake light': 'sunrise', 'Analyze each morning': 'sparkle', 'CO2 limit (ppm)': 'wind', 'Temperature limit (\u00b0C)': 'thermo', 'No beep in sleep hours': 'bell', 'Fade-in (min)': 'sunrise', 'Stay lit after (min)': 'sun', 'Colour': 'palette', 'Temperature unit': 'thermo', 'Clock format': 'clock' };
var GRP = { 'Alerts and wake-up': 'bell', 'Look and time': 'palette', 'WiFi and PIN': 'wifi', 'Advanced': 'tool' };

[].forEach.call(document.querySelectorAll('h2'), function (e) { mark(e, H2[e.textContent.trim()]); });
[].forEach.call(document.querySelectorAll('.rd>span,.r>span'), function (e) { var t = e.firstChild && e.firstChild.nodeType === 3 ? e.firstChild.nodeValue.trim() : e.textContent.trim(); mark(e, ROW[t]); });
[].forEach.call(document.querySelectorAll('details.grp>summary b'), function (e) { mark(e, GRP[e.textContent.trim()]); });
mark(document.getElementById('scan'), 'wifi'); mark(document.getElementById('join'), 'wifi'); mark(document.getElementById('sync'), 'refresh'); mark(document.getElementById('cal'), 'target');
mark(document.getElementById('aip'), 'moon'); mark(document.getElementById('rms'), 'sparkle'); mark(document.getElementById('rma'), 'cal');

// accessibility for the drawn switches
['lon', 'ab', 'so', 'dk', 'ale', 'wl', 'aut', 'aq', 'ma', 'wy'].forEach(function (id) {
  var b = document.getElementById(id); if (!b) return;
  var lab = b.previousElementSibling; b.setAttribute('role', 'switch'); b.setAttribute('aria-label', lab ? lab.textContent.trim() : id);
  var sync = function () { b.setAttribute('aria-checked', b.classList.contains('on') ? 'true' : 'false'); };
  sync(); new MutationObserver(sync).observe(b, { attributes: true, attributeFilter: ['class'] });
});

// header connection dot
var stEl = document.getElementById('st');
function stSync() { var t = stEl.textContent.toLowerCase(); stEl.dataset.s = /not connected|offline|lost|error|غير متصل/.test(t) ? 'offline' : /setup|hotspot|وضع الإعداد/.test(t) ? 'hotspot' : /connected|online|^متصل$/.test(t) ? 'online' : ''; }
stSync(); new MutationObserver(stSync).observe(stEl, { childList: true, characterData: true, subtree: true });

// WiFi list: padlock drawing instead of the emoji, plus signal bars
var LOCK = '<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="2" stroke-linecap="round" stroke-linejoin="round" aria-label="secured">' + S.lock + '</svg>';
function fixNets() {
  [].forEach.call(document.querySelectorAll('#nets button.net'), function (b) {
    if (b.dataset.done) return; b.dataset.done = 1;
    var t = b.firstChild; if (t && t.nodeType === 3 && t.nodeValue.indexOf('\u{1F512}') > -1) { t.nodeValue = t.nodeValue.replace(/\s*\u{1F512}/u, ''); var l = document.createElement('span'); l.innerHTML = LOCK; l.style.color = '#9fb0c2'; b.insertBefore(l, b.children[0]); }
    var sp = b.querySelector('span:last-child'), db = sp ? parseInt(sp.textContent, 10) : NaN;
    if (!isNaN(db)) { var n = db >= -55 ? 4 : db >= -65 ? 3 : db >= -75 ? 2 : 1, g = document.createElement('span'); g.className = 'sig'; g.setAttribute('aria-label', 'signal ' + n + ' of 4');
      for (var i = 1; i <= 4; i++) { var bar = document.createElement('i'); bar.style.height = (3 + i * 3) + 'px'; if (i <= n) bar.className = 'f'; g.appendChild(bar); } sp.insertBefore(g, sp.firstChild); }
  });
}
new MutationObserver(fixNets).observe(document.getElementById('nets'), { childList: true }); fixNets();
})();
