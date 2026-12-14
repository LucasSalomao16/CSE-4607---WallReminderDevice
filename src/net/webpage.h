// GENERATED from web/index.html by tools/make_webpage.ps1. Do not edit by hand.
// 17599 bytes. httpserver.cpp sends it in chunks as the phone ACKs, so it
// can be bigger than TCP_SND_BUF, but every byte costs flash and load time.
#pragma once

static const char WEB_PAGE[] = R"html(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>Wall Reminder</title>
<link rel="icon" href="data:,">
<style>
*{box-sizing:border-box}
body{margin:0;background:#111418;color:#e8eaed;font:16px/1.4 -apple-system,system-ui,sans-serif}
main{max-width:480px;margin:0 auto;padding:16px}
header{display:flex;justify-content:space-between;align-items:center;margin-bottom:16px}
h1{font-size:22px;margin:0}
h2{font-size:15px;color:#9aa0a6;font-weight:600;margin:24px 0 8px}
#conn{font-size:13px;color:#9aa0a6}
#conn::before{content:"";display:inline-block;width:9px;height:9px;border-radius:50%;margin-right:6px;background:#666}
#conn.ok::before{background:#3ddc84}
#conn.bad{color:#ff8a80}
#conn.bad::before{background:#ff5252}
.card{background:#1c2026;border-radius:14px;padding:14px}
input{width:100%;font-size:17px;padding:12px;border-radius:10px;border:1px solid #333a44;background:#111418;color:inherit}
label{display:block;font-size:13px;color:#9aa0a6;margin:12px 0 6px}
button{font:inherit;cursor:pointer}
.chips{display:flex;gap:6px;flex-wrap:wrap}
.chips button{flex:1;padding:10px 4px;border-radius:10px;border:1px solid #333a44;background:transparent;color:inherit;font-size:15px}
.chips button.on{background:#f2b84b;border-color:#f2b84b;color:#111418;font-weight:600}
#pick{display:none;position:relative;height:180px;margin-top:10px;background:#111418;border-radius:12px;overflow:hidden}
#pick::before{content:"";position:absolute;left:6px;right:6px;top:72px;height:36px;border-radius:8px;background:#ffffff14;pointer-events:none}
#pick::after{content:"";position:absolute;inset:0;pointer-events:none;background:linear-gradient(#111418,#11141800 38%,#11141800 62%,#111418)}
.cols{display:flex;height:100%}
.wheel{flex:1;height:100%;overflow-y:scroll;scroll-snap-type:y mandatory;scrollbar-width:none;text-align:center}
.wheel::-webkit-scrollbar{display:none}
.wheel.day{flex:2.3}
.wheel div{height:36px;line-height:36px;scroll-snap-align:center;font-size:17px;color:#6f767e;white-space:nowrap}
.wheel div.sel{color:#e8eaed;font-weight:600}
.wheel .pad{height:72px}
#dueText{font-size:14px;color:#f2b84b;margin-top:8px;min-height:20px}
#add{width:100%;margin-top:16px;padding:14px;border:0;border-radius:12px;background:#f2b84b;color:#111418;font-size:17px;font-weight:700}
#add:disabled{opacity:.5}
#msg{min-height:20px;font-size:14px;margin-top:8px}
#msg.err{color:#ff8a80}
#msg.ok{color:#3ddc84}
ul{list-style:none;margin:0;padding:0}
li{display:flex;align-items:center;gap:10px;padding:12px 14px;border-bottom:1px solid #262b33}
li:last-child{border:0}
.txt{flex:1;min-width:0;overflow-wrap:anywhere}
.sub{font-size:13px;color:#9aa0a6}
.due .when{color:#f2b84b;font-weight:600}
.when{text-align:right;font-size:14px;white-space:nowrap}
.del,.play{border:0;background:#2a3038;color:#e8eaed;border-radius:8px;padding:8px 12px;font-size:15px}
.del.arm{background:#ff5252;color:#fff}
.empty{color:#9aa0a6;text-align:center;padding:20px;display:block}
#songs li{cursor:pointer}
.chk{width:20px;color:#f2b84b;font-weight:700}
#alert{position:fixed;inset:0;z-index:9;display:none;align-items:center;justify-content:center;padding:20px;background:#000c}
#alert.show{display:flex}
.box{width:100%;max-width:380px;padding:24px;text-align:center;background:#1c2026;border:2px solid #f2b84b;border-radius:18px;animation:pulse 1.2s infinite}
@keyframes pulse{50%{border-color:#ff5252}}
.bell{font-size:44px;line-height:1}
#alertText{font-size:24px;font-weight:700;margin:8px 0 22px;overflow-wrap:anywhere}
.btns{display:flex;gap:10px}
.btns button{flex:1;padding:16px;border:0;border-radius:12px;font-size:18px;font-weight:700}
.done{background:#3ddc84;color:#111418}
.snz{background:#2a3038;color:#e8eaed}
#snoozed{display:none;align-items:center;gap:12px;margin-bottom:16px;border:1px solid #f2b84b55}
#snoozed.show{display:flex}
#snoozed .done{border:0;border-radius:10px;padding:10px 18px;font-weight:700}
</style>
</head>
<body>
<div id="alert"><div class="box">
  <div class="bell">🔔</div>
  <div class="sub">Reminder alerting</div>
  <div id="alertText"></div>
  <div class="btns"><button class="snz" id="aSnooze">Snooze</button><button class="done" id="aDone">Done</button></div>
</div></div>

<main>
<header><h1>Wall Reminder</h1><span id="conn">connecting…</span></header>

<div id="snoozed" class="card">
  <div class="txt"><div class="sub">Snoozed · rings again soon</div><div id="snzText"></div></div>
  <button class="done" id="sDone">Done</button>
</div>

<form id="form" class="card">
  <input id="text" maxlength="63" placeholder="What to remember…" autocomplete="off">
  <label>When</label>
  <div class="chips" id="when">
    <button type="button" data-min="5" class="on">+5m</button>
    <button type="button" data-min="30">+30m</button>
    <button type="button" data-min="60">+1h</button>
    <button type="button" data-min="pick">Pick</button>
  </div>
  <div id="pick"><div class="cols">
    <div class="wheel day" id="wDay"></div><div class="wheel" id="wHour"></div><div class="wheel" id="wMin"></div><div class="wheel" id="wSec"></div><div class="wheel" id="wAmpm"></div>
  </div></div>
  <div id="dueText"></div>
  <label>Repeat</label>
  <div class="chips" id="repeat">
    <button type="button" data-sec="0" class="on">None</button>
    <button type="button" data-sec="86400">Daily</button>
    <button type="button" data-sec="604800">Weekly</button>
  </div>
  <button id="add" type="submit">Add reminder</button>
  <div id="msg"></div>
</form>

<h2 id="count">Coming up</h2>
<div class="card" style="padding:0"><ul id="list"><li class="empty">Loading…</li></ul></div>

<h2>Alarm sound</h2>
<div class="card" style="padding:0"><ul id="songs"><li class="empty">Loading…</li></ul></div>
<p class="sub" style="text-align:center">Tap a song to use it. ▶ plays it once on the device.</p>
</main>

<script>
// Served by the Pico: same origin, so paths are relative.
// Opened as a file on the laptop: talk to the Pico directly (CORS is allowed).
const BASE = location.protocol === 'file:' ? 'http://172.20.10.4' : '';
const $ = id => document.getElementById(id);

let reminders = [];   // last list from the Pico
let fetchedAt = 0;    // Date.now() when that list arrived (inSec is relative to it)
let status = null;    // last GET /status: {state, id?, text?, song, songs}

// The Pico serves ONE connection at a time, so requests go strictly in order
// through this chain, and a failed one is retried once.
let chain = Promise.resolve();
function api(method, path, body) {
  const run = async () => {
    const opts = { method };
    if (body) { opts.headers = { 'Content-Type': 'application/json' }; opts.body = JSON.stringify(body); }
    try { return await fetch(BASE + path, opts); }
    catch (e) { await new Promise(r => setTimeout(r, 300)); return fetch(BASE + path, opts); }
  };
  const p = chain.then(run);
  chain = p.catch(() => {});
  return p;
}

function setConn(ok) {
  $('conn').className = ok ? 'ok' : 'bad';
  $('conn').textContent = ok ? 'live' : "can't reach device";
}

function say(text, kind) { $('msg').textContent = text; $('msg').className = kind || ''; }

// ---- time formatting
function countdown(sec) {
  if (sec <= 0) return 'due now';
  if (sec < 60) return 'in ' + Math.ceil(sec) + 's';
  const m = Math.floor(sec / 60), h = Math.floor(m / 60), d = Math.floor(h / 24);
  if (h < 1) return 'in ' + m + 'm';
  if (d < 1) return 'in ' + h + 'h ' + (m % 60) + 'm';
  return 'in ' + d + 'd ' + (h % 24) + 'h';
}
function clock(ms, withSec) {
  const d = new Date(ms), now = new Date();
  const opt = { hour: 'numeric', minute: '2-digit' };
  if (withSec) opt.second = '2-digit';
  const t = d.toLocaleTimeString([], opt);
  return d.toDateString() === now.toDateString() ? t : d.toLocaleDateString([], { weekday: 'short' }) + ' ' + t;
}
const REPEAT = { 86400: 'Daily', 604800: 'Weekly' };
const pad2 = n => String(n).padStart(2, '0');

// ---- chips: one selected button per group
function chipGroup(id, onPick) {
  $(id).addEventListener('click', e => {
    const b = e.target.closest('button');
    if (!b) return;
    for (const c of $(id).children) c.classList.toggle('on', c === b);
    if (onPick) onPick(b);
  });
}
chipGroup('when', b => {
  if (b.dataset.min === 'pick') { if ($('pick').style.display !== 'block') openPicker(); }
  else $('pick').style.display = 'none';
  showDue();
});
chipGroup('repeat');
const chosen = id => $(id).querySelector('.on');

// ---- scroll-wheel time picker
// Each column is a scrolling list with scroll-snap, 36 px per row. 72 px of
// padding above and below lets the first and last rows reach the middle band;
// the row in the band is the selected one: index = scrollTop / 36.
const ROW = 36;
const W = { day: $('wDay'), hour: $('wHour'), min: $('wMin'), sec: $('wSec'), ampm: $('wAmpm') };
const range = (n, f) => Array.from({ length: n }, (_, i) => f(i));

function dayLabel(i) {
  if (i === 0) return 'Today';
  if (i === 1) return 'Tomorrow';
  const d = new Date(); d.setDate(d.getDate() + i);
  return d.toLocaleDateString([], { weekday: 'short', month: 'short', day: 'numeric' });
}
function fillWheel(el, labels) {   // labels are generated here, never user text
  el.innerHTML = '<div class="pad"></div>' + labels.map(l => '<div>' + l + '</div>').join('') + '<div class="pad"></div>';
}
function wheelGet(el) {
  const n = el.children.length - 2;
  return Math.min(n - 1, Math.max(0, Math.round(el.scrollTop / ROW)));
}
function wheelSet(el, i) { el.scrollTop = i * ROW; }

for (const el of Object.values(W)) {
  el.addEventListener('scroll', () => requestAnimationFrame(showDue));
  // Tapping a row scrolls it into the band.
  el.addEventListener('click', e => {
    const i = [...el.children].indexOf(e.target) - 1;
    if (i >= 0 && i < el.children.length - 2) el.scrollTo({ top: i * ROW, behavior: 'smooth' });
  });
}

// Opens the picker on the current day and time, to the second.
function openPicker() {
  fillWheel(W.day, range(60, dayLabel));
  fillWheel(W.hour, range(12, i => i + 1));
  fillWheel(W.min, range(60, pad2));
  fillWheel(W.sec, range(60, pad2));
  fillWheel(W.ampm, ['AM', 'PM']);
  $('pick').style.display = 'block';          // must be visible before scrollTop works
  const now = new Date(), h = now.getHours();
  wheelSet(W.day, 0);
  wheelSet(W.hour, (h % 12 || 12) - 1);
  wheelSet(W.min, now.getMinutes());
  wheelSet(W.sec, now.getSeconds());
  wheelSet(W.ampm, h >= 12 ? 1 : 0);
  showDue();
}

function pickedTime() {
  const d = new Date();
  d.setHours(0, 0, 0, 0);
  d.setDate(d.getDate() + wheelGet(W.day));
  const h = (wheelGet(W.hour) + 1) % 12 + (wheelGet(W.ampm) ? 12 : 0);   // 12 AM -> 0, 12 PM -> 12
  d.setHours(h, wheelGet(W.min), wheelGet(W.sec));
  return d.getTime();
}

function dueTime() {
  const w = chosen('when').dataset.min;
  return w === 'pick' ? pickedTime() : Date.now() + w * 60e3;
}

// The orange line under "When": what you picked, live.
function showDue() {
  if ($('pick').style.display === 'block') {
    for (const el of Object.values(W)) {
      const i = wheelGet(el) + 1;
      [...el.children].forEach((c, k) => c.classList.toggle('sel', k === i));
    }
  }
  const t = dueTime(), left = (t - Date.now()) / 1000;
  $('dueText').textContent = left <= 0
    ? (left > -60 ? 'Starting from now: scroll to a later time' : 'That time has passed: scroll forward')
    : 'Rings ' + countdown(left) + ' · ' + clock(t, true);
}

// ---- reminder list
// Rows are rebuilt only when the list itself changes. The 1 s tick() only
// rewrites text, so a button is never swapped out from under a finger.
let rows = [];
let listKey = '';

function build() {
  const ul = $('list');
  $('count').textContent = 'Coming up (' + reminders.length + ')';
  rows = [];
  if (!reminders.length) { ul.innerHTML = '<li class="empty">No reminders</li>'; return; }
  ul.textContent = '';
  for (const r of reminders) {
    const li = document.createElement('li');

    const txt = document.createElement('div');
    txt.className = 'txt';
    txt.textContent = r.text;                    // textContent: never treated as HTML
    if (r.repeatSec) {
      const s = document.createElement('div');
      s.className = 'sub';
      s.textContent = REPEAT[r.repeatSec] || 'every ' + countdown(r.repeatSec).slice(3);
      txt.appendChild(s);
    }

    const when = document.createElement('div');
    when.className = 'when';
    when.innerHTML = '<div></div><div class="sub"></div>';

    const del = document.createElement('button');
    del.onclick = () => remove(r.id);

    li.append(txt, when, del);
    ul.appendChild(li);
    rows.push({ r, li, left: when.firstChild, clock: when.lastChild, del });
  }
  tick();
}

function tick() {
  const elapsed = (Date.now() - fetchedAt) / 1000;
  for (const row of rows) {
    const left = row.r.inSec - elapsed;
    row.li.className = left <= 0 ? 'due' : '';
    row.left.textContent = countdown(left);
    row.clock.textContent = left > 0 ? clock(Date.now() + left * 1000) : '';
    const armed = row.r.id === armedId;
    row.del.className = armed ? 'del arm' : 'del';
    row.del.textContent = armed ? 'Delete?' : '✕';
  }
  showDue();
}

// Two taps to delete: the first tap arms that row's button for 3 s.
let armedId = null, armTimer;
async function remove(id) {
  clearTimeout(armTimer);
  if (armedId !== id) {
    armedId = id;
    armTimer = setTimeout(() => { armedId = null; tick(); }, 3000);
    return tick();
  }
  armedId = null;
  try {
    const res = await api('DELETE', '/reminders/' + id);
    say(res.ok ? 'Deleted' : 'Already gone', res.ok ? 'ok' : 'err');
  } catch (e) { say("Couldn't reach the device", 'err'); }
  refresh();
}

// ---- device state: alert pop-up and snoozed banner
function showStatus() {
  const s = status.state;
  $('alert').classList.toggle('show', s === 'alerting');
  $('alertText').textContent = s === 'alerting' ? status.text || '' : '';
  $('snoozed').classList.toggle('show', s === 'snoozed');
  $('snzText').textContent = s === 'snoozed' ? status.text || '' : '';
  showSongs();
}

async function press(path) {
  for (const b of [$('aDone'), $('aSnooze'), $('sDone')]) b.disabled = true;
  try {
    const res = await api('POST', path);
    if (res.ok) $('alert').classList.remove('show');   // the device handles it on its next loop pass
  } catch (e) { setConn(false); }
  for (const b of [$('aDone'), $('aSnooze'), $('sDone')]) b.disabled = false;
  setTimeout(refresh, 300);
}
$('aDone').onclick = () => press('/done');
$('sDone').onclick = () => press('/done');
$('aSnooze').onclick = () => press('/snooze');

// ---- alarm sound
let songsKey = '', songRows = [];
function showSongs() {
  const key = JSON.stringify(status.songs);
  if (key !== songsKey) {
    songsKey = key;
    const ul = $('songs');
    ul.textContent = '';
    songRows = status.songs.map((name, i) => {
      const li = document.createElement('li');
      li.innerHTML = '<span class="chk"></span><span class="txt"></span><button class="play">▶</button>';
      li.children[1].textContent = name;
      li.onclick = () => chooseSong(i);
      li.children[2].onclick = e => { e.stopPropagation(); api('POST', '/preview', { song: i }); };
      ul.appendChild(li);
      return li;
    });
  }
  songRows.forEach((li, i) => li.firstChild.textContent = i === status.song ? '✓' : '');
}
async function chooseSong(i) {
  status.song = i;          // show it right away; the next status poll confirms
  showSongs();
  try { await api('POST', '/song', { song: i }); } catch (e) { setConn(false); }
}

// ---- polling
async function refresh() {
  try {
    let res = await api('GET', '/status');
    if (!res.ok) throw new Error(res.status);
    status = await res.json();
    showStatus();

    res = await api('GET', '/reminders');
    if (!res.ok) throw new Error(res.status);
    reminders = await res.json();
    fetchedAt = Date.now();
    setConn(true);
    const key = JSON.stringify(reminders.map(r => [r.id, r.text, r.repeatSec]));
    if (key !== listKey) { listKey = key; build(); }
    else {
      // Same reminders in the same order: keep the rows, but give them the
      // fresh data. inSec is relative to fetchedAt, so the old inSec with the
      // new fetchedAt would jump the countdown back every poll.
      rows.forEach((row, i) => row.r = reminders[i]);
      tick();
    }
  } catch (e) {
    setConn(false);
  }
}

// ---- add
$('form').addEventListener('submit', async e => {
  e.preventDefault();
  const text = $('text').value.trim();
  if (!text) return say('Type what to remember', 'err');

  const now = Date.now();
  const due = dueTime();
  if (due <= now) return say('That time is in the past', 'err');

  $('add').disabled = true;
  try {
    const res = await api('POST', '/reminders', {
      text,
      dueEpoch: Math.floor(due / 1000),     // seconds, not ms
      nowEpoch: Math.floor(now / 1000),
      repeatSec: +chosen('repeat').dataset.sec
    });
    if (res.status === 201) {
      say('Added', 'ok');
      if ($('text').value.trim() === text) $('text').value = '';   // don't wipe something typed meanwhile
    }
    else if (res.status === 503) say('Queue is full (16 max)', 'err');
    else say('Device said ' + res.status, 'err');
  } catch (e) { say("Couldn't reach the device", 'err'); }
  $('add').disabled = false;
  refresh();
});

refresh();
setInterval(refresh, 3000);   // ask the Pico (status + list)
setInterval(tick, 1000);      // tick countdowns locally in between
</script>
</body>
</html>
)html";