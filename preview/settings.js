/* PROPOSED Settings page for the Sleepy phone dashboard (preview only).
   Reuses the page's own api() (adds the PIN, handles 401/429) and its card/button styles. */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
var C = {};                                       // last settings from the device
var DEF = { co2On: 1200, co2Off: 1000, tOn: 26, tOff: 25, tLo: 16, tHi: 20, hLo: 40, hHi: 60, ramp: 20, hold: 10, tAdj: 0, hAdj: 0 };

var cards = [
  { id: 'al', title: 'Alerts', note: 'Turns on at the first level, off below the second.',
    f: [['co2On', 'CO2 alert on', 'ppm', 50], ['co2Off', 'CO2 alert off below', 'ppm', 50], ['tOn', 'Heat alert on', '°C', 0.5], ['tOff', 'Heat alert off below', '°C', 0.5]] },
  { id: 'cf', title: 'Comfort ranges', note: 'Scores lose points outside these ranges.',
    f: [['tLo', 'Temperature from', '°C', 0.5], ['tHi', 'Temperature to', '°C', 0.5], ['hLo', 'Humidity from', '%', 5], ['hHi', 'Humidity to', '%', 5]] },
  { id: 'wk', title: 'Sunrise wake light', note: 'Fades up before wake time, then stays on.',
    f: [['ramp', 'Fade-up before wake time', 'min', 5], ['hold', 'Stay on after wake time', 'min', 5]] },
  { id: 'sn', title: 'Sensors', note: 'Added to every reading.',
    f: [['tAdj', 'Temperature offset', '°C', 0.1], ['hAdj', 'Humidity offset', '%', 1]], extra: 'cal' }
];

var css = '.c .row{display:flex;align-items:center;justify-content:space-between;gap:16px;margin:8px 0}.c .row label{flex:1;font-size:15px}' +
  '.c .row input[type=number]{width:96px;text-align:right}.c .row u{text-decoration:none;color:#6b7c8e;font-size:13px;width:30px}' +
  '.c .acts{display:flex;gap:8px;margin-top:16px}.c .acts button{flex:1}' +
  '.c .ok{color:#3ecf8e}.c .bad{color:#ff6b7d}' +
  '.c button.danger{background:#3a1a22;color:#ff8a98}.c button.danger.arm{background:#e2445a;color:#fff}' +
  '.c .kv{display:flex;justify-content:space-between;font-size:14px;margin:8px 0;color:#c9d6e3}.c .kv span:first-child{color:#6b7c8e}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var sv = document.createElement('div'); sv.id = 'sv';
var h = '';
function sec() {}
cards.forEach(function (c, i) {
  h += '<div class="c" id="c_' + c.id + '"><h2>' + c.title + '</h2><div class="m" style="margin:-8px 0 16px">' + c.note + '</div>';
  c.f.forEach(function (f) {
    h += '<div class="row"><label for="s_' + f[0] + '">' + f[1] + '</label><input type="number" id="s_' + f[0] + '" data-k="' + f[0] + '" step="' + f[3] + '" inputmode="decimal"><u>' + f[2] + '</u></div>';
  });
  if (c.extra === 'cal') h += '<div class="row"><label>CO2 reading now<div class="m" style="margin:4px 0 0" id="calnow"></div></label><button id="cal">Set air to 400 ppm</button></div><div class="m">Run after airing the room for 10 minutes.</div>';
  h += '<div class="acts"><button class="on" data-save="' + c.id + '">Save</button><button data-reset="' + c.id + '">Defaults</button></div><div class="m" id="m_' + c.id + '"></div></div>';
});
h += '<div class="c" id="c_pin"><h2>Change PIN</h2><div class="row"><label for="p_old">Current PIN</label><input type="password" id="p_old" inputmode="numeric" maxlength="6" style="width:110px;text-align:center"></div>' +
  '<div class="row"><label for="p_new">New PIN (6 digits)</label><input type="password" id="p_new" inputmode="numeric" maxlength="6" style="width:110px;text-align:center"></div>' +
  '<div class="acts"><button class="on" id="pinsave">Change PIN</button></div><div class="m" id="m_pin"></div></div>' +
  '<div class="c" id="c_ap"><h2>Hotspot password</h2><div class="m" style="margin:-8px 0 16px">Used when Sleepy cannot find your WiFi.</div>' +
  '<input type="text" id="s_apPw" data-k="apPw" maxlength="63" autocomplete="off"><div class="acts"><button class="on" id="appw">Save</button></div><div class="m" id="m_ap"></div></div>';
h += '<div class="c" id="c_about"><h2>About</h2><div id="about"></div></div>' +
  '<div class="c" id="c_maint"><h2>Maintenance</h2><div class="acts" style="flex-direction:column;margin-top:0">' +
  '<button data-act="reboot">Reboot Sleepy</button><button class="danger" data-act="clearhist">Clear history</button><button class="danger" data-act="factory">Factory reset</button></div>' +
  '<div class="m" id="m_act">Red buttons need a second tap.</div></div>';
sv.innerHTML = h; sv.style.display = 'none'; document.body.appendChild(sv);

