#!/usr/bin/env python3
"""Builds the Sleepy dashboard preview page.

The page itself is taken byte-for-byte from web_ui.h in the repo. Only four things are injected:
a title/search meta, a small <style> (phone-width column, safe-area padding, preview chip),
the simulated-device script (before the page's own script) and the preview chip.
build.py then reverses every injection and asserts the result equals the original, so the
claim "exact same page" is checked, not assumed."""
import re, subprocess, sys, pathlib

REPO = str(pathlib.Path(__file__).resolve().parent.parent)
HERE = pathlib.Path(__file__).parent
ref = sys.argv[1] if len(sys.argv) > 1 else 'origin/master'

src = subprocess.check_output(['git', '-C', REPO, 'show', ref + ':web_ui.h'], text=True)
sha = subprocess.check_output(['git', '-C', REPO, 'rev-parse', '--short', ref], text=True).strip()
label = ref.replace('origin/', '') + ' @ ' + sha
orig = re.search(r'R"HTML\((.*)\)HTML"', src, re.S).group(1)

TITLE = 'Sleepy Dashboard Preview with Settings and Tabs'
META = ('<meta name="claude:search" content="A phone control dashboard for Sleepy, an ESP32 bedside room monitor: '
        'live temperature, humidity, CO2 and light readings, room and sleep scores, history charts, light strip, '
        'sleep schedule, pomodoro, themes and WiFi setup, regrouped into Home, Insights, Control and Settings tabs, with a proposed Settings page (alert levels, comfort ranges, calibration, PIN). Dark mobile page that runs here against a simulated '
        'device with sample data. Also called the Sleepy web app or phone control page.">')

CSS = '''<style>
html{background:#05070c}
body{max-width:520px;margin:0 auto;padding-top:max(16px,env(safe-area-inset-top));padding-left:max(16px,env(safe-area-inset-left));padding-right:max(16px,env(safe-area-inset-right));padding-bottom:max(64px,calc(env(safe-area-inset-bottom) + 64px))}
/* spacing scale: 4 8 16 24 32 px */
h1{margin:0 0 16px}.t,.c{padding:16px}.c{margin-bottom:16px}.c h2{margin:0 0 16px}
.r{gap:16px;margin:8px 0}.g{gap:8px;margin-bottom:16px}
button,input[type=time],input[type=number],input[type=text],input[type=password]{padding:8px 16px;min-height:40px}
#th button,.tabs button,#pv button,#tb button{min-height:0}
.big small{margin-top:8px}.sc{gap:24px}.bar{margin:4px 0 16px}.al{padding:16px;margin-bottom:16px}.tip{margin-top:8px}pre{margin:16px 0 0}.tabs{gap:8px}
input[type=range]{margin:8px 0}#pinbox div{padding:24px}#pinbox input{margin:16px 0}
#pv{position:fixed;left:8px;bottom:8px;z-index:20;font:12px system-ui,sans-serif;color:#9fb0c2;max-width:calc(100vw - 16px)}
#pv button{padding:8px 16px;font-size:12px;border-radius:999px;margin:0 8px 8px 0}
#pvt{background:#101822!important;color:#9fb0c2!important;border:1px solid #1b2836!important}
#pvp{background:#101822;border:1px solid #1b2836;border-radius:14px;padding:16px;margin-bottom:8px;width:300px;max-width:100%;line-height:1.45}
#pvp[hidden]{display:none}
#pvp b{color:#e8f0f8}
@media (prefers-reduced-motion:reduce){*,*::before,*::after{animation:none!important;transition:none!important}}
</style>'''

PANEL = '''<div id="pv"><div id="pvp" hidden><b>Simulated device</b><br>Sample data, no real Sleepy is connected, and AI replies are simulated.<br>Built from straightupali/sleepy <span id="pvc"></span><br>PIN: 123456
<div style="margin:8px 0 4px">Try a scenario</div><div id="pvs"></div><button id="pvpin">Show PIN screen</button></div><button id="pvt">PREVIEW &middot; sample data</button></div>
<script>
(function(){
var D=window.PVDEV,$=function(i){return document.getElementById(i)};
var scn=[['normal','Normal'],['stuffy','Stuffy air'],['hot','Hot room'],['hotspot','Hotspot'],['fault','Sensor fault']];
var box=$('pvs');
function mark(){[].forEach.call(box.children,function(b){b.className=b.dataset.s===D.dev.scn?'on':''})}
scn.forEach(function(s){var b=document.createElement('button');b.textContent=s[1];b.dataset.s=s[0];b.onclick=function(){D.scenario(s[0]);mark()};box.appendChild(b)});
mark();
$('pvt').onclick=function(){$('pvp').hidden=!$('pvp').hidden};
$('pvpin').onclick=function(){try{localStorage.removeItem('sleepyPin')}catch(e){}location.hash='pin-screen';location.reload()};
$('pvc').textContent=D.commit;
})();
</script>'''

SETTINGS = (HERE / 'settings.js').read_text()
LAYOUT = (HERE / 'layout.js').read_text()
ICONS = (HERE / 'icons.js').read_text()
CHART = (HERE / 'chart.js').read_text()
COPY = (HERE / 'copy.js').read_text()
SHIM = (HERE / 'device.js').read_text().replace('__COMMIT__', label)

injections = [
    ('<title>Sleepy</title>', '<title>' + TITLE + '</title>\n' + META),
    ('</style></head><body>', '</style>' + CSS + '</head><body>'),
    ('<script>\nconst $=id=>document.getElementById(id);', '<script>\n' + SHIM + '\n</script>\n<script>\nconst $=id=>document.getElementById(id);'),
    ('</script></body></html>', '</script>\n<script>\n' + SETTINGS + '\n</script>\n<script>\n' + LAYOUT + '\n</script>\n<script>\n' + ICONS + '\n</script>\n<script>\n' + CHART + '\n</script>\n<script>\n' + COPY + '\n</script>\n' + PANEL + '</body></html>'),
]

out = orig
for anchor, repl in injections:
    assert out.count(anchor) == 1, 'anchor not unique/found: ' + anchor[:40]
    out = out.replace(anchor, repl)

# prove the original page is untouched: undo every injection, compare byte for byte
rev = out
for anchor, repl in reversed(injections):
    assert rev.count(repl) == 1
    rev = rev.replace(repl, anchor)
assert rev == orig, 'original markup changed!'

assert '</script>' not in COPY and '</script>' not in CHART and '</script>' not in ICONS and '</script>' not in LAYOUT and '</script>' not in SETTINGS and '</script>' not in SHIM and '</script>' not in PANEL.replace('</script>', '', 1)
(HERE / 'index.html').write_text(out)
(HERE / 'original.html').write_text(orig)
print('built', label, len(out), 'bytes; original', len(orig), 'bytes; exact-match check passed')
