// Epsilon Halo lab - UI, audio graph and the measured Decay Landscape. DSP = the plugin's engine (halo.wasm).
import { makeDemo } from './demo.js?v=2b62cb7';

const $ = (id) => document.getElementById(id);
const BANDS = ['#ffb36b', '#eef4fc', '#6fe3ff'];
const KNOBS = [
  { id: 'decay', name: 'Decay', min: 0.2, max: 30, step: 0.01, value: 2.6, fmt: (v) => v.toFixed(v < 10 ? 2 : 1) + ' s', log: true, group: 'main', help: 'DECAY: how long the reverb rings (RT60). 0.5-1 s rooms and drums, 1.2-2.5 s vocals, 3 s+ halls and pads.' },
  { id: 'size', name: 'Size', min: 0, max: 100, step: 0.5, value: 70, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'main', help: 'SIZE: how big the space is. Small = close and tight, big = wide and far away.' },
  { id: 'predelay', name: 'Pre-delay', min: 0, max: 500, step: 1, value: 24, fmt: (v) => Math.round(v) + ' ms', group: 'main', help: 'PRE-DELAY: a gap before the reverb starts, so the dry sound stays clear. 10-30 ms drums, 30-80 ms vocals.' },
  { id: 'mix', name: 'Mix', min: 0, max: 100, step: 0.5, value: 30, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'main', help: 'MIX: how much reverb you hear. 100 % on a send track, 15-35 % directly on a track.' },
  { id: 'bass', name: 'Bass', min: 0.25, max: 2.5, step: 0.01, value: 1.25, fmt: (v) => v.toFixed(2) + ' ×', group: 'tone', help: 'BASS: how long the lows ring compared with DECAY. Below 1 = tight (808s), above 1 = warm and big.' },
  { id: 'treble', name: 'Treble', min: 0.1, max: 1.2, step: 0.01, value: 0.5, fmt: (v) => v.toFixed(2) + ' ×', group: 'tone', help: 'TREBLE: how long the highs ring compared with DECAY. Lower = darker and more natural.' },
  { id: 'lowcut', name: 'Low cut', min: 20, max: 1000, step: 1, value: 90, fmt: (v) => Math.round(v) + ' Hz', log: true, group: 'tone', help: 'LOW CUT: removes lows from the reverb only. 200-350 Hz keeps kicks and 808s clean.' },
  { id: 'highcut', name: 'High cut', min: 1000, max: 20000, step: 10, value: 11000, fmt: (v) => (v / 1000).toFixed(1) + ' kHz', log: true, group: 'tone', help: 'HIGH CUT: removes highs from the reverb only. Lower = darker, vintage, less harsh S sounds.' },
  { id: 'build', name: 'Build', min: 0, max: 100, step: 0.5, value: 0, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'motion', help: 'BUILD: the reverb swells in instead of starting at full level. Words stay clear, then the space blooms.' },
  { id: 'diffusion', name: 'Diffusion', min: 0, max: 100, step: 0.5, value: 80, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'motion', help: 'DIFFUSION: how fast the echoes blur into a wash. High = silky, low = grainy and echoey.' },
  { id: 'modulation', name: 'Movement', min: 0, max: 100, step: 0.5, value: 35, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'motion', help: 'MOVEMENT: slow motion inside the tail. Lush, no metallic ringing (WANDER in RANDOM).' },
  { id: 'modrate', name: 'Speed', min: 0.05, max: 5, step: 0.01, value: 0.8, fmt: (v) => v.toFixed(2) + ' Hz', log: true, group: 'motion', help: 'SPEED: speed of the movement (SPIN in RANDOM). Slow = subtle drift, fast = shimmer.' },
  { id: 'early', name: 'Early', min: 0, max: 100, step: 0.5, value: 50, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'stage', help: 'EARLY: the first bounces off the walls. They tell your ear how big the room is (not in PLATE).' },
  { id: 'width', name: 'Width', min: 0, max: 150, step: 0.5, value: 100, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'stage', help: 'WIDTH: stereo width of the reverb. 0 = mono, 100 = natural, 150 = extra wide.' },
  { id: 'duck', name: 'Duck', min: 0, max: 100, step: 0.5, value: 0, fmt: (v) => Math.round(v) + ' %', send: (v) => v / 100, group: 'stage', help: 'DUCK: the reverb steps back while you sing or rap and blooms in the gaps.' },
  { id: 'output', name: 'Output', min: -18, max: 6, step: 0.1, value: 0, fmt: (v) => v.toFixed(1) + ' dB', group: 'stage', help: 'OUTPUT: final level.' },
];
const HUE = { main: '#8fd8ff', tone: '#ffb36b', motion: '#b9a4ff', stage: '#8fd8ff' };
const MODE_SUB = ['Bright · dense', 'Big · smooth', 'Warm · close', 'Short · real', 'Huge · epic'];
const MODE_HELP = ['PLATE: the classic studio plate. Bright and dense, perfect on vocals and snares.', 'HALL: a big concert hall. Smooth, wide and long: the all-rounder.',
  'CHAMBER: an echo chamber. Warm, close and natural, great on keys and vocals.', 'ROOM: a real room. Short, with strong first bounces: puts drums in a space.',
  'CATHEDRAL: a huge stone space. Long and majestic, for pads and big moments.'];
