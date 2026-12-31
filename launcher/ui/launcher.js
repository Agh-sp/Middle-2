const slides = [
  ['دفاع خاورمیانه ۲', 'نسخه رسمی آنلاین — آماده اجرا'],
  ['نقشه‌ها و سلاح‌های جدید', 'آخرین تغییرات بازی را در بخش اطلاعیه‌ها دنبال کنید.'],
  ['ورود به میدان', 'فایل‌های بازی را بررسی کنید و برای شروع روی لانچ بزنید.']
];
let slide = 0;
let busy = false;
let loggedIn = false;
let authenticating = false;
let ready = false;
let installed = false;
let online = false;
let currentPercent = 0;
let currentSpeed = 0;
const $ = id => document.getElementById(id);

function send(type, data = {}) {
  window.chrome.webview.postMessage({ type, ...data });
}
function toast(text) {
  const el = $('toast');
  el.textContent = text || 'درخواست انجام نشد';
  el.classList.remove('hidden');
  clearTimeout(window.toastTimer);
  window.toastTimer = setTimeout(() => el.classList.add('hidden'), 5000);
}
function renderDots() {
  const host = $('dots');
  host.innerHTML = '';
  slides.forEach((_, i) => {
    const dot = document.createElement('button');
    dot.className = i === slide ? 'active' : '';
    dot.onclick = () => setSlide(i);
    host.appendChild(dot);
  });
}
function setSlide(index) {
  slide = (index + slides.length) % slides.length;
  $('slideTitle').textContent = slides[slide][0];
  $('slideText').textContent = slides[slide][1];
  document.querySelector('.hero-index').textContent = `${String(slide + 1).padStart(2, '0')} / 03`;
  renderDots();
}
function changeSlide(amount) { setSlide(slide + amount); }
function toggleSettings() { $('settingsMenu').classList.toggle('hidden'); }
function applyFlow() {
  const verified = ready && installed;
  const failed = /خطا|ناموفق|قطع شد/.test($('statusTitle').textContent);
  document.querySelector('.progress').classList.toggle('hidden', failed);
  if (failed) $('progressMeta').textContent = 'ناموفق';
  $('preparationPanel').classList.toggle('hidden', verified && !busy);
  $('loginPanel').classList.toggle('hidden', !verified || loggedIn || busy);
  $('signedPanel').classList.toggle('hidden', !loggedIn);
  $('username').disabled = !verified || loggedIn || busy || authenticating;
  $('password').disabled = !verified || loggedIn || busy || authenticating;
  $('primaryButton').classList.toggle('hidden', !verified || busy);
  $('primaryButton').disabled = !verified || busy || authenticating || (!loggedIn && (!$('username').value.trim() || !$('password').value));
  $('primaryText').textContent = authenticating ? 'در حال ورود...' : loggedIn ? 'لانچ' : 'ورود به حساب';
  $('primarySub').textContent = loggedIn ? 'شروع بازی' : 'ورود امن';
  $('downloadButtons').classList.toggle('hidden', !busy);
}
function primaryAction() {
  if (!ready || !installed || busy || authenticating) return;
  if (loggedIn) {
    send('launch');
    return;
  }
  const username = $('username').value.trim();
  const password = $('password').value;
  if (!username || !password) return;
  authenticating = true;
  applyFlow();
  send('login', { username, password });
}
function receive(state) {
  if (state.server !== undefined) {
    online = !!state.server;
    $('serverDot').className = online ? 'online' : 'offline';
    $('serverText').textContent = online ? 'سرور ایران: آنلاین' : 'سرور ایران: آفلاین / نامشخص';
  }
  if (state.version !== undefined) {
    $('gameVersion').textContent = state.version || '—';
    $('buildVersion').textContent = state.version || '—';
  }
  if (state.notes !== undefined) $('notes').textContent = state.notes || 'یادداشتی برای این نسخه ثبت نشده است.';
  if (state.launcherVersion) $('launcherVersion').textContent = `نسخه ${state.launcherVersion}`;
  if (state.installPath !== undefined) $('installPath').textContent = state.installPath || 'مسیر نصب انتخاب نشده';
  if (state.loggedIn !== undefined) {
    loggedIn = !!state.loggedIn;
    authenticating = false;
    if (loggedIn) {
      $('playerName').textContent = state.nickname || state.username || 'بازیکن';
      $('avatar').textContent = (state.username || 'MD').slice(0, 2).toUpperCase();
      $('password').value = '';
      $('username').value = '';
    }
  }
  if (state.busy !== undefined) busy = !!state.busy;
  if (state.ready !== undefined) ready = !!state.ready;
  if (state.installed !== undefined) installed = !!state.installed;
  if (state.progress !== undefined) {
    currentPercent = Math.max(0, Math.min(100, Number(state.progress) || 0));
    currentSpeed = Number(state.speed || 0);
    $('progressFill').style.width = `${currentPercent}%`;
    $('progressMeta').textContent = state.progressLabel || `${Math.round(currentPercent)}% · ${currentSpeed.toFixed(1)} MB/s`;
  }
  if (state.indeterminate !== undefined)
    document.querySelector('.progress').classList.toggle('indeterminate', !!state.indeterminate);
  if (state.status) {
    $('statusTitle').textContent = state.status;
    if (!/خطا|ناموفق|قطع شد/.test(state.status))
      $('progressMeta').textContent = state.progressLabel || `${Math.round(currentPercent)}% · ${currentSpeed.toFixed(1)} MB/s`;
  }
  if (state.detail) $('statusDetail').textContent = state.detail;
  if (state.message) {
    authenticating = false;
    toast(state.message);
    if (!loggedIn) $('password').value = '';
  }
  if (state.paused !== undefined) {
    $('pauseButton').classList.toggle('hidden', !!state.paused);
    $('resumeButton').classList.toggle('hidden', !state.paused);
  }
  applyFlow();
}

window.md2Receive = receive;
window.chrome.webview.addEventListener('message', event => receive(event.data));
renderDots();
document.addEventListener('keydown', event => {
  if (event.key === 'Enter' && ready && installed && !busy && (loggedIn || (document.activeElement === $('username') || document.activeElement === $('password')))) {
    event.preventDefault();
    primaryAction();
  }
  if (event.key === 'Escape') $('settingsMenu').classList.add('hidden');
});
document.addEventListener('input', event => {
  if (event.target === $('username') || event.target === $('password')) applyFlow();
});
document.addEventListener('mousedown', event => {
  if (event.target.closest('#dragbar') && !event.target.closest('.window-actions')) send('drag');
});
applyFlow();
send('ready');
