// The list of 2026-12-19 (hero_viewer_audit30.py --shots): headless Chrome over its debugging protocol, with Node's own WebSocket
// (Node 22 and up: nothing installed). Opens the viewer page served at <url>, and for each job calls window.__heroview.shoot(job)
// and saves the page's picture.
//   node hero_viewer_shoot30.mjs <jobs.json> <chrome.exe>
// jobs.json: {"url": "http://127.0.0.1:8930/", "size": [1280, 960], "jobs": [{"hero", "clip", "t", "view", "weapon", "out"}, ...]}
import { spawn } from 'node:child_process';
import { readFileSync, writeFileSync, mkdtempSync, rmSync } from 'node:fs';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const [, , jobsPath, chrome] = process.argv;
const J = JSON.parse(readFileSync(jobsPath, 'utf8'));
const [W, H] = J.size || [1280, 960];
// (Chrome chooses a free port and writes it in its profile: a random one of 400 met another shoot's, and both drove one page)
let port = 0;
const profile = mkdtempSync(join(tmpdir(), 'hv30-'));
const proc = spawn(chrome, ['--headless=new', '--remote-debugging-port=0', `--user-data-dir=${profile}`, '--use-angle=d3d11',
  '--enable-webgl', '--ignore-gpu-blocklist', `--window-size=${W},${H}`, '--no-first-run', '--no-default-browser-check', 'about:blank'],
  { stdio: 'ignore' });
const sleep = ms => new Promise(r => setTimeout(r, ms));
let ws = null, id = 0; const waiting = new Map();
function send(method, params = {}) {
  const i = ++id; ws.send(JSON.stringify({ id: i, method, params }));
  return new Promise((ok, no) => waiting.set(i, { ok, no }));
}
async function evaluate(expr, timeoutMs = 180000) {
  // (the timer is cleared: left running, each kept Node alive for three minutes after the last picture)
  let timer;
  const r = await Promise.race([send('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true }),
    new Promise(ok => { timer = setTimeout(() => ok({ timeout: true }), timeoutMs); })]).finally(() => clearTimeout(timer));
  if (r.timeout) throw new Error('timed out: ' + expr.slice(0, 80));
  if (r.exceptionDetails) throw new Error(JSON.stringify(r.exceptionDetails).slice(0, 400));
  return r.result.value;
}
const out = [];
try {
  let target = null;
  for (let k = 0; k < 100 && !target; k++) {
    await sleep(200);
    try { port = +readFileSync(join(profile, 'DevToolsActivePort'), 'utf8').split('\n')[0]; const l = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json(); target = l.find(t => t.type === 'page'); } catch { }
  }
  if (!target) throw new Error('chrome did not answer on its debugging port');
  ws = new WebSocket(target.webSocketDebuggerUrl);
  await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = no; });
  ws.onmessage = m => { const d = JSON.parse(m.data); if (d.id && waiting.has(d.id)) { const w = waiting.get(d.id); waiting.delete(d.id); d.error ? w.no(new Error(d.error.message)) : w.ok(d.result); } };
  await send('Page.enable'); await send('Runtime.enable');
  await send('Emulation.setDeviceMetricsOverride', { width: W, height: H, deviceScaleFactor: 1, mobile: false });
  const first = J.jobs.length ? J.jobs[0].hero : '';
  await send('Page.navigate', { url: J.url + (first ? '?hero=' + encodeURIComponent(first) + '&paused' : '') });
  const t0 = Date.now();
  while (Date.now() - t0 < 180000) {
    const s = await evaluate('window.__heroview ? JSON.stringify({r: __heroview.ready, e: __heroview.error}) : "{}"').catch(() => '{}');
    const o = JSON.parse(s || '{}'); if (o.r || o.e) { if (o.e) throw new Error('page: ' + o.e); break; }
    await sleep(250);
  }
  for (const j of J.jobs) {
    // (a job that fails (a timeout, a page error) is recorded and the next one taken: one failure stopped every shot after it)
    try {
      const r = await evaluate(`__heroview.shoot(${JSON.stringify(j)})`);
      if (r && r.error) { out.push({ ...j, error: r.error }); continue; }
      await sleep(120);
      const pic = await send('Page.captureScreenshot', { format: 'png' });
      writeFileSync(j.out, Buffer.from(pic.data, 'base64'));
      out.push({ ...j, ...r });
    } catch (e) { out.push({ ...j, error: String(e) }); }
  }
} catch (e) { out.push({ error: String(e) }); }
finally {
  try { ws && ws.close(); } catch { }
  proc.kill();
  await sleep(500);
  try { rmSync(profile, { recursive: true, force: true }); } catch { }
}
console.log(JSON.stringify(out));
