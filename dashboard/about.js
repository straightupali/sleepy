/* "About this device" card: the info text as label / value rows, and a reset message that says what happens to the PIN. */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
var T = function (s) { return window.PVT ? PVT(s) : s; };
var css = '.c .kv{display:flex;justify-content:space-between;gap:16px;font-size:14px;margin:8px 0;color:#c9d6e3}.c .kv span:first-child{color:#6b7c8e;flex:none}.c .kv span:last-child{text-align:end}' +
  '.c button#rst{background:#e2445a;color:#fff}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var box = document.createElement('div'); box.id = 'info'; box.textContent = '';
var old = $('info'); old.replaceWith(box);
window.loadInfo = async function () {
  try {
    var i = await api('/api/info'), u = i.up, d = Math.floor(u / 86400), h = Math.floor(u % 86400 / 3600), m = Math.floor(u % 3600 / 60);
    var rows = [
      ['Address', S.ip || '(hotspot)'],
      ['WiFi signal', i.rssi ? i.rssi + ' dBm' : 'Not connected'],
      ['Uptime', (d ? d + ' d ' : '') + h + ' h ' + m + ' min'],
      ['Free memory', Math.round(i.heap / 1024) + ' KB'],
      ['History stored', i.logn + ' h logged'],
      ['Air sensor', i.sim ? 'No sensor signal: air values are simulated' : 'Real air sensor reading'],
      ['Firmware', i.fw]
    ];
    box.innerHTML = rows.map(function (r) { return '<div class="kv"><span></span><span></span></div>'; }).join('');
    [].forEach.call(box.children, function (e, k) { e.children[0].textContent = T(rows[k][0]); e.children[1].textContent = T(rows[k][1]); if (k === 5 && i.sim) e.children[1].style.color = '#f0b13a'; });
  } catch (e) {}
};
})();
