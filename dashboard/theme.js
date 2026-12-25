/* PROPOSED bright (light) mode. Dark stays the default. Settings > App appearance: Light mode / Dark mode / Automatic.
   Only the phone page changes; the Sleepy screen has its own colour settings. The choice is kept on this phone. */
(function () {
'use strict';
var $ = function (id) { return document.getElementById(id); };
var MODES = ['light', 'dark', 'auto'], mode = 'dark';
try { mode = localStorage.sleepyTheme || 'dark'; } catch (e) {}
if (MODES.indexOf(mode) < 0) mode = 'dark';
var mq = window.matchMedia ? matchMedia('(prefers-color-scheme: light)') : null;

var L = ':where(html[data-theme=light]) ', H = 'html[data-theme=light] ';
var css = H + '{background:#f3f6fa;color-scheme:light}html[data-theme=dark]{color-scheme:dark}' +
  L + 'body{background:#f3f6fa;color:#14202e}' +
  L + 'h1 small,' + L + '.m,' + L + '.big small,' + L + '.rd em,' + L + '.pane>.hint,' + L + '.sl,' + L + '#hero .hk,' + L + '#hero .hl,' + L + '.kv span:first-child,' + L + '.row u{color:#5b6b7c}' +
  L + '.t,' + L + '.c{background:#fff;box-shadow:0 0 0 1px #e1e8f0}' +
  L + '.c h2{color:#14202e}' +
  L + 'button,' + L + 'input[type=time],' + L + 'input[type=number],' + L + 'input[type=text],' + L + 'input[type=password],' + L + 'select{color:#14202e;background:#e8eef5}' +
  L + 'button.sel{outline-color:#14202e}' + L + '.bar{background:#e1e8f0}' +
  L + '.tip,' + L + '#hero .ht{color:#34465a}' + H + '.c .kv{color:#34465a}' + H + '.c .kv span:first-child{color:#5b6b7c}' + L + 'pre{color:#1f2d3d}' +
  L + '.rd em.chip{background:#e8eef5;color:#4a5a6b}' + L + '.rd em.g{background:#d6f1e2;color:#157a45}' + L + '.rd em.a{background:#fbe9c6;color:#8a5600}' + L + '.rd em.r{background:#fbdde2;color:#b3263c}' +
  L + '#pinbox{background:#f3f6faf2}' + L + '#pinbox div{background:#fff}' +
  L + '#lon,' + L + '#ab,' + L + '#so,' + L + '#dk,' + L + '#ale,' + L + '#wl,' + L + '#aut,' + L + '#aq,' + L + '#ma,' + L + '#wy{background:#c5d1de}' +
  L + '#lon::after,' + L + '#ab::after,' + L + '#so::after,' + L + '#dk::after,' + L + '#ale::after,' + L + '#wl::after,' + L + '#aut::after,' + L + '#aq::after,' + L + '#ma::after,' + L + '#wy::after{background:#fff}' +
  L + '.net .sig i{background:#c5d1de}' + L + '.rem{border-top-color:#e1e8f0}' + L + '.msg.bot{background:#e8eef5;color:#14202e}' + H + '.msg.me{background:#2f7fc4;color:#fff}' + L + '.msg.err{background:#fbdde2;color:#b3263c}' + L + '.act{background:#fff;border-color:#dde5ee}' + L + '.acth,' + L + '#cempty{color:#5b6b7c}' + L + '#cempty b{color:#14202e}' + L + '#cempty .av,' + L + '#cclr{background:#e8eef5}' + L + '#ind{background:#fbdde2;color:#b3263c}' + H + '#rmc{background:#2f7fc4;color:#fff}' + L + 'input[type=date]{color:#14202e;background:#e8eef5}' +
  L + 'h2.ico::before,' + L + 'details.grp>summary b.ico::before{background:#2f7fc4}' +
  L + '#tb{background:#ffffffee;border-top-color:#dde5ee}' + L + '#tb button{color:#5b6b7c}' + H + '#tb button[aria-selected=true]{color:#2f7fc4}' + H + '#tb svg circle[fill]{fill:#fff}' +
  L + 'details.grp{background:#fff;box-shadow:0 0 0 1px #e1e8f0}' + L + 'details.grp>summary span{color:#5b6b7c}' + L + 'details.grp .c{border-top-color:#e1e8f0;box-shadow:none}' +
  L + '#hero .hn{fill:#14202e}' + L + '#hero circle:first-child{stroke:#e1e8f0}' + L + '.pre button,' + L + '.mine .sw1{border-color:#fff}' +
  L + '#tabs button{background:#e8eef5;color:#14202e}' + L + '#tabs button .nm{color:#4a5a6b}' + L + '#tabs button b small{color:#5b6b7c}' + L + '#tabs button.off{background:transparent;border-color:#dde5ee}' +
  L + '.c .ok{color:#157a45}' + L + '.c .bad{color:#cf2f45}' + H + '.c button.danger{background:#fbe4e8;color:#b3263c}' + H + '.c button.danger.arm{background:#e2445a;color:#fff}' +
  L + '#nlp{background:#dbe3ec;color:#4a5a6b}' + L + '.mine .add{border-color:#aebccb;color:#5b6b7c}' + L + '.pickl{background:#e8eef5}' +
  L + 'textarea{color:#14202e;background:#e8eef5}' + L + '.ed{border-top-color:#e1e8f0}' + H + '.ed .f>small,' + H + '#pmp small,' + H + '#pch summary{color:#5b6b7c}' + H + '.dkb.no{box-shadow:inset 0 0 0 1px #c5d1de}' + H + '.dkc{border-color:#fff}' + H + '.dkc:last-child{box-shadow:0 0 0 1px #c5d1de}' +
  H + '#pvt{background:#fff!important;color:#4a5a6b!important;border-color:#dde5ee!important}' + L + '#pvp{background:#fff;border-color:#dde5ee}' + L + '#pv{color:#5b6b7c}' +
  H + 'input[type=range]:not(#lh){color-scheme:dark}' +
  '.segx{display:flex;gap:8px}.segx button{flex:1}.segx button[aria-pressed=true]{background:#5b9bd5;color:#05070c}';
var st = document.createElement('style'); st.textContent = css; document.head.appendChild(st);

var card = document.createElement('div'); card.className = 'c'; card.id = 'c_appearance';
card.innerHTML = '<h2>App appearance</h2><div class="segx" role="group" aria-label="App appearance"><button data-m="light">Light mode</button><button data-m="dark">Dark mode</button><button data-m="auto">Automatic</button></div>';
var pane = $('pane-settings'); pane.insertBefore(card, pane.firstChild);
if (window.PVIcon) PVIcon(card.querySelector('h2'), 'sun');

var meta = document.querySelector('meta[name=theme-color]');
function eff() { return mode === 'auto' ? (mq && mq.matches ? 'light' : 'dark') : mode; }
function apply() {
  var e = eff(); document.documentElement.dataset.theme = e;
  if (meta) meta.setAttribute('content', e === 'light' ? '#f3f6fa' : '#05070c');
  [].forEach.call(card.querySelectorAll('button'), function (b) { b.setAttribute('aria-pressed', b.dataset.m === mode ? 'true' : 'false'); });
  if (window.draw) draw();
}
card.addEventListener('click', function (e) {
  var b = e.target.closest('button'); if (!b) return;
  mode = b.dataset.m; try { localStorage.sleepyTheme = mode; } catch (x) {} apply();
});
if (mq && mq.addEventListener) mq.addEventListener('change', function () { if (mode === 'auto') apply(); });
apply();
})();
