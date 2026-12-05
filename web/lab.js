// Epsilon Halo lab - UI, audio graph and the measured Decay Landscape. DSP = the plugin's engine (halo.wasm).
import { makeDemo } from './demo.js';

const $ = (id) => document.getElementById(id);
const BANDS = ['#ffb36b', '#eef4fc', '#6fe3ff'];
const KNOBS = [
  { id: 'decay', name: 'Decay', min: 0.2, max: 30, step: 0.01, value: 2.6, fmt: (v) => v.toFixed(v < 10 ? 2 : 1) + ' s', log: true, hero: true },
  { id: 'mix', name: 'Mix', min: 0, max: 100, step: 0.5, value: 30, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, hero: true },
  { id: 'predelay', name: 'Pre-delay', min: 0, max: 500, step: 1, value: 24, fmt: (v) => Math.round(v) + ' ms' },
  { id: 'size', name: 'Size', min: 0, max: 100, step: 0.5, value: 70, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100 },
  { id: 'diffusion', name: 'Diffusion', min: 0, max: 100, step: 0.5, value: 80, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100 },
  { id: 'modulation', name: 'Modulation', min: 0, max: 100, step: 0.5, value: 35, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100 },
  { id: 'bass', name: 'Bass decay', min: 0.25, max: 2.5, step: 0.01, value: 1.25, fmt: (v) => v.toFixed(2) + ' ×' },
  { id: 'treble', name: 'Treble decay', min: 0.1, max: 1.2, step: 0.01, value: 0.5, fmt: (v) => v.toFixed(2) + ' ×' },
  { id: 'early', name: 'Early', min: 0, max: 100, step: 0.5, value: 50, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100 },
  { id: 'width', name: 'Width', min: 0, max: 150, step: 0.5, value: 100, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100 },
  { id: 'lowcut', name: 'Low cut', min: 20, max: 1000, step: 1, value: 90, fmt: (v) => Math.round(v) + ' Hz', log: true },
  { id: 'highcut', name: 'High cut', min: 1000, max: 20000, step: 10, value: 11000, fmt: (v) => (v / 1000).toFixed(1) + ' kHz', log: true },
  { id: 'build', name: 'Build', min: 0, max: 100, step: 0.5, value: 0, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100 },
  { id: 'modrate', name: 'Mod rate', min: 0.05, max: 5, step: 0.01, value: 0.8, fmt: (v) => v.toFixed(2) + ' Hz', log: true },
  { id: 'duck', name: 'Duck', min: 0, max: 100, step: 0.5, value: 0, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100 },
  { id: 'output', name: 'Output', min: -18, max: 6, step: 0.1, value: 0, fmt: (v) => v.toFixed(1) + ' dB' },
];
const state = { params: {}, ctx: null, node: null, src: null, playing: false, wasm: null, fileBuf: null, mic: null, status: null,
                info: null, measure: null, measured: null, mode: 1, freeze: false, measureTimer: 0 };

{ let d = 'M0 4'; for (let i = 1; i <= 48; i++) { const t = i / 48; d += ` L${(t * 110).toFixed(2)} ${(4 + Math.sin(t * Math.PI * 4) * 2.2 * (1 - t * 0.6)).toFixed(2)}`; } $('wave').setAttribute('d', d); }

async function loadWasm() {
  if (!state.wasm) { const r = await fetch(new URL('halo.wasm', import.meta.url)); if (!r.ok) throw new Error('halo.wasm ' + r.status); state.wasm = await r.arrayBuffer(); }
  return state.wasm;
}
const wasi = { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0 };

