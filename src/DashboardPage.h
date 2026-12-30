#pragma once

// Single-page dashboard: plain HTML/CSS/JS, no build step, polls the JSON
// API in WebDashboard.cpp every 2s. Kept in its own header so WebDashboard.cpp
// stays readable.
static const char kDashboardHtml[] = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>Alarm Clock</title>
<style>
  body { font-family: system-ui, sans-serif; max-width: 480px; margin: 0 auto; padding: 1rem; background: #12151a; color: #e8eaed; }
  h1 { font-size: 1.3rem; }
  h2 { font-size: 1rem; color: #9aa5b1; margin-top: 2rem; }
  section { background: #1c2128; border-radius: 10px; padding: 1rem; margin-bottom: 1rem; }
  label { display: block; margin: 0.5rem 0 0.2rem; font-size: 0.85rem; color: #9aa5b1; }
  input[type=text], input[type=password], input[type=number], select, textarea { width: 100%; box-sizing: border-box; padding: 0.5rem; border-radius: 6px; border: 1px solid #3a4450; background: #12151a; color: #e8eaed; font-family: inherit; }
  /* Hour/minute alarm fields: the default width only left room for one
     digit before the browser's native up/down spinner, hiding the second
     digit -- padding around the spinner didn't help since its rendered
     width isn't reserved by padding, it just overlaps it. Removing the
     spinner outright (typing/scrolling still work) is the reliable fix. */
  input[type=number].time-input { width: 3rem; padding: 0.5rem 0.3rem; text-align: center; -moz-appearance: textfield; appearance: textfield; }
  input[type=number].time-input::-webkit-outer-spin-button,
  input[type=number].time-input::-webkit-inner-spin-button { -webkit-appearance: none; margin: 0; }
  button { padding: 0.5rem 0.9rem; border-radius: 6px; border: none; background: #3a6df0; color: white; margin: 0.2rem 0.3rem 0.2rem 0; cursor: pointer; }
  button.secondary { background: #3a4450; }
  a.button { display: inline-block; text-decoration: none; padding: 0.5rem 0.9rem; border-radius: 6px; background: #3a4450; color: #e8eaed; margin: 0.2rem 0.3rem 0.2rem 0; }
  .row { display: flex; align-items: center; gap: 0.5rem; flex-wrap: wrap; }
  .days { display: flex; gap: 0.3rem; }
  .days label { display: flex; flex-direction: column; align-items: center; font-size: 0.7rem; margin: 0; }
  .status { font-size: 0.85rem; color: #9aa5b1; }
  .status.low-battery { color: #e05252; }
  .alarm-ringing { border: 2px solid #e05252; }
  textarea { height: 5rem; font-size: 0.75rem; }
  .credential-banner { display: none; background: #2a2410; border: 1px solid #d4a017; border-radius: 10px; padding: 0.85rem; margin-bottom: 1rem; font-size: 0.85rem; }
  .credential-banner code { background: #12151a; padding: 0.15rem 0.4rem; border-radius: 4px; }
</style>
</head>
<body>
<h1>ESP32 Radio Alarm Clock</h1>
<div class="status" id="statusLine">Loading&hellip;</div>
<div class="credential-banner" id="credentialBanner"></div>

<section id="wifiSection">
  <h2>WiFi</h2>
  <div class="row">
    <label style="flex:1">SSID<input type="text" id="wifiSsid"></label>
    <label style="flex:1">Password<input type="password" id="wifiPassword"></label>
  </div>
  <button onclick="saveWifi()">Join network</button>
  <a class="button" href="/update">Firmware update</a>
</section>

<section>
  <h2>Security</h2>
  <div class="row">
    <label style="flex:1">Username<input type="text" id="authUsername"></label>
    <label style="flex:1">New password<input type="password" id="authPassword"></label>
  </div>
  <button onclick="saveSecurity()">Update login</button>
  <div class="status">You'll be asked to log in again with the new credentials.</div>
</section>

<section>
  <h2>Date &amp; Time</h2>
  <label>Time zone
    <select id="tzSelect" onchange="setTimezone()"></select>
  </label>
  <div class="status">The clock follows as soon as the device is online (it needs NTP to shift the time).</div>
  <label>Clock format</label>
  <button class="secondary" id="timeFormatBtn" onclick="toggleTimeFormat()">--</button>
</section>

<section>
  <h2>Radio</h2>
  <label>Region
    <select id="regionSelect" onchange="setRegion()"></select>
  </label>
  <div class="status">Sets FM de-emphasis and tuning band for your region.</div>
  <div class="row">
    <span id="radioFreq" style="font-size:1.4rem">--.- MHz</span>
    <button onclick="radioAction('seekDown')">&laquo; Seek</button>
    <button onclick="radioAction('seekUp')">Seek &raquo;</button>
  </div>
  <div class="status" id="rdsStatus"></div>
  <label>Tune (MHz)
    <input type="number" id="tuneInput" step="0.1">
  </label>
  <button onclick="tuneRadio()">Tune</button>
  <label>Volume: <span id="volumeValue">--</span></label>
  <input type="range" id="volumeSlider" min="0" max="63" oninput="setVolume(this.value)" onchange="refresh()">
  <button class="secondary" id="muteBtn" onclick="toggleMute()">Mute</button>
  <div id="presets" class="row"></div>
  <label>Sleep timer</label>
  <div class="row">
    <select id="sleepMinutes">
      <option value="15">15 min</option>
      <option value="30">30 min</option>
      <option value="45">45 min</option>
      <option value="60">60 min</option>
    </select>
    <button class="secondary" onclick="radioAction('sleepTimer', parseInt(document.getElementById('sleepMinutes').value, 10))">Set</button>
    <button class="secondary" onclick="radioAction('sleepTimer', 0)">Cancel</button>
    <span id="sleepStatus" class="status"></span>
  </div>
</section>

<section>
  <h2>Alarms</h2>
  <div id="alarmList"></div>
  <div class="row">
    <button onclick="alarmAction('snooze')">Snooze</button>
    <input type="number" id="snoozeMinutes" min="1" max="60" class="time-input" title="Snooze duration (minutes)">
    <span class="status">min</span>
    <button class="secondary" onclick="saveSnoozeMinutes()">Save</button>
    <button class="secondary" onclick="alarmAction('dismiss')">Dismiss</button>
  </div>
</section>

<section>
  <h2>Settings backup</h2>
  <textarea id="settingsBlob" placeholder="Export shows alarms, snooze length, timezone, clock format, region, and radio presets/volume/mute as JSON here. Paste a previous export and Apply to restore it."></textarea>
  <div class="row">
    <button class="secondary" onclick="exportSettings()">Export</button>
    <button onclick="importSettings()">Apply</button>
  </div>
</section>

<script>
const dayLabels = ['Su','Mo','Tu','We','Th','Fr','Sa'];

// Reads (GET) return the parsed body, or throw if there isn't a good one.
// Writes (POST) never throw for a server-side refusal: they alert the
// reason and return {ok:false}, so callers can tell a save that didn't
// happen from one that did -- a rejected write used to be silently
// ignored, the next poll just snapping the control back with no hint why.
// Not every refusal has a JSON body (a 401, or the server turning away a
// malformed or oversized request), so the status code is checked too.
async function api(path, options) {
  const isWrite = !!(options && options.method === 'POST');
  const res = await fetch(path, options);
  let body = null;
  try { body = await res.json(); } catch (e) { /* no JSON body */ }
  if (res.ok && body && body.ok !== false) return body;
  const message = (body && body.error) || `Request failed (HTTP ${res.status}).`;
  if (!isWrite) throw new Error(message);
  alert(message);
  return { ok: false, error: message };
}
const jsonPost = (payload) => ({ method: 'POST', headers: { 'Content-Type': 'application/json' },
  body: JSON.stringify(payload) });

const wakeSources = [['radio', 'Radio'], ['beep', 'Beep'], ['chime', 'Chime']];

// 24h stored/transmitted value <-> 12h digit + AM/PM, for alarm display
// when status.is24HourFormat is false (mirrors MenuSystem's TFT format).
function to12Hour(h24) {
  const period = h24 < 12 ? 'AM' : 'PM';
  let h12 = h24 % 12;
  if (h12 === 0) h12 = 12;
  return { h12, period };
}
function to24Hour(h12, period) {
  const h = h12 % 12; // 12 AM/PM -> 0
  return period === 'PM' ? h + 12 : h;
}

let rebooting = false;
let is24HourFormat = true;  // kept in sync by refresh(); toggleTimeFormat() flips this

// Alarm rows with edits not saved yet -- refresh() leaves those alone.
// Going by keyboard focus alone lost an edit the moment the field was left
// (dismissing a phone keyboard, say) and the next poll arrived, before
// Save had been tapped.
const dirtyAlarms = new Set();
let lastPresetsKey = null;

// One poll at a time. On a slow or unreachable device the 2s timer (and
// every action's own refresh) used to stack requests up, which then landed
// in a burst and could apply an older answer over a newer one. A refresh
// asked for mid-poll runs once that poll is done, so a save still shows up.
let refreshing = false;
let refreshQueued = false;

function renderPreset(presetsEl, freq, i) {
  const wrap = document.createElement('span');
  wrap.style.display = 'inline-flex';
  wrap.style.marginRight = '0.3rem';

  const b = document.createElement('button');
  b.className = 'secondary';
  b.style.margin = '0.2rem 0';
  b.textContent = freq ? (freq / 100).toFixed(1) : `Set ${i + 1}`;
  b.onclick = () => freq ? radioPreset('recall', i) : radioPreset('store', i);
  wrap.appendChild(b);

  if (freq) {
    // Tapping the preset itself always recalls it once assigned -- this
    // is the only way to overwrite it with the current frequency.
    const reassign = document.createElement('button');
    reassign.className = 'secondary';
    reassign.title = 'Reassign to current frequency';
    reassign.textContent = '✎';
    reassign.style.margin = '0.2rem 0 0.2rem 1px';
    reassign.style.padding = '0.5rem 0.6rem';
    reassign.onclick = () => radioPreset('store', i);
    wrap.appendChild(reassign);
  }

  presetsEl.appendChild(wrap);
}

// Was 5 separate requests (status/security/timezone/radio/alarms) every
// 2s -- each one blocks on the device's shared state lock until loop()
// releases it, and that much sustained contention was enough to trip the
// async_tcp task's watchdog and reboot the device. One combined endpoint
// cuts that 5x. The timezone dropdown's option list is loaded once
// separately (see loadTimezoneOptions()), since it never changes at
// runtime and doesn't need to ride along on every poll.
async function refresh() {
  if (rebooting) return;
  if (refreshing) { refreshQueued = true; return; }
  refreshing = true;
  try {
    const status = await api('/api/status');
    const battery = status.batteryPercent === undefined ? '' :
      ` · battery: ${status.batteryPercent.toFixed(0)}%${status.batteryLow ? ' (low!)' : ''}`;
    const statusEl = document.getElementById('statusLine');
    statusEl.textContent =
      `${status.mode === 'ap' ? 'Setup mode' : 'Connected: ' + status.ssid} · ${status.ip} · ${status.time || 'no RTC'} · alarm: ${status.alarmState}${battery}`;
    statusEl.className = 'status' + (status.batteryLow ? ' low-battery' : '');

    const banner = document.getElementById('credentialBanner');
    if (status.dashboardPassword) {
      banner.style.display = 'block';
      // Built with text nodes, not innerHTML -- the username is whatever
      // was last typed into the Security form, so it must never be
      // interpreted as markup.
      banner.replaceChildren();
      const strong = document.createElement('strong');
      strong.textContent = 'Save this dashboard login';
      const user = document.createElement('code');
      user.textContent = status.dashboardUsername;
      const pass = document.createElement('code');
      pass.textContent = status.dashboardPassword;
      banner.append(strong, " — you'll need it once connected to WiFi: username ", user,
        ', password ', pass, '. Change it below under Security.');
    } else {
      banner.style.display = 'none';
    }

    const usernameField = document.getElementById('authUsername');
    if (document.activeElement !== usernameField) usernameField.value = status.security.username;

    const tzSelect = document.getElementById('tzSelect');
    if (tzSelect.dataset.loaded) tzSelect.value = status.timezoneIndex;
    is24HourFormat = status.is24HourFormat;
    document.getElementById('timeFormatBtn').textContent =
      is24HourFormat ? 'Switch to 12-hour' : 'Switch to 24-hour';

    const radio = status.radio;
    const regionSelect = document.getElementById('regionSelect');
    if (regionSelect.dataset.loaded) regionSelect.value = radio.regionIndex;
    document.getElementById('radioFreq').textContent =
      (radio.frequency10kHz / 100).toFixed(1) + ' MHz' + (radio.seeking ? ' (seeking…)' : '');
    const tuneInput = document.getElementById('tuneInput');
    tuneInput.min = (radio.bandStart10kHz / 100).toFixed(1);
    tuneInput.max = (radio.bandEnd10kHz / 100).toFixed(1);
    document.getElementById('rdsStatus').textContent =
      [radio.stationName, radio.radioText].filter(Boolean).join(' — ');
    document.getElementById('volumeValue').textContent = radio.volume;
    // Same clobbering guard as the alarm list/username field above --
    // don't yank the slider mid-drag.
    const volumeSlider = document.getElementById('volumeSlider');
    if (document.activeElement !== volumeSlider) volumeSlider.value = radio.volume;
    document.getElementById('muteBtn').textContent = radio.muted ? 'Unmute' : 'Mute';
    document.getElementById('sleepStatus').textContent =
      radio.sleepTimerMinutes > 0 ? `${radio.sleepTimerMinutes} min left` : '';
    const presetsEl = document.getElementById('presets');
    // Rebuilt only when a preset actually changed, not on every poll.
    const presetsKey = JSON.stringify(radio.presets);
    const presetsChanged = presetsKey !== lastPresetsKey;
    lastPresetsKey = presetsKey;
    if (presetsChanged) {
      presetsEl.innerHTML = '';
      radio.presets.forEach((freq, i) => renderPreset(presetsEl, freq, i));
    }

    const alarms = status.alarms;
    const snoozeMinutesInput = document.getElementById('snoozeMinutes');
    if (document.activeElement !== snoozeMinutesInput) snoozeMinutesInput.value = alarms.snoozeMinutes;
    const list = document.getElementById('alarmList');
    const use12h = !status.is24HourFormat;
    alarms.alarms.forEach((a, i) => {
      let row = document.getElementById('alarmRow' + i);
      if (!row) {
        row = document.createElement('div');
        row.id = 'alarmRow' + i;
        row.addEventListener('input', () => dirtyAlarms.add(i));
        row.addEventListener('change', () => dirtyAlarms.add(i));
        list.appendChild(row);
      }
      row.className = 'row' + (status.alarmState !== 'idle' && alarms.ringingIndex === i ? ' alarm-ringing' : '');
      // A row is redrawn only when the device's copy of it changed, and
      // never while it holds an unsaved edit or the field being typed in.
      const active = document.activeElement;
      const editing = row.contains(active) && (active.tagName === 'INPUT' || active.tagName === 'SELECT');
      const key = JSON.stringify(a) + (use12h ? '/12' : '/24');
      if (dirtyAlarms.has(i) || editing || row.dataset.key === key) return;
      row.dataset.key = key;
      const hour12 = use12h ? to12Hour(a.hour) : null;
      const hourValue = use12h ? hour12.h12 : a.hour;
      const hourMin = use12h ? 1 : 0;
      const hourMax = use12h ? 12 : 23;
      const ampmSelect = use12h ? `
        <select id="p${i}" style="width:auto">
          <option value="AM" ${hour12.period === 'AM' ? 'selected' : ''}>AM</option>
          <option value="PM" ${hour12.period === 'PM' ? 'selected' : ''}>PM</option>
        </select>` : '';
      row.innerHTML = `
        <input type="checkbox" ${a.enabled ? 'checked' : ''} onchange="updateAlarm(${i})" id="en${i}">
        <input type="number" value="${hourValue}" min="${hourMin}" max="${hourMax}" class="time-input" id="h${i}">:
        <input type="number" value="${a.minute}" min="0" max="59" class="time-input" id="m${i}">
        ${ampmSelect}
        <span class="days">${dayLabels.map((d, di) => `<label><input type="checkbox" ${a.days[di] ? 'checked' : ''} id="d${i}_${di}">${d}</label>`).join('')}</span>
        <select id="w${i}" style="width:auto">${wakeSources.map(([v, l]) => `<option value="${v}" ${a.wakeSource === v ? 'selected' : ''}>${l}</option>`).join('')}</select>
        <button onclick="updateAlarm(${i})">Save</button>`;
    });
  } catch (e) {
    /* device unreachable or busy (e.g. mid-reboot after a WiFi save) -- the next poll retries */
  } finally {
    refreshing = false;
    if (refreshQueued) { refreshQueued = false; refresh(); }
  }
}

// The option list itself is static (never changes at runtime), so it's
// fetched once here rather than riding along on every 2s poll -- refresh()
// still keeps the selected value in sync via status.timezoneIndex.
async function loadTimezoneOptions() {
  try {
    const tz = await api('/api/timezone');
    const tzSelect = document.getElementById('tzSelect');
    tzSelect.innerHTML = tz.options.map((label, i) => `<option value="${i}">${label}</option>`).join('');
    tzSelect.value = tz.index;
    tzSelect.dataset.loaded = 'true';
  } catch (e) {}
}

// Same one-time-load pattern as loadTimezoneOptions() above.
async function loadRegionOptions() {
  try {
    const radio = await api('/api/radio');
    const regionSelect = document.getElementById('regionSelect');
    regionSelect.innerHTML = radio.regionOptions.map((label, i) => `<option value="${i}">${label}</option>`).join('');
    regionSelect.value = radio.regionIndex;
    regionSelect.dataset.loaded = 'true';
  } catch (e) {}
}

async function saveWifi() {
  const result = await api('/api/wifi', jsonPost({ ssid: document.getElementById('wifiSsid').value,
    password: document.getElementById('wifiPassword').value }));
  // Refused (no SSID entered, say): nothing was saved and nothing is
  // rebooting, so keep polling.
  if (!result.ok) return;
  // The device waits ~1.5s before actually rebooting, so without this the
  // next periodic poll could land in that window and flicker this message
  // back to a stale status right before the connection drops anyway.
  rebooting = true;
  document.getElementById('statusLine').textContent = 'Saved. Rebooting to join network...';
}

async function saveSecurity() {
  const password = document.getElementById('authPassword').value;
  if (!password) { alert('Enter a new password.'); return; }
  const result = await api('/api/security',
    jsonPost({ username: document.getElementById('authUsername').value, password }));
  if (!result.ok) return;
  document.getElementById('authPassword').value = '';
  alert('Login updated. Reload the page and sign in with the new credentials.');
}

async function setTimezone() {
  const index = parseInt(document.getElementById('tzSelect').value, 10);
  await api('/api/timezone', jsonPost({ index }));
  refresh();
}

async function toggleTimeFormat() {
  await api('/api/timeformat', jsonPost({ is24Hour: !is24HourFormat }));
  refresh();
}

async function setRegion() {
  const index = parseInt(document.getElementById('regionSelect').value, 10);
  await radioAction('setRegion', index);
}

function tuneRadio() {
  const mhz = parseFloat(document.getElementById('tuneInput').value);
  if (!isNaN(mhz)) radioAction('tune', Math.round(mhz * 100));
}
// The slider's input event fires per pixel of drag -- throttle to one
// request per 100ms (always sending the latest value) rather than one per
// event, and skip radioAction()'s own refresh() (the slider's onchange
// does one once the drag ends).
let pendingVolume = null;
let volumeTimer = null;
function setVolume(v) {
  pendingVolume = parseInt(v, 10);
  if (volumeTimer) return;
  volumeTimer = setTimeout(async () => {
    volumeTimer = null;
    const value = pendingVolume;
    pendingVolume = null;
    await api('/api/radio', jsonPost({ action: 'volume', value }));
  }, 100);
}
function toggleMute() { radioAction('toggleMute'); }
function radioPreset(action, index) { radioAction(action === 'recall' ? 'recallPreset' : 'storePreset', index); }

async function radioAction(action, value) {
  await api('/api/radio', jsonPost({ action, value }));
  refresh();
}

async function updateAlarm(i) {
  const days = dayLabels.map((_, di) => document.getElementById(`d${i}_${di}`).checked);
  let hour = parseInt(document.getElementById(`h${i}`).value, 10);
  const minute = parseInt(document.getElementById(`m${i}`).value, 10);
  const periodEl = document.getElementById(`p${i}`);  // only present in 12h format
  const hourOk = periodEl ? (hour >= 1 && hour <= 12) : (hour >= 0 && hour <= 23);
  if (!hourOk || !(minute >= 0 && minute <= 59)) { alert('Enter a valid time.'); return; }
  if (periodEl) hour = to24Hour(hour, periodEl.value);
  const result = await api('/api/alarms', jsonPost({
    index: i,
    enabled: document.getElementById(`en${i}`).checked,
    hour,
    minute,
    wakeSource: document.getElementById(`w${i}`).value,
    days,
  }));
  // Saved: the row is the device's again. Refused: keep the edit on screen
  // so it can be corrected.
  if (result.ok) dirtyAlarms.delete(i);
  refresh();
}

async function alarmAction(action) {
  await api('/api/alarm/' + action, { method: 'POST' });
  refresh();
}

async function saveSnoozeMinutes() {
  const minutes = parseInt(document.getElementById('snoozeMinutes').value, 10);
  await api('/api/alarms/snooze-minutes', jsonPost({ minutes }));
  refresh();
}

async function exportSettings() {
  try {
    const settings = await api('/api/settings');
    document.getElementById('settingsBlob').value = JSON.stringify(settings, null, 2);
  } catch (e) {
    alert('Export failed: ' + e.message);
  }
}

async function importSettings() {
  let parsed;
  try {
    parsed = JSON.parse(document.getElementById('settingsBlob').value);
  } catch (e) {
    alert('Invalid JSON: ' + e.message);
    return;
  }
  // Applied settings replace every alarm row, edited or not.
  const result = await api('/api/settings', jsonPost(parsed));
  if (result.ok) dirtyAlarms.clear();
  refresh();
}

loadTimezoneOptions();
loadRegionOptions();
refresh();
setInterval(refresh, 2000);
</script>
</body>
</html>
)rawliteral";
