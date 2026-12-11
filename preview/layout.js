/* PROPOSED layout: the same cards, regrouped by job into four tabs.
   Home = what is the room like now. Insights = how has it been and what to change.
   Control = things you operate. Settings = things you configure once, in collapsible groups.
   Cards are moved, never rewritten, so the page's own script keeps working by element id. */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
function card(t) {
  var all = document.querySelectorAll('.c');
  for (var i = 0; i < all.length; i++) { var h = all[i].querySelector(':scope > h2'); if (h && h.textContent.trim() === t) return all[i]; }
  return null;
}
function byId(id) { return $(id); }

var css = 'body{padding-bottom:calc(72px + 32px + env(safe-area-inset-bottom))!important}' +
  '#pv{bottom:calc(72px + 8px + env(safe-area-inset-bottom))!important}' +
  '.pane[hidden]{display:none}' +
  '#tb{position:fixed;left:50%;bottom:0;transform:translateX(-50%);width:min(520px,100%);z-index:10;display:flex;background:#0a0f16f2;border-top:1px solid #1b2836;padding:8px 8px max(8px,env(safe-area-inset-bottom));backdrop-filter:blur(8px)}' +
  '#tb button{flex:1;background:none;border-radius:12px;padding:8px 0;font-size:11px;letter-spacing:.04em;color:#6b7c8e;display:flex;flex-direction:column;align-items:center;gap:4px}' +
  '#tb button svg{width:24px;height:24px;fill:none;stroke:currentColor;stroke-width:1.8;stroke-linecap:round;stroke-linejoin:round}' +
  '#tb button[aria-selected=true]{color:#5b9bd5}' +
  'details.grp{background:#101822;border-radius:14px;margin-bottom:16px;overflow:hidden}' +
  'details.grp>summary{list-style:none;cursor:pointer;padding:16px;display:flex;justify-content:space-between;align-items:center;gap:16px}' +
  'details.grp>summary::-webkit-details-marker{display:none}' +
  'details.grp>summary b{display:block;font-size:16px;font-weight:600}details.grp>summary span{display:block;font-size:13px;color:#6b7c8e;margin-top:4px}' +
  'details.grp>summary::after{content:"";width:9px;height:9px;border-right:2px solid #6b7c8e;border-bottom:2px solid #6b7c8e;transform:rotate(45deg);margin:0 4px 4px 0;flex:none;transition:transform .15s}' +
  'details.grp[open]>summary::after{transform:rotate(225deg);margin:4px 4px 0 0}' +
  'details.grp .c{background:transparent;border-radius:0;margin:0;border-top:1px solid #1b2836}' +
  '.pane>.hint{color:#6b7c8e;font-size:13px;margin:0 0 16px}' +
  '@media (prefers-reduced-motion:reduce){details.grp>summary::after{transition:none}}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var P = {
  home: { label: 'Home', icon: '<path d="M4 11l8-7 8 7"/><path d="M6 10v10h12V10"/>', cards: ['Sleep score', 'Live readings'] },
  insights: { label: 'Insights', icon: '<path d="M5 20V10M12 20V4M19 20v-7"/>', cards: ['History', 'AI analysis'] },
  control: { label: 'Control', icon: '<path d="M5 6h14M5 12h14M5 18h14"/><circle cx="9" cy="6" r="2" fill="#0a0f16"/><circle cx="15" cy="12" r="2" fill="#0a0f16"/><circle cx="8" cy="18" r="2" fill="#0a0f16"/>', cards: ['Light strip', 'Sleep schedule', 'Pomodoro', 'Screen brightness'] },
  settings: { label: 'Settings', icon: '<circle cx="12" cy="12" r="3"/><path d="M12 3v3M12 18v3M3 12h3M18 12h3M5.6 5.6l2.1 2.1M16.3 16.3l2.1 2.1M18.4 5.6l-2.1 2.1M7.7 16.3l-2.1 2.1"/>' }
};
var GROUPS = [
  ['Automations and alerts', 'What Sleepy does on its own', [['Automations'], ['c_al'], ['c_wk']]],
  ['Comfort and sensors', 'Score ranges and calibration', [['c_cf'], ['c_sn']]],
  ['Appearance and time', 'Theme, clock', [['Theme'], ['Clock']]],
  ['Network and security', 'WiFi, PIN, hotspot', [['WiFi'], ['c_pin'], ['c_ap']]],
  ['Device', 'Firmware info, reboot, reset', [['c_about'], ['c_maint']]]
];

var alb = $('alb'), host = document.createElement('div'), nav = document.createElement('nav');
nav.id = 'tb'; nav.setAttribute('role', 'tablist'); nav.setAttribute('aria-label', 'Sections');
alb.after(host);
var order = ['home', 'insights', 'control', 'settings'], panes = {};
order.forEach(function (k) {
  var d = document.createElement('section'); d.className = 'pane'; d.id = 'pane-' + k; d.hidden = true; d.setAttribute('role', 'tabpanel'); host.appendChild(d); panes[k] = d;
  if (P[k].cards) P[k].cards.forEach(function (t) { var c = card(t); if (c) d.appendChild(c); });
  var b = document.createElement('button'); b.id = 'tab-' + k; b.setAttribute('role', 'tab'); b.setAttribute('aria-controls', 'pane-' + k);
  b.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true">' + P[k].icon + '</svg>' + P[k].label;
  b.onclick = function () { show(k); }; nav.appendChild(b);
});
var hint = document.createElement('p'); hint.className = 'hint'; hint.textContent = 'Set once. Daily controls are on Control.'; panes.settings.appendChild(hint);
GROUPS.forEach(function (g) {
  var d = document.createElement('details'); d.className = 'grp';
  d.innerHTML = '<summary><div><b>' + g[0] + '</b><span>' + g[1] + '</span></div></summary>';
  g[2].forEach(function (x) { var c = x[0].indexOf('c_') === 0 ? byId(x[0]) : card(x[0]); if (c) d.appendChild(c); });
  panes.settings.appendChild(d);
});
var sv = $('sv'); if (sv) sv.remove();
document.body.appendChild(nav);

function show(k) {
  order.forEach(function (o) { panes[o].hidden = o !== k; $('tab-' + o).setAttribute('aria-selected', o === k ? 'true' : 'false'); });
  try { sessionStorage.sleepyTab = k; } catch (e) {}
  window.scrollTo(0, 0);
  if (k === 'insights' && window.draw) draw();
  if (k === 'settings' && window.PVLoadSettings) PVLoadSettings();
}
var start = 'home'; try { if (panes[sessionStorage.sleepyTab]) start = sessionStorage.sleepyTab; } catch (e) {}
show(start);
})();
