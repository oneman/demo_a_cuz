// Cameras and screens as small framebuffers. A camera pointed at a screen reads
// that screen's last frame, so feedback is not faked: it is just the loop.
const VW = 128, VH = 96, VN = VW * VH * 3;

class Video {
  constructor(rig) {
    this.rig = rig; this.t = 0; this.noise = 7;
    this.cam = {}; this.scr = {}; this.agc = {};
    for (const g of rig.gear) {
      if (g.cat === 'cam') { this.cam[g.id] = new Float32Array(VN); this.agc[g.id] = 1; }
      if (g.cat === 'tv') this.scr[g.id] = new Float32Array(VN);
    }
    this.deck = { vcr: new Float32Array(VN), tosh: new Float32Array(VN), hcd: new Float32Array(VN) };
  }
  rand() { this.noise = (Math.imul(this.noise, 1664525) + 1013904223) >>> 0; return this.noise / 4294967296; }

  step(dt) {
    this.t += dt;
    const rig = this.rig;
    this.tape(this.deck.vcr); this.disc(this.deck.tosh, rig.play.tosh, 0); this.disc(this.deck.hcd, rig.play.hcd, 1);
    for (const id in this.cam) if (rig.powered(rig.idx[id])) this.shoot(id);
    for (const id in this.scr) this.show(id);
  }

  // One camera frame.
  shoot(id) {
    const rig = this.rig, c = rig.cam[id], out = this.cam[id], color = rig.gear[rig.idx[id]].color, t = this.t;
    if (c.aim === 'party') this.party(out, id);
    else {
      const src = this.scr[c.aim], a = c.rot * Math.PI / 180, ca = Math.cos(a) / c.zoom, sa = Math.sin(a) / c.zoom;
      const gain = c.gain * this.agc[id] * (rig.quad > 0 ? 4 : 1);
      // One lamp reflects off the glass and seeds the loop; one hand waves in front of it.
      const lx = 0.33 * Math.sin(t * 0.53), ly = 0.28 * Math.cos(t * 0.71), mx = 0.2 * Math.cos(t * 0.37), my = 0.2 * Math.sin(t * 0.91), hr = 0.5 + 0.5 * Math.sin(t * 0.9), hb = 0.5 + 0.5 * Math.cos(t * 0.6);
      let i = 0, sum = 0;
      for (let y = 0; y < VH; y++) {
        const v = (y + 0.5) / VH - 0.5;
        for (let x = 0; x < VW; x++, i += 3) {
          const u = ((x + 0.5) / VW - 0.5) * 1.333;
          const su = (u * ca - v * sa) / 1.333, sv = u * sa + v * ca, au = Math.abs(su), av = Math.abs(sv);
          let r, g, b;
          if (au < 0.5 && av < 0.5) {
            const fx = (su + 0.5) * VW - 0.5, fy = (sv + 0.5) * VH - 0.5;
            const x0 = Math.max(0, Math.floor(fx)), y0 = Math.max(0, Math.floor(fy)), x1 = Math.min(VW - 1, x0 + 1), y1 = Math.min(VH - 1, y0 + 1);
            const wx = Math.max(0, fx - x0), wy = Math.max(0, fy - y0), p = (y0 * VW + x0) * 3, q = (y0 * VW + x1) * 3, m = (y1 * VW + x0) * 3, n = (y1 * VW + x1) * 3;
            const w0 = (1 - wx) * (1 - wy), w1 = wx * (1 - wy), w2 = (1 - wx) * wy, w3 = wx * wy;
            r = src[p] * w0 + src[q] * w1 + src[m] * w2 + src[n] * w3;
            g = src[p + 1] * w0 + src[q + 1] * w1 + src[m + 1] * w2 + src[n + 1] * w3;
            b = src[p + 2] * w0 + src[q + 2] * w1 + src[m + 2] * w2 + src[n + 2] * w3;
            const d = (su - lx) * (su - lx) + (sv - ly) * (sv - ly), glow = d < 0.012 ? (0.012 - d) * 45 : 0;
            const e = (su - mx) * (su - mx) + (sv - my) * (sv - my), dark = e < 0.02 ? 1 - (0.02 - e) * 30 : 1;
            r = knee((r - 0.014) * gain) * dark + glow * (0.1 + hr * 1.2); g = knee((g - 0.014) * gain) * dark + glow * (1.1 - hr * 0.8); b = knee((b - 0.014) * gain) * dark + glow * (0.1 + hb * 1.2);
          } else if (au < 0.56 && av < 0.57) { r = g = b = 0.05; } else { const w = 0.10 + 0.06 * (0.5 - v); r = w * 1.2; g = w; b = w * 0.8; }
          out[i] = r; out[i + 1] = g; out[i + 2] = b; sum += r + g + b;
        }
      }
      // Automatic gain, like the real ones: hold the average picture level.
      const mean = sum / VN; this.agc[id] = Math.max(0.6, Math.min(1.5, this.agc[id] * (1 + (0.36 - mean) * 0.06)));
    }
    // The tube: hue, saturation or B/W, noise.
    const h = c.hue * Math.PI / 180, ch = Math.cos(h), sh = Math.sin(h), n = 0.025;
    for (let i = 0; i < VN; i += 3) {
      const r = out[i], g = out[i + 1], b = out[i + 2], y = 0.3 * r + 0.59 * g + 0.11 * b, z = (this.rand() - 0.5) * n;
      if (!color) { const k = clamp1(y * 1.06 - 0.02 + z); out[i] = out[i + 1] = out[i + 2] = k; continue; }
      const cr = (r - y) * 1.3, cb = (b - y) * 1.3, R = cr * ch - cb * sh, B = cr * sh + cb * ch;
      out[i] = clamp1(y + R + z); out[i + 1] = clamp1(y - 0.51 * R - 0.19 * B + z); out[i + 2] = clamp1(y + B + z);
    }
    if (id === 'pelco' && rig.faultOn('sync')) this.roll(out, Math.floor(t * 40) % VH);
  }
  roll(buf, k) {
    const copy = Float32Array.from(buf), row = VW * 3;
    for (let y = 0; y < VH; y++) buf.set(copy.subarray(((y + k) % VH) * row, ((y + k) % VH) * row + row), y * row);
    buf.fill(0, 0, 0); const at = ((VH - k) % VH) * row; buf.fill(0.02, at, Math.min(VN, at + row * 5));
  }

