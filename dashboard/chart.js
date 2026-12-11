/* PROPOSED chart: all four readings on one chart at the same time, each in its own colour.
   Replaces the page's one-metric-at-a-time draw(). Each line is scaled to its own range so the shapes compare;
   the legend chips show the real values and drag/tap on the chart reads all four at one moment. */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
var T = function (s) { return window.PVT ? PVT(s) : s; };
var LT = function () { return document.documentElement.dataset.theme === 'light'; };
var LC = { t: '#d4472c', h: '#2f7fc4', p: '#2e9e5e', l: '#c99a00' };
var col = function (k) { return LT() ? LC[k] : M[k][1]; };
var KEYS = ['t', 'h', 'p', 'l'], vis = { t: 1, h: 1, p: 1, l: 1 }, cur = null;
var NAME = { t: 'Temp', h: 'Humidity', p: 'Air', l: 'Light' };
var FMT = { t: function (v) { return (F ? v * 9 / 5 + 32 : v).toFixed(1) + '<small>' + (F ? '°F' : '°C') + '</small>'; }, h: function (v) { return Math.round(v) + '<small>%</small>'; },
            p: function (v) { return Math.round(v) + '<small>ppm</small>'; }, l: function (v) { return Math.round(v) + '<small>%</small>'; } };

var css = '#cv{height:200px;touch-action:pan-y;cursor:crosshair}' +
  '#tabs{display:grid;grid-template-columns:repeat(4,1fr);gap:8px;margin-bottom:16px}' +
  '#tabs button{display:flex;flex-direction:column;align-items:flex-start;gap:4px;padding:8px;text-align:start;font-size:12px;min-width:0;border:1px solid transparent;background:#1b2836;color:#e8f0f8}' +
  '#tabs button .nm{display:flex;align-items:center;gap:8px;color:#9fb0c2;white-space:nowrap}' +
  '#tabs button .nm i{width:8px;height:8px;border-radius:50%;flex:none}' +
  '#tabs button b{font-size:16px;white-space:nowrap}#tabs button b small{font-size:11px;font-weight:400;color:#9fb0c2;margin-inline-start:4px}' +
  '#tabs button.off{background:transparent;border-color:#1b2836;opacity:.55}#tabs button.off b{color:#6b7c8e}' +
  '#cr{display:flex;justify-content:space-between;margin:0 0 8px}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var cv = $('cv'), cr = document.createElement('div'); cr.className = 'm'; cr.id = 'cr'; cr.style.margin = '0 0 8px';
cv.before(cr);
var cn = document.createElement('div'); cn.className = 'm'; cn.textContent = 'Lines use separate scales. Drag to read values. Tap a name to hide it.';
cv.after(cn);

// build the legend chips once (replaces the page's one-at-a-time tabs)
var tabs = $('tabs'); tabs.innerHTML = '';
var chip = {};
KEYS.forEach(function (k) {
  var b = document.createElement('button'); b.setAttribute('aria-pressed', 'true');
  b.innerHTML = '<span class="nm"><i style="background:' + M[k][1] + '"></i>' + NAME[k] + '</span><b>--</b>';
  b.onclick = function () { var n = KEYS.filter(function (x) { return vis[x]; }).length; if (vis[k] && n === 1) return; vis[k] = vis[k] ? 0 : 1; window.draw(); };
  tabs.appendChild(b); chip[k] = b;
});

function ser(k) {                              // same data the page's series() builds, for any metric
  if (!H) return null;
  if (!range) return { d: H[k], unit: H.step, kind: 'm' };
  var L = H.log; if (!L || L.length < 2) return null;
  var a = L[0][0], b = L[L.length - 1][0], d = new Array(b - a + 1).fill(null);
  L.forEach(function (r) { d[r[0] - a] = r[IDX[k]]; });
  return { d: d, unit: 3600, kind: 'h' };
}
function ago(i, n, s) {
  var sec = (n - 1 - i) * s.unit;
  if (sec < 45) return 'Now';
  if (s.kind === 'm') return Math.round(sec / 60) + ' min ago';
  var h = Math.round(sec / 3600); return h >= 48 ? (Math.round(h / 2.4) / 10) + ' days ago' : h + ' h ago';
}

