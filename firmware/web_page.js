// Additions to ESPHome's own web page: the e-ink screen above the debug log, and a log that scrolls.
const LOG_LINES = 300;

const until = (find) => new Promise((done) => {
  const look = () => { const x = find(); x ? done(x) : setTimeout(look, 100); };
  look();
});
const addStyle = (root, css) => {
  const style = document.createElement('style');
  style.textContent = css;
  root.append(style);
};

const app = (await until(() => document.querySelector('esp-app')?.shadowRoot?.querySelector('esp-log'))).getRootNode();
const logs = app.querySelector('#col_logs');
const log = logs.querySelector('esp-log');

// --- screen ---
const card = document.createElement('div');
card.innerHTML = '<div class="tab-header">Screen</div><div class="tab-container rig-screen"></div>';
let shown = new Image();
card.lastChild.append(shown);
addStyle(app, `
  .rig-screen { padding: 16px; text-align: center; }
  .rig-screen img { width: 300px; max-width: 100%; border-radius: 4px; vertical-align: top; }
  .rig-screen img.stale { opacity: .3; }
`);
// Load the next picture out of sight, so the page doesn't flicker.
const update = () => {
  if (document.hidden) return;
  const next = new Image();
  next.alt = 'What the e-ink screen shows';
  next.onload = () => { shown.replaceWith(next); shown = next; };
  next.onerror = () => shown.classList.add('stale');   // box not answering
  next.src = '/screen.bmp?' + Date.now();
};
update();
setInterval(update, 5000);
document.addEventListener('visibilitychange', update);

// Wide page: top of the right column. Phone: top of the page.
const narrow = matchMedia('(width <= 1024px)');
const place = () => (narrow.matches ? app.querySelector('main') : logs).prepend(card);
narrow.addEventListener('change', place);
place();

// --- debug log: fixed height, follows the newest line unless you scrolled up ---
log.rows = LOG_LINES;
const box = await until(() => log.shadowRoot?.querySelector('.logs'));
addStyle(log.shadowRoot, `
  .logs { height: 360px; overflow-y: auto; }
`);
let follow = true;
box.addEventListener('scroll', () => { follow = box.scrollHeight - box.scrollTop - box.clientHeight < 30; });
new MutationObserver(() => { if (follow) box.scrollTop = box.scrollHeight; })
  .observe(box, { childList: true, subtree: true });
