// What the front left speaker hears, made with oscillators. Nothing is sampled.
class Sound {
  constructor(rig) { this.rig = rig; this.ctx = null; this.beat = 0; this.next = 0; }
  start() {
    if (!this.ctx) {
      const c = this.ctx = new (window.AudioContext || window.webkitAudioContext)();
      this.master = c.createGain(); this.master.gain.value = 0;
      const limit = c.createDynamicsCompressor(); this.thin = c.createBiquadFilter(); this.thin.type = 'highpass'; this.thin.frequency.value = 10;
      this.master.connect(this.thin); this.thin.connect(limit); limit.connect(c.destination);
      this.bus = {};
      for (const n of ['JVC tape', 'Toshiba disc', 'Sony disc', 'camcorder mic', 'party mic', '60 Hz buzz', 'hum', 'howl']) { const g = c.createGain(); g.gain.value = 0; g.connect(this.master); this.bus[n] = g; }
      const osc = (type, f, bus, v) => { const o = c.createOscillator(), g = c.createGain(); o.type = type; o.frequency.value = f; g.gain.value = v; o.connect(g); g.connect(this.bus[bus]); o.start(); return o; };
      osc('sine', 60, 'hum', 0.5); osc('sine', 120, 'hum', 0.3); osc('triangle', 180, 'hum', 0.12);
      osc('sawtooth', 60, '60 Hz buzz', 0.25); this.howl = osc('sine', 1900, 'howl', 0.12);
      const len = c.sampleRate, nb = this.nb = c.createBuffer(1, len, len), d = nb.getChannelData(0); for (let i = 0; i < len; i++) d[i] = Math.random() * 2 - 1;
      const s = c.createBufferSource(), lp = c.createBiquadFilter(), g = c.createGain(); s.buffer = nb; s.loop = true; lp.type = 'bandpass'; lp.frequency.value = 500; g.gain.value = 0.15; s.connect(lp); lp.connect(g); g.connect(this.bus['camcorder mic']); s.start();
    }
    this.ctx.resume(); this.next = this.ctx.currentTime + 0.1;
  }
  note(bus, type, f, at, len, v) {
    const c = this.ctx, o = c.createOscillator(), g = c.createGain(); o.type = type; o.frequency.value = f;
    g.gain.setValueAtTime(v, at); g.gain.exponentialRampToValueAtTime(0.001, at + len); o.connect(g); g.connect(this.bus[bus]); o.start(at); o.stop(at + len);
  }
  hat(bus, at, len, v) { const c = this.ctx, s = c.createBufferSource(), h = c.createBiquadFilter(), g = c.createGain(); s.buffer = this.nb; h.type = 'highpass'; h.frequency.value = 6000; g.gain.setValueAtTime(v, at); g.gain.exponentialRampToValueAtTime(0.001, at + len); s.connect(h); h.connect(g); g.connect(this.bus[bus]); s.start(at); s.stop(at + len); }
  tick() {
    const rig = this.rig;
    if (!rig.sound) { if (this.ctx && this.master.gain.value > 0.001) this.master.gain.setTargetAtTime(0, this.ctx.currentTime, 0.05); return; }
    if (!this.ctx) return;
    const t = this.ctx.currentTime, lvl = {}, amp = rig.powered(rig.idx.avr);
    for (const [n, v] of rig.hear(rig.idx.rvxl)) lvl[n] = v / 100;
    if (amp && rig.faultOn('hum')) lvl.hum = 0.25;
    if (amp && rig.faultOn('howl')) { lvl.howl = 0.2 * rig.vol / 98; this.howl.frequency.setTargetAtTime(1900 + 300 * Math.sin(t * 3), t, 0.05); }
    for (const n in this.bus) this.bus[n].gain.setTargetAtTime(lvl[n] || 0, t, 0.04);
    this.master.gain.setTargetAtTime(0.9, t, 0.05);
    this.thin.frequency.setTargetAtTime(rig.faultOn('polarity') ? 320 : 10, t, 0.1); // backwards speaker: the bass cancels
    if (this.next < t) this.next = t + 0.05;
    while (this.next < t + 0.15) { // two tunes, always playing; the faders decide what you hear
      const b = this.beat++, at = this.next, hz = n => 55 * 2 ** (n / 12), root = [0, 0, -4, 3][(b >> 4) & 3];
      if (b % 4 === 0) this.note('JVC tape', 'sine', 60, at, 0.18, 0.9);
      if (b % 2 === 0) this.hat('JVC tape', at, 0.05, 0.18);
      this.note('JVC tape', 'sawtooth', hz(root + (b % 4 === 3 ? 12 : 0)), at, 0.14, 0.22);
      this.note('JVC tape', 'square', hz(root + 24 + [0, 7, 12, 15][b % 4]), at, 0.12, 0.07);
      if (b % 8 === 0) for (const k of [24, 31, 36, 40]) this.note('Toshiba disc', 'triangle', hz(root + k), at, 1, 0.13);
      if (b % 8 === 4) this.hat('Toshiba disc', at, 0.2, 0.25);
      if (b % 3 === 0) this.note('Sony disc', 'square', hz(24 + [0, 3, 5, 7, 10][b % 5]), at, 0.1, 0.14);
      this.next += 0.125;
    }
  }
}