// a second copy of the engine on the main thread, only for measuring the decay of the current settings
async function loadMeasurer() {
  const { instance } = await WebAssembly.instantiate(await loadWasm(), { wasi_snapshot_preview1: wasi });
  const ex = instance.exports; ex._initialize();
  const h = ex.halo_create(48000);
  const p = ex.halo_info_json(), mem = new Uint8Array(ex.memory.buffer); let e = p; while (mem[e]) e++;
  state.info = JSON.parse(new TextDecoder().decode(mem.slice(p, e)));
  const ids = { mode: 0, mix: 1, predelay: 2, decay: 3, size: 4, bass: 5, treble: 6, diffusion: 7, modulation: 8, early: 9, width: 10, lowcut: 11, highcut: 12, duck: 13, freeze: 14, output: 15, voicing: 16, modrate: 17, build: 18 };
  state.measure = () => {
    for (const [k, v] of Object.entries(state.params)) if (k in ids) ex.halo_set(h, ids[k], Number(v));
    const ptr = ex.halo_measure(h), f = new Float32Array(ex.memory.buffer, ptr, 4 + 3 * 240 + 64);
    state.measured = { seconds: f[0], rt: [f[1], f[2], f[3]], curves: [0, 1, 2].map((b) => Array.from(f.subarray(4 + b * 240, 4 + (b + 1) * 240))), early: Array.from(f.subarray(4 + 720, 4 + 784)) };
    state.measured.rt.forEach((v, b) => { $('rt' + b).textContent = v > 0 ? v.toFixed(v < 10 ? 2 : 1) : '--'; });
  };
}
function remeasure() { clearTimeout(state.measureTimer); state.measureTimer = setTimeout(() => state.measure && state.measure(), 120); }

function send(param, value) { state.params[param] = value; state.node?.port.postMessage({ param, value }); if (param !== 'mix' && param !== 'duck' && param !== 'output' && param !== 'freeze') remeasure(); }

// ---------------------------------------------------------------- controls
const setters = {}, outputs = {}, knobEls = {}, knobValue = {};
// tempo sync (same tables as the plugin; beats = quarter notes)
const PRE_SYNC = [['Free', 0], ['1/64', 1 / 16], ['1/32', 1 / 8], ['1/16 T', 1 / 6], ['1/16', 1 / 4], ['1/16 D', 3 / 8], ['1/8 T', 1 / 3], ['1/8', 1 / 2],
                  ['1/8 D', 3 / 4], ['1/4 T', 2 / 3], ['1/4', 1], ['1/4 D', 1.5], ['1/2', 2]];
const DECAY_SYNC = [['Free', 0], ['1/4', 1], ['1/2', 2], ['1 bar', 4], ['2 bars', 8], ['4 bars', 16], ['8 bars', 32]];
function makeKnob(k, parent) {
  const d = document.createElement('div'); d.className = 'knob' + (k.hero ? ' hero' : '');
  d.innerHTML = `<label>${k.name.toUpperCase()}<output></output></label><input type="range" min="0" max="1000" step="1">`;
  parent.appendChild(d);
  const el = d.querySelector('input'), out = d.querySelector('output');
  const toV = (x) => k.log ? k.min * Math.pow(k.max / k.min, x / 1000) : k.min + (k.max - k.min) * x / 1000;
  const toX = (v) => k.log ? 1000 * Math.log(v / k.min) / Math.log(k.max / k.min) : 1000 * (v - k.min) / (k.max - k.min);
  const upd = () => {
    const v = toV(Number(el.value)); knobValue[k.id] = v;
    if (!d.classList.contains('synced')) { out.textContent = k.fmt(v); send(k.id, k.send ? k.send(v) : v); }
  };
  el.oninput = upd; outputs[k.id] = out; knobEls[k.id] = d;
  setters[k.id] = (v) => { el.value = String(Math.round(toX(v))); upd(); };
  setters[k.id](k.value);
}
KNOBS.filter((k) => k.hero).forEach((k) => makeKnob(k, $('heroes')));
KNOBS.filter((k) => !k.hero).forEach((k) => makeKnob(k, $('knobs')));

function applySync() {
  const bpm = Math.max(40, Math.min(240, Number($('bpm').value) || 90)), beat = 60 / bpm;
  [['predelay', PRE_SYNC[Number($('presync').value)], (b) => b * beat * 1000, (v) => Math.round(v) + ' ms'],
   ['decay', DECAY_SYNC[Number($('decaysync').value)], (b) => b * beat, (v) => v.toFixed(2) + ' s']].forEach(([id, [name, beats], conv, fmt]) => {
    const el = knobEls[id];
    if (beats > 0) { el.classList.add('synced'); const v = conv(beats); outputs[id].textContent = `${name} = ${fmt(v)}`; send(id, v); }
    else if (el.classList.contains('synced')) { el.classList.remove('synced'); setters[id](knobValue[id]); }
  });
}
PRE_SYNC.forEach(([n], i) => { const o = document.createElement('option'); o.value = String(i); o.textContent = n; $('presync').appendChild(o); });
DECAY_SYNC.forEach(([n], i) => { const o = document.createElement('option'); o.value = String(i); o.textContent = n; $('decaysync').appendChild(o); });
['presync', 'decaysync', 'bpm'].forEach((id) => { $(id).onchange = applySync; });
function setVoicing(v) { send('voicing', v); [...$('voicings').children].forEach((b, i) => b.classList.toggle('on', i === v)); }

