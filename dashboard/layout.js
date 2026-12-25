/* PROPOSED layout: the same cards, regrouped by job into tabs.
   Home = what is the room like now. Insights = how has it been and what to change.
   PC = the computer Sleepy is linked to. Control = things you operate. Settings = things you configure once, in collapsible groups.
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

var css = '#nav,.tab{display:none!important}' +
  'body{padding-bottom:calc(72px + 32px + env(safe-area-inset-bottom))!important}' +
  '#pv{bottom:calc(72px + 8px + env(safe-area-inset-bottom))!important}' +
  '.pane[hidden]{display:none}' +
  '#tb{position:fixed;left:50%;bottom:0;transform:translateX(-50%);width:min(520px,100%);z-index:10;display:flex;background:#0a0f16f2;border-top:1px solid #1b2836;padding:8px 8px max(8px,env(safe-area-inset-bottom));backdrop-filter:blur(8px)}' +
  '#tb button{flex:1;background:none;border-radius:12px;padding:8px 0;min-width:0;font-size:11px;letter-spacing:.02em;color:#6b7c8e;display:flex;flex-direction:column;align-items:center;gap:4px}' +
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
  '@media (max-width:359px){#tb button{font-size:10px;letter-spacing:0}}' +
  /* on a computer, where macros are set up: the deck beside the rest */
  '@media (min-width:900px){#pane-pc:not([hidden]){display:grid;grid-template:auto 1fr/1fr 1fr;gap:0 16px;align-items:start;max-width:1160px;margin:auto}#pane-pc>.c:nth-child(2){grid-area:1/1/3/2}}' +
  '@media (prefers-reduced-motion:reduce){details.grp>summary::after{transition:none}}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var P = {
  home: { label: 'Home', icon: '<path d="M4 11l8-7 8 7"/><path d="M6 10v10h12V10"/>', cards: ['Sleep score', 'Live readings', 'Reminders', 'Pomodoro'] },
  insights: { label: 'Trends', icon: '<path d="M5 20V10M12 20V4M19 20v-7"/>', cards: ['History', 'AI analysis'] },
  assistant: { label: 'Sleepy', icon: '<path d="M4 5h16v11H9l-5 4z"/><path d="M8 10h.01M12 10h.01M16 10h.01"/>', cards: ['Sleepy'] },
  pc: { label: 'PC', icon: '<rect x="3" y="4" width="18" height="12" rx="2"/><path d="M8 20h8M12 16v4"/>', cards: ['Your PC', 'Macro deck', 'PC screen'] },
  control: { label: 'Controls', icon: '<path d="M5 6h14M5 12h14M5 18h14"/><circle cx="9" cy="6" r="2" fill="#0a0f16"/><circle cx="15" cy="12" r="2" fill="#0a0f16"/><circle cx="8" cy="18" r="2" fill="#0a0f16"/>', cards: ['Light strip', 'Light schedule', 'Sleep schedule', 'Screen brightness'] },
  settings: { label: 'Settings', icon: '<circle cx="12" cy="12" r="3"/><path d="M12 3v3M12 18v3M3 12h3M18 12h3M5.6 5.6l2.1 2.1M16.3 16.3l2.1 2.1M18.4 5.6l-2.1 2.1M7.7 16.3l-2.1 2.1"/>' }
};
var GROUPS = [
  ['Alerts and wake-up', 'Warnings and the sunrise light', [['Alerts'], ['Wake light']]],
  ['Look and time', 'Colours, units, date and time', [['Theme'], ['Display'], ['Clock']]],
  ['WiFi and PIN', 'Connect Sleepy and protect the page', [['WiFi'], ['Security']]],
  ['Advanced', 'Sleep advice key, device info, backup', [['AI'], ['Device'], ['Backup & reset']]]
];

var alb = $('alb'), host = document.createElement('div'), nav = document.createElement('nav');
nav.id = 'tb'; nav.setAttribute('role', 'tablist'); nav.setAttribute('aria-label', 'Sections');
alb.after(host);
var order = ['home', 'insights', 'assistant', 'pc', 'control', 'settings'], panes = {};
order.forEach(function (k) {
  var d = document.createElement('section'); d.className = 'pane'; d.id = 'pane-' + k; d.hidden = true; d.setAttribute('role', 'tabpanel'); host.appendChild(d); panes[k] = d;
  if (P[k].cards) P[k].cards.forEach(function (t) { var c = card(t); if (c) d.appendChild(c); });
  var b = document.createElement('button'); b.id = 'tab-' + k; b.setAttribute('role', 'tab'); b.setAttribute('aria-controls', 'pane-' + k);
  b.innerHTML = '<svg viewBox="0 0 24 24" aria-hidden="true">' + P[k].icon + '</svg>' + P[k].label;
  b.onclick = function () { show(k); }; nav.appendChild(b);
});
var hint = document.createElement('p'); hint.className = 'hint'; hint.textContent = 'Set once. Daily controls are on Controls.'; panes.settings.appendChild(hint);
GROUPS.forEach(function (g) {
  var d = document.createElement('details'); d.className = 'grp';
  d.innerHTML = '<summary><div><b>' + g[0] + '</b><span>' + g[1] + '</span></div></summary>';
  g[2].forEach(function (x) { var c = x[0].indexOf('c_') === 0 ? byId(x[0]) : card(x[0]); if (c) d.appendChild(c); });
  panes.settings.appendChild(d);
});
document.body.appendChild(nav);

function show(k) {
  order.forEach(function (o) { panes[o].hidden = o !== k; $('tab-' + o).setAttribute('aria-selected', o === k ? 'true' : 'false'); });
  try { sessionStorage.sleepyTab = k; } catch (e) {}
  window.scrollTo(0, 0);
  if (k === 'insights') { if (!H && window.loadHist) loadHist(); else if (window.draw) draw(); }
  try { tab = k === 'settings' ? 2 : 0; } catch (e) {}
  if (k === 'settings' && window.loadInfo) loadInfo();
  if (k === 'pc' && window.loadPc) loadPc();
  document.body.classList.toggle('chat', k === 'assistant');
  if (k === 'assistant') { fitChat(); var c = $('chat'); c.scrollTop = c.scrollHeight; }
}
// the chat fills the space between the header and the tab bar
function fitChat() { var h = document.querySelector('h1'); if (h) document.documentElement.style.setProperty('--hdr', Math.round(h.getBoundingClientRect().bottom + 8) + 'px'); }
addEventListener('resize', fitChat);
var start = 'home'; try { if (panes[sessionStorage.sleepyTab]) start = sessionStorage.sleepyTab; } catch (e) {}
show(start);
})();
