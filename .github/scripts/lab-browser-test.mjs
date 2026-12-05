// Headless Chrome test of the Halo lab over the DevTools protocol (Node 22+, no npm packages).
// Usage: CHROME=/path/to/chrome node lab-browser-test.mjs http://localhost:8080/ [screenshot.png]
import { spawn } from 'node:child_process';
import { mkdtempSync, writeFileSync } from 'node:fs';
import { resolve } from 'node:path';
import { tmpdir } from 'node:os';
import { join } from 'node:path';

const url = process.argv[2] || 'http://localhost:8080/';
const shot = process.argv[3] || 'lab-test.png';
const chrome = process.env.CHROME || 'google-chrome';
const port = 9300 + Math.floor(Math.random() * 500);
const proc = spawn(chrome, ['--headless=new', `--remote-debugging-port=${port}`, '--no-sandbox', '--no-first-run',
  '--autoplay-policy=no-user-gesture-required', '--use-fake-ui-for-media-stream', '--window-size=1280,1000',
  `--user-data-dir=${mkdtempSync(join(tmpdir(), 'halo-'))}`, 'about:blank'], { stdio: 'ignore' });
const sleep = (ms) => new Promise((r) => setTimeout(r, ms));
let failures = 0;
const check = (ok, msg) => { console.log((ok ? '  ok   ' : '  FAIL ') + msg); if (!ok) failures++; };

let pages;
// a cold runner can take a while to start Chrome: wait up to 30 s for a page target
let page;
for (let i = 0; i < 150 && !page; i++) {
  try { pages = await (await fetch(`http://127.0.0.1:${port}/json/list`)).json(); page = pages.find((p) => p.type === 'page'); } catch { /* not up yet */ }
  if (!page) await sleep(200);
}
if (!page) { console.log('  FAIL Chrome did not start (' + chrome + ')'); proc.kill('SIGKILL'); process.exit(1); }
const ws = new WebSocket(page.webSocketDebuggerUrl);
await new Promise((r) => (ws.onopen = r));
let id = 0; const waiting = new Map(); const errors = [];
ws.onmessage = (e) => {
  const m = JSON.parse(e.data);
  if (m.id && waiting.has(m.id)) { waiting.get(m.id)(m); waiting.delete(m.id); }
  if (m.method === 'Runtime.exceptionThrown') errors.push(m.params.exceptionDetails.exception?.description || m.params.exceptionDetails.text);
  if (m.method === 'Runtime.consoleAPICalled' && m.params.type === 'error') errors.push(m.params.args.map((a) => a.value ?? a.description).join(' '));
};
const cmd = (method, params = {}) => new Promise((r) => { const i = ++id; waiting.set(i, r); ws.send(JSON.stringify({ id: i, method, params })); });
const js = async (expr) => {
  const r = await cmd('Runtime.evaluate', { expression: expr, awaitPromise: true, returnByValue: true });
  if (r.result?.exceptionDetails) throw new Error(r.result.exceptionDetails.exception?.description || 'eval failed');
  return r.result?.result?.value;
};