const MODE_ICON = [
  '<rect x="4" y="12" width="20" height="13" rx="2"/><path d="M8 12 6 3M20 12l2-9M7 18.5q3.5-3.5 7 0t7 0"/>',
  '<path d="M1 26h26M2 26V13Q14 0 26 13v13M9 16v10M14 16v10M19 16v10"/>',
  '<rect x="3" y="4" width="22" height="21" rx="3"/><rect x="10" y="10.5" width="8" height="8" rx="1.5"/><path d="M4 5l6 5.5M24 5l-6 5.5M4 24l6-5.5M24 24l-6-5.5"/>',
  '<rect x="2" y="10" width="16" height="16"/><path d="M2 10l8-8h16l-8 8M26 2v16l-8 8"/>',
  '<path d="M4.5 27V13Q4.5 4 14 1q9.5 3 9.5 12v14M10 27v-8q4-4 8 0v8"/><circle cx="14" cy="9.5" r="2.3"/>'];
const VOICE_SUB = ['Clean · dense', 'Lush · swirling', "Dark · '76"];
const VOICE_HELP = ['MODERN: the modern flagship sound. Ultra-dense, natural and still.', 'RANDOM: the legendary 80s random hall. Lush, swimmy, never repeats.',
  'VINTAGE: the first digital reverb (1976). Dark, chorused, with gentle 12-bit grit.'];

const state = { params: {}, ctx: null, node: null, src: null, playing: false, wasm: null, fileBuf: null, mic: null, status: null,
                info: null, measure: null, measured: null, mode: 1, freeze: false, measureTimer: 0, phase: 0, view: 'halo', drag: null };

{ let d = 'M0 4'; for (let i = 1; i <= 48; i++) { const t = i / 48; d += ` L${(t * 110).toFixed(2)} ${(4 + Math.sin(t * Math.PI * 4) * 2.2 * (1 - t * 0.6)).toFixed(2)}`; } $('wave').setAttribute('d', d); }