function msg(id, text, ok) { var e = $(id); e.textContent = text; e.className = 'm ' + (ok ? 'ok' : 'bad'); if (ok) setTimeout(function () { if (e.textContent === text) e.textContent = ''; }, 2500); }
function fill(c) {
  C = c;
  var ac = [].filter.call(document.querySelectorAll('.c'), function (x) { var h = x.querySelector(':scope > h2'); return h && h.textContent.trim() === 'Automations'; })[0];
  if (ac) { var ms = ac.querySelectorAll('.m'); if (ms[0]) ms[0].innerHTML = 'CO2 above ' + c.co2On + ' ppm or heat above ' + c.tOn + ' &deg;C. No beeps between bedtime and wake time.'; if (ms[1]) ms[1].textContent = 'Fades up ' + c.ramp + ' min before wake time.'; }
  [].forEach.call(document.querySelectorAll('#c_al [data-k],#c_cf [data-k],#c_wk [data-k],#c_sn [data-k],#s_apPw'), function (i) { if (document.activeElement !== i) i.value = c[i.dataset.k]; });
  $('calnow').textContent = c.live.p + ' ppm' + (c.pAdj ? ' (offset ' + (c.pAdj > 0 ? '+' : '') + c.pAdj + ')' : '');
  var a = c.about, u = a.up, up = Math.floor(u / 3600) + ' h ' + Math.floor(u % 3600 / 60) + ' min';
  $('about').innerHTML = [['Firmware', a.fw], ['Address', a.host + ' · ' + a.ip], ['WiFi', a.ssid + (a.rssi ? ' (' + a.rssi + ' dBm)' : '')], ['Uptime', up], ['Free memory', a.heap + ' KB'], ['History stored', a.hist + ' hours']]
    .map(function (r) { return '<div class="kv"><span>' + r[0] + '</span><span>' + r[1] + '</span></div>'; }).join('');
}
function load() { return api('/api/settings').then(fill).catch(function () {}); }
function post(params) { return api('/api/settings', { method: 'POST', headers: { 'Content-Type': 'application/x-www-form-urlencoded' }, body: new URLSearchParams(params).toString() }); }

window.PVLoadSettings = load;
load();
setInterval(function () { if ($('c_al').offsetParent !== null) load(); }, 3000);

document.addEventListener('click', function (e) {
  var b = e.target.closest('button'); if (!b || !b.closest('.c[id^="c_"]')) return;
  if (b.dataset.save) {
    var c = cards.filter(function (x) { return x.id === b.dataset.save; })[0], p = {};
    c.f.forEach(function (f) { p[f[0]] = $('s_' + f[0]).value; });
    post(p).then(function (r) { if (r.err) msg('m_' + c.id, r.err, 0); else { fill(r); msg('m_' + c.id, 'Saved', 1); } }).catch(function () {});
  } else if (b.dataset.reset) {
    var c2 = cards.filter(function (x) { return x.id === b.dataset.reset; })[0], p2 = {};
    c2.f.forEach(function (f) { p2[f[0]] = DEF[f[0]]; });
    post(p2).then(function (r) { if (r.err) msg('m_' + c2.id, r.err, 0); else { fill(r); msg('m_' + c2.id, 'Back to defaults', 1); } }).catch(function () {});
  } else if (b.id === 'cal') {
    api('/api/calibrate').then(function (r) { fill(r); msg('m_sn', 'Calibrated: the current air now reads 400 ppm', 1); }).catch(function () {});
  } else if (b.id === 'appw') {
    post({ apPw: $('s_apPw').value }).then(function (r) { if (r.err) msg('m_ap', r.err, 0); else { fill(r); msg('m_ap', 'Saved. Takes effect the next time the hotspot starts.', 1); } }).catch(function () {});
  } else if (b.id === 'pinsave') {
    api('/api/pin?old=' + encodeURIComponent($('p_old').value) + '&new=' + encodeURIComponent($('p_new').value)).then(function (r) {
      if (r.err) return msg('m_pin', r.err, 0);
      PIN = $('p_new').value; localStorage.sleepyPin = PIN; $('p_old').value = ''; $('p_new').value = ''; msg('m_pin', 'PIN changed', 1);
    }).catch(function () {});
  } else if (b.dataset.act) {
    var a = b.dataset.act;
    if (a !== 'reboot' && !b.classList.contains('arm')) {            // red buttons need a second tap
      b.classList.add('arm'); b.dataset.t = b.textContent; b.textContent = 'Tap again to confirm';
      setTimeout(function () { b.classList.remove('arm'); if (b.dataset.t) b.textContent = b.dataset.t; }, 3000); return;
    }
    api('/api/action?do=' + a).then(function (r) {
      b.classList.remove('arm'); if (b.dataset.t) b.textContent = b.dataset.t;
      if (a === 'factory') { PIN = r.pin; localStorage.sleepyPin = PIN; }
      msg('m_act', a === 'reboot' ? 'Rebooting… Sleepy is back in a few seconds.' : a === 'clearhist' ? 'History cleared.' : 'Factory reset done. PIN is 123456 again.', 1);
      load();
    }).catch(function () {});
  }
});
})();