  // One screen frame.
  show(id) {
    const rig = this.rig, s = rig.screen(rig.idx[id]), out = this.scr[id], t = this.t;
    if (s.off) { for (let i = 0; i < VN; i++) out[i] *= 0.6; return; }
    const src = s.src < 0 ? null : this.cam[rig.gear[s.src].id] || this.deck[rig.gear[s.src].id];
    const dim = id === 'trin' && rig.faultOn('term'), hum = rig.faultOn('hum'), mag = id === 'trin' && rig.faultOn('magnet'), burn = id === 'plas' && rig.faultOn('burn');
    let i = 0;
    for (let y = 0; y < VH; y++) {
      const bar = hum && ((y / VH + t * 0.13) % 1) < 0.3 ? 0.45 : 1;
      const tear = s.bad ? Math.floor(20 * Math.sin(y * 0.4 + t * 9) + y * 3 + t * 300) : 0;
      for (let x = 0; x < VW; x++, i += 3) {
        let r, g, b;
        if (!src) { r = 0.02; g = 0.04; b = 0.42; } else {
          const p = s.bad ? (((y + Math.floor(t * 70)) % VH) * VW + ((x + tear) % VW + VW) % VW) * 3 : i;
          r = src[p]; g = src[p + 1]; b = src[p + 2];
          if (s.bad) { const z = this.rand() * 0.5; r = r * 0.6 + z; b = b * 0.6 + z; g = g * 0.4; }
        }
        if (dim) { const e = x > 6 ? src ? src[i - 18] : 0 : 0; r = r * 0.42 + e * 0.12; g *= 0.42; b *= 0.42; }
        if (mag) { const d = Math.hypot(x - 12, y - 70) / 60; if (d < 1) { const k = 1 - d; g *= 1 - k; r += 0.3 * k; b += 0.35 * k; } }
        if (burn && ((y > 60 && y < 66) || (y > 72 && y < 78)) && x > 30 && x < 98) { r += 0.14; g += 0.14; b += 0.14; }
        out[i] = out[i] * 0.22 + clamp1(r * bar) * 0.78; out[i + 1] = out[i + 1] * 0.22 + clamp1(g * bar) * 0.78; out[i + 2] = out[i + 2] * 0.22 + clamp1(b * bar) * 0.78;
      }
    }
  }