async function loadWasm() {
  if (!state.wasm) { const r = await fetch(new URL('halo.wasm?v=2b62cb7', import.meta.url)); if (!r.ok) throw new Error('halo.wasm ' + r.status); state.wasm = await r.arrayBuffer(); }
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
    state.measured.rt.forEach((v, b) => { $('rt' + b).textContent = v > 0 ? v.toFixed(v < 10 ? 2 : 1) + ' s' : '--'; });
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
const rangeEls = {};
function arcPath(cx, cy, r, a0, a1) {
  const p = (a) => [cx + r * Math.cos(a), cy + r * Math.sin(a)], [x0, y0] = p(a0), [x1, y1] = p(a1);
  return `M${x0.toFixed(2)} ${y0.toFixed(2)} A${r} ${r} 0 ${a1 - a0 > Math.PI ? 1 : 0} 1 ${x1.toFixed(2)} ${y1.toFixed(2)}`;
}
function makeKnob(k, parent) {
  const hero = k.group === 'main', d = document.createElement('div'); d.className = 'knob' + (hero ? ' hero' : ''); d.dataset.help = k.help;
  const hue = HUE[k.group], A0 = Math.PI * 0.75, A1 = Math.PI * 2.25;
  let ticks = ''; for (let i = 0; i <= 10; i++) { const a = A0 + (A1 - A0) * i / 10; ticks += `<line x1="${50 + 44 * Math.cos(a)}" y1="${50 + 44 * Math.sin(a)}" x2="${50 + 47.5 * Math.cos(a)}" y2="${50 + 47.5 * Math.sin(a)}" stroke="#3a4a6a" stroke-width="1.6"/>`; }
  d.innerHTML = `<svg viewBox="0 0 100 100">${ticks}<path d="${arcPath(50, 50, 38, A0, A1)}" stroke="#223049" stroke-width="5" fill="none" stroke-linecap="round"/>
    <path class="val" stroke="${hue}" stroke-width="5" fill="none" stroke-linecap="round"/>
    <circle cx="50" cy="50" r="30" fill="url(#kb)" stroke="#2f3d5c" stroke-width="1.5"/><circle cx="50" cy="50" r="24" fill="none" stroke="#1a2438" stroke-width="1"/>
    <line class="ptr" x1="50" y1="50" x2="50" y2="26" stroke="${hue}" stroke-width="3.4" stroke-linecap="round"/><circle cx="50" cy="50" r="3" fill="#dbe7f7"/></svg>
    <div class="name">${k.name.toUpperCase()}</div><output></output><input type="range" min="0" max="1000" step="1">`;
  parent.appendChild(d);
  const el = d.querySelector('input'), out = d.querySelector('output'), svg = d.querySelector('svg'), val = d.querySelector('.val'), ptr = d.querySelector('.ptr');
  const toV = (x) => k.log ? k.min * Math.pow(k.max / k.min, x / 1000) : k.min + (k.max - k.min) * x / 1000;
  const toX = (v) => k.log ? 1000 * Math.log(v / k.min) / Math.log(k.max / k.min) : 1000 * (v - k.min) / (k.max - k.min);
  const draw = () => {
    const a = A0 + (A1 - A0) * Number(el.value) / 1000;
    val.setAttribute('d', Number(el.value) > 2 ? arcPath(50, 50, 38, A0, a) : '');
    ptr.setAttribute('x2', (50 + 24 * Math.cos(a)).toFixed(2)); ptr.setAttribute('y2', (50 + 24 * Math.sin(a)).toFixed(2));
  };
  const upd = () => {
    const v = toV(Number(el.value)); knobValue[k.id] = v; draw();
    if (!d.classList.contains('synced')) { out.textContent = k.fmt(v); send(k.id, k.send ? k.send(v) : v); }
  };
  el.oninput = upd; outputs[k.id] = out; knobEls[k.id] = d; rangeEls[k.id] = el;
  setters[k.id] = (v) => { el.value = String(Math.round(toX(v))); upd(); };
  let drag = null;
  svg.addEventListener('pointerdown', (e) => { if (d.classList.contains('synced')) return; drag = { y: e.clientY, x: e.clientX, v: Number(el.value) }; svg.setPointerCapture(e.pointerId); e.preventDefault(); });
  svg.addEventListener('pointermove', (e) => {
    if (!drag) return; const fine = e.shiftKey ? 0.25 : 1;
    el.value = String(Math.max(0, Math.min(1000, Math.round(drag.v + ((drag.y - e.clientY) + (e.clientX - drag.x) * 0.5) * 5 * fine)))); upd();
  });
  svg.addEventListener('pointerup', () => { drag = null; });
  svg.addEventListener('dblclick', () => setters[k.id](k.value));
  setters[k.id](k.value);
  return d;
}
document.body.insertAdjacentHTML('beforeend', '<svg width="0" height="0" style="position:absolute"><defs><radialGradient id="kb" cx="40%" cy="32%" r="75%"><stop offset="0" stop-color="#2c3a58"/><stop offset="1" stop-color="#0d1424"/></radialGradient></defs></svg>');
// the main four (DECAY first), with the sync menus under DECAY and PRE-DELAY
for (const id of ['decay', 'size', 'predelay', 'mix']) {
  const cell = document.createElement('div'); $('heroes').appendChild(cell);
  makeKnob(KNOBS.find((k) => k.id === id), cell);
  if (id === 'decay' || id === 'predelay') {
    const sel = document.createElement('select'); sel.id = id === 'decay' ? 'decaysync' : 'presync';
    sel.dataset.help = id === 'decay' ? 'DECAY SYNC: the reverb dies away exactly over a beat, a bar or more at your BPM. Free = use the knob.' : 'PRE-DELAY SYNC: lock the pre-delay to a note at your BPM. Free = use the knob.';
    cell.appendChild(sel);
  }
}
for (const gName of ['tone', 'motion', 'stage']) KNOBS.filter((k) => k.group === gName).forEach((k) => makeKnob(k, $('g-' + gName)));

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
  await ctx.audioWorklet.addModule(new URL('worklet.js?v=2b62cb7', import.meta.url));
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
// ---------------------------------------------------------------- the Halo (same drawing as the plugin)
const hv = $('halo'), hg = hv.getContext('2d');
const RGB = [[255, 179, 107], [238, 244, 252], [111, 227, 255]];
function drawHalo() {
  const W = hv.width, H = hv.height, P = state.params, live = state.status ? state.status[0] : 0;
  const bg = hg.createRadialGradient(W / 2, H * 0.45, 0, W / 2, H * 0.45, W * 0.62); bg.addColorStop(0, '#0e1a33'); bg.addColorStop(1, '#060910');
  hg.fillStyle = bg; hg.fillRect(0, 0, W, H);
  const energy = Math.min(1, Math.sqrt(Math.max(0, live)) * 1.6), glow = 0.55 + 0.45 * energy, frozen = state.freeze;
  const widthK = 0.78 + 0.22 * Math.min(1.5, P.width ?? 1) / 1.5 * 1.4;
  const outer = W * 0.47 * widthK * (0.55 + 0.45 * (P.size ?? 0.7)), pre = Math.min(1, (P.predelay ?? 24) / 300), inner = outer * (0.22 + 0.30 * pre);
  const tilt = 0.40, cx = W / 2, cy = H * 0.52, ph = state.phase;
  const core = inner * 1.9, cg = hg.createRadialGradient(cx, cy, 0, cx, cy, core * 1.6);
  cg.addColorStop(0, `rgba(143,216,255,${0.10 + 0.30 * energy})`); cg.addColorStop(1, 'rgba(143,216,255,0)');
  hg.save(); hg.translate(cx, cy); hg.scale(1, tilt * 1.8); hg.translate(-cx, -cy); hg.fillStyle = cg; hg.fillRect(cx - core * 1.6, cy - core * 1.6, core * 3.2, core * 3.2); hg.restore();
  const rt = state.measured ? state.measured.rt.map((v, i) => (v > 0 ? v : [2.4, 2, 1][i])) : [2.4, 2, 1];
  const shown = Math.max(0.4, Math.min(30, Math.max(...rt) * 1.05)), N = 13, v = P.voicing ?? 0;
  const modAmt = (P.modulation ?? 0.35) * (v === 0 ? 0.45 : v === 1 ? 1.35 : 1), diff = P.diffusion ?? 0.8, build = P.build ?? 0, buildT = 0.02 + 0.3 * build;
  hg.lineJoin = 'round';
  for (let k = N - 1; k >= 0; k--) {
    const u = k / (N - 1), t = u * shown; let sum = 0, top = 0; const lvl = [0, 1, 2].map((b) => { const l = Math.max(0, Math.min(1, 1 - t / Math.max(0.05, rt[b]))); sum += l; top = Math.max(top, l); return l; });
    if (top <= 0.002) continue;
    let col = [0, 1, 2].map((ch) => lvl.reduce((a, l, b) => a + RGB[b][ch] * l, 0) / sum);
    if (frozen) col = col.map((c, ch) => c * 0.45 + [223, 246, 255][ch] * 0.55);
    const swell = build > 0.01 ? Math.max(0.25, Math.min(1, t / buildT)) : 1;
    const alpha = Math.min(1, Math.pow(top, 1.1) * glow * swell * 1.25), rx = inner + (outer - inner) * u, ry = rx * tilt;
    hg.beginPath();
    for (let i = 0; i <= 120; i++) {
      const a = Math.PI * 2 * i / 120;
      let wob = Math.sin(3 * a + ph + k * 0.7) + 0.6 * Math.sin(5 * a - ph * 1.37 + k * 1.3);
      if (v === 1) wob += 0.8 * Math.sin(7 * a + ph * 2.11 + k * 2.9) * Math.sin(ph * 0.37 + k);
      const dd = 1 + modAmt * 0.035 * (0.25 + u) * wob, x = cx + Math.cos(a) * rx * dd, y = cy + Math.sin(a) * ry * dd;
      i ? hg.lineTo(x, y) : hg.moveTo(x, y);
    }
    hg.closePath();
    const c = `${col[0] | 0},${col[1] | 0},${col[2] | 0}`, lead = k === 0;
    const strokes = lead ? [[56, 0.05], [26, 0.12], [9, 0.28], [2.6, 1]] : [[12 + 10 * diff, 0.06], [4 + 4 * diff, 0.14 + 0.12 * diff], [1.2 + 0.8 * (1 - u), 0.95 - 0.4 * diff]];
    for (const [w, a] of strokes) { hg.strokeStyle = `rgba(${c},${alpha * a})`; hg.lineWidth = w; hg.stroke(); }
  }
  let seed = 77; const rnd = () => ((seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff);
  for (let i = 0; i < 48; i++) {
    const x = rnd() * W, speed = 0.015 + 0.04 * rnd(), y01 = (rnd() + ph * speed) % 1, y = H - y01 * H;
    const a = Math.max(0, (0.10 + 0.45 * energy) * Math.sin(Math.PI * y01)), r = 1.4 + 2.6 * rnd();
    hg.fillStyle = i % 5 === 0 ? `rgba(255,179,107,${a})` : `rgba(143,216,255,${a})`; hg.beginPath(); hg.arc(x, y, r, 0, 7); hg.fill();
  }
  if (state.mode !== 0 && (P.early ?? 0.5) > 0.02) {
    seed = 1234 + state.mode; const n = 10 + Math.floor(22 * P.early);
    for (let i = 0; i < n; i++) {
      const u = rnd() * 0.22, a = rnd() * Math.PI * 2, rx = inner + (outer - inner) * u, tw = 0.55 + 0.45 * Math.sin(ph * 2.3 + i * 1.7), r = 2.4 + 4.4 * rnd();
      hg.fillStyle = `rgba(238,244,252,${Math.min(1, P.early * tw * glow)})`; hg.beginPath(); hg.arc(cx + Math.cos(a) * rx, cy + Math.sin(a) * rx * tilt, r, 0, 7); hg.fill();
    }
  }
  hg.font = font(19); hg.textBaseline = 'middle';
  hg.textAlign = 'left'; hg.fillStyle = '#66748c'; hg.fillText(`${state.info?.modes[state.mode] ?? ''}  ·  ${state.info?.voicings[v] ?? ''}`, 30, 34);
  hg.textAlign = 'center';
  if (state.drag) { hg.fillStyle = '#eef4fc'; hg.font = font(28); hg.fillText(`SIZE ${Math.round((P.size ?? 0) * 100)} %   ·   DECAY ${(P.decay ?? 0).toFixed(2)} s`, W / 2, H - 40); }
  else { hg.fillStyle = '#66748c'; hg.fillText('DRAG   ↔ SIZE    ↕ DECAY', W / 2, H - 34); }
  if (frozen) { hg.textAlign = 'right'; hg.fillStyle = '#dff6ff'; hg.font = font(28); hg.fillText('FROZEN', W - 30, 38); }
}
let lastT = 0;
function tick(t) {
  const dt = lastT ? Math.min(0.1, (t - lastT) / 1000) : 0; lastT = t;
  const P = state.params;
  if (!state.freeze) state.phase += dt * Math.PI * 2 * (P.modrate ?? 0.8) * (0.25 + 0.75 * (P.modulation ?? 0.35)) * 0.5;
  state.view === 'halo' ? drawHalo() : drawLand();
  requestAnimationFrame(tick);
}
// drag the halo: left / right = SIZE, up / down = DECAY (Shift = fine), double-click = reset
hv.addEventListener('pointerdown', (e) => { state.drag = { x: e.clientX, y: e.clientY, s: Number(rangeEls.size.value), d: Number(rangeEls.decay.value) }; hv.setPointerCapture(e.pointerId); });
hv.addEventListener('pointermove', (e) => {
  if (!state.drag) return; const r = hv.getBoundingClientRect(), f = e.shiftKey ? 0.25 : 1;
  const set = (id, x) => { rangeEls[id].value = String(Math.max(0, Math.min(1000, Math.round(x)))); rangeEls[id].oninput(); };
  set('size', state.drag.s + (e.clientX - state.drag.x) / r.width * 1100 * f);
  if (!knobEls.decay.classList.contains('synced')) set('decay', state.drag.d - (e.clientY - state.drag.y) / r.height * 1100 * f);
});
hv.addEventListener('pointerup', () => { state.drag = null; });
hv.addEventListener('dblclick', () => { setters.size(70); if (!knobEls.decay.classList.contains('synced')) setters.decay(2.6); });
const setView = (v) => { state.view = v; $('halo').style.display = v === 'halo' ? 'block' : 'none'; $('land').style.display = v === 'halo' ? 'none' : 'block';
  $('tabHalo').classList.toggle('on', v === 'halo'); $('tabDecay').classList.toggle('on', v !== 'halo'); };
$('tabHalo').onclick = () => setView('halo'); $('tabDecay').onclick = () => setView('decay');
// help line: explains whatever the pointer is over
const DEFAULT_HELP = $('helpText').textContent;
document.addEventListener('pointerover', (e) => { const h = e.target.closest?.('[data-help]'); $('helpText').textContent = h ? h.dataset.help : DEFAULT_HELP; $('help').classList.toggle('on', !!h); });

// ---------------------------------------------------------------- start
loadMeasurer().then(() => {
  state.info.modes.forEach((name, i) => {
    const b = document.createElement('button'); b.className = 'cardbtn'; b.dataset.help = MODE_HELP[i];
    b.innerHTML = `<svg viewBox="0 0 28 28">${MODE_ICON[i]}</svg><div><span>${name}</span><small>${MODE_SUB[i]}</small></div>`;
    b.onclick = () => setMode(i); $('modes').appendChild(b);
  });
  state.info.voicings.forEach((name, i) => {
    const b = document.createElement('button'); b.className = 'cardbtn'; b.dataset.help = VOICE_HELP[i];
    b.innerHTML = `<div><span>${name}</span><small>${VOICE_SUB[i]}</small></div>`;
    b.onclick = () => setVoicing(i); $('voicings').appendChild(b);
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