window.draw = function () {
  [].forEach.call($('rng').children, function (b, i) { b.className = i === range ? 'on' : ''; });
  var w = cv.clientWidth, h = cv.clientHeight, dpr = devicePixelRatio || 1; if (!w) return;
  cv.width = w * dpr; cv.height = h * dpr;
  var x = cv.getContext('2d'); x.scale(dpr, dpr); x.clearRect(0, 0, w, h);
  var data = {}, any = null;
  KEYS.forEach(function (k) { var s = ser(k); if (s && s.d.length >= 2) { data[k] = s; any = any || s; } });
  KEYS.forEach(function (k) { chip[k].querySelector('i').style.background = col(k); chip[k].className = vis[k] ? '' : 'off'; chip[k].setAttribute('aria-pressed', vis[k] ? 'true' : 'false'); });
  if (!any) { x.fillStyle = '#6b7c8e'; x.font = '14px system-ui'; x.fillText(T('collecting data...'), 8, 24); cr.textContent = ''; return; }

  var top = 8, bot = h - 24, left = 4, right = w - 4;
  x.strokeStyle = LT() ? '#e1e8f0' : '#1b2836'; x.lineWidth = 1;
  for (var g = 0; g < 4; g++) { var gy = Math.round(top + (bot - top) * g / 3) + .5; x.beginPath(); x.moveTo(left, gy); x.lineTo(right, gy); x.stroke(); }

  var fi = cur == null ? null : Math.min(1, Math.max(0, cur));
  var vals = {};
  KEYS.forEach(function (k) {
    var s = data[k]; if (!s) return;
    var sc = M[k][2], d = s.d.map(function (v) { return v == null ? null : v * sc; }), v = d.filter(function (a) { return a != null; });
    if (!v.length) return;
    var lo = Math.min.apply(null, v), hi = Math.max.apply(null, v); if (hi - lo < 1e-9) { lo -= .5; hi += .5; } var pad = (hi - lo) * .1; lo -= pad; hi += pad;
    var idx = fi == null ? d.length - 1 : Math.round(fi * (d.length - 1)); vals[k] = d[idx];
    if (!vis[k]) return;
    var X = function (i) { return left + i / (d.length - 1) * (right - left); }, Y = function (a) { return bot - (a - lo) / (hi - lo) * (bot - top); };
    x.strokeStyle = col(k); x.lineWidth = 2; x.lineJoin = 'round'; x.lineCap = 'round'; x.beginPath();
    var pen = false; d.forEach(function (a, i) { if (a == null) { pen = false; return; } pen ? x.lineTo(X(i), Y(a)) : x.moveTo(X(i), Y(a)); pen = true; }); x.stroke();
    if (vals[k] != null) { x.fillStyle = col(k); x.beginPath(); x.arc(X(idx), Y(vals[k]), 4, 0, 6.2832); x.fill(); x.strokeStyle = LT() ? '#ffffff' : '#101822'; x.lineWidth = 2; x.stroke(); }
  });
  if (fi != null) { var cx = left + fi * (right - left); x.strokeStyle = LT() ? '#7a8a9b' : '#9fb0c2'; x.lineWidth = 1; x.setLineDash([4, 4]); x.beginPath(); x.moveTo(cx, top); x.lineTo(cx, bot); x.stroke(); x.setLineDash([]); }

  x.fillStyle = LT() ? '#5b6b7c' : '#6b7c8e'; x.font = '12px system-ui'; x.textAlign = 'left';
  var lab = !range ? '-' + Math.round(H.n * H.step / 60) + ' min' : ago(0, any.d.length, any).replace(' ago', '');
  x.fillText(T(!range ? lab : '-' + lab), 4, h - 4); x.textAlign = 'right'; x.fillText(T('now'), w - 4, h - 4);

  KEYS.forEach(function (k) { chip[k].lastChild.innerHTML = vals[k] == null ? '--' : FMT[k](vals[k]); });
  var ix = fi == null ? any.d.length - 1 : Math.round(fi * (any.d.length - 1));
  cr.textContent = fi == null ? 'Latest values' : ago(ix, any.d.length, any);
};

function at(e) { var r = cv.getBoundingClientRect(); cur = (e.clientX - r.left - 4) / (r.width - 8); window.draw(); }
cv.addEventListener('pointerdown', at); cv.addEventListener('pointermove', at);
['pointerleave', 'pointercancel'].forEach(function (n) { cv.addEventListener(n, function () { cur = null; window.draw(); }); });
cv.addEventListener('pointerup', function (e) { if (e.pointerType !== 'mouse') { cur = null; window.draw(); } });
window.draw();
})();