function setMode(m) {
  state.mode = m; send('mode', m);
  [...$('modes').children].forEach((b, i) => b.classList.toggle('on', i === m));
}
$('freeze').onclick = () => { state.freeze = !state.freeze; $('freeze').classList.toggle('on', state.freeze); send('freeze', state.freeze); };
function applyPreset(i) {
  const p = state.info.presets[i];
  $('preset').value = String(i); $('blurb').textContent = p.blurb;
  setMode(p.mode);
  setters.mix(p.mix * 100); setters.predelay(p.predelay); setters.decay(p.decay); setters.size(p.size * 100);
  setters.bass(p.bass); setters.treble(p.treble); setters.diffusion(p.diffusion * 100); setters.modulation(p.modulation * 100);
  setters.early(p.early * 100); setters.width(p.width * 100); setters.lowcut(p.lowcut); setters.highcut(p.highcut); setters.duck(p.duck * 100);
  setVoicing(p.voicing); setters.modrate(p.modrate); setters.build(p.build * 100);
  $('presync').value = String(p.presync); $('decaysync').value = '0'; applySync();
  if (state.freeze) $('freeze').click();
}

// ---------------------------------------------------------------- audio
async function makeNode(ctx) {
  await ctx.audioWorklet.addModule(new URL('worklet.js', import.meta.url));
  return new AudioWorkletNode(ctx, 'epsilon-halo', { numberOfInputs: 1, numberOfOutputs: 1, outputChannelCount: [2],
    processorOptions: { wasm: (await loadWasm()).slice(0), params: { ...state.params } } });
}
async function ensureAudio() {
  if (state.ctx) { if (state.ctx.state !== 'running') await state.ctx.resume(); return; }
  state.ctx = new AudioContext({ latencyHint: 'interactive' });
  state.node = await makeNode(state.ctx);
  state.node.connect(state.ctx.destination);
  state.node.port.onmessage = (e) => { state.status = e.data.s; };
  window.__haloLab = state;
  setStatus(`Engine running at ${state.ctx.sampleRate} Hz · zero latency`);
}
function setStatus(t) { $('status').textContent = t; }
function sourceBuffer(ctx) {
  const k = $('source').value;
  return k === 'file' && state.fileBuf ? state.fileBuf : makeDemo(ctx, k === 'file' || k === 'mic' ? 'vocal' : k);
}
async function play() {
  await ensureAudio();
  if ($('source').value === 'mic') {
    try { state.mic = state.mic || await navigator.mediaDevices.getUserMedia({ audio: { echoCancellation: false, noiseSuppression: false, autoGainControl: false } }); }
    catch (err) { setStatus('Microphone not available: ' + err.message); return; }
    state.src = state.ctx.createMediaStreamSource(state.mic); state.src.connect(state.node);
    setStatus('Live input · use headphones to avoid feedback');
  } else {
    const s = state.ctx.createBufferSource(); s.buffer = sourceBuffer(state.ctx); s.loop = true; s.connect(state.node); s.start(); state.src = s;
  }
  state.playing = true; $('play').textContent = 'STOP';
}
function stop() {
  if (state.src) { try { state.src.stop?.(); } catch (_) {} state.src.disconnect(); state.src = null; }
  state.playing = false; $('play').textContent = 'PLAY';
}
async function loadFile(file) {
  setStatus(`Loading ${file.name}…`);
  await ensureAudio();
  try {
    const bytes = await file.arrayBuffer();
    state.fileBuf = await new Promise((ok, fail) => { const p = state.ctx.decodeAudioData(bytes, ok, fail); if (p && p.then) p.then(ok, fail); });
    $('source').value = 'file';
    setStatus(`${file.name} · ${state.fileBuf.duration.toFixed(1)} s`);
    if (state.playing) stop();
    play();
  } catch (err) { setStatus(`Could not read ${file.name}. Try WAV or MP3.`); }
}
async function render() {
  await ensureAudio();
  const src = sourceBuffer(state.ctx), sr = state.ctx.sampleRate;
  const secs = Math.min(60, src.duration + Math.min(12, state.params.decay * 1.3 + 0.5));
  const off = new OfflineAudioContext(2, Math.ceil(secs * sr), sr);
  const node = await makeNode(off);
  const s = off.createBufferSource(); s.buffer = src; s.connect(node); node.connect(off.destination); s.start(0);
  setStatus('Rendering…');
  const out = await off.startRendering();
  const url = URL.createObjectURL(new Blob([wav(out)], { type: 'audio/wav' }));
  const a = document.createElement('a'); a.href = url; a.download = `Epsilon Halo ${$('preset').selectedOptions[0]?.text || ''}.wav`; a.click();
  setStatus(`Rendered ${secs.toFixed(1)} s to WAV (with the full tail)`);
  window.__haloLastRender = out;
}
function wav(buf) {
  const n = buf.length, ch = buf.numberOfChannels, b = new ArrayBuffer(44 + n * ch * 2), v = new DataView(b);
  const w = (o, s) => [...s].forEach((c, i) => v.setUint8(o + i, c.charCodeAt(0)));
  w(0, 'RIFF'); v.setUint32(4, 36 + n * ch * 2, true); w(8, 'WAVEfmt '); v.setUint32(16, 16, true); v.setUint16(20, 1, true);
  v.setUint16(22, ch, true); v.setUint32(24, buf.sampleRate, true); v.setUint32(28, buf.sampleRate * ch * 2, true);
  v.setUint16(32, ch * 2, true); v.setUint16(34, 16, true); w(36, 'data'); v.setUint32(40, n * ch * 2, true);
  const d = [...Array(ch).keys()].map((c) => buf.getChannelData(c)); let o = 44;
  for (let i = 0; i < n; i++) for (let c = 0; c < ch; c++) { v.setInt16(o, Math.max(-1, Math.min(1, d[c][i])) * 32767, true); o += 2; }
  return b;
}
$('play').onclick = () => (state.playing ? stop() : play());
$('bypass').onclick = () => { $('bypass').classList.toggle('on'); state.node?.port.postMessage({ bypass: $('bypass').classList.contains('on') }); };
$('render').onclick = render;
$('loadBtn').addEventListener('click', () => { ensureAudio().catch(() => {}); });
$('file').onchange = (e) => { const f = e.target.files && e.target.files[0]; if (f) loadFile(f); e.target.value = ''; };
$('source').onchange = () => { if ($('source').value === 'file' && !state.fileBuf) { setStatus('Tap LOAD AUDIO to pick your file.'); return; } if (state.playing) { stop(); play(); } };
document.addEventListener('dragover', (e) => e.preventDefault());
document.addEventListener('drop', (e) => { e.preventDefault(); const f = e.dataTransfer.files[0]; if (f) loadFile(f); });

