/* Sleepy dashboard preview: simulated device.
   Answers the page's /api/* calls the way web_server.h does, with sample data.
   Scoring functions are ported 1:1 from scores.h, alert thresholds from automations.h.
   Also stands in for api.groq.com / api.anthropic.com (blocked here), so AI replies are simulated. */
(function () {
'use strict';

// ---------- storage guard (page assumes localStorage works) ----------
try { localStorage.setItem('_pv', '1'); localStorage.removeItem('_pv'); }
catch (e) {
  var mem = {};
  var ls = new Proxy(mem, {
    get: function (t, k) {
      if (k === 'getItem') return function (x) { return x in t ? t[x] : null; };
      if (k === 'setItem') return function (x, v) { t[x] = String(v); };
      if (k === 'removeItem') return function (x) { delete t[x]; };
      if (k === 'clear') return function () { for (var x in t) delete t[x]; };
      return t[k];
    },
    set: function (t, k, v) { t[k] = String(v); return true; },
    deleteProperty: function (t, k) { delete t[k]; return true; }
  });
  try { Object.defineProperty(window, 'localStorage', { value: ls, configurable: true }); } catch (e2) {}
}
if (!localStorage.sleepyPin && location.hash !== '#pin-screen') localStorage.sleepyPin = '123456';
if (!localStorage.sleepyKey) localStorage.sleepyKey = 'gsk_preview';

// ---------- device state (firmware defaults, schedule on) ----------
var dev = {
  pin: '123456', fails: 0, lockUntil: 0,
  lon: 1, lh: 0, lb: 128, ab: 1, mb: 255, alr: 1, wl: 1,
  so: 1, bedH: 23, bedM: 0, wakeH: 7, wakeM: 0,
  pw: 25, pb: 5, pa: 0, pp: 0, pend: 0, th: 0, dk: 1,
  ap: 0, sta: 1, ssid: 'HomeWiFi_5G', ip: '192.168.1.42',
  scn: 'normal', co2Hi: false, hot: false, clock: 0
};

// ---------- proposed settings (defaults = values hard-coded in the firmware today) ----------
var DEF = { co2On: 1200, co2Off: 1000, tOn: 26, tOff: 25, tLo: 16, tHi: 20, hLo: 40, hHi: 60,
            ramp: 20, hold: 10, tAdj: 0, hAdj: 0, pAdj: 0, apPw: 'sleepy1234' };
var cfg = JSON.parse(JSON.stringify(DEF)), rawP = 450, bootAt = Date.now();

// ---------- scores.h (ported) ----------
function c100(v) { return v < 0 ? 0 : (v > 100 ? 100 : Math.floor(v + 0.5)); }
function subTemp(t)  { var d = Math.max(Math.max(0, cfg.tLo - t), t - cfg.tHi); return c100(100 - d * 12); }
function subHum(h)   { var d = Math.max(Math.max(0, cfg.hLo - h), h - cfg.hHi); return c100(100 - d * 2.5); }
function subCo2(p)   { return c100(100 - Math.max(0, p - 800) / 8); }
function subLight(l) { return c100(100 - Math.max(0, l - 3) * 3); }
function roomScore(t, h, p) {
  var s = { t: subTemp(t), h: subHum(h), c: subCo2(p), l: 100 };
  s.total = c100(s.t * 0.40 + s.h * 0.25 + s.c * 0.35); return s;
}
function sleepScore(t, h, p, l) {
  var s = { t: subTemp(t), h: subHum(h), c: subCo2(p), l: subLight(l) };
  s.total = c100(s.t * 0.35 + s.h * 0.20 + s.c * 0.30 + s.l * 0.15); return s;
}
function scoreTip(t, h, p, s) {
  if (s.total >= 90) return 'Conditions are great. Nothing to fix.';
  if (s.t <= s.h && s.t <= s.c) var rng = ' (aim for ' + cfg.tLo + '-' + cfg.tHi + ' C).'; return t < cfg.tLo ? 'Too cold. Warm the room a little' + rng : 'Too warm. Cool the room or open a window' + rng;
  if (s.c <= s.h) return 'CO2 is high. Open a window or door for a few minutes.';
  return h < cfg.hLo ? 'Air is dry. A humidifier or a bowl of water helps.' : 'Air is humid. Ventilate or use a dehumidifier.';
}

// ---------- simulated room ----------
function jit(ms, s) { return Math.sin(ms / 1500000 + s) * Math.sin(ms / 610000 + s * 2); }
function model(hf, di) {                       // typical bedroom, hf = local hour of day (float)
  var vt = ((di * 37) % 11) / 11 * 3 - 0.7, vp = ((di * 53) % 9) * 35;
  var t = 21.8 + vt + 2.4 * Math.sin(2 * Math.PI * (hf - 9) / 24);
  var h = 51 - 6 * Math.sin(2 * Math.PI * (hf - 9) / 24) + (vp / 280) * 3;
  var p, l;
  var inNight = hf >= 23 || hf < 7;
  if (inNight) { var k = ((hf - 23 + 24) % 24) / 8; p = 470 + (560 + vp) * Math.pow(k, 0.8); }
  else p = 450 + 70 * Math.sin(hf / 24 * 4 * Math.PI) + vp * 0.2;
  if (hf >= 23 || hf < 6) l = 0.5; else if (hf < 8) l = (hf - 6) / 2 * 50; else if (hf < 18) l = 50; else l = 35;
  return { t: t, h: h, p: p, l: l };
}
function localHours(ms) { var d = new Date(ms); return d.getHours() + d.getMinutes() / 60 + d.getSeconds() / 3600; }
function dayIdx(ms) { return Math.floor((ms - new Date(ms).getTimezoneOffset() * 60000) / 86400000); }
function sensorAt(ms) {
  var m = model(localHours(ms), dayIdx(ms));
  return { t: m.t + 0.12 * jit(ms, 1), h: m.h + 1.2 * jit(ms, 2), p: m.p + 18 * jit(ms, 3), l: Math.max(0, m.l + (m.l > 5 ? 3 : 0) * jit(ms, 4)) };
}
function devNow() { return Date.now() + dev.clock; }
function liveSensors() {
  var ms = devNow(), s = sensorAt(ms);
  if (dev.scn === 'stuffy') s.p = 1380 + 20 * jit(ms, 5);
  if (dev.scn === 'hot') s.t = 27.2 + 0.1 * jit(ms, 6);
  rawP = s.p;
  if (dev.scn === 'fault') { s.t = null; s.h = null; return s; }
  s.t += cfg.tAdj; s.h = Math.min(100, Math.max(0, s.h + cfg.hAdj)); s.p = Math.max(400, s.p + cfg.pAdj);
  return s;
}
function updAlerts(s) {                         // automations.h thresholds + hysteresis
  if (s.p >= cfg.co2On) dev.co2Hi = true; else if (s.p < cfg.co2Off) dev.co2Hi = false;
  if (s.t != null) { if (s.t >= cfg.tOn) dev.hot = true; else if (s.t < cfg.tOff) dev.hot = false; }
}

// ---------- 2 h history (30 s) + 7 day hourly log ----------
var HIST = 240, hist = { t: [], h: [], p: [], l: [] }, log = [];
function addSample(s) {
  hist.t.push(s.t == null ? null : Math.round(s.t * 10));
  hist.h.push(s.h == null ? null : Math.round(s.h));
  hist.p.push(Math.round(s.p)); hist.l.push(Math.round(s.l));
  for (var k in hist) if (hist[k].length > HIST) hist[k].shift();
}
(function init() {
  var now = Date.now();
  for (var i = HIST - 1; i >= 0; i--) addSample(sensorAt(now - 30000 * i));
  var localHr = Math.floor((now - new Date().getTimezoneOffset() * 60000) / 3600000);
  for (var hr = localHr - 168; hr < localHr; hr++) {
    var m = model(hr % 24 + 0.5, Math.floor(hr / 24));
    log.push([hr, Math.round(m.t * 10), Math.round(m.h), Math.round(m.p), Math.round(m.l)]);
  }
  setInterval(function () { addSample(liveSensors()); }, 30000);
})();

function sleepNightScore() {                    // scores.h sleepNightScore
  var inWin = function (hr) { var hod = hr % 24; return dev.bedH <= dev.wakeH ? (hod >= dev.bedH && hod < dev.wakeH) : (hod >= dev.bedH || hod < dev.wakeH); };
  var night = function (hr) { return Math.floor((hr + 24 - dev.bedH) / 24); };
  var last = 0, found = false, i;
  for (i = log.length - 1; i >= 0; i--) if (inWin(log[i][0])) { last = night(log[i][0]); found = true; break; }
  if (!found) return { score: -1, hours: 0 };
  var n = 0, sum = 0;
  for (i = 0; i < log.length; i++) {
    if (!inWin(log[i][0]) || night(log[i][0]) !== last) continue;
    sum += sleepScore(log[i][1] / 10, log[i][2], log[i][3], log[i][4]).total; n++;
  }
  return { score: n >= 2 ? Math.floor(sum / n + 0.5) : -1, hours: n };
}

// ---------- /api/state ----------
function pad(x) { return (x < 10 ? '0' : '') + x; }
function stateObj() {
  var n = new Date(devNow()), s = liveSensors(); updAlerts(s);
  var ok = s.t != null && s.h != null;
  var r = ok ? roomScore(s.t, s.h, s.p) : { total: -1, t: 0, h: 0, c: 0, l: 0 };
  var sn = sleepNightScore();
  var left = dev.pa ? Math.trunc((dev.pend - Date.now()) / 1000) : 0; if (left < 0) left = 0;
  return {
    t: ok ? +s.t.toFixed(1) : null, h: ok ? Math.round(s.h) : null, ppm: Math.round(s.p), lgt: Math.round(s.l),
    time: pad(n.getHours()) + ':' + pad(n.getMinutes()) + ':' + pad(n.getSeconds()),
    date: n.getFullYear() + '-' + pad(n.getMonth() + 1) + '-' + pad(n.getDate()),
    lon: dev.lon, lh: dev.lh, lb: dev.lb, ab: dev.ab, mb: dev.mb,
    so: dev.so, bed: pad(dev.bedH) + ':' + pad(dev.bedM), wake: pad(dev.wakeH) + ':' + pad(dev.wakeM),
    pa: dev.pa, pp: dev.pp, left: left, pw: dev.pw, pb: dev.pb, th: dev.th, dk: dev.dk, ap: dev.ap,
    rs: r.total, rt: r.t, rh: r.h, rc: r.c, ss: sn.score, sn: sn.hours,
    tip: ok ? scoreTip(s.t, s.h, s.p, r) : 'Sensor not reading.',
    sta: dev.sta, ssid: dev.sta ? dev.ssid : '', ip: dev.sta ? dev.ip : '',
    al: !dev.alr ? '' : dev.co2Hi ? 'CO2 is high. Open a window.' : dev.hot ? 'Too hot. Cool the room.' : '',
    ae: dev.alr, wl: dev.wl
  };
}

// ---------- /api/set (applySet ported, same ranges) ----------
function applySet(p) {
  function ai(k, lo, hi) { if (!p.has(k)) return null; var n = parseInt(p.get(k), 10); if (isNaN(n)) n = 0; return Math.min(hi, Math.max(lo, n)); }
  var v;
  if ((v = ai('lon', 0, 1)) !== null) dev.lon = v;
  if ((v = ai('lh', 0, 255)) !== null) dev.lh = v;
  if ((v = ai('lb', 0, 255)) !== null) dev.lb = v;
  if ((v = ai('ab', 0, 1)) !== null) dev.ab = v;
  if ((v = ai('mb', 0, 255)) !== null) dev.mb = v;
  if ((v = ai('alr', 0, 1)) !== null) { dev.alr = v; }
  if ((v = ai('wl', 0, 1)) !== null) dev.wl = v;
  if ((v = ai('so', 0, 1)) !== null) dev.so = v;
  if ((v = ai('bh', 0, 23)) !== null) dev.bedH = v;
  if ((v = ai('bm', 0, 59)) !== null) dev.bedM = v;
  if ((v = ai('wh', 0, 23)) !== null) dev.wakeH = v;
  if ((v = ai('wm', 0, 59)) !== null) dev.wakeM = v;
  if ((v = ai('pw', 1, 60)) !== null) dev.pw = v;
  if ((v = ai('pb', 1, 30)) !== null) dev.pb = v;
  if ((v = ai('pa', 0, 1)) !== null) { dev.pa = v; dev.pp = 0; if (v) dev.pend = Date.now() + dev.pw * 60000; }
  if ((v = ai('dk', 0, 1)) !== null) dev.dk = v;
  if ((v = ai('th', 0, 11)) !== null) dev.th = v;
  if (p.has('y')) {
    var y = ai('y', 2000, 2099), mo = ai('mo', 1, 12), d = ai('d', 1, 31), h = ai('h', 0, 23), mi = ai('mi', 0, 59), s = ai('s', 0, 59);
    if (y !== null && mo !== null && d !== null && h !== null && mi !== null && s !== null)
      dev.clock = new Date(y, mo - 1, d, h, mi, s).getTime() - Date.now();
  }
}

// ---------- WiFi (scan + join) ----------
var scanAt = 0, NETS = [
  { s: 'HomeWiFi_5G', r: -48, o: 0 }, { s: 'HomeWiFi_2G', r: -55, o: 0 }, { s: 'Neighbour-4G-2F9A', r: -66, o: 0 },
  { s: 'Cafe-Guest', r: -72, o: 1 }, { s: 'TP-Link_B3C1', r: -79, o: 0 }
];
function joinWifi(ss, pw) {
  var net = NETS.filter(function (n) { return n.s === ss; })[0];
  setTimeout(function () {                                  // device needs a few seconds to connect
    if (net && (net.o || pw.length >= 8)) { dev.sta = 1; dev.ap = 0; dev.ssid = ss; dev.ip = '192.168.1.' + (40 + Math.floor(Math.random() * 60)); dev.scn = dev.scn === 'hotspot' ? 'normal' : dev.scn; }
  }, 4000);
}

// ---------- settings endpoints ----------
var LIM = { co2On: [600, 3000], co2Off: [500, 2900], tOn: [20, 40], tOff: [15, 39], tLo: [5, 30], tHi: [6, 35], hLo: [10, 70], hHi: [30, 90],
            ramp: [5, 60], hold: [0, 30], tAdj: [-5, 5], hAdj: [-15, 15] };
function settingsObj() {
  var o = JSON.parse(JSON.stringify(cfg)), s = liveSensors();
  o.live = { t: s.t == null ? null : +s.t.toFixed(1), h: s.h == null ? null : Math.round(s.h), p: Math.round(s.p) };
  o.about = { fw: '__COMMIT__', host: 'sleepy.local', ip: dev.sta ? dev.ip : '192.168.4.1', ssid: dev.sta ? dev.ssid : '(hotspot)',
              rssi: dev.sta ? -52 : 0, up: Math.floor((Date.now() - bootAt) / 1000), heap: 168 + Math.floor(jit(Date.now(), 7) * 6), hist: log.length };
  return o;
}
function saveSettings(p) {
  var next = JSON.parse(JSON.stringify(cfg)), bad = null;
  p.forEach(function (v, k) {
    if (k === 'pin') return;
    if (k === 'apPw') { if (v.length < 8 || v.length > 63) bad = 'Hotspot password must be 8-63 characters'; else next.apPw = v; return; }
    if (!LIM[k]) return;
    var n = parseFloat(v); if (isNaN(n)) { bad = 'Not a number: ' + k; return; }
    if (n < LIM[k][0] || n > LIM[k][1]) { bad = k + ' must be between ' + LIM[k][0] + ' and ' + LIM[k][1]; return; }
    next[k] = n;
  });
  if (!bad && next.co2Off >= next.co2On) bad = 'CO2 off level must be below the on level';
  if (!bad && next.tOff >= next.tOn) bad = 'Heat off level must be below the on level';
  if (!bad && next.tLo >= next.tHi) bad = 'Temperature range: low must be below high';
  if (!bad && next.hLo >= next.hHi) bad = 'Humidity range: low must be below high';
  if (bad) return J({ err: bad }, 400);
  cfg = next; return J(settingsObj());
}

// ---------- request plumbing ----------
function J(o, st) { return new Response(JSON.stringify(o), { status: st || 200, headers: { 'content-type': 'application/json' } }); }
function params(url, init) {
  var p = new URLSearchParams(url.search), b = init && init.body;
  if (b) { try { var bp = (b instanceof URLSearchParams) ? b : new URLSearchParams(String(b)); bp.forEach(function (v, k) { if (!p.has(k)) p.set(k, v); }); } catch (e) {} }
  return p;
}
function auth(p) {                                           // authed() in web_server.h
  if (!p.get('pin')) return J({ err: 'pin' }, 401);
  if (Date.now() < dev.lockUntil) return J({ err: 'locked' }, 429);
  if (p.get('pin') === dev.pin) { dev.fails = 0; return null; }
  if (++dev.fails >= 5) { dev.lockUntil = Date.now() + 30000; dev.fails = 0; }
  return J({ err: 'pin' }, 401);
}
function handleApi(raw, init) {
  var url = new URL(raw, 'http://sleepy.local/'), p = params(url, init), a = auth(p);
  if (a) return a;
  switch (url.pathname) {
    case '/api/state': return J(stateObj());
    case '/api/settings':
      if (init && init.method === 'POST') return saveSettings(p);
      return J(settingsObj());
    case '/api/calibrate': cfg.pAdj = Math.round(400 - rawP); return J(settingsObj());
    case '/api/pin': {
      var np = p.get('new') || '';
      if (p.get('old') !== dev.pin) return J({ err: 'Current PIN is wrong' }, 400);
      if (!/^\d{6}$/.test(np)) return J({ err: 'New PIN must be 6 digits' }, 400);
      dev.pin = np; return J({ ok: 1 });
    }
    case '/api/action': {
      var w = p.get('do');
      if (w === 'clearhist') { for (var k in hist) hist[k] = []; log.length = 0; return J({ ok: 1 }); }
      if (w === 'reboot') { bootAt = Date.now(); return J({ ok: 1 }); }
      if (w === 'factory') { cfg = JSON.parse(JSON.stringify(DEF)); dev.pin = '123456'; dev.so = 0; dev.lh = 0; dev.lb = 128; dev.pw = 25; dev.pb = 5; dev.th = 0; dev.dk = 1; bootAt = Date.now(); return J({ ok: 1, pin: dev.pin }); }
      return J({ err: 'bad' }, 400);
    }
    case '/api/history': return J({ step: 30, n: hist.t.length, t: hist.t, h: hist.h, p: hist.p, l: hist.l, log: log });
    case '/api/set': applySet(p); return J(stateObj());
    case '/api/scan':
      if (p.has('go')) { scanAt = Date.now(); return J({ busy: 1 }); }
      if (Date.now() - scanAt < 1800) return J({ busy: 1 });
      return J({ busy: 0, nets: NETS });
    case '/api/wifi': {
      var ss = p.get('ssid') || '', pw = p.get('pass') || '';
      if (!ss.length || ss.length > 32 || pw.length > 64) return J({ err: 'bad' }, 400);
      joinWifi(ss, pw); return J({ ok: 1 });
    }
  }
  return new Response('not found', { status: 404 });
}

// ---------- simulated AI (stands in for Groq / Anthropic) ----------
function aiText(d) {
  var L = d.hourly_log || [], bed = parseInt(d.schedule.bed, 10), wake = parseInt(d.schedule.wake, 10), i;
  var inWin = function (h) { return bed <= wake ? (h >= bed && h < wake) : (h >= bed || h < wake); };
  var w = [], started = false;
  for (i = L.length - 1; i >= 0; i--) { if (inWin(L[i].hour)) { w.unshift(L[i]); started = true; } else if (started) break; }
  var note = '\n\n[Preview: simulated reply. No AI request was made.]';
  if (w.length < 2) return 'Not enough overnight data yet to judge last night. Check back after a full night with the sleep schedule on.' + note;
  var sT = 0, sH = 0, sL = 0, mP = 0, mPh = 0;
  w.forEach(function (r) { sT += r.temp_c; sH += r.humidity_pct; sL += r.light_pct; if (r.co2_ppm > mP) { mP = r.co2_ppm; mPh = r.hour; } });
  var aT = Math.round(sT / w.length * 10) / 10, aH = Math.round(sH / w.length), aL = Math.round(sL / w.length * 10) / 10;
  var f = [
    { s: subTemp(aT), k: 't' }, { s: subCo2(mP), k: 'c' }, { s: subHum(aH), k: 'h' }, { s: subLight(aL), k: 'l' }
  ].filter(function (x) { return x.s < 90; }).sort(function (a, b) { return a.s - b.s; }).slice(0, 3);
  var act = { t: aT > 20 ? 'Cool the bedroom to 16-20 C before bed (it averaged ' + aT + ' C overnight).' : 'Warm the room slightly (it averaged ' + aT + ' C, aim for 16-20 C).',
    c: 'Let fresh air in: open a window or the door a little at bedtime. CO2 climbed to about ' + mP + ' ppm around ' + pad(mPh) + ':00; aim to stay under 800.',
    h: aH < 40 ? 'Humidity averaged ' + aH + '%. A humidifier or a bowl of water helps (aim for 40-60%).' : 'Humidity averaged ' + aH + '%. Ventilate or use a dehumidifier (aim for 40-60%).',
    l: 'Cut light overnight (it averaged ' + aL + '%): close the curtains and cover standby LEDs.' };
  var verdict = d.scores.last_night >= 0 ? 'Last night the room scored ' + d.scores.last_night + '/100' + (f.length ? ', held back by ' + (f[0].k === 't' ? 'temperature' : f[0].k === 'c' ? 'air quality' : f[0].k === 'h' ? 'humidity' : 'light') + '.' : ' and stayed in range.') : 'Overnight data is still thin, but here is what it shows.';
  var out = verdict + '\n\n';
  if (!f.length) out += 'Nothing needs fixing. Keep the same bedtime routine.\n\nWatch: temperature if the weather warms up.';
  else { f.forEach(function (x, n) { out += (n + 1) + '. ' + act[x.k] + '\n'; }); out += '\nWatch: CO2 after about ' + pad(mPh) + ':00 if the door stays closed.'; }
  return out + note;
}
function aiReply(raw, init) {
  var body = {}; try { body = JSON.parse(init.body); } catch (e) {}
  var delay = new Promise(function (r) { setTimeout(r, 900 + Math.random() * 500); });
  if (raw.indexOf('/models') > -1) return J({ data: [{ id: 'openai/gpt-oss-120b' }, { id: 'llama-3.3-70b-versatile' }] });
  var msgs = body.messages || [], user = msgs[msgs.length - 1] ? msgs[msgs.length - 1].content : '{}', d;
  try { d = JSON.parse(user); } catch (e) { d = { schedule: { bed: '23:00', wake: '07:00' }, scores: {}, hourly_log: [] }; }
  var text = aiText(d);
  return delay.then(function () {
    return raw.indexOf('anthropic.com') > -1 ? J({ stop_reason: 'end_turn', content: [{ type: 'text', text: text }] })
                                             : J({ choices: [{ message: { content: text } }] });
  });
}

// ---------- fetch shim ----------
var realFetch = window.fetch.bind(window);
window.fetch = function (input, init) {
  var raw = typeof input === 'string' ? input : (input && input.url) || '';
  if (raw.indexOf('/api/') === 0) return new Promise(function (r) { setTimeout(function () { r(handleApi(raw, init || {})); }, 20 + Math.random() * 60); });
  if (raw.indexOf('https://api.groq.com/') === 0 || raw.indexOf('https://api.anthropic.com/') === 0) return Promise.resolve(aiReply(raw, init || {}));
  return realFetch(input, init);
};

// ---------- hooks for the preview panel ----------
window.PVDEV = {
  dev: dev, commit: '__COMMIT__',
  scenario: function (name) {
    dev.scn = name;
    if (name === 'hotspot') { dev.ap = 1; dev.sta = 0; } else { dev.ap = 0; dev.sta = 1; }
  }
};
})();