try {
  await cmd('Runtime.enable'); await cmd('Page.enable');
  await cmd('Page.navigate', { url });
  await sleep(2500);
  check(await js(`document.title`) === 'Epsilon Halo Lab', 'lab page loads');
  const info = await js(`({ modes: document.getElementById('modes').children.length, presets: document.getElementById('preset').options.length,
                            rt: window.__haloState && window.__haloState.measured ? window.__haloState.measured.rt : null })`);
  console.log('  info', JSON.stringify(info));
  check(info.modes === 5 && info.presets >= 10, 'modes and presets come from the engine');
  check(info.rt && Math.abs(info.rt[1] - 2.6) < 0.6, `measured mid RT60 matches the Halo Hall preset (${info.rt && info.rt[1].toFixed(2)} s for 2.6 s)`);

  // turn DECAY to ~6 s: the measured landscape must follow
  await js(`(() => { const el = document.querySelector('#heroes input'); el.value = String(Math.round(1000 * Math.log(6 / 0.2) / Math.log(30 / 0.2))); el.oninput(); })()`);
  await sleep(1500);
  const rt6 = await js(`window.__haloState.measured.rt[1]`);
  check(Math.abs(rt6 - 6) < 1.5, `measured mid RT60 follows DECAY (${rt6.toFixed(2)} s for 6 s)`);
  await js(`(() => { const el = document.querySelector('#heroes input'); el.value = String(Math.round(1000 * Math.log(2.6 / 0.2) / Math.log(30 / 0.2))); el.oninput(); })()`);

  // tempo sync: 90 BPM, PRE 1/8 -> 333 ms; DECAY 1 bar -> 2.67 s and the measurement follows
  const sync = await js(`(async () => {
      document.getElementById('bpm').value = '90';
      const p = document.getElementById('presync'); p.value = '7'; p.onchange();
      const d = document.getElementById('decaysync'); d.value = '3'; d.onchange();
      await new Promise(r => setTimeout(r, 1200));
      const out = { pre: window.__haloState.params.predelay, decay: window.__haloState.params.decay, rt: window.__haloState.measured.rt[1] };
      p.value = '0'; p.onchange(); d.value = '0'; d.onchange();
      return out; })()`);
  console.log('  sync', JSON.stringify(sync));
  check(Math.abs(sync.pre - 333.3) < 1 && Math.abs(sync.decay - 2.667) < 0.01, 'tempo sync turns 1/8 and 1 bar into 333 ms and 2.67 s at 90 BPM');
  check(Math.abs(sync.rt - 2.667) < 0.6, `measured decay follows the synced bar (${sync.rt.toFixed(2)} s)`);

  // voicings
  const vo = await js(`(async () => { const b = document.getElementById('voicings').children, out = [];
      for (let i = 0; i < b.length; i++) { b[i].click(); await new Promise(r => setTimeout(r, 500)); out.push(window.__haloState.measured.rt[1]); }
      b[0].click(); return out; })()`);
  console.log('  per-voicing mid RT60', JSON.stringify(vo.map((v) => +v.toFixed(2))));
  check(vo.length === 3 && vo.every((v) => v > 1.6 && v < 3.6), 'all three voicings work and keep the decay');

  // every mode measures something sensible
  const modes = await js(`(async () => { const out = []; const b = document.getElementById('modes').children;
      for (let i = 0; i < b.length; i++) { b[i].click(); await new Promise(r => setTimeout(r, 400)); out.push(window.__haloState.measured.rt[1]); } b[1].click(); return out; })()`);
  console.log('  per-mode mid RT60', JSON.stringify(modes.map((v) => +v.toFixed(2))));
  check(modes.every((v) => v > 1.6 && v < 3.6), 'every mode decays close to the setting');

  await js(`document.getElementById('play').click()`);
  await sleep(4000);
  const st = await js(`({ state: window.__haloLab.ctx.state, s: window.__haloLab.status })`);
  console.log('  status', JSON.stringify(st));
  check(st.state === 'running' && st.s && st.s[0] > 0.0005, 'plays and the reverb tail is live');
  await js(`document.getElementById('freeze').click()`);
  await sleep(1200);
  check(await js(`window.__haloLab.status[3] === 1`), 'FREEZE engages in the engine');
  const shotData = await cmd('Page.captureScreenshot', { format: 'png' });
  writeFileSync(shot, Buffer.from(shotData.result.data, 'base64'));
  await js(`document.getElementById('freeze').click()`);
  await js(`document.getElementById('play').click()`);

  // render: the tail must continue after the source ends
  const r = await js(`(async () => {
      const before = window.__haloLastRender; document.getElementById('render').click();
      for (let t = 0; t < 600 && window.__haloLastRender === before; t++) await new Promise(r => setTimeout(r, 50));
      const out = window.__haloLastRender, a = out.getChannelData(0), b = out.getChannelData(1);
      const srcLen = Math.round(16 * 60 / 90 * out.sampleRate); let peak = 0, bad = 0, tail = 0;
      for (let i = 0; i < a.length; i++) { if (!Number.isFinite(a[i]) || !Number.isFinite(b[i])) bad++; peak = Math.max(peak, Math.abs(a[i]), Math.abs(b[i])); }
      for (let i = srcLen + 2000; i < Math.min(a.length, srcLen + 20000); i++) tail += a[i] * a[i];
      return { secs: a.length / out.sampleRate, peak, bad, tail };
    })()`);
  console.log('  render', JSON.stringify(r));
  check(r.bad === 0 && r.peak > 0.05 && r.peak <= 1.0, 'render is sane');
  check(r.tail > 1e-4, 'the rendered file keeps the reverb tail after the sound ends');

  // upload a WAV through LOAD AUDIO
  const sr = 44100, n = sr * 2, wav = Buffer.alloc(44 + n * 2);
  wav.write('RIFF', 0); wav.writeUInt32LE(36 + n * 2, 4); wav.write('WAVEfmt ', 8); wav.writeUInt32LE(16, 16); wav.writeUInt16LE(1, 20);
  wav.writeUInt16LE(1, 22); wav.writeUInt32LE(sr, 24); wav.writeUInt32LE(sr * 2, 28); wav.writeUInt16LE(2, 32); wav.writeUInt16LE(16, 34);
  wav.write('data', 36); wav.writeUInt32LE(n * 2, 40);
  for (let i = 0; i < n; i++) wav.writeInt16LE(i % 22050 < 2000 ? Math.round(12000 * Math.sin(i * 0.07)) : 0, 44 + i * 2);
  const wavPath = resolve(mkdtempSync(join(tmpdir(), 'halo-wav-')), 'my vocal.wav');
  writeFileSync(wavPath, wav);
  const doc = await cmd('DOM.getDocument', {});
  const q = await cmd('DOM.querySelector', { nodeId: doc.result.root.nodeId, selector: '#file' });
  await cmd('DOM.setFileInputFiles', { nodeId: q.result.nodeId, files: [wavPath] });
  let up = null;
  for (let t = 0; t < 50; t++) { up = await js(`({ dur: window.__haloLab.fileBuf ? window.__haloLab.fileBuf.duration : 0, playing: window.__haloLab.playing, status: document.getElementById('status').textContent })`); if (up.dur > 0 && up.playing) break; await sleep(100); }
  check(up.dur > 1.9 && up.playing && up.status.includes('my vocal.wav'), 'uploaded audio decodes and plays');
  check(errors.length === 0, 'no page errors' + (errors.length ? ': ' + errors.join(' | ') : ''));
} catch (err) {
  check(false, 'test crashed: ' + err.message);
} finally {
  ws.close(); proc.kill('SIGKILL');
}
console.log(failures ? `${failures} FAILURE(S)` : 'ALL PASSED');
process.exit(failures ? 1 : 0);