// ---------------------------------------------------------------- the Decay Landscape
const cv = $('land'), g = cv.getContext('2d');
const font = (px) => `700 ${px}px "Epsilon Dial", system-ui`;
function drawLand() {
  const W = cv.width, H = cv.height, P = { x: 90, y: 40, w: W - 130, h: H - 100 };
  const bg = g.createLinearGradient(0, 0, 0, H); bg.addColorStop(0, '#0d1526'); bg.addColorStop(1, '#070b13');
  g.fillStyle = bg; g.fillRect(0, 0, W, H);
  const m = state.measured, secs = m ? m.seconds : 3;
  g.font = font(19); g.textAlign = 'right'; g.textBaseline = 'middle';
  for (let db = 0; db >= -60; db -= 10) {
    const y = P.y + P.h * -db / 60; g.strokeStyle = db === -60 ? '#2a3754' : 'rgba(42,55,84,.5)'; g.lineWidth = 2;
    g.beginPath(); g.moveTo(P.x, y); g.lineTo(P.x + P.w, y); g.stroke(); g.fillStyle = '#66748c'; g.fillText(db + ' dB', P.x - 12, y);
  }
  const step = secs > 8 ? 2 : secs > 3 ? 1 : secs > 1.2 ? 0.5 : 0.2;
  g.textAlign = 'center';
  for (let t = 0; t <= secs + 1e-3; t += step) {
    const x = P.x + P.w * t / secs; g.strokeStyle = 'rgba(42,55,84,.35)'; g.beginPath(); g.moveTo(x, P.y); g.lineTo(x, P.y + P.h); g.stroke();
    g.fillStyle = '#66748c'; g.fillText((step < 1 ? t.toFixed(1) : t.toFixed(0)) + ' s', x, P.y + P.h + 24);
  }
  const live = state.status ? state.status[0] : 0;
  if (live > 0.0005) {
    const a = Math.min(0.55, Math.sqrt(live) * 1.2), gr = g.createRadialGradient(P.x, P.y + P.h * 0.25, 0, P.x, P.y + P.h * 0.25, P.w * 0.6);
    gr.addColorStop(0, `rgba(143,216,255,${a})`); gr.addColorStop(1, 'rgba(143,216,255,0)'); g.fillStyle = gr; g.fillRect(P.x, P.y, P.w, P.h);
  }
  if (!m) { g.fillStyle = '#66748c'; g.font = font(24); g.fillText('MEASURING…', P.x + P.w / 2, P.y + P.h / 2); return; }
  const mx = Math.max(...m.early, 1e-6), erW = P.w * Math.min(1, 0.16 / secs);
  g.fillStyle = 'rgba(143,216,255,.55)';
  m.early.forEach((e, k) => { const h = P.h * 0.22 * Math.pow(e / mx, 0.6); if (h > 1) g.fillRect(P.x + erW * k / 64, P.y, Math.max(2, erW / 64 * 0.6), h); });
  for (const b of [0, 2, 1]) {
    const pts = [];
    for (let k = 0; k < 240; k++) { const v = m.curves[b][k]; pts.push([P.x + P.w * k / 239, P.y + P.h * Math.min(1, Math.max(0, -v / 60))]); if (v <= -60) break; }
    const c = BANDS[b];
    const fill = g.createLinearGradient(0, P.y, 0, P.y + P.h); fill.addColorStop(0, c + (b === 1 ? '29' : '1a')); fill.addColorStop(1, c + '00');
    g.beginPath(); g.moveTo(pts[0][0], P.y + P.h); pts.forEach(([x, y]) => g.lineTo(x, y)); g.lineTo(pts[pts.length - 1][0], P.y + P.h); g.closePath(); g.fillStyle = fill; g.fill();
    g.beginPath(); pts.forEach(([x, y], i) => (i ? g.lineTo(x, y) : g.moveTo(x, y)));
    g.lineCap = 'round'; g.lineJoin = 'round';
    g.strokeStyle = c + '38'; g.lineWidth = 14; g.stroke();
    g.strokeStyle = c; g.lineWidth = b === 1 ? 5 : 4; g.stroke();
  }
  g.textAlign = 'left'; g.font = font(19);
  ['BASS', 'MIDS', 'TREBLE'].forEach((n, b) => { const x = P.x + P.w - 470 + b * 160; g.fillStyle = BANDS[b]; g.beginPath(); g.arc(x, P.y + 18, 7, 0, 7); g.fill(); g.fillText(n, x + 16, P.y + 19); });
  if (state.freeze) { g.textAlign = 'right'; g.fillStyle = '#8fd8ff'; g.font = font(28); g.fillText('FROZEN', P.x + P.w - 10, P.y + P.h - 20); }
}
function tick() { drawLand(); requestAnimationFrame(tick); }

