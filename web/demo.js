// Epsilon Halo lab - demo material synthesised in the browser: sparse hits and notes with gaps,
// so you hear the reverb tail. Each loop is 4 bars at 90 BPM.
function rng(seed) { let s = seed >>> 0; return () => ((s = (s * 1664525 + 1013904223) >>> 0) / 4294967296) * 2 - 1; }
const N = (m) => 440 * Math.pow(2, (m - 69) / 12);

function snare(L, R, sr, at, r, g = 1) {
  let lp = 0;
  for (let i = 0; i < sr * 0.22 && at + i < L.length; i++) {
    const t = i / sr, n = r(); lp += 0.45 * (n - lp);
    const v = g * (0.5 * (n - lp) * Math.exp(-t * 22) + 0.35 * Math.sin(2 * Math.PI * 185 * t) * Math.exp(-t * 35));
    L[at + i] += v; R[at + i] += v;
  }
}
function kick(L, R, sr, at) {
  for (let i = 0; i < sr * 0.4 && at + i < L.length; i++) {
    const t = i / sr, ph = 2 * Math.PI * (50 * t + (90 / 30) * (1 - Math.exp(-t * 30)));
    const v = 0.8 * Math.sin(ph) * Math.exp(-t * 8); L[at + i] += v; R[at + i] += v;
  }
}
function pluck(L, R, sr, at, f, len, g, pan) {
  let ph = 0, lp = 0;
  for (let i = 0; i < len && at + i < L.length; i++) {
    const t = i / sr; ph += f / sr; ph -= Math.floor(ph);
    const sq = (ph < 0.5 ? 1 : -1) * 0.6 + Math.sin(2 * Math.PI * ph) * 0.4;
    lp += (0.05 + 0.4 * Math.exp(-t * 14)) * (sq - lp);
    const v = g * lp * Math.exp(-t * 6) * Math.min(1, (len - i) / 300);
    L[at + i] += v * (1 - pan); R[at + i] += v * (1 + pan);
  }
}
function voice(L, R, sr, at, f, len, g) {   // a vowel-ish formant tone, like a sung "ah"
  let ph = 0; const fm = [730, 1090, 2440], bw = [0.06, 0.05, 0.04]; const st = fm.map(() => [0, 0]);
  for (let i = 0; i < len && at + i < L.length; i++) {
    const t = i / sr; ph += f * (1 + 0.006 * Math.sin(2 * Math.PI * 5.2 * t)) / sr; ph -= Math.floor(ph);
    const src = 2 * ph - 1; let y = 0;
    fm.forEach((F, k) => { const w = 2 * Math.sin(Math.PI * F / sr), q = bw[k] * 8; const s = st[k];
      s[0] += w * s[1]; s[1] += w * (src - s[0] - q * s[1]); y += s[1] * (k === 0 ? 1 : 0.6); });
    const env = Math.min(1, t * 12) * Math.min(1, (len - i) / (sr * 0.06));
    L[at + i] += g * y * env; R[at + i] += g * y * env;
  }
}

export function makeDemo(ctx, kind, bpm = 90) {
  const sr = ctx.sampleRate, spb = 60 / bpm * sr, len = Math.round(spb * 16);
  const buf = ctx.createBuffer(2, len, sr), L = buf.getChannelData(0), R = buf.getChannelData(1), r = rng(3);
  if (kind === 'snare') {
    for (let b = 0; b < 4; b++) { kick(L, R, sr, Math.round(b * 4 * spb)); snare(L, R, sr, Math.round((b * 4 + 1) * spb), r); snare(L, R, sr, Math.round((b * 4 + 3) * spb), r); }
  } else if (kind === 'vocal') {
    const mel = [[0, 64, 1.5], [2, 67, 1], [3.5, 69, 0.5], [4, 67, 2.5], [8, 62, 1.5], [10, 64, 1], [11.5, 67, 0.5], [12, 64, 3]];
    mel.forEach(([beat, m, d]) => voice(L, R, sr, Math.round(beat * spb), N(m - 12), Math.round(d * spb * 0.9), 0.25));
  } else {
    const notes = [64, 67, 71, 74, 72, 67, 69, 64];
    notes.forEach((m, i) => pluck(L, R, sr, Math.round(i * 2 * spb), N(m), Math.round(spb * 0.5), 0.5, i % 2 ? 0.3 : -0.3));
    for (let b = 0; b < 4; b++) snare(L, R, sr, Math.round((b * 4 + 3) * spb), r, 0.6);
  }
  let pk = 0; for (let i = 0; i < len; i++) pk = Math.max(pk, Math.abs(L[i]), Math.abs(R[i]));
  for (let i = 0; i < len; i++) { L[i] *= 0.7 / pk; R[i] *= 0.7 / pk; }
  return buf;
}
