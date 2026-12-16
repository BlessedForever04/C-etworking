// Runs immediately (the script sits in <head>): pick the theme before first paint
// so the page never flashes the wrong colors.
(function () {
  var theme = null;
  try { theme = localStorage.getItem('theme'); } catch (e) {}
  if (!theme) theme = matchMedia('(prefers-color-scheme: light)').matches ? 'light' : 'dark';
  document.documentElement.dataset.theme = theme;
})();

// Everything that touches the page waits until the HTML has been parsed.
document.addEventListener('DOMContentLoaded', () => {
  const $ = (sel) => document.querySelector(sel);
  const out = $('#out');
  const fmtBytes = (n) => (n < 1024 ? n + ' B' : (n / 1024).toFixed(1) + ' KB');

  // Real numbers about how this page was delivered (Navigation Timing API).
  const nav = performance.getEntriesByType('navigation')[0];
  if (nav) {
    $('#proto').textContent = nav.nextHopProtocol || 'n/a';
    $('#size').textContent = nav.transferSize === 0 ? '0 B (from cache)' : fmtBytes(nav.transferSize);
    $('#time').textContent = Math.round(nav.responseEnd - nav.startTime) + ' ms';
  } else {
    for (const id of ['#proto', '#size', '#time']) $(id).textContent = 'n/a';
  }

  $('#theme').addEventListener('click', () => {
    const next = document.documentElement.dataset.theme === 'dark' ? 'light' : 'dark';
    document.documentElement.dataset.theme = next;
    try { localStorage.setItem('theme', next); } catch (e) {}
  });

  async function request() {
    const t0 = performance.now();
    const res = await fetch('/api', { cache: 'no-store' });
    const text = await res.text();
    return { res, text, ms: performance.now() - t0 };
  }

  $('#ping').addEventListener('click', async () => {
    out.textContent = 'Waiting for the server…';
    try {
      const { res, text, ms } = await request();
      out.textContent = 'HTTP ' + res.status + ' ' + res.statusText + '\n' + ms.toFixed(1) + ' ms\n\n' + text;
    } catch (e) {
      out.textContent = 'Request failed: ' + e.message + '\nIs the /api route implemented?';
    }
  });

  $('#burst').addEventListener('click', async () => {
    const times = [];
    out.textContent = 'Sending 20 requests…';
    try {
      for (let i = 0; i < 20; i++) times.push((await request()).ms);
    } catch (e) {
      out.textContent = 'Failed after ' + times.length + ' requests: ' + e.message;
      return;
    }
    const avg = times.reduce((a, b) => a + b, 0) / times.length;
    out.textContent = '20 requests, one after another\n' +
      'first  : ' + times[0].toFixed(1) + ' ms\n' +
      'average: ' + avg.toFixed(1) + ' ms\n' +
      'min/max: ' + Math.min(...times).toFixed(1) + ' / ' + Math.max(...times).toFixed(1) + ' ms';
  });
});