// ---------------------------------------------------------------- start
loadMeasurer().then(() => {
  state.info.modes.forEach((name, i) => {
    const b = document.createElement('button'); b.className = 'toggle'; b.textContent = name; b.onclick = () => setMode(i); $('modes').appendChild(b);
  });
  const vt = ['MODERN: ultra-dense, natural, true stereo (the modern flagship sound)', 'RANDOM: spin & wander random modulation, lush (the 80s random hall)', 'VINTAGE: dark, chorused, 12-bit grit (the first digital reverbs)'];
  state.info.voicings.forEach((name, i) => {
    const b = document.createElement('button'); b.className = 'toggle'; b.textContent = name; b.title = vt[i]; b.onclick = () => setVoicing(i); $('voicings').appendChild(b);
  });
  state.info.presets.forEach((p, i) => { const o = document.createElement('option'); o.value = String(i); o.textContent = p.name; $('preset').appendChild(o); });
  $('preset').onchange = () => applyPreset(Number($('preset').value));
  $('prev').onclick = () => applyPreset((Number($('preset').value) + state.info.presets.length - 1) % state.info.presets.length);
  $('next').onclick = () => applyPreset((Number($('preset').value) + 1) % state.info.presets.length);
  applyPreset(0);
  state.measure();
  window.__haloInfo = state.info; window.__haloState = state;
  requestAnimationFrame(tick);
}).catch((err) => setStatus('Could not load the engine: ' + err.message));