  // ---- program material -----------------------------------------------------
  tape(out) { // color bars and a ball, with a tracking error rolling through
    const t = this.t, bx = 0.5 + 0.36 * Math.sin(t * 1.1), by = 0.72 - 0.5 * Math.abs(Math.sin(t * 2.3)), play = this.rig.play.vcr;
    let i = 0;
    for (let y = 0; y < VH; y++) {
      const v = y / VH, track = Math.abs(((v + t * 0.09) % 1) - 0.5) < 0.025, off = track ? Math.floor(this.rand() * 24) : 0;
      for (let x = 0; x < VW; x++, i += 3) {
        const k = 7 - Math.floor(((x + off) % VW) / VW * 7), lvl = v < 0.8 ? 0.72 : 0.2;
        let r = k & 2 ? lvl : 0.04, g = k & 4 ? lvl : 0.04, b = k & 1 ? lvl : 0.04;
        const d = Math.hypot((x / VW - bx) * 1.333, v - by);
        if (d < 0.11) { const h = 1 - d * 5; r = 1 * h + 0.2; g = 0.45 * h; b = 0.1; }
        if (track) { const z = this.rand(); r = r * 0.4 + z * 0.6; g = g * 0.4 + z * 0.6; b = b * 0.4 + z * 0.6; }
        if (!play) { r = g = b = 0; }
        out[i] = r; out[i + 1] = g; out[i + 2] = b;
      }
    }
  }
  disc(out, playing, which) {
    const t = this.t; let i = 0;
    const tri = (x, n) => { const m = ((x % (2 * n)) + 2 * n) % (2 * n); return m < n ? m : 2 * n - m; };
    const lx = 0.14 + tri(t * 0.11, 0.72), ly = 0.12 + tri(t * 0.083, 0.76), hue = Math.floor(t * 0.153) + which;
    const ca = Math.cos(t * 0.4), sa = Math.sin(t * 0.4), zz = 5 + 3 * Math.sin(t * 0.7);
    for (let y = 0; y < VH; y++) for (let x = 0; x < VW; x++, i += 3) {
      const u = x / VW, v = y / VH; let r = 0, g = 0, b = 0;
      if (!playing) { // the bouncing logo everybody waits for
        const e = ((u - lx) / 0.12) ** 2 + ((v - ly) / 0.08) ** 2;
        if (e < 1 && !(e > 0.35 && e < 0.55)) { r = hue % 3 === 0 ? 1 : 0.2; g = hue % 3 === 1 ? 1 : 0.35; b = hue % 3 === 2 ? 1 : 0.3; } else b = 0.05;
      } else if (which) { // rotozoomer
        const a = (u - 0.5) * 1.333, c = v - 0.5, k = (Math.floor((a * ca - c * sa) * zz + 50) + Math.floor((a * sa + c * ca) * zz + 50)) & 1;
        r = k ? 0.95 : 0.1; g = k ? 0.75 : 0.15; b = k ? 0.2 : 0.45;
      } else { // plasma, on a plasma
        const p = Math.sin(u * 9 + t) + Math.sin(v * 7 - t * 1.3) + Math.sin((u + v) * 6 + t * 0.7) + Math.sin(Math.hypot(u - 0.5, v - 0.5) * 16 - t * 2);
        r = 0.5 + 0.5 * Math.sin(p * 1.6); g = 0.5 + 0.5 * Math.sin(p * 1.6 + 2.1); b = 0.5 + 0.5 * Math.sin(p * 1.6 + 4.2);
      }
      out[i] = r; out[i + 1] = g; out[i + 2] = b;
    }
  }
  party(out, id) { // the dance floor as this camera sees it
    const rig = this.rig, t = this.t, pan = (id.charCodeAt(0) % 5 - 2) * 0.05;
    const r0 = 0.5 + 0.5 * Math.sin(t * 1.7), g0 = 0.5 + 0.5 * Math.sin(t * 1.7 + 2), b0 = 0.5 + 0.5 * Math.sin(t * 1.7 + 4);
    let i = 0;
    for (let y = 0; y < VH; y++) for (let x = 0; x < VW; x++, i += 3) {
      const v = y / VH, u = x / VW, floor = v > 0.62, sp = Math.max(0, 1 - Math.hypot(u - 0.5 - 0.35 * Math.sin(t * 0.8), (v - 0.8) * 2.2) * 2.6);
      out[i] = (floor ? 0.30 : 0.10) + sp * r0 * 0.7; out[i + 1] = (floor ? 0.15 : 0.20) + sp * g0 * 0.7; out[i + 2] = (floor ? 0.10 : 0.22) + sp * b0 * 0.7;
    }
    const n = rig.cowgirls + 3;
    for (let k = 0; k < n; k++) {
      const girl = k >= 3, slot = (k * 5 + 2) % n, x = (0.5 + (slot - (n - 1) / 2) / Math.max(n, 5) * 0.95 + pan) * VW + Math.sin(t * 2 + k) * 2;
      const hop = girl ? Math.abs(Math.sin(t * 5 + k * 1.3)) * 4 : Math.abs(Math.sin(t * 2.5 + k)) * 1.5, wide = [6, 4, 9][k] || 4.5, tall = 34, foot = VH * 0.92 - hop;
      const shirt = [[0.2, 0.45, 0.75], [0.6, 0.45, 0.2], [0.85, 0.25, 0.15]][k] || [[0.95, 0.35, 0.5], [0.95, 0.8, 0.3], [0.4, 0.8, 0.7], [0.9, 0.9, 0.9]][k % 4];
      this.blob(out, x - 2.2, foot - 8, 2, 10, 0.12, 0.16, 0.35); this.blob(out, x + 2.2, foot - 8, 2, 10, 0.12, 0.16, 0.35);
      this.blob(out, x, foot - tall * 0.62, wide, 10, ...shirt);
      const arm = girl ? Math.sin(t * 5 + k) * 6 : 2;
      this.blob(out, x - wide - 1, foot - tall * 0.7 - arm, 1.6, 6, ...shirt); this.blob(out, x + wide + 1, foot - tall * 0.7 + arm, 1.6, 6, ...shirt);
      this.blob(out, x, foot - tall - 3, 3.6, 4.6, 0.85, 0.62, 0.48);
      if (girl) { this.blob(out, x, foot - tall - 6, 8, 1.6, 0.62, 0.40, 0.18); this.blob(out, x, foot - tall - 8, 3.8, 3, 0.62, 0.40, 0.18); }
      else if (k === 1) this.blob(out, x, foot - tall - 6.5, 3.4, 2, 0.9, 0.9, 0.9);
    }
  }
  blob(out, cx, cy, rx, ry, r, g, b) {
    const x0 = Math.max(0, Math.floor(cx - rx)), x1 = Math.min(VW - 1, Math.ceil(cx + rx)), y0 = Math.max(0, Math.floor(cy - ry)), y1 = Math.min(VH - 1, Math.ceil(cy + ry));
    for (let y = y0; y <= y1; y++) for (let x = x0; x <= x1; x++) {
      const e = ((x - cx) / rx) ** 2 + ((y - cy) / ry) ** 2;
      if (e < 1) { const i = (y * VW + x) * 3, k = 1.1 - 0.35 * (x - cx) / rx; out[i] = r * k; out[i + 1] = g * k; out[i + 2] = b * k; }
    }
  }
}
// Bright parts crush and fold back a little, the way a hot CCD does.
function knee(x) { return x > 0.86 ? 0.86 - (x - 0.86) * 0.7 : x; }
function clamp1(x) { return x < 0 ? 0 : x > 1 ? 1 : x; }
if (typeof module !== 'undefined') module.exports = { Video, VW, VH, VN };
