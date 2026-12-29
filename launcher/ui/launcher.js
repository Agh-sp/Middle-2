const slides = [
  ['دفاع خاورمیانه ۲', 'نسخه رسمی آنلاین — آماده ورود به سرور'],
  ['نقشه‌ها و سلاح‌های جدید', 'آخرین تغییرات و آپدیت‌های بازی را در بخش اخبار دنبال کنید.'],
  ['حساب کاربری اختصاصی', 'با حساب دفاع خاورمیانه ۲ وارد شوید و به سرورهای رسمی متصل شوید.']
];
let slide = 0;
let loggedIn = false;
let busy = false;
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
  document.querySelector('.hero-index').innerHTML = `${String(slide + 1).padStart(2, '0')} <span>/ 03</span>`;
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
  $('username').disabled = !verified || loggedIn || busy;
  $('password').disabled = !verified || loggedIn || busy;
  $('primaryButton').classList.toggle('hidden', !verified || busy);
  $('primaryButton').disabled = loggedIn && (!verified || busy);
  $('primaryText').textContent = loggedIn ? 'شروع بازی' : 'ورود به حساب';
  $('primarySub').textContent = loggedIn ? 'شروع بازی' : 'ورود به حساب';
  $('downloadButtons').classList.toggle('hidden', !busy);
}
function primaryAction() {
  if (!ready || !installed || busy) return;
  if (loggedIn) {
    send('launch');
    return;
  }
  const username = $('username').value.trim();
  const password = $('password').value;
  if (!username || !password) {
    toast('نام کاربری و کلمهٔ عبور را وارد کنید.');
    return;
  }
  send('login', { username, password });
  $('primaryText').textContent = 'در حال ورود...';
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
    if (loggedIn) {
      $('playerName').textContent = state.username || 'بازیکن';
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
setInterval(() => changeSlide(1), 8500);
renderDots();
document.addEventListener('keydown', event => {
  if (event.key === 'Enter' && !loggedIn && ready && installed && !busy) primaryAction();
  if (event.key === 'Escape') $('settingsMenu').classList.add('hidden');
});
document.addEventListener('mousedown', event => {
  if (event.target.closest('#dragbar') && !event.target.closest('.window-actions')) send('drag');
});
applyFlow();
send('ready');
