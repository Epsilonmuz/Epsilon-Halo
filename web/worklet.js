// Epsilon Halo lab - AudioWorklet running the plugin's own C++ reverb engine (halo.wasm).
const PARAM = { mode: 0, mix: 1, predelay: 2, decay: 3, size: 4, bass: 5, treble: 6, diffusion: 7, modulation: 8,
                early: 9, width: 10, lowcut: 11, highcut: 12, duck: 13, freeze: 14, output: 15,
                voicing: 16, modrate: 17, build: 18 };

class EpsilonHaloProcessor extends AudioWorkletProcessor {
  constructor(options) {
    super();
    const o = options.processorOptions || {};
    const wasi = { fd_close: () => 0, fd_seek: () => 0, fd_write: () => 0 };
    this.ex = new WebAssembly.Instance(new WebAssembly.Module(o.wasm), { wasi_snapshot_preview1: wasi }).exports;
    this.ex._initialize();
    this.h = this.ex.halo_create(sampleRate);
    this.pL = this.ex.halo_left(this.h); this.pR = this.ex.halo_right(this.h);
    this.views();
    this.bypass = false; this.every = Math.round(sampleRate / 30); this.since = 0;
    for (const [k, v] of Object.entries(o.params || {})) this.set(k, v);
    this.port.onmessage = (e) => {
      const m = e.data;
      if (m.param) this.set(m.param, m.value);
      if (m.bypass !== undefined) this.bypass = m.bypass;
      if (m.reset) this.ex.halo_reset(this.h);
    };
  }
  views() {
    this.buf = this.ex.memory.buffer;
    this.L = new Float32Array(this.buf, this.pL, 4096); this.R = new Float32Array(this.buf, this.pR, 4096);
  }
  set(k, v) { if (k in PARAM) this.ex.halo_set(this.h, PARAM[k], Number(v)); }
  process(inputs, outputs) {
    if (this.ex.memory.buffer !== this.buf) this.views();
    const out = outputs[0], n = out[0].length, inp = inputs[0] || [];
    const i0 = inp[0], i1 = inp[1] || inp[0];
    for (let i = 0; i < n; i++) { this.L[i] = i0 ? i0[i] : 0; this.R[i] = i1 ? i1[i] : 0; }
    this.ex.halo_process(this.h, n);
    const oL = out[0], oR = out[1] || out[0];
    if (this.bypass) for (let i = 0; i < n; i++) { oL[i] = i0 ? i0[i] : 0; oR[i] = i1 ? i1[i] : 0; }
    else { oL.set(this.L.subarray(0, n)); oR.set(this.R.subarray(0, n)); }
    this.since += n;
    if (this.since >= this.every) {
      this.since = 0;
      const p = this.ex.halo_status(this.h);
      this.port.postMessage({ s: Array.from(new Float32Array(this.ex.memory.buffer, p, 4)) });
    }
    return true;
  }
}
registerProcessor('epsilon-halo', EpsilonHaloProcessor);
