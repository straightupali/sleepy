/* PROPOSED night light preview (one flat colour) and custom colours.
   The strip only has hue and brightness, so a custom colour is saved as exactly those two values
   (kept on this phone). The preview is that colour at that brightness. */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
var T = function (s, a) { return window.PVT ? PVT(s, a) : s; };
var MAX = 8, KEY = 'sleepyColors';
function fire(el, type) { el.dispatchEvent(new Event(type, { bubbles: true })); }
function load() { try { var a = JSON.parse(localStorage[KEY] || '[]'); return Array.isArray(a) ? a.filter(function (c) { return c && c.h >= 0 && c.h <= 255 && c.b >= 0 && c.b <= 255; }).slice(0, MAX) : []; } catch (e) { return []; } }
function save(a) { try { localStorage[KEY] = JSON.stringify(a); } catch (e) {} }
var colors = load(), edit = false;

var css = '#nlp{display:flex;align-items:center;justify-content:center;height:64px;border-radius:14px;margin:16px 0;font-size:13px;color:#9fb0c2;background:#26323f;transition:background .2s}' +
  '.mine{display:flex;flex-wrap:wrap;align-items:center;gap:8px}' +
  '.mine .sw1{position:relative;width:44px;height:44px;padding:0;border-radius:50%;border:2px solid #05070c}' +
  '.mine .sw1 span{position:absolute;inset:0;display:none;align-items:center;justify-content:center;border-radius:50%;background:#000a;color:#fff;font-size:20px}' +
  '.mine.edit .sw1 span{display:flex}' +
  '.mine .add{width:44px;height:44px;padding:0;border-radius:50%;border:2px dashed #3a4a5c;background:none;color:#9fb0c2;font-size:24px;line-height:1}' +
  '.mine .add:disabled{opacity:.4}' +
  '.nlrow{display:flex;gap:8px;margin-top:16px}.nlrow button,.nlrow label{flex:1;text-align:center}' +
  '.pickl{display:flex;align-items:center;justify-content:center;min-height:44px;padding:8px 16px;border-radius:10px;background:#1b2836;cursor:pointer;position:relative;overflow:hidden}' +
  '.pickl input{padding:0;margin:0;border:0;min-height:0;position:absolute;inset:0;opacity:0;width:100%;height:100%;cursor:pointer}' +
  '@media (prefers-reduced-motion:reduce){#nlp{transition:none}}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var powerRow = $('lon').closest('.r'), pre = document.querySelector('.pre');

/* ---------- preview: one flat colour ---------- */
var prev = document.createElement('div'); prev.id = 'nlp'; prev.setAttribute('role', 'img'); prev.setAttribute('aria-label', 'Night light preview');
powerRow.after(prev);
function hsl(h, b, a) { var deg = h * 360 / 255; return 'hsl(' + deg.toFixed(0) + ',100%,' + (a === undefined ? Math.max(8, 50 * b) : a) + '%)'; }
function render() {
  var on = $('lon').classList.contains('on'), h = +$('lh').value, b = +$('lb').value / 255;
  prev.style.background = on ? hsl(h, b) : '';
  prev.textContent = on ? '' : T('Lights are off');
}
['lh', 'lb'].forEach(function (id) { $(id).addEventListener('input', render); });
setInterval(render, 300); render();

/* ---------- my colours ---------- */
var lab = document.createElement('div'); lab.className = 'sl'; lab.textContent = 'My colours';
var mine = document.createElement('div'); mine.className = 'mine'; mine.setAttribute('role', 'group'); mine.setAttribute('aria-label', 'My colours');
pre.after(lab); lab.after(mine);
var hint = document.createElement('div'); hint.className = 'm'; hint.id = 'nlhint'; mine.after(hint);
var row = document.createElement('div'); row.className = 'nlrow'; hint.after(row);
var pick = document.createElement('label'); pick.className = 'pickl'; pick.innerHTML = '<span>Pick a colour</span><input type="color" id="nlpick" value="#ff8800" aria-label="Choose a colour">';
var ed = document.createElement('button'); ed.id = 'nled'; ed.textContent = 'Edit'; row.appendChild(pick); row.appendChild(ed);

function apply(c) { if (!$('lon').classList.contains('on')) $('lon').click(); $('lh').value = c.h; fire($('lh'), 'input'); $('lb').value = c.b; fire($('lb'), 'input'); render(); }
function draw() {
  mine.innerHTML = ''; mine.classList.toggle('edit', edit);
  colors.forEach(function (c, i) {
    var b = document.createElement('button'); b.className = 'sw1'; b.style.background = hsl(c.h, 1, 50);
    b.setAttribute('aria-label', T('Custom colour') + ' ' + (i + 1)); b.innerHTML = '<span aria-hidden="true">\u00d7</span>';
    b.onclick = function () { if (edit) { colors.splice(i, 1); save(colors); if (!colors.length) edit = false; draw(); } else apply(c); };
    mine.appendChild(b);
  });
  var add = document.createElement('button'); add.className = 'add'; add.textContent = '+'; add.setAttribute('aria-label', 'Save current colour'); add.disabled = colors.length >= MAX || edit;
  add.onclick = function () { colors.push({ h: +$('lh').value, b: +$('lb').value }); save(colors); draw(); };
  mine.appendChild(add);
  hint.textContent = colors.length ? '' : 'Tap + to save the current colour.';
  ed.textContent = edit ? 'Done' : 'Edit'; ed.style.display = colors.length ? '' : 'none';
}
ed.onclick = function () { edit = !edit; draw(); };
$('nlpick').addEventListener('input', function (e) {
  var v = e.target.value, r = parseInt(v.substr(1, 2), 16) / 255, g = parseInt(v.substr(3, 2), 16) / 255, b = parseInt(v.substr(5, 2), 16) / 255;
  var mx = Math.max(r, g, b), mn = Math.min(r, g, b), d = mx - mn, h = 0;
  if (d) h = mx === r ? ((g - b) / d) % 6 : mx === g ? (b - r) / d + 2 : (r - g) / d + 4;
  h = Math.round(((h * 60 + 360) % 360) * 255 / 360);
  apply({ h: h, b: Math.max(16, Math.round(mx * 255)) });
});
draw();
})();
