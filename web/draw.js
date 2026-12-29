// Everything that lands on the canvas. Three views (room, plan, wiring) times
// six looks. A look is only a palette plus a few switches, listed here.
const LOOKS = {
  party: {
    bg: '#0f4a4c', floor: '#a4502a', rug: '#d9772f', wallL: '#176163', wallB: '#1d7072', trim: '#f4c04e', ink: '#fff4dc', edge: 'rgba(20,10,0,.45)', solid: true, font: '600 13px Barlow, Arial, sans-serif', head: '700 15px "Barlow Condensed", Arial, sans-serif',
    floor2: '#9b9a8e', ramp: '#5f6462', grass: '#5d7a3a', runway: '#3c4042', paint: '#fff4dc', skin: '#d9a07a', plane: '#f7f3e8', planeTrim: '#c8322b', node: '#0b3839', nodeHead: '#f4c04e', nodeInk: '#231200', curve: true,
    cat: { wall: '#efe6cf', strip: '#e9dfc6', xfmr: '#c97a2b', cam: '#d8d4c8', deck: '#3b3d42', mic: '#26282b', switch: '#5a6f86', mixer: '#4b4f57', conv: '#6f7b52', amp: '#2d2f33', tv: '#4a443d', spk: '#7a4a24', sub: '#33302d', table: '#c79a5b', wood: '#8a5a2e', shelf: '#8a5a2e', sofa: '#c9a227', chair: '#7f8c8a', post: '#5c625f', red: '#c8322b' },
    wire: { ac: '#d6ccb4', lv12: '#ff9d3b', lv24: '#ffd23e', usb: '#cfd6d8', video: '#ffe54a', vga: '#5aa0ff', audio: '#ff5b4a', spdif: '#ff7ad1', spk: '#d99a5b' },
  },
  acad: {
    bg: '#000', floor: null, rug: null, wallL: null, wallB: null, trim: '#808080', ink: '#fff', edge: null, solid: false, font: '13px "DejaVu Sans Mono", Consolas, monospace', head: '13px "DejaVu Sans Mono", Consolas, monospace',
    ramp: null, grass: null, runway: null, paint: '#808080', skin: '#ff0', plane: null, planeTrim: '#0ff', node: '#000', nodeHead: null, cross: true, ortho: true, dims: true,
    cat: { wall: '#f00', strip: '#f00', xfmr: '#f00', cam: '#0ff', deck: '#0f0', mic: '#f0f', switch: '#ff0', mixer: '#f0f', conv: '#ff0', amp: '#f0f', tv: '#0ff', spk: '#0f0', sub: '#0f0', table: '#808080', wood: '#808080', shelf: '#808080', sofa: '#606060', chair: '#606060', post: '#606060', red: '#f00' },
    wire: { ac: '#f00', lv12: '#ff7f00', lv24: '#ff7f00', usb: '#fff', video: '#ff0', vga: '#4a6cff', audio: '#f0f', spdif: '#f0f', spk: '#0f0' },
  },
  win31: {
    bg: '#fff', floor: '#c0c0c0', rug: '#008080', wallL: '#e4e4e4', wallB: '#f6f6f6', trim: '#000080', ink: '#000', edge: '#000', solid: true, font: '13px "MS Sans Serif", Geneva, Tahoma, sans-serif', head: '13px "MS Sans Serif", Geneva, Tahoma, sans-serif',
    ramp: '#808080', grass: '#008000', runway: '#404040', paint: '#fff', skin: '#ffcc99', plane: '#fff', planeTrim: '#f00', node: '#fff', nodeHead: '#000080', nodeInk: '#fff', icons: true, ortho: true,
    cat: { wall: '#fff', strip: '#fff', xfmr: '#ff0', cam: '#c0c0c0', deck: '#808080', mic: '#000', switch: '#0ff', mixer: '#00f', conv: '#0f0', amp: '#808080', tv: '#c0c0c0', spk: '#808000', sub: '#404040', table: '#808000', wood: '#800000', shelf: '#800000', sofa: '#800080', chair: '#808080', post: '#808080', red: '#f00' },
    wire: { ac: '#000', lv12: '#f00', lv24: '#f00', usb: '#808080', video: '#808000', vga: '#00f', audio: '#f00', spdif: '#f0f', spk: '#008000' },
  },
  chart: {
    bg: '#f3edcf', floor: '#fbf8ea', rug: '#f7e6a4', wallL: '#e6dfbd', wallB: '#efe8c8', trim: '#a3195b', ink: '#1b2a4a', edge: '#5b5f63', solid: true, font: '600 13px Barlow, Arial, sans-serif', head: 'italic 700 15px "Barlow Condensed", Arial, sans-serif',
    ramp: '#d8d2b4', grass: '#cfdca6', runway: '#a3195b', paint: '#fff', skin: '#e2b48f', plane: '#fff', planeTrim: '#24509b', node: '#fbf8ea', nodeHead: '#24509b', nodeInk: '#fff', curve: true, rose: true,
    cat: { wall: '#fff', strip: '#fff', xfmr: '#f0c987', cam: '#cfe0f2', deck: '#d9d3ba', mic: '#a3195b', switch: '#9fc1e6', mixer: '#dfa6c2', conv: '#cfdca6', amp: '#c9c2a4', tv: '#9fc1e6', spk: '#e3c08b', sub: '#c9a46a', table: '#efe3bd', wood: '#e0cf9c', shelf: '#e0cf9c', sofa: '#cfdca6', chair: '#e6e0c8', post: '#e6e0c8', red: '#dfa6c2' },
    wire: { ac: '#5b5f63', lv12: '#c9731c', lv24: '#c9731c', usb: '#8b8f93', video: '#24509b', vga: '#3a8fc7', audio: '#a3195b', spdif: '#7b3fa0', spk: '#2f7a46' },
  },
  blueprint: {
    bg: '#123f86', floor: null, rug: null, wallL: null, wallB: null, trim: '#fff', ink: '#fff', edge: null, solid: false, font: '600 13px Barlow, Arial, sans-serif', head: '700 15px "Barlow Condensed", Arial, sans-serif', grid: '#1d4f9d',
    ramp: null, grass: null, runway: null, paint: '#9fbdf0', skin: '#fff', plane: null, planeTrim: '#fff', node: '#123f86', nodeHead: null, ortho: true, dims: true,
    cat: {}, one: '#fff', wire: { ac: '#fff', lv12: '#ffd98a', lv24: '#ffd98a', usb: '#cfe0ff', video: '#aef0ff', vga: '#aef0ff', audio: '#ffc2d4', spdif: '#ffc2d4', spk: '#c9ffcf' },
  },
  phosphor: {
    bg: '#020a04', floor: null, rug: null, wallL: null, wallB: null, trim: '#1f7a40', ink: '#6dff9c', edge: null, solid: false, font: '13px "DejaVu Sans Mono", Consolas, monospace', head: '13px "DejaVu Sans Mono", Consolas, monospace', glow: true,
    ramp: null, grass: null, runway: null, paint: '#1f7a40', skin: '#6dff9c', plane: null, planeTrim: '#6dff9c', node: '#020a04', nodeHead: null, ortho: true, tint: true,
    cat: {}, one: '#4be07c', wire: { ac: '#1f7a40', lv12: '#2fae5b', lv24: '#2fae5b', usb: '#1f7a40', video: '#9dffbe', vga: '#9dffbe', audio: '#4be07c', spdif: '#4be07c', spk: '#2fae5b' },
  },
};
const shade = (hex, k) => { // k > 1 lighter, < 1 darker
  const h = hex.length === 4 ? hex.replace(/[^#]/g, '$&$&') : hex, n = parseInt(h.slice(1), 16), f = v => Math.max(0, Math.min(255, Math.round(k > 1 ? v + (255 - v) * (k - 1) : v * k)));
  return `rgb(${f(n >> 16)},${f((n >> 8) & 255)},${f(n & 255)})`;
};

class Draw {
  constructor(rig, video, canvas) {
    Object.assign(this, { rig, video, canvas, ctx: canvas.getContext('2d'), scale: 2, ox: 0, oy: 0, hits: [], hover: -1, mouse: null, node: {}, t: 0 });
    this.tex = {};
    for (const g of rig.gear) if (g.cat === 'tv' || g.cat === 'cam') { const c = document.createElement('canvas'); c.width = VW; c.height = VH; const x = c.getContext('2d'); this.tex[g.id] = { c, x, img: x.createImageData(VW, VH) }; }
    this.layout();
  }
  layout() { this.rig.gear.forEach(g => { this.node[g.id] = { x: g.sch[0] * 208, y: g.sch[1] * 118 }; }); }
  get L() { return LOOKS[this.rig.look]; }
  color(cat) { return this.L.one || this.L.cat[cat] || '#888'; }

  // ---- projection: inches in, pixels out -------------------------------------
  P(x, y, z = 0) {
    if (this.rig.view === 'plan') return [this.ox + x * this.scale, this.oy + y * this.scale];
    return [this.ox + (x - y) * 0.866 * this.scale, this.oy + ((x + y) * 0.5 - z) * this.scale];
  }
  bounds() {
    const r = this.rig, v = r.m.venues[r.venue];
    if (r.view === 'wiring') { const n = Object.values(this.node); return [Math.min(...n.map(p => p.x)) - 20, Math.min(...n.map(p => p.y)) - 34, Math.max(...n.map(p => p.x)) + 176, Math.max(...n.map(p => p.y)) + 122]; }
    if (r.view === 'plan') return [-30, -24, v.w + 20, v.d + 24];
    if (r.venue) return [-v.d * 0.866 - 90, -v.h - 40, v.w * 0.866 + 10, (v.w + v.d) * 0.5 + 10];
    return [-v.d * 0.866 - 10, -v.h - 6, v.w * 0.866 + 10, (v.w + v.d) * 0.5 + 10];
  }
  fit() {
    const [x0, y0, x1, y1] = this.bounds(), w = this.canvas.clientWidth, h = this.canvas.clientHeight;
    this.scale = Math.min(w / (x1 - x0), h / (y1 - y0)) * 0.98;
    this.ox = (w - (x0 + x1) * this.scale) / 2; this.oy = (h - (y0 + y1) * this.scale) / 2;
  }
  zoom(k, cx = this.canvas.clientWidth / 2, cy = this.canvas.clientHeight / 2) {
    const s = Math.max(0.15, Math.min(14, this.scale * k)); k = s / this.scale;
    this.ox = cx - (cx - this.ox) * k; this.oy = cy - (cy - this.oy) * k; this.scale = s;
  }

  // ---- small drawing helpers --------------------------------------------------
  poly(pts, fill, stroke, w = 1) {
    const c = this.ctx; c.beginPath(); pts.forEach((p, i) => i ? c.lineTo(p[0], p[1]) : c.moveTo(p[0], p[1])); c.closePath();
    if (fill) { c.fillStyle = fill; c.fill(); } if (stroke) { c.strokeStyle = stroke; c.lineWidth = w; c.stroke(); }
  }
  line(pts, stroke, w = 1, dash) {
    const c = this.ctx; c.beginPath(); pts.forEach((p, i) => i ? c.lineTo(p[0], p[1]) : c.moveTo(p[0], p[1]));
    if (dash) c.setLineDash(dash); c.strokeStyle = stroke; c.lineWidth = w; c.stroke(); if (dash) c.setLineDash([]);
  }
  text(s, x, y, color, align = 'left', font) { const c = this.ctx; c.font = font || this.L.font; c.textAlign = align; c.textBaseline = 'middle'; c.fillStyle = color; c.fillText(s, x, y); }
  tag(s, x, y, hot) { // a label with its own ground, so it reads over anything
    const c = this.ctx, L = this.L; c.font = L.font; const w = c.measureText(s).width + 10;
    c.fillStyle = hot ? L.trim : L.solid ? (L.icons ? '#ffffe1' : L.bg) : L.bg; c.globalAlpha = 0.9; c.fillRect(x - w / 2, y - 9, w, 18); c.globalAlpha = 1;
    if (L.icons || !L.solid) { c.strokeStyle = L.ink; c.lineWidth = 1; c.strokeRect(x - w / 2, y - 9, w, 18); }
    this.text(s, x, y + 0.5, hot ? (L.solid && !L.icons && L.trim !== '#a3195b' ? '#231200' : L.icons || L.trim === '#a3195b' ? '#fff' : L.bg) : L.ink, 'center');
  }
  // Draw in inches on one face of a box: (0,0) is its top left corner.
  onFace(b, face, fn) {
    const [x, y, z, w, d, h] = b, s = this.scale, k = 0.866 * s, c = this.ctx; c.save();
    if (face === 'S') { const o = this.P(x, y + d, z + h); c.transform(k, 0.5 * s, 0, s, o[0], o[1]); fn(c, w, h); } else { const o = this.P(x + w, y + d, z + h); c.transform(k, -0.5 * s, 0, s, o[0], o[1]); fn(c, d, h); }
    c.restore();
  }
  box(b, col) {
    const [x, y, z, w, d, h] = b, L = this.L, P = (a, b, c) => this.P(a, b, c);
    const top = [P(x, y, z + h), P(x + w, y, z + h), P(x + w, y + d, z + h), P(x, y + d, z + h)];
    if (this.rig.view === 'plan') { this.poly(top, L.solid ? shade(col, 1.12) : L.bg, L.solid ? L.edge : col); return top; }
    const s = [P(x, y + d, z + h), P(x + w, y + d, z + h), P(x + w, y + d, z), P(x, y + d, z)], e = [P(x + w, y + d, z + h), P(x + w, y, z + h), P(x + w, y, z), P(x + w, y + d, z)];
    const st = L.solid ? L.edge : col;
    this.poly(top, L.solid ? shade(col, 1.22) : L.bg, st); this.poly(s, L.solid ? shade(col, 0.95) : L.bg, st); this.poly(e, L.solid ? shade(col, 0.72) : L.bg, st);
    return [top[0], top[1], e[2], e[3], s[3], top[3]];
  }

  // ---- frame ------------------------------------------------------------------
  frame(dt) {
    const c = this.ctx, dpr = window.devicePixelRatio || 1, w = this.canvas.clientWidth, h = this.canvas.clientHeight, rig = this.rig;
    this.t += dt;
    if (this.canvas.width !== Math.round(w * dpr) || this.canvas.height !== Math.round(h * dpr)) { this.canvas.width = Math.round(w * dpr); this.canvas.height = Math.round(h * dpr); this.fit(); }
    const key = rig.view + rig.venue; if (this.key !== key) { this.key = key; this.fit(); }
    c.setTransform(dpr, 0, 0, dpr, 0, 0); c.fillStyle = this.L.bg; c.fillRect(0, 0, w, h); c.lineJoin = 'round';
    if (this.L.grid) { c.strokeStyle = this.L.grid; c.lineWidth = 1; c.beginPath(); for (let x = this.ox % 24; x < w; x += 24) { c.moveTo(x, 0); c.lineTo(x, h); } for (let y = this.oy % 24; y < h; y += 24) { c.moveTo(0, y); c.lineTo(w, y); } c.stroke(); }
    this.upload(); this.hits = [];
    if (rig.view === 'wiring') this.wiring(); else this.room();
    if (rig.rofl > 0) this.roflcopter(w);
    if (rig.quad > 0) { c.fillStyle = 'rgba(70,90,255,.16)'; c.fillRect(0, 0, w, h); }
    if (this.L.cross) this.cad(w, h);
    if (this.L.icons) this.winframe(w, h);
    if (this.L.rose) this.compass(w - 74, 78);
    if (this.L.glow) { c.fillStyle = 'rgba(0,0,0,.22)'; for (let y = 0; y < h; y += 3) c.fillRect(0, y, w, 1); }
  }
  upload() {
    const tint = this.L.tint;
    for (const id in this.tex) {
      const src = this.video.scr[id] || this.video.cam[id], T = this.tex[id], d = T.img.data;
      for (let i = 0, j = 0; i < VN; i += 3, j += 4) {
        if (tint) { const y = 0.3 * src[i] + 0.59 * src[i + 1] + 0.11 * src[i + 2]; d[j] = y * 90; d[j + 1] = y * 255; d[j + 2] = y * 130; } else { d[j] = src[i] * 255; d[j + 1] = src[i + 1] * 255; d[j + 2] = src[i + 2] * 255; }
        d[j + 3] = 255;
      }
      T.x.putImageData(T.img, 0, 0);
    }
  }

  // ---- room and plan ------------------------------------------------------------
  gearBox(g) { const s = this.rig.m.venues[this.rig.venue].shift; let [x, y, z] = g.at; if (g.id === 'c1l' && this.rig.faultOn('magnet')) { x = 81; y = 28; z = 29; } return [x + s[0], y + s[1], z, g.w, g.d, g.h]; }
  room() {
    const rig = this.rig, L = this.L, v = rig.m.venues[rig.venue], s = v.shift, P = (x, y, z) => this.P(x, y, z), plan = rig.view === 'plan', st = L.solid ? L.edge : L.trim;
    if (rig.venue === 1) this.airfield(v);
    this.poly([P(0, 0), P(v.w, 0), P(v.w, v.d), P(0, v.d)], (rig.venue && L.floor2) || L.floor || (L.solid ? null : L.bg), st, 1.5);
    if (L.rug) this.poly([P(84 + s[0], 100), P(200 + s[0], 100), P(200 + s[0], 158), P(84 + s[0], 158)], L.rug, L.edge);
    else this.line([P(84 + s[0], 100), P(200 + s[0], 100), P(200 + s[0], 158), P(84 + s[0], 158), P(84 + s[0], 100)], st, 1, [4, 4]);
    if (!plan) {
      this.poly([P(0, 0), P(v.w, 0), P(v.w, 0, v.h), P(0, 0, v.h)], L.wallB, st);
      if (rig.venue === 0) this.poly([P(0, 0), P(0, v.d), P(0, v.d, v.h), P(0, 0, v.h)], L.wallL, st);
      else { this.line([P(0, 0, v.h), P(0, 0, 0)], st, 3); this.line([P(0, v.d, 0), P(0, v.d, v.h)], st, 3); this.line([P(0, 0, v.h), P(0, v.d, v.h)], st, 3); }
      if (L.solid) for (let x = 24; x < v.w; x += 24) this.line([P(x, 0, 0), P(x, 0, v.h)], 'rgba(0,0,0,.10)');
      const sign = rig.venue ? 'WILLIAMSBURG EXECUTIVE AIRPORT' : 'ANALOG DEMO COUSINS';
      this.onFace([0, 0, 0, v.w, 0, v.h], 'S', c => { c.font = `700 ${rig.venue ? 25 : 17}px "Barlow Condensed", Arial, sans-serif`; c.textAlign = 'center'; c.textBaseline = 'middle'; c.fillStyle = L.trim; c.fillText(sign, v.w / 2, rig.venue ? 40 : 15); });
    }
    const items = [];
    const add = (b, draw, g = -1) => items.push({ b, draw, g });
    for (const f of [...rig.m.furniture.map(f => ({ ...f, box: [f.box[0] + s[0], f.box[1] + s[1], ...f.box.slice(2)] })), ...v.furniture]) this.furniture(f, add);
    rig.gear.forEach((g, i) => { const b = this.gearBox(g); add(b, () => this.gear(g, i, b), i); });
    for (const p of rig.people) add([p.x - p.w / 2, p.y - 6, 0, p.w, 12, p.h], () => this.person(p));
    for (let i = 0; i < rig.cowgirls; i++) { const p = this.dancer(i); add([p.x - 7, p.y - 6, 0, 14, 12, 66], () => this.cowgirl(p, i)); }
    this.sorted(items).forEach(it => it.draw());
    this.sight();
    rig.wires.forEach((w, i) => { if (w.on && rig.layers[w.kind]) this.cable(w, i); });
    for (let i = 0; i < rig.drones; i++) this.drone(i, s);
    if (rig.labels) this.labels();
    if (L.dims) this.dims(v);
    for (const p of rig.people) if (p.sayT > 0) { const q = plan ? P(p.x, p.y) : P(p.x, p.y, p.h + 14); this.tag(p.say, q[0], q[1] - 14, true); }
    const g = this.hover; if (g >= 0 && g !== rig.selected) { const b = this.gearBox(rig.gear[g]), q = P(b[0] + b[3] / 2, b[1] + b[4] / 2, b[2] + b[5]); this.tag(`${rig.gear[g].name}, ${rig.gear[g].model}`, q[0], q[1] - 26, true); }
  }
  furniture(f, add) {
    const [x, y, z, w, d, h] = f.box, col = this.color(f.kind), put = b => add(b, () => this.box(b, col));
    if (this.rig.view === 'plan') return put([x, y, z, w, d, Math.min(h, 20)]);
    if (f.kind === 'table') { for (const [a, b] of [[1, 1], [w - 3, 1], [1, d - 3], [w - 3, d - 3]]) put([x + a, y + b, 0, 2, 2, h - 1.5]); put([x, y, h - 1.5, w, d, 1.5]); }
    else if (f.kind === 'shelf') { for (const k of [3, 15, 27, 39]) put([x, y, k, w, d, 1]); for (const [a, b] of [[0, 0], [w - 1.2, 0]]) put([x + a, y + b, 0, 1.2, 1.2, 3]); }
    else if (f.kind === 'sofa') { put([x, y, 0, w, d - 9, 17]); put([x, y + d - 9, 0, w, 9, h]); }
    else if (f.kind === 'chair') { put([x, y, 16, w, d - 2, 1.5]); put([x, y + d - 2, 0, w, 2, h]); put([x, y, 0, 1.5, 1.5, 16]); put([x + w - 1.5, y, 0, 1.5, 1.5, 16]); }
    else if (f.kind === 'post') { const m = Math.min(w, d); put([x + w / 2 - 1.5, y + d / 2 - 1.5, 0, 3, 3, h - 1.5]); if (m > 10) put([x, y, h - 1.5, w, d, 1.5]); }
    else put(f.box);
  }
  sorted(items) { // back to front: a box goes first if it lies wholly behind, left of or under another
    const n = items.length, out = [], seen = new Uint8Array(n), e = 0.01;
    for (const it of items) { const [x, y, z, w, d, h] = it.b; it.l = (x - y - d) * 0.866; it.r = (x + w - y) * 0.866; it.u = (x + y) / 2 - z - h; it.v = (x + w + y + d) / 2 - z; }
    const plan = this.rig.view === 'plan';
    if (plan) return items.sort((a, b) => a.b[2] + a.b[5] - b.b[2] - b.b[5]);
    const before = (a, b) => a.b[0] + a.b[3] <= b.b[0] + e || a.b[1] + a.b[4] <= b.b[1] + e || a.b[2] + a.b[5] <= b.b[2] + e;
    items.sort((a, b) => a.b[0] + a.b[1] + a.b[2] - b.b[0] - b.b[1] - b.b[2]);
    const visit = i => { if (seen[i]) return; seen[i] = 1; const B = items[i]; for (let j = 0; j < n; j++) { const A = items[j]; if (!seen[j] && A.l < B.r && B.l < A.r && A.u < B.v && B.u < A.v && before(A, B) && !before(B, A)) visit(j); } out.push(B); };
    for (let i = 0; i < n; i++) visit(i);
    return out;
  }
  gear(g, i, b) {
    const L = this.L, rig = this.rig, on = rig.powered(i), plan = rig.view === 'plan';
    if (g.cat === 'cam' && !plan) { // tripod
      const [x, y, z] = [b[0] + b[3] / 2, b[1] + b[4] / 2, b[2]], col = L.solid ? '#33363a' : this.color('cam'), a = this.P(x, y, z);
      for (const [dx, dy] of [[-11, 8], [11, 8], [0, -13]]) this.line([a, this.P(x + dx, y + dy, 0)], L.icons ? '#000' : col, Math.max(1.2, this.scale * 0.9));
    }
    const hull = this.box(b, this.color(g.cat)); this.hits.push({ g: i, pts: hull });
    if (i === rig.selected || i === this.hover) this.poly(hull, null, L.trim === '#808080' ? '#fff' : L.trim, 2.5);
    if (plan) { if (g.cat === 'tv') { const f = g.face === 'E' ? [this.P(b[0] + b[3], b[1]), this.P(b[0] + b[3], b[1] + b[4])] : [this.P(b[0], b[1] + b[4]), this.P(b[0] + b[3], b[1] + b[4])]; this.line(f, L.wire.video, 3); } return; }
    if (g.face !== 'S' && g.face !== 'E') { if (g.cat === 'spk') return; if (g.cat === 'cam' && on) { const p = this.P(b[0] + b[3] / 2, b[1] + b[4], b[2] + b[5]); this.ctx.fillStyle = '#ff3b2f'; this.ctx.beginPath(); this.ctx.arc(p[0], p[1], Math.max(1.5, this.scale * 0.6), 0, 7); this.ctx.fill(); } return; }
    this.onFace(b, g.face, (c, w, h) => this.front(c, g, i, w, h, on));
  }
  // The front panel of each kind of box, in inches.
  front(c, g, i, w, h, on) {
    const L = this.L, rig = this.rig, ink = L.solid ? '#14110d' : L.one || this.color(g.cat), lit = L.solid ? '#ffcf4a' : ink;
    const circ = (x, y, r, fill, stroke) => { c.beginPath(); c.arc(x, y, r, 0, 7); if (L.solid && fill) { c.fillStyle = fill; c.fill(); } c.strokeStyle = stroke || ink; c.lineWidth = L.solid ? 0.18 : 0.8 / this.scale; c.stroke(); };
    const rect = (x, y, a, b, fill) => { if (L.solid && fill) { c.fillStyle = fill; c.fillRect(x, y, a, b); } else { c.strokeStyle = ink; c.lineWidth = 0.8 / this.scale; c.strokeRect(x, y, a, b); } };
    if (g.cat === 'tv') {
      const flat = g.id === 'plas', m = flat ? 2 : w * 0.075, sw = w - 2 * m, sh = flat ? h - 6 : h - m * 2.1;
      c.save(); c.beginPath(); if (c.roundRect) c.roundRect(m, m, sw, sh, flat ? 0.2 : w * 0.06); else c.rect(m, m, sw, sh); c.fillStyle = '#000'; c.fill(); c.clip();
      c.imageSmoothingEnabled = true; c.drawImage(this.tex[g.id].c, m, m, sw, sh);
      if (!flat && L.solid) { const gl = c.createLinearGradient(m, m, m + sw, m + sh); gl.addColorStop(0, 'rgba(255,255,255,.20)'); gl.addColorStop(0.35, 'rgba(255,255,255,0)'); c.fillStyle = gl; c.fillRect(m, m, sw, sh); }
      c.restore(); c.fillStyle = on ? '#41e06a' : '#5a2020'; c.fillRect(w - m - 1, h - m * 0.75, 0.8, 0.5);
      if (!L.solid) { c.strokeStyle = ink; c.lineWidth = 0.8 / this.scale; c.strokeRect(m, m, sw, sh); }
    } else if (g.cat === 'spk') {
      const two = g.id.startsWith('rvx') || g.id.startsWith('c2'), hz = rig.hear(i).length ? 0.12 * Math.sin(this.t * 40) : 0;
      if (two) { const r = Math.min(w * 0.4, h * 0.2); circ(w / 2, h * 0.24, r, '#1d1b19'); circ(w / 2, h * 0.24, r * 0.45 + hz, '#b9803e'); circ(w / 2, h * 0.76, r, '#1d1b19'); circ(w / 2, h * 0.76, r * 0.45 + hz, '#b9803e'); if (g.id.startsWith('rvx')) rect(w * 0.25, h * 0.43, w * 0.5, h * 0.13, '#0d0c0b'); }
      else { circ(w / 2, h * 0.62, w * 0.36, '#1d1b19'); circ(w / 2, h * 0.62, w * 0.17 + hz, '#cbbf9f'); circ(w / 2, h * 0.2, w * 0.12, '#1d1b19'); }
    } else if (g.cat === 'sub') { const r = Math.min(w, h) * 0.38; circ(w / 2, h / 2, r, '#0f0e0d'); circ(w / 2, h / 2, r * 0.6 + (rig.hear(i).length ? 0.3 * Math.sin(this.t * 25) : 0), g.id === 'rw12' ? '#c77b3c' : '#4b4744'); }
    else if (g.id === 'avr') { rect(3.4, 1.6, w - 6.8, 1.4, '#0c1a14'); if (on) { c.fillStyle = '#58ffc0'; c.font = '1.2px monospace'; c.textBaseline = 'middle'; c.textAlign = 'center'; if (L.solid) c.fillText(`${rig.avr.toUpperCase()}  ${rig.vol}`, w / 2, 2.35); } circ(1.9, 2.4, 1.1, '#17181a', '#888'); circ(w - 1.9, 2.4, 1.1, '#17181a', '#888'); for (let k = 0; k < 8; k++) rect(3.5 + k * 1.3, 4.6, 0.9, 0.35, '#8d9094'); }
    else if (g.cat === 'deck' || g.id === 'hcd') {
      rect(1, h * 0.22, w * 0.48, h * 0.24, '#0b0b0c'); const run = rig.play[g.id];
      rect(w * 0.56, h * 0.2, w * 0.26, h * 0.4, '#08120f'); if (on && L.solid) { c.fillStyle = '#45e8ff'; c.font = `${h * 0.32}px monospace`; c.textBaseline = 'middle'; c.textAlign = 'center'; c.fillText(run ? 'PLAY' : this.t % 1 < 0.5 ? '12:00' : '', w * 0.69, h * 0.42); }
      for (let k = 0; k < 4; k++) rect(w * 0.56 + k * 1.3, h * 0.72, 0.9, h * 0.12, '#9a9da1');
    } else if (g.cat === 'strip' && g.id !== 'usb') { for (let k = 0; k < 7; k++) rect(0.8 + k * 1.7, 0.5, 1, 1, '#3a3630'); if (on) { c.fillStyle = '#ff5a2a'; c.fillRect(w - 1.4, 0.5, 0.9, 1); } }
    else if (g.cat === 'wall') { for (const y of [0.7, 2.9]) rect(0.8, y, 1.4, 1.4, '#6f685a'); }
    else if (g.cat === 'cam') { circ(w / 2, h / 2, Math.min(w, h) * 0.38, '#0c1420'); }
    else if (on) { c.fillStyle = lit; c.fillRect(w * 0.8, h * 0.3, w * 0.06, h * 0.2); }
  }
  center(i) { const b = this.gearBox(this.rig.gear[i]); return [b[0] + b[3] / 2, b[1] + b[4] / 2, b[2] + b[5] / 2]; }
  sight() { // where each camera is looking
    const rig = this.rig, L = this.L, s = rig.m.venues[rig.venue].shift;
    for (const id in rig.cam) {
      const i = rig.idx[id]; if (!rig.powered(i)) continue;
      const a = this.center(i), aim = rig.cam[id].aim; let b = [142 + s[0], 126, 34];
      if (aim !== 'party') { const g = rig.idx[aim], q = this.gearBox(rig.gear[g]); b = rig.gear[g].face === 'E' ? [q[0] + q[3], q[1] + q[4] / 2, q[2] + q[5] / 2] : [q[0] + q[3] / 2, q[1] + q[4], q[2] + q[5] / 2]; }
      const hot = i === rig.selected || i === this.hover;
      this.ctx.globalAlpha = hot ? 1 : 0.5; this.line([this.P(...a), this.P(...b)], L.wire.video, hot ? 2.5 : 1.2, [2, 5]); this.ctx.globalAlpha = 1;
    }
  }
  cable(w, i) { // down to the floor, square across it, and up again
    const rig = this.rig, L = this.L, a = this.center(w.a), b = this.center(w.b), k = 1 + KINDS.indexOf(w.kind) * 1.6, j = ((i * 7) % 9) - 4;
    const hot = w.a === rig.selected || w.b === rig.selected || w.a === this.hover || w.b === this.hover, y = Math.min(a[1], b[1]) > 60 ? Math.min(a[1], b[1]) - 6 + j : 36 + k * 1.5 + j;
    const pts = rig.view === 'plan' ? [a, [a[0] + j, y, 0], [b[0] + j, y, 0], b] : [a, [a[0] + j, a[1], 0], [a[0] + j, y, 0], [b[0] + j, y, 0], [b[0] + j, b[1], 0], b];
    const px = pts.map(p => this.P(...p)), thick = { ac: 2, spk: 2.2, vga: 2.4 }[w.kind] || 1.5;
    this.ctx.globalAlpha = hot ? 1 : L.solid ? 0.45 : 0.6; this.line(px, L.wire[w.kind], hot ? thick + 1.4 : thick, w.kind === 'spdif' ? [6, 3] : L.cross && w.kind === 'ac' ? [10, 4, 2, 4] : null);
    if (hot && rig.powered(w.a)) { this.ctx.lineDashOffset = -this.t * 40; this.line(px, L.solid && !L.icons ? '#fff' : L.ink, 1.4, [3, 13]); this.ctx.lineDashOffset = 0; }
    this.ctx.globalAlpha = 1;
  }
  labels() {
    const rig = this.rig, used = [];
    const put = (s, x, y, hot) => { let n = 0; while (used.some(u => Math.abs(u[0] - x) < 34 + s.length * 3.4 && Math.abs(u[1] - y) < 19)) { y -= 19; if (++n > 3) return; } used.push([x, y]); this.tag(s, x, y, hot); };
    if (rig.selected >= 0) { const g = rig.gear[rig.selected], b = this.gearBox(g), q = this.P(b[0] + b[3] / 2, b[1] + b[4] / 2, b[2] + b[5]); put(g.name, q[0], q[1] - 16, true); }
    rig.gear.forEach((g, i) => { if (i === rig.selected || (this.scale < 3.2 && !['tv', 'cam'].includes(g.cat)) || (this.scale < 1.1 && g.cat !== 'tv')) return; const b = this.gearBox(g), q = this.P(b[0] + b[3] / 2, b[1] + b[4] / 2, b[2] + b[5]); put(g.id, q[0], q[1] - 12); });
    if (this.scale > 1) for (const p of rig.people) { const q = this.P(p.x, p.y, 0); put(p.name, q[0], q[1] + 12); }
  }
  dims(v) {
    const L = this.L, P = (x, y) => this.P(x, y, 0), ft = n => `${Math.floor(n / 12)}'-${n % 12}"`, col = L.cross ? '#0f0' : L.ink;
    const a = P(0, v.d + 12), b = P(v.w, v.d + 12), c = P(v.w + 12, 0), d = P(v.w + 12, v.d); this.line([a, b], col); this.line([c, d], col);
    this.text(ft(v.w), (a[0] + b[0]) / 2, (a[1] + b[1]) / 2 + 12, col, 'center'); this.text(ft(v.d), (c[0] + d[0]) / 2 + 10, (c[1] + d[1]) / 2 + 10, col);
  }

  // ---- people, drones, airplanes ---------------------------------------------------
  figure(x, y, h, w, shirt, opt = {}) { // a standing person, feet at (x, y)
    const c = this.ctx, L = this.L, s = this.scale, hop = opt.hop || 0;
    if (this.rig.view === 'plan') { const p = this.P(x, y), r = Math.max(4, w * 0.55 * s); c.beginPath(); c.ellipse(p[0], p[1], r, r * 0.65, 0, 0, 7); if (L.solid) { c.fillStyle = shirt; c.fill(); } c.strokeStyle = L.solid ? L.edge : L.skin; c.stroke(); c.beginPath(); c.arc(p[0], p[1], Math.max(2.5, 4 * s), 0, 7); c.fillStyle = L.solid ? (opt.hat || L.skin) : L.bg; c.fill(); c.stroke(); return; }
    const p = this.P(x, y); c.save(); c.translate(p[0], p[1] - hop * s); c.scale(s, s); c.lineCap = 'round';
    const fill = (col, path) => { c.beginPath(); path(); if (L.solid) { c.fillStyle = col; c.fill(); if (L.icons) { c.strokeStyle = '#000'; c.lineWidth = 0.6; c.stroke(); } } else { c.fillStyle = L.bg; c.fill(); c.strokeStyle = L.skin; c.lineWidth = 1 / s; c.stroke(); } };
    if (L.solid) { c.fillStyle = 'rgba(0,0,0,.22)'; c.beginPath(); c.ellipse(0, hop, w * 0.7, w * 0.33, 0, 0, 7); c.fill(); }
    const leg = h * 0.45, hip = -leg, sh = -h * 0.82, sw = opt.sway || 0, lw = Math.max(4.5, w * 0.3);
    fill(opt.pants || '#2c3d63', () => { c.rect(-w * 0.32, hip - 1, lw, leg - 1); c.rect(w * 0.32 - lw, hip - 1, lw, leg - 1); });
    if (opt.boots) fill(opt.boots, () => { c.rect(-w * 0.34, -10, lw + 1, 10); c.rect(w * 0.34 - lw - 1, -10, lw + 1, 10); });
    c.strokeStyle = L.solid ? shirt : L.skin; c.lineWidth = L.solid ? Math.max(3, w * 0.17) : 1 / s; c.beginPath(); c.moveTo(-w * 0.4, sh + 3); c.lineTo(-w * 0.62 - 1, sh + 13 - sw); c.lineTo(-w * 0.55, sh + 22 - sw * 2.4); c.moveTo(w * 0.4, sh + 3); c.lineTo(w * 0.62 + 1, sh + 13 + sw); c.lineTo(w * 0.55, sh + 22 + sw * 2.4); c.stroke();
    fill(shirt, () => { const belly = w > 24 ? w * 0.6 : w * 0.42; c.moveTo(-w * 0.44, sh); c.quadraticCurveTo(-belly - (w > 24 ? 3 : 0), (sh + hip) / 2 + 3, -w * 0.36, hip + 2); c.lineTo(w * 0.36, hip + 2); c.quadraticCurveTo(belly + (w > 24 ? 3 : 0), (sh + hip) / 2 + 3, w * 0.44, sh); c.closePath(); });
    fill(L.solid ? L.skin : '', () => c.ellipse(0, -h + 5.5, 4.4, 5.8, 0, 0, 7));
    if (opt.hair) fill(opt.hair, () => { c.ellipse(0, -h + 3.4, 4.8, 3.8, 0, Math.PI, 0); c.closePath(); });
    if (opt.long) fill(opt.long, () => { c.rect(-5, -h + 3, 2, 11); c.rect(3, -h + 3, 2, 11); });
    if (opt.hat) { fill(opt.hat, () => c.ellipse(0, -h + 2.2, 10, 2.1, 0, 0, 7)); fill(opt.hat, () => { c.moveTo(-4.8, -h + 2); c.quadraticCurveTo(-4.6, -h - 5, -1.6, -h - 4.4); c.quadraticCurveTo(0, -h - 3, 1.6, -h - 4.4); c.quadraticCurveTo(4.6, -h - 5, 4.8, -h + 2); c.closePath(); }); }
    if (opt.cap) fill(opt.cap, () => { c.ellipse(0, -h + 3, 4.9, 4.4, 0, Math.PI, 0); c.lineTo(9, -h + 3.4); c.closePath(); });
    c.restore();
  }
  person(p) {
    const moving = Math.hypot(p.tx - p.x, p.ty - p.y) > 2, sway = moving ? Math.sin(this.t * 9) * 3 : Math.sin(this.t * 1.5) * 0.4;
    this.figure(p.x, p.y, p.h, p.w, p.color, { sway, hop: moving ? Math.abs(Math.sin(this.t * 9)) * 1.5 : 0, ...(p.id === 'larry' ? { hair: '#f2f2f2', pants: '#6b6b60' } : p.id === 'carlton' ? { cap: '#24292e', pants: '#3f4a3a' } : { hair: '#4a2f1b' }) });
  }
  dancer(i) { const s = this.rig.m.venues[this.rig.venue].shift, n = this.rig.cowgirls, a = i / n * 6.283 + this.t * 0.25; return { x: 142 + s[0] + Math.cos(a) * (n > 1 ? 44 : 0), y: 129 + Math.sin(a) * (n > 1 ? 20 : 0) }; }
  cowgirl(p, i) { const t = this.t * 5 + i * 1.7; this.figure(p.x, p.y, 65, 14, ['#e4587c', '#f4c04e', '#49b9a8', '#f4efe2', '#e0762f', '#7a9ee0'][i % 6], { hop: Math.abs(Math.sin(t)) * 4, sway: Math.sin(t) * 5, hat: ['#9a6330', '#f0e3c2', '#5b3a20', '#c8322b'][i % 4], boots: ['#7a3f1d', '#c8322b', '#e9dcc0'][i % 3], long: ['#8a4b20', '#e0b04a', '#2b1a10'][i % 3], pants: '#345a92' }); }
  drone(i, s) {
    const c = this.ctx, L = this.L, a = this.t * (0.5 + i * 0.07) + i * 2.1, x = 140 + s[0] + Math.cos(a) * (70 + i * 6), y = 100 + Math.sin(a * 1.3) * 60, z = 78 + 7 * Math.sin(a * 2 + i), p = this.P(x, y, z), g = this.P(x, y, 0), k = this.scale * 5, col = L.solid ? '#22262b' : L.ink;
    if (L.solid) { c.fillStyle = 'rgba(0,0,0,.2)'; c.beginPath(); c.ellipse(g[0], g[1], k * 1.3, k * 0.6, 0, 0, 7); c.fill(); }
    for (const [dx, dy] of [[-1, -0.5], [1, -0.5], [-1, 0.5], [1, 0.5]]) { const q = [p[0] + dx * k, p[1] + dy * k]; this.line([p, q], col, Math.max(1.5, k * 0.16)); c.strokeStyle = L.solid ? 'rgba(240,240,240,.85)' : L.ink; c.lineWidth = 1; c.beginPath(); c.ellipse(q[0], q[1] - 2, k * 0.62, k * 0.24, 0, 0, 7); c.stroke(); const r = this.t * 31 + dx; this.line([[q[0] - Math.cos(r) * k * 0.6, q[1] - 2 - Math.sin(r) * k * 0.22], [q[0] + Math.cos(r) * k * 0.6, q[1] - 2 + Math.sin(r) * k * 0.22]], c.strokeStyle, 1.5); }
    c.fillStyle = col; c.fillRect(p[0] - k * 0.35, p[1] - k * 0.22, k * 0.7, k * 0.44); c.fillStyle = this.t * 2 % 1 < 0.5 ? '#ff3b2f' : '#41e06a'; c.fillRect(p[0] - 1.5, p[1] - 1.5, 3, 3);
  }
  roflcopter(w) {
    const c = this.ctx, f = Math.floor(this.t * 12) % 2, art = [f ? ' ROFL:ROFL:LOL:         ' : '         LOL:ROFL:ROFL  ', '         ______^____', f ? ' L     __/        [] \\' : ' O     __/        [] \\', 'LOL===__              \\', f ? ' L      \\______________]' : ' O      \\______________]', '            I     I', '         --------------/'];
    const x = w + 80 - (12 - this.rig.rofl) / 12 * (w + 420); c.font = '700 17px "DejaVu Sans Mono", Consolas, monospace'; c.textAlign = 'left'; c.textBaseline = 'top';
    art.forEach((s, i) => { c.strokeStyle = this.L.bg; c.lineWidth = 5; c.strokeText(s, x, 60 + i * 18 + Math.sin(this.t * 3) * 8); c.fillStyle = this.L.ink; c.fillText(s, x, 60 + i * 18 + Math.sin(this.t * 3) * 8); });
  }
  airfield(v) { // the ramp and a slice of runway 13/31 outside the open doors
    const L = this.L, P = (x, y, z) => this.P(x, y, z), st = L.solid ? L.edge : L.trim, q = (a, b, x, y) => [P(a, b), P(x, b), P(x, y), P(a, y)];
    this.poly(q(-900, -160, 0, 560), L.grass, L.grass ? null : st); this.poly(q(-420, -60, 0, 440), L.ramp, st); this.poly(q(-780, -160, -560, 560), L.runway, st);
    for (let y = -130; y < 520; y += 90) this.poly(q(-674, y, -666, y + 46), L.solid ? L.paint : null, L.solid ? null : L.paint);
    for (let x = -760; x < -580; x += 26) this.poly(q(x, 500, x + 13, 545), L.solid ? L.paint : null, L.solid ? null : L.paint);
    const lab = P(-670, 470); this.text('13', lab[0], lab[1], L.solid ? L.paint : L.ink, 'center', `700 ${Math.max(13, 40 * this.scale)}px "Barlow Condensed", Arial, sans-serif`);
    this.line([P(-420, 190), P(-20, 190)], L.solid ? '#f4c04e' : L.trim, Math.max(1, 3 * this.scale));
    // Windsock
    if (this.rig.view === 'room') { const a = P(-470, 20, 0), b = P(-470, 20, 110); this.line([a, b], L.solid ? '#8b8f93' : L.ink, 2); const k = this.scale, f = Math.sin(this.t * 2) * 4 * k; this.poly([[b[0], b[1] - 9 * k], [b[0] + 46 * k, b[1] - 2 * k + f], [b[0] + 46 * k, b[1] + 5 * k + f], [b[0], b[1] + 9 * k]], L.solid ? '#f0762a' : null, L.solid ? null : L.ink); }
    this.plane(-196, 190);
  }
  plane(x, y) { // a high-wing four-seater, nose toward the hangar. 27 ft long, 36 ft span.
    const L = this.L, P = (a, b, c) => this.P(x + a, y + b, c), f = L.plane, st = L.solid ? L.edge : L.ink, sh = k => f ? shade(f, k) : L.bg;
    if (L.solid) { this.ctx.globalAlpha = 0.25; this.poly([P(20, -200, 0), P(80, -200, 0), P(80, 200, 0), P(20, 200, 0)], '#000'); this.poly([P(-160, -14, 0), P(140, -18, 0), P(140, 18, 0), P(-160, 14, 0)], '#000'); this.ctx.globalAlpha = 1; }
    for (const [a, b] of [[30, -44], [30, 44], [120, 0]]) { this.line([P(a, b * 0.4, 38), P(a, b, 9)], L.solid ? '#8b8f93' : L.ink, Math.max(1.5, 3 * this.scale)); const c = P(a, b, 8); this.ctx.beginPath(); this.ctx.arc(c[0], c[1], 8 * this.scale, 0, 7); this.ctx.fillStyle = L.solid ? '#1c1d1f' : L.bg; this.ctx.fill(); this.ctx.strokeStyle = st; this.ctx.stroke(); }
    this.poly([P(-172, -64, 50), P(-138, -64, 50), P(-138, 64, 50), P(-172, 64, 50)], sh(1), st);
    this.poly([P(-160, 0, 55), P(-60, 20, 32), P(60, 21, 28), P(140, 17, 34), P(148, 10, 62), P(74, 21, 66), P(58, 21, 84), P(-20, 18, 82), P(-160, 3, 62)], sh(0.86), st);
    this.poly([P(140, 17, 34), P(140, -17, 34), P(148, -10, 62), P(148, 10, 62)], sh(0.95), st);
    this.poly([P(148, 10, 62), P(148, -10, 62), P(74, -21, 66), P(74, 21, 66)], sh(1.1), st); this.poly([P(74, 21, 66), P(74, -21, 66), P(58, -21, 84), P(58, 21, 84)], L.solid ? '#7fb2c9' : L.bg, st);
    this.poly([P(50, 21, 66), P(12, 20, 66), P(12, 20, 79), P(50, 21, 79)], L.solid ? '#7fb2c9' : L.bg, st);
    if (L.solid) this.poly([P(146, 14, 46), P(-150, 6, 56), P(-150, 6, 60), P(146, 14, 52)], L.planeTrim);
    this.line([P(30, 22, 36), P(34, 92, 86)], st, Math.max(1.5, 2.5 * this.scale));
    this.poly([P(10, -216, 89), P(68, -216, 89), P(72, 0, 86), P(68, 216, 89), P(10, 216, 89), P(4, 0, 86)], sh(1.1), st);
    for (const b of [-1, 1]) this.poly([P(12, b * 216, 89), P(67, b * 216, 89), P(67, b * 192, 89), P(12, b * 192, 89)], L.solid ? L.planeTrim : null, st);
    this.poly([P(-176, 0, 60), P(-132, 0, 60), P(-160, 0, 107), P(-180, 0, 107)], L.solid ? L.planeTrim : L.bg, st);
    const r = this.t * 0.4, tip = k => P(151, Math.cos(r) * 37 * k, 50 + Math.sin(r) * 37 * k); this.line([tip(-1), tip(1)], L.solid ? '#2a2c2f' : L.ink, Math.max(2, 4 * this.scale));
  }

  // ---- wiring diagram ------------------------------------------------------------
  ports(i) {
    const L = [], R = []; for (const w of this.rig.wires) { if (w.b === i && !L.includes(w.pb)) L.push(w.pb); if (w.a === i && !R.includes(w.pa)) R.push(w.pa); }
    return [L, R];
  }
  wiring() {
    const rig = this.rig, L = this.L, c = this.ctx, s = this.scale, W = 156, S = p => [this.ox + p[0] * s, this.oy + p[1] * s], sizes = {}, anchor = {};
    rig.gear.forEach((g, i) => {
      const n = this.node[g.id], [a, b] = this.ports(i), pic = this.tex[g.id] && !L.icons, top = pic ? 78 : 24, row = 14, h = L.icons ? 78 : top + Math.max(a.length, b.length, 1) * row + 4; sizes[g.id] = h;
      a.forEach((p, k) => { anchor[i + '<' + p] = L.icons ? [n.x + 50, n.y + 28] : [n.x, n.y + top + 7 + k * row]; });
      b.forEach((p, k) => { anchor[i + '>' + p] = L.icons ? [n.x + 106, n.y + 28] : [n.x + W, n.y + top + 7 + k * row]; });
    });
    rig.wires.forEach((w, i) => {
      if (!w.on || !rig.layers[w.kind]) return;
      const a = anchor[w.a + '>' + w.pa], b = anchor[w.b + '<' + w.pb], hot = [w.a, w.b].includes(rig.selected) || [w.a, w.b].includes(this.hover), A = S(a), B = S(b), fwd = b[0] > a[0] + 20;
      c.beginPath(); c.moveTo(A[0], A[1]);
      const power = ['ac', 'lv12', 'lv24', 'usb'].includes(w.kind), lane = ((i * 5) % 11 - 5) * 3.2;
      if (L.ortho) { const m = this.ox + (fwd ? (power ? a[0] + 26 : b[0] - 26) + lane : a[0] + 26 + lane) * s; c.lineTo(m, A[1]); if (!fwd) { const y = (A[1] + B[1]) / 2, m2 = this.ox + (b[0] - 22 + lane) * s; c.lineTo(m, y); c.lineTo(m2, y); c.lineTo(m2, B[1]); } else c.lineTo(m, B[1]); c.lineTo(B[0], B[1]); }
      else { const d = Math.max(50, Math.abs(b[0] - a[0]) * 0.45) * s; c.bezierCurveTo(A[0] + d, A[1], B[0] - d, B[1], B[0], B[1]); }
      c.strokeStyle = L.wire[w.kind]; c.lineWidth = (hot ? 3.4 : 1.8) * Math.max(0.7, Math.min(1.4, s)); c.globalAlpha = hot ? 1 : power ? 0.4 : 0.85; if (w.kind === 'spdif') c.setLineDash([6, 3]); c.stroke(); c.setLineDash([]);
      if (hot && rig.powered(w.a)) { c.setLineDash([3, 13]); c.lineDashOffset = -this.t * 45; c.strokeStyle = L.icons || L.rose ? '#000' : '#fff'; c.lineWidth = 1.5; c.stroke(); c.setLineDash([]); c.lineDashOffset = 0; }
      c.globalAlpha = 1;
    });
    rig.gear.forEach((g, i) => {
      const n = this.node[g.id], h = sizes[g.id], [x, y] = S([n.x, n.y]), on = rig.powered(i), hot = i === rig.selected || i === this.hover;
      c.save(); c.translate(x, y); c.scale(s, s);
      this.hits.push({ g: i, pts: [[x, y], [x + W * s, y], [x + W * s, y + h * s], [x, y + h * s]] });
      if (L.icons) { const f = '17px "MS Sans Serif", Geneva, Tahoma, sans-serif'; c.save(); c.translate(78, 0); c.scale(1.22, 1.22); this.icon(g, -23, 0, on); c.restore(); c.font = f; const tw = c.measureText(g.name).width + 6; c.fillStyle = hot ? '#000080' : '#fff'; c.fillRect(W / 2 - tw / 2, 57, tw, 19); this.text(g.name, W / 2, 67, hot ? '#fff' : '#000', 'center', f); c.restore(); return; }
      const col = L.one || (L.solid ? L.ink : this.color(g.cat));
      c.fillStyle = L.node; c.fillRect(0, 0, W, h); c.strokeStyle = hot ? (L.solid ? L.trim : '#fff') : L.solid ? L.nodeHead : col; c.lineWidth = hot ? 3 : 1; c.strokeRect(0, 0, W, h);
      if (L.nodeHead) { c.fillStyle = on ? L.nodeHead : '#8b8a80'; c.fillRect(0, 0, W, 19); } else this.line([[0, 19], [W, 19]], col, 1);
      this.text(g.name.length > 24 ? g.name.slice(0, 23) + '\u2026' : g.name, W / 2, 10, L.nodeHead ? L.nodeInk : on ? col : L.trim, 'center', L.solid ? '700 16px "Barlow Condensed", Arial, sans-serif' : `12px ${L.font.split('px ')[1]}`);
      const top = this.tex[g.id] ? 78 : 24; if (this.tex[g.id]) { c.fillStyle = '#000'; c.fillRect(42, 21, 72, 54); if (on || g.cat === 'tv') c.drawImage(this.tex[g.id].c, 42, 21, 72, 54); }
      const [a, b] = this.ports(i), pf = `12.5px ${L.font.split('px ')[1]}`; a.forEach((p, k) => this.text(p, 5, top + 7 + k * 14, L.ink, 'left', pf)); b.forEach((p, k) => this.text(p, W - 5, top + 7 + k * 14, L.ink, 'right', pf));
      c.restore();
    });
  }
  icon(g, x, y, on) { // 46 x 46, sixteen colors, thick black outlines
    const c = this.ctx, r = (a, b, w, h, f) => { c.fillStyle = f; c.fillRect(x + a, y + b, w, h); c.strokeStyle = '#000'; c.lineWidth = 1.5; c.strokeRect(x + a, y + b, w, h); }, o = (a, b, q, f) => { c.beginPath(); c.arc(x + a, y + b, q, 0, 7); c.fillStyle = f; c.fill(); c.strokeStyle = '#000'; c.lineWidth = 1.5; c.stroke(); };
    if (this.tex[g.id] && g.cat === 'tv') { r(3, 3, 40, 34, '#c0c0c0'); c.drawImage(this.tex[g.id].c, x + 7, y + 7, 32, 24); r(15, 38, 16, 6, '#808080'); }
    else if (g.cat === 'cam') { r(4, 12, 28, 18, '#c0c0c0'); r(32, 16, 9, 10, '#000080'); r(9, 6, 12, 6, '#808080'); this.line([[x + 18, y + 30], [x + 8, y + 45]], '#000', 2); this.line([[x + 18, y + 30], [x + 28, y + 45]], '#000', 2); if (on) o(9, 17, 2, '#f00'); }
    else if (g.cat === 'spk') { r(11, 2, 24, 42, '#808000'); o(23, 13, 6, '#404040'); o(23, 31, 9, '#404040'); o(23, 31, 3, '#c0c0c0'); }
    else if (g.cat === 'sub') { r(4, 4, 38, 38, '#404040'); o(23, 23, 14, '#808080'); o(23, 23, 5, '#ff0'); }
    else if (g.cat === 'mixer') { r(2, 6, 42, 36, '#0000ff'); for (let k = 0; k < 4; k++) { this.line([[x + 9 + k * 9, y + 11], [x + 9 + k * 9, y + 37]], '#fff', 2); r(5 + k * 9, 33 - this.rig.fader[k + 1] * 2.2, 8, 5, '#c0c0c0'); } }
    else if (g.cat === 'switch') { r(1, 12, 44, 22, '#00ffff'); for (let k = 0; k < 12; k++) r(4 + (k % 6) * 7, k < 6 ? 16 : 24, 5, 5, Object.values(this.rig.sel).includes(k + 1) ? '#f00' : '#fff'); }
    else if (g.cat === 'amp') { r(1, 10, 44, 26, '#808080'); r(12, 14, 22, 7, '#000'); o(8, 27, 4, '#c0c0c0'); o(38, 27, 4, '#c0c0c0'); if (on) r(14, 16, 12, 3, '#0f0'); }
    else if (g.cat === 'deck') { r(1, 14, 44, 18, '#808080'); r(5, 18, 20, 5, '#000'); r(30, 18, 11, 5, on ? '#00ffff' : '#000'); }
    else if (g.cat === 'xfmr') { r(6, 8, 34, 30, '#ffff00'); for (let k = 0; k < 3; k++) { o(17, 15 + k * 8, 4, '#f00'); o(29, 15 + k * 8, 4, '#f00'); } }
    else if (g.cat === 'mic') { o(23, 13, 9, '#808080'); r(19, 21, 8, 22, '#000'); }
    else if (g.cat === 'wall') { r(9, 2, 28, 42, '#fff'); for (const k of [8, 26]) { r(16, k, 3, 8, '#000'); r(27, k, 3, 8, '#000'); } }
    else if (g.cat === 'strip') { r(1, 16, 44, 14, '#fff'); for (let k = 0; k < 4; k++) r(5 + k * 9, 19, 6, 7, '#404040'); r(41, 20, 3, 6, on ? '#f00' : '#808080'); }
    else { r(6, 12, 34, 22, '#00ff00'); this.line([[x + 12, y + 23], [x + 32, y + 23]], '#000', 2); this.line([[x + 26, y + 18], [x + 33, y + 23], [x + 26, y + 28]], '#000', 2); }
  }

  // ---- window dressing ---------------------------------------------------------------
  cad(w, h) {
    const c = this.ctx, m = this.mouse, r = this.rig; if (m) { this.line([[m[0], 0], [m[0], h]], '#fff', 0.7); this.line([[0, m[1]], [w, m[1]]], '#fff', 0.7); c.strokeStyle = '#fff'; c.strokeRect(m[0] - 5, m[1] - 5, 10, 10); }
    const y = h - 74; this.line([[26, y], [26, y - 38]], '#fff', 1.5); this.line([[26, y], [64, y]], '#fff', 1.5); this.text('Y', 22, y - 48, '#fff'); this.text('X', 70, y, '#fff'); this.text('W', 32, y - 10, '#fff');
    this.text(`LAYER 0   ORTHO  SNAP   ${m && r.view === 'plan' ? ((m[0] - this.ox) / this.scale / 12).toFixed(2) + "', " + ((m[1] - this.oy) / this.scale / 12).toFixed(2) + "'" : 'MODEL'}`, 14, 14, '#fff');
    KINDS.filter(k => r.layers[k]).forEach((k, i) => { c.fillStyle = this.L.wire[k]; c.fillRect(14, 34 + i * 17, 10, 10); this.text(`E-${KIND_LABEL[k].toUpperCase()}`, 30, 39 + i * 17, this.L.wire[k]); });
  }
  winframe(w, h) {
    const c = this.ctx; c.fillStyle = '#000080'; c.fillRect(0, 0, w, 22); c.fillStyle = '#c0c0c0'; c.fillRect(1, 1, 20, 20); c.fillRect(w - 42, 1, 20, 20); c.fillRect(w - 21, 1, 20, 20); c.fillStyle = '#000'; c.fillRect(5, 9, 12, 4);
    this.poly([[w - 37, 8], [w - 27, 8], [w - 32, 14]], '#000'); this.poly([[w - 16, 14], [w - 6, 14], [w - 11, 8]], '#000');
    this.text(this.rig.view === 'wiring' ? 'Program Manager - [Demo Cousins]' : `ROOM.EXE - ${this.rig.m.venues[this.rig.venue].id.toUpperCase()}`, w / 2, 11.5, '#fff', 'center', '700 13px "MS Sans Serif", Geneva, Tahoma, sans-serif');
    c.strokeStyle = '#808080'; c.lineWidth = 3; c.strokeRect(1.5, 1.5, w - 3, h - 3);
  }
  compass(x, y) {
    const c = this.ctx, r = 54, col = '#24509b'; c.strokeStyle = col; c.lineWidth = 1.2; c.beginPath(); c.arc(x, y, r, 0, 7); c.stroke();
    for (let k = 0; k < 72; k++) { const a = k * Math.PI / 36, n = k % 6 === 0 ? 9 : 4; c.beginPath(); c.moveTo(x + Math.sin(a) * r, y - Math.cos(a) * r); c.lineTo(x + Math.sin(a) * (r - n), y - Math.cos(a) * (r - n)); c.stroke(); }
    for (let k = 0; k < 12; k += 3) { const a = k * Math.PI / 6; this.text(String(k * 3), x + Math.sin(a) * (r - 18), y - Math.cos(a) * (r - 18), col, 'center'); }
    this.text('KJGG', x, y - 6, '#a3195b', 'center', this.L.head); this.text('49 L 32', x, y + 10, '#a3195b', 'center');
  }
  pick(x, y) {
    for (let i = this.hits.length - 1; i >= 0; i--) { const p = this.hits[i].pts; let hit = false; for (let a = 0, b = p.length - 1; a < p.length; b = a++) if ((p[a][1] > y) !== (p[b][1] > y) && x < (p[b][0] - p[a][0]) * (y - p[a][1]) / (p[b][1] - p[a][1]) + p[a][0]) hit = !hit; if (hit) return this.hits[i].g; }
    return -1;
  }
}
