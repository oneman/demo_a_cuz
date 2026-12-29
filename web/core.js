// The rig itself: power, signal tracing, mistakes, people and the console.
// No drawing in here. xcb/core.c is the same program in C, and tests/parity.sh
// feeds both the same commands and compares every line they print.

const KIND_LABEL = { ac: '120V', lv12: '12V AC', lv24: '24V AC', usb: '5V USB', video: 'video', vga: 'VGA', audio: 'audio', spdif: 'S/PDIF', spk: 'speaker' };
const KINDS = Object.keys(KIND_LABEL);
const POWER_KINDS = ['ac', 'lv12', 'lv24', 'usb'];
const COWGIRLS = ['Dusty', 'Annie', 'Belle', 'June', 'Jolene', 'Calamity', 'Rosie', 'Sadie', 'Cassidy', 'Montana', 'Cheyenne', 'Dallas'];
const AVR_INPUTS = { sat: 'opt1', vcr: 'a_vcr', dvd: 'coax1', aux: 'a_aux' };

function portKind(p) {
  if (/^(in\d+|out[A-D]|vin|vout|mon|dvr|v_.*)$/.test(p)) return 'video';
  if (p === 'vga') return 'vga';
  if (/^(opt|coax)/.test(p)) return 'spdif';
  if (/^(fl|fr|sl|sr|bl|br|spk|inl|inr|outl|outr)$/.test(p)) return 'spk';
  if (/^(aout|ain|ch\d|main|rec|line|sub|a_.*)$/.test(p)) return 'audio';
  if (p === '24v' || /^[a-h]$/.test(p)) return 'lv24';
  if (p === '12v') return 'lv12';
  if (p === '5v') return 'usb';
  return 'ac';
}

class Rig {
  constructor(model) {
    this.m = model;
    this.gear = model.gear;
    this.idx = {};
    this.gear.forEach((g, i) => { this.idx[g.id] = i; });
    this.lines = [];
    this.quiet = 0;
    this.seed = 1998;
    this.look = 'party'; this.view = 'room'; this.labels = true; this.sound = false;
    this.layers = Object.fromEntries(KINDS.map(k => [k, true]));
    this.selected = -1; this.wantQuit = false; this.quad = 0; this.rofl = 0; this.flash = '';
    this.venue = 0; this.mode = ''; this.crew = 1; this.done = model.checklist.map(() => false);
    this.fault = model.mistakes.map(() => false);
    this.gremlin = model.gremlins.map(() => 0);
    this.oopsCount = 0;
    this.mistakes = true; this.autofix = true;
    this.people = []; this.cowgirls = 0; this.drones = 0; this.time = 0; this.oopsAt = 9; this.fixAt = 0; this.jamAt = 0;
    this.job = null; this.fixJob = null;
    this.reset();
  }

  reset() {
    this.setVenue(0);
    this.fault.fill(false); this.gremlin.fill(0);
    this.factory();
    this.cam = {};
    for (const g of this.gear) if (g.cat === 'cam') this.cam[g.id] = { aim: 'party', zoom: 1, rot: 0, gain: 1.06, hue: g.color ? 14 : 0 };
    this.setCowgirls(3); this.drones = 2;
    this.run('config cousins');
  }
  factory() {
    this.wires = this.m.wires.map(([kind, from, to]) => this.wire(kind, from, to, true));
    this.on = this.gear.map(() => true);
    this.trip = this.m.circuits.map(() => false);
    this.sel = { A: 1, B: 2, C: 4, D: 3 };
    this.avr = 'sat'; this.hcd = 'opt'; this.vol = 45; this.hvol = 25;
    this.fader = [0, 7, 0, 0, 0];
    this.play = { vcr: true, tosh: false, hcd: false };
  }
  wire(kind, from, to, on) {
    const [a, pa] = from.split('.'), [b, pb] = to.split('.');
    return { kind, a: this.idx[a], pa, b: this.idx[b], pb, on };
  }
  rnd(n) { this.seed = (Math.imul(this.seed, 1103515245) + 12345) & 0x7fffffff; return (this.seed >>> 8) % n; }

  // ---- power ----------------------------------------------------------------
  feed(g) { return this.wires.find(w => w.on && w.b === g && POWER_KINDS.includes(w.kind)); }
  circuitOf(g) {
    for (let n = 0; n < 8; n++) {
      const c = this.gear[g].circuit;
      if (c) return this.m.circuits.findIndex(x => x.id === c);
      const w = this.feed(g); if (!w) return -1;
      g = w.a;
    }
    return -1;
  }
  passive(g) { return ['spk', 'mic'].includes(this.gear[g].cat); }
  powered(g) {
    if (!this.on[g]) return false;
    if (this.passive(g)) return true;
    for (let n = 0; n < 8; n++) {
      if (!this.on[g]) return false;
      const c = this.gear[g].circuit;
      if (c) return !this.trip[this.m.circuits.findIndex(x => x.id === c)];
      const w = this.feed(g); if (!w) return false;
      g = w.a;
    }
    return false;
  }
  load(c) {
    let watts = c === 0 && this.faultOn('coffee') ? 1500 : 0;
    this.gear.forEach((g, i) => { if (g.watts && this.powered(i) && this.circuitOf(i) === c) watts += g.watts; });
    return watts;
  }
  checkBreakers() {
    this.m.circuits.forEach((c, i) => {
      if (!this.trip[i] && this.load(i) > c.amps * 120) {
        this.say(`*** CLUNK. Breaker ${c.id} tripped: ${this.load(i)} W on a ${c.amps} A circuit.`);
        this.trip[i] = true;
      }
    });
  }

  // ---- signals --------------------------------------------------------------
  into(g, port, kinds) { return this.wires.find(w => w.on && w.b === g && w.pb === port && kinds.includes(w.kind)); }
  // What picture reaches this input? Returns {src, bad, path}.
  videoIn(g, port, depth = 0) {
    const w = this.into(g, port, ['video', 'vga']);
    if (!w || depth > 12) return { src: -1, bad: false, path: [] };
    const r = this.videoOut(w.a, w.pa, depth + 1);
    r.path.unshift(`${this.gear[w.a].id}.${w.pa}`);
    if (port === 'vga' && (w.kind !== 'vga' || (this.faultOn('vga') && this.gear[g].id === '7dw'))) r.bad = true;
    return r;
  }
  videoOut(g, port, depth) {
    const id = this.gear[g].id, cat = this.gear[g].cat, none = { src: -1, bad: false, path: [] };
    if (!this.powered(g)) return none;
    if (cat === 'cam') return { src: g, bad: false, path: [] };
    if (id === 'vcr') {
      if (this.play.vcr) return { src: g, bad: this.faultOn('rca'), path: [] };
      return this.videoIn(g, 'vin', depth);
    }
    if (id === 'tosh' || id === 'hcd') return { src: g, bad: false, path: [] };
    if (cat === 'switch') return this.videoIn(g, 'in' + this.sel[port.slice(3)], depth);
    if (id === 'avr') return this.videoIn(g, 'v_' + this.avr, depth);
    if (cat === 'tv' || cat === 'conv') return this.videoIn(g, 'vin', depth);
    return none;
  }
  screenPort(g) { return ['7dw', 'q71'].includes(this.gear[g].id) ? 'vga' : 'vin'; }
  screen(g) {
    if (!this.powered(g)) return { src: -1, bad: false, path: [], off: true };
    return this.videoIn(g, this.screenPort(g));
  }

  audioIn(g, port, level, depth, list) {
    const w = this.into(g, port, ['audio', 'spdif', 'spk']);
    if (w && depth < 12 && level > 0) this.audioOut(w.a, w.pa, level, depth + 1, list);
  }
  audioOut(g, port, level, depth, list) {
    const id = this.gear[g].id;
    if (id === 'psw') return this.audioIn(g, port === 'outl' ? 'inl' : 'inr', level, depth, list);
    if (!this.powered(g)) return;
    if (id === 'vcr') { if (this.play.vcr) list.push([this.faultOn('rca') ? '60 Hz buzz' : 'JVC tape', level]); }
    else if (id === 'tosh') { if (this.play.tosh) list.push(['Toshiba disc', level]); }
    else if (id === 'jvc') list.push(['camcorder mic', level]);
    else if (id === 'mic') list.push(['party mic', level]);
    else if (id === 'mixer') for (let c = 1; c <= 4; c++) this.audioIn(g, 'ch' + c, Math.trunc(level * this.fader[c] / 10), depth, list);
    else if (id === 'adc1' || id === 'adc2') this.audioIn(g, 'ain', level, depth, list);
    else if (id === 'avr') this.audioIn(g, AVR_INPUTS[this.avr], Math.trunc(level * this.vol / 98), depth, list);
    else if (id === 'hcd') {
      const l = Math.trunc(level * this.hvol / 50);
      if (this.hcd === 'disc') { if (this.play.hcd && l > 0) list.push(['Sony disc', l]); }
      else this.audioIn(g, 'opt', l, depth, list);
    }
  }
  hear(g) {
    const list = [], id = this.gear[g].id;
    if (!this.powered(g)) return list;
    this.audioIn(g, id === 'psw' ? 'inl' : this.gear[g].cat === 'sub' ? 'line' : 'spk', 100, 0, list);
    return list;
  }

  // ---- mistakes -------------------------------------------------------------
  faultOn(id) { return this.fault[this.m.mistakes.findIndex(x => x.id === id)]; }
  oops(i) {
    const f = this.m.mistakes[i];
    if (this.fault[i]) return;
    this.fault[i] = true; this.oopsCount++;
    this.say(`*** Carlton ${f.did}.`);
    if (f.id === 'tripod' && this.cam.pelco) this.cam.pelco.rot += 27;
    if (f.id === 'remote') this.sel.B = 9 + this.rnd(4);
    if (f.id === 'tape') this.play.vcr = false;
    if (f.id === 'crash') this.on[this.idx.emer] = false;
    if (f.id === 'howl') this.fader[4] = 9;
    this.checkBreakers();
  }
  repair(i) {
    const f = this.m.mistakes[i];
    if (!this.fault[i]) return;
    this.fault[i] = false;
    this.say(`+++ Fixed: ${f.title}. ${f.fix}`);
    if (f.id === 'coffee') this.trip.fill(false);
    if (f.id === 'tripod' && this.cam.pelco) this.cam.pelco.rot -= 27;
    if (f.id === 'remote') this.sel.B = 2;
    if (f.id === 'tape') this.play.vcr = true;
    if (f.id === 'crash') this.on[this.idx.emer] = true;
    if (f.id === 'howl') this.fader[4] = 0;
  }
  gremlinHit() {
    const k = this.rnd(this.gremlin.length), what = this.m.gremlins[k];
    this.gremlin[k]++; this.oopsCount++;
    let detail = '';
    if (what.id === 'cable') {
      const w = this.wires[this.rnd(this.wires.length)]; w.on = false;
      detail = this.wireText(w);
    } else if (what.id === 'switch') {
      const ids = ['trin', 'emer', 'plas', '7dw', 'q71', 'mixer', 'sw', 'avr', 'rw12', 'vcr'], id = ids[this.rnd(ids.length)];
      this.on[this.idx[id]] = false; detail = this.gear[this.idx[id]].name;
    } else if (what.id === 'aim') {
      const ids = Object.keys(this.cam), id = ids[this.rnd(ids.length)];
      this.cam[id].rot = this.rnd(180) - 90; detail = `${id} is at ${this.cam[id].rot} degrees`;
    } else if (what.id === 'button') {
      const b = 'ABCD'[this.rnd(4)]; this.sel[b] = 1 + this.rnd(12); detail = `output ${b} is on input ${this.sel[b]}`;
    } else { this.vol = 98; detail = 'Denon at 98'; }
    this.say(`*** Carlton ${what.did}: ${detail}.`);
  }
  fixAll() {
    let n = 0;
    this.fault.forEach((f, i) => { if (f) { this.repair(i); n++; } });
    const g = this.gremlin.reduce((a, b) => a + b, 0);
    if (g) { this.gremlin.fill(0); this.factory(); n += g; this.say(`+++ Put back ${g} loose cables, switches and knobs.`); }
    this.trip.fill(false);
    return n;
  }

  // ---- people ---------------------------------------------------------------
  setVenue(v) {
    this.venue = v;
    const s = this.m.venues[v].shift;
    this.people = this.m.people.map(p => ({ id: p.id, name: p.name, h: p.h, w: p.w, color: p.color, x: p.at[0] + s[0], y: p.at[1] + s[1], tx: p.at[0] + s[0], ty: p.at[1] + s[1], say: '', sayT: 0 }));
    this.job = this.fixJob = null;
  }
  setCowgirls(n) { this.cowgirls = Math.max(0, Math.min(COWGIRLS.length, n)); }
  person(id) { return this.people.find(p => p.id === id); }
  speak(p, text) { p.say = text; p.sayT = 5; }
  walk(p, dt, speed) {
    const dx = p.tx - p.x, dy = p.ty - p.y, d = Math.hypot(dx, dy);
    if (d < 1) return true;
    const s = Math.min(1, speed * dt / d); p.x += dx * s; p.y += dy * s;
    return false;
  }
  tick(dt) {
    this.time += dt;
    const shift = this.m.venues[this.venue].shift, carl = this.person('carlton'), ryan = this.person('ryan'), larry = this.person('larry');
    const wild = this.mode === 'carlton';
    for (const p of this.people) if (p.sayT > 0) p.sayT -= dt;
    this.rofl = Math.max(0, this.rofl - dt); this.quad = Math.max(0, this.quad - dt);
    if (this.time % 23 < dt) { const says = this.m.people.find(p => p.id === 'larry').says; this.speak(larry, says[this.rnd(says.length)]); }
    if (this.mode === 'ryan' && this.jamAt && this.time > this.jamAt) { this.run('jam'); }
    if (this.mistakes) {
      if (!this.job && this.time > this.oopsAt) {
        const free = this.fault.map((f, i) => f ? -1 : i).filter(i => i >= 0);
        if (wild && (!free.length || this.rnd(3) === 0)) { this.gremlinHit(); this.oopsAt = this.time + 3; } else if (free.length) {
          this.job = { i: free[this.rnd(free.length)] };
          const at = this.m.mistakes[this.job.i].at; carl.tx = at[0] + shift[0]; carl.ty = at[1] + shift[1];
        }
      }
      if (this.job && this.walk(carl, dt, wild ? 130 : 45)) {
        this.oops(this.job.i); this.job = null;
        const says = this.m.people.find(p => p.id === 'carlton').says; this.speak(carl, says[this.rnd(says.length)]);
        this.oopsAt = this.time + (wild ? 3 : 18);
      }
    }
    if (this.autofix && !wild) {
      const i = this.fault.indexOf(true);
      if (!this.fixJob && i >= 0) {
        if (!this.fixAt) this.fixAt = this.time + 9;
        else if (this.time > this.fixAt) { this.fixJob = { i }; const at = this.m.mistakes[i].at; ryan.tx = at[0] + shift[0] + 14; ryan.ty = at[1] + shift[1] + 10; }
      }
      if (this.fixJob && this.walk(ryan, dt, 60)) {
        this.repair(this.fixJob.i); this.fixJob = null; this.fixAt = 0;
        const says = this.m.people.find(p => p.id === 'ryan').says; this.speak(ryan, says[this.rnd(says.length)]);
        const home = this.m.people.find(p => p.id === 'ryan').at; ryan.tx = home[0] + shift[0]; ryan.ty = home[1] + shift[1];
      } else if (!this.fixJob) this.walk(ryan, dt, 60);
    }
  }

  // ---- checklist ------------------------------------------------------------
  verify(rule) { // 1 good, 0 not yet, -1 nothing to measure
    if (!rule) return -1;
    const [verb, a, b] = rule.split(' ');
    if (verb === 'wired') return +this.wires.every(w => w.on || w.kind !== a || (b && this.gear[w.a].id !== b && this.gear[w.b].id !== b));
    if (verb === 'off') return +(this.vol === 0 && this.fader.every(f => !f));
    if (verb === 'power') return +this.powered(this.idx[a]);
    if (verb === 'load') return +this.m.circuits.every((c, i) => !this.trip[i] && this.load(i) > 0 && this.load(i) <= c.amps * 120);
    if (verb === 'signal') return +this.gear.every((g, i) => g.cat !== 'tv' || (a !== 'all' && a !== g.id) || (this.screen(i).src >= 0 && !this.screen(i).bad));
    if (verb === 'hear') return +this.gear.every((g, i) => !['spk', 'sub'].includes(g.cat) || (a !== 'all' && a !== g.id) || this.hear(i).length > 0);
    if (verb === 'clean') return +(!this.fault.includes(true) && !this.trip.includes(true) && this.wires.every(w => w.on));
    return 0;
  }
  stepState(i) { // 0 to do, 1 done, 2 was done but has come undone
    if (!this.done[i]) return 0;
    const rule = this.m.checklist[i].verify;
    return this.verify(rule) === 0 && !rule.startsWith('off') ? 2 : 1;
  }
  stepMinutes(s) { return s.split ? Math.ceil(s.min / this.crew) : s.min; }
  nextStep() { return this.done.indexOf(false); }
  minutesLeft() { return this.m.checklist.reduce((t, s, i) => t + (this.done[i] ? 0 : this.stepMinutes(s)), 0); }
  minutesTotal() { return this.m.checklist.reduce((t, s) => t + this.stepMinutes(s), 0); }
  hm(min) { return `${Math.trunc(min / 60)} h ${String(min % 60).padStart(2, '0')} min`; }

  // ---- console --------------------------------------------------------------
  say(s) { if (this.lines.length > 600) this.lines.splice(0, 200); this.lines.push(s); this.flash = s; }
  out(s) { if (!this.quiet) this.say(s); }
  find(id) {
    if (!id) return -1;
    if (id in this.idx) return this.idx[id];
    const hits = this.gear.map((g, i) => g.id.startsWith(id) ? i : -1).filter(i => i >= 0);
    return hits.length === 1 ? hits[0] : -1;
  }
  wireText(w) { return `${KIND_LABEL[w.kind]}: ${this.gear[w.a].id}.${w.pa} > ${this.gear[w.b].id}.${w.pb}`; }
  screenText(i) {
    const s = this.screen(i), g = this.gear[i];
    if (s.off) return `${g.id}: no power`;
    if (s.src < 0) return `${g.id}: no signal`;
    return `${g.id}: ${this.gear[s.src].id}${s.bad ? ' (scrambled)' : ''}  [${s.path.join(' < ')}]`;
  }
  hearText(i) {
    const l = this.hear(i);
    return `${this.gear[i].id}: ${l.length ? l.map(([n, v]) => `${n} ${v}%`).join(' + ') : 'silent'}`;
  }
  exec(line) { this.say(']' + line); this.run(line); }
  script(list) { this.quiet++; for (const c of list) this.run(c); this.quiet--; }

  run(line) {
    const [cmd = '', a = '', b = '', c = ''] = line.trim().split(/\s+/).map((t, i) => i ? t : t.toLowerCase());
    const lo = a.toLowerCase(), out = s => this.out(s), num = (s, lo, hi, d) => { const n = parseFloat(s); return Number.isFinite(n) ? Math.max(lo, Math.min(hi, n)) : d; };
    const onoff = (s, was) => s === 'on' ? true : s === 'off' ? false : !was;
    const g = this.find(lo), G = g >= 0 ? this.gear[g] : null;
    const bad = () => out(`No gear called "${a}". Try: list gear`);
    switch (cmd) {
      case '': return;
      case 'help':
        out('LOOK AROUND  list [gear|wires|cams|screens|speakers|people|mistakes|configs|looks|venues|ideas]   info ID   trace SCREEN   hear   power   check');
        out('VIDEO        route A-D 1-12   aim CAM SCREEN|party   zoom CAM 1.1   rot CAM 30   gain CAM 1.1   hue CAM 20');
        out('AUDIO        fader 1-4 0-10   vol 0-98   hvol 0-50   avr sat|vcr|dvd|aux   hcd disc|opt   play|stop vcr|tosh|hcd   sound');
        out('PATCHING     plug KIND|all [ID]   unplug KIND|ID|all   patch FROM.JACK TO.JACK   on|off ID|all   reset');
        out('PEOPLE       cowgirls N   drones N   say WHO WORDS   mistakes on|off   oops [NAME]   fix [NAME]   autofix on|off');
        out('MODES        mode larry|ryan|carlton   checklist   next   skip   crew N   jam');
        out('SCREEN       look NAME   view room|plan|wiring   venue house|airport   config NAME   layer KIND on|off   labels   clear   quit');
        return;
      case 'list': return this.list(lo);
      case 'info': {
        if (!G) return bad();
        out(`${G.name}  (${G.maker ? G.maker + ' ' : ''}${G.model})`);
        out(`  ${G.w} x ${G.d} x ${G.h} in, ${G.watts} W, ${this.powered(g) ? 'powered' : 'not powered'}`);
        out(`  Controls: ${G.controls}`);
        out(`  ${G.note}`);
        for (const w of this.wires) if (w.a === g || w.b === g) out(`  ${w.on ? '' : '(unplugged) '}${this.wireText(w)}`);
        this.selected = g; return;
      }
      case 'select': this.selected = g; return;
      case 'trace':
        if (!G || G.cat !== 'tv') return out('Trace which screen? trin, emer, plas, 7dw or q71');
        return out(this.screenText(g));
      case 'hear': this.gear.forEach((x, i) => { if (['spk', 'sub'].includes(x.cat)) out(this.hearText(i)); }); return;
      case 'power':
        this.m.circuits.forEach((x, i) => { const w = this.load(i); out(`Circuit ${x.id} (${x.what}): ${w} W, ${(w / 120).toFixed(1)} A of ${x.amps} A${this.trip[i] ? '  TRIPPED' : ''}`); });
        return;
      case 'check': return this.check();
      case 'route': {
        const o = a.toUpperCase(), n = Math.trunc(num(b, 1, 12, 0));
        if (!'ABCD'.includes(o) || !o || !n) return out('route A-D 1-12');
        this.sel[o] = n; const w = this.into(this.idx.sw, 'in' + n, ['video']);
        return out(`Output ${o} is on input ${n}: ${w ? this.gear[w.a].name : 'nothing plugged in'}`);
      }
      case 'aim': case 'zoom': case 'rot': case 'gain': case 'hue': {
        if (!G || G.cat !== 'cam') return out(`Which camera? ${Object.keys(this.cam).join(', ')}`);
        const cam = this.cam[G.id];
        if (cmd === 'aim') {
          const t = this.find(b.toLowerCase());
          if (b !== 'party' && (t < 0 || this.gear[t].cat !== 'tv')) return out('Aim at a screen or at party');
          cam.aim = b === 'party' ? 'party' : this.gear[t].id;
          return out(`${G.name} is looking at ${cam.aim}`);
        }
        const wide = this.mode === 'ryan';
        if (cmd === 'zoom') cam.zoom = num(b, 0.3, wide ? 8 : 4, cam.zoom);
        if (cmd === 'rot') cam.rot = num(b, -360, 360, cam.rot);
        if (cmd === 'gain') cam.gain = num(b, 0, wide ? 3 : 1.6, cam.gain);
        if (cmd === 'hue') cam.hue = num(b, -180, 180, cam.hue);
        return out(`${G.name}: zoom ${cam.zoom.toFixed(2)}, rot ${cam.rot.toFixed(0)}, gain ${cam.gain.toFixed(2)}, hue ${cam.hue.toFixed(0)}`);
      }
      case 'fader': {
        const n = Math.trunc(num(a, 1, 4, 0)); if (!n) return out('fader 1-4 0-10');
        this.fader[n] = Math.trunc(num(b, 0, 10, 0)); return out(`Fader ${n} at ${this.fader[n]}`);
      }
      case 'vol': this.vol = Math.trunc(num(a, 0, 98, this.vol)); return out(`Denon volume ${this.vol}`);
      case 'hvol': this.hvol = Math.trunc(num(a, 0, 50, this.hvol)); return out(`Sony volume ${this.hvol}`);
      case 'avr': if (!(lo in AVR_INPUTS)) return out('avr sat|vcr|dvd|aux'); this.avr = lo; return out(`Denon input: ${lo}`);
      case 'hcd': if (lo !== 'disc' && lo !== 'opt') return out('hcd disc|opt'); this.hcd = lo; return out(`Sony function: ${lo}`);
      case 'play': case 'stop':
        if (!(lo in this.play)) return out(`${cmd} vcr|tosh|hcd`);
        this.play[lo] = cmd === 'play'; return out(`${G.name}: ${cmd}`);
      case 'on': case 'off': {
        const v = cmd === 'on';
        if (lo === 'all') { this.gear.forEach((x, i) => { if (x.cat !== 'wall' && x.cat !== 'spk') this.on[i] = v; }); return out(`Every switch ${cmd}`); }
        if (lo === 'speakers') { this.gear.forEach((x, i) => { if (x.cat === 'spk') this.on[i] = v; }); return out(`Speakers ${cmd}`); }
        if (!G) return bad();
        this.on[g] = v; this.checkBreakers(); return out(`${G.name} ${cmd}`);
      }
      case 'plug': case 'unplug': {
        const v = cmd === 'plug'; let n = 0; const only = this.find(b.toLowerCase());
        if (!a || (lo !== 'all' && !KINDS.includes(lo) && !G)) return out(`${cmd} KIND|ID|all   kinds: ${KINDS.join(' ')}`);
        for (const w of this.wires) if ((lo === 'all' || w.kind === lo || (!KINDS.includes(lo) && (w.a === g || w.b === g))) && (!b || w.a === only || w.b === only) && w.on !== v) { w.on = v; n++; }
        this.checkBreakers();
        return out(`${n} cable${n === 1 ? '' : 's'} ${v ? 'plugged in' : 'pulled'}`);
      }
      case 'patch': {
        const [ga, pa] = a.split('.'), [gb, pb] = b.split('.'), A = this.find(ga.toLowerCase()), B = this.find((gb || '').toLowerCase());
        if (A < 0 || B < 0 || !pa || !pb) return out('patch FROM.JACK TO.JACK   for example: patch pelco.vout plas.vin');
        const ka = portKind(pa), kb = portKind(pb);
        for (const w of this.wires) if (w.on && w.b === B && w.pb === pb) { w.on = false; out(`Pulled ${this.wireText(w)}`); }
        const w = { kind: ka, a: A, pa, b: B, pb, on: true };
        if (this.wires.length > 180) return out('Out of cable.');
        this.wires.push(w); out(`Patched ${this.wireText(w)}`);
        if (ka !== kb && this.mode !== 'ryan') out(`WARNING: that is ${KIND_LABEL[ka]} into a ${KIND_LABEL[kb]} jack.`);
        return;
      }
      case 'mistakes': this.mistakes = onoff(lo, this.mistakes); this.job = null; if (!this.mistakes) this.fixAll(); this.oopsAt = this.time + 6; return out(`Mistakes ${this.mistakes ? 'on. Watch Carlton.' : 'off. Carlton is getting snacks.'}`);
      case 'autofix': this.autofix = onoff(lo, this.autofix); this.fixJob = null; this.fixAt = 0; return out(`Ryan ${this.autofix ? 'fixes things' : 'leaves it broken'}`);
      case 'oops': {
        let i = this.m.mistakes.findIndex(x => x.id === lo);
        if (a && i < 0) return out('No such mistake. Try: list mistakes');
        if (i < 0) i = this.rnd(this.fault.length);
        return this.oops(i);
      }
      case 'fix': {
        const i = this.m.mistakes.findIndex(x => x.id === lo);
        if (i >= 0) return this.repair(i);
        const n = this.fixAll(); return out(n ? `${n} fixed.` : 'Nothing is broken.');
      }
      case 'cowgirls': this.setCowgirls(Math.trunc(num(a, 0, 12, this.cowgirls + 1))); return out(this.cowgirls ? `${this.cowgirls} cowgirl${this.cowgirls === 1 ? '' : 's'} on the floor: ${COWGIRLS.slice(0, this.cowgirls).join(', ')}` : 'The dance floor is empty.');
      case 'drones': case 'drone':
        this.drones = Math.trunc(num(a, 0, 8, Math.min(8, this.drones + 1))); out(`${this.drones} quadrotors up`);
        if (this.venue === 1 && this.drones) out('Larry: indoors only, doors shut. This is an airport.');
        return;
      case 'rofl': this.rofl = 12; this.drones = Math.max(this.drones, 4);
        for (const s of ['  ROFL:ROFL:LOL:ROFL:ROFL', '          ____^____', ' L     __/      [] \\', 'LOL===__            \\', ' L      \\____________]', '           I     I', '         ------------/']) out(s);
        return;
      case 'quad': this.quad = 30; return out('QUAD DAMAGE. Camera gain x4 for 30 seconds.');
      case 'god': return out('Carlton already thinks he is.');
      case 'noclip': return out('Do not walk through the plasma.');
      case 'say': { const p = this.person(lo); if (!p) return out('say ryan|larry|carlton WORDS'); const t = line.trim().split(/\s+/).slice(2).join(' '); this.speak(p, t); return out(`${p.name}: ${t}`); }
      case 'config': {
        const s = this.m.configs.find(x => x.id === lo);
        if (!s) return out(`config ${this.m.configs.map(x => x.id).join('|')}`);
        this.script(s.run); return out(`${s.id}: ${s.about}`);
      }
      case 'mode': {
        const s = this.m.modes.find(x => x.id === lo);
        if (lo === 'off' || lo === 'party') { this.mode = ''; this.jamAt = 0; this.script(['fix all', 'factory', 'config cousins', 'autofix on', 'mistakes on']); return out('Party mode. Carlton breaks it, Ryan fixes it.'); }
        if (!s) return out('mode larry|ryan|carlton|off');
        this.mode = s.id; this.jamAt = 0; this.oopsCount = 0; this.script(s.run); return out(`${s.name}: ${s.about}`);
      }
      case 'cold': for (const w of this.wires) w.on = false; this.on = this.gear.map(x => ['wall', 'spk'].includes(x.cat)); this.play = { vcr: false, tosh: false, hcd: false }; this.vol = this.hvol = 0; this.fader.fill(0); this.done.fill(false); return out('Cold and dark. Everything is unplugged.');
      case 'factory': this.factory(); return out('Every cable back where the wiring list says.');
      case 'reset': this.mode = ''; this.jamAt = 0; this.mistakes = this.autofix = true; this.reset(); return out('Back to the start.');
      case 'jam': {
        const outs = ['A', 'B', 'C', 'D'], tvs = ['trin', 'emer', 'plas', 'q71'];
        for (const o of outs) this.sel[o] = 1 + this.rnd(5);
        for (const id of Object.keys(this.cam)) Object.assign(this.cam[id], { aim: tvs[this.rnd(4)], rot: this.rnd(120) - 60, zoom: 0.9 + this.rnd(35) / 100, hue: this.gear[this.idx[id]].color ? this.rnd(50) - 25 : 0 });
        if (this.mode === 'ryan') this.jamAt = this.time + 15;
        return out(`Jam: A${this.sel.A} B${this.sel.B} C${this.sel.C} D${this.sel.D}`);
      }
      case 'crew': this.crew = Math.trunc(num(a, 1, 6, this.crew)); return out(`Crew of ${this.crew}: ${this.hm(this.minutesTotal())} start to finish`);
      case 'checklist':
        this.m.checklist.forEach((s, i) => { out(`${String(i + 1).padStart(2)} [${' x!'[this.stepState(i)]}] ${String(this.stepMinutes(s)).padStart(2)} min  ${s.do}`); });
        return out(`${this.hm(this.minutesLeft())} left of ${this.hm(this.minutesTotal())}, crew of ${this.crew}`);
      case 'next': case 'skip': {
        const i = this.nextStep(); if (i < 0) return out('Checklist complete. Doors can open.');
        const s = this.m.checklist[i];
        if (cmd === 'next') this.script(s.run);
        this.done[i] = true; const v = this.verify(s.verify);
        out(`${i + 1}. ${s.do} ${cmd === 'skip' ? 'SKIPPED' : v === 1 ? 'CHECKED' : v === 0 ? 'NOT RIGHT YET' : 'DONE BY HAND'}`);
        return out(`   ${s.why}`);
      }
      case 'look': if (!this.m.looks.some(x => x.id === lo)) return out(`look ${this.m.looks.map(x => x.id).join('|')}`); this.look = lo; return out(`Look: ${lo}`);
      case 'view': if (!['room', 'plan', 'wiring'].includes(lo)) return out('view room|plan|wiring'); this.view = lo; return out(`View: ${lo}`);
      case 'venue': { const v = this.m.venues.findIndex(x => x.id === lo); if (v < 0) return out('venue house|airport'); this.setVenue(v); return out(`${this.m.venues[v].name}. ${this.m.venues[v].about}`); }
      case 'layer': if (lo === 'all') { for (const k of KINDS) this.layers[k] = onoff(b, false); } else if (KINDS.includes(lo)) this.layers[lo] = onoff(b, this.layers[lo]); else return out(`layer ${KINDS.join('|')}|all on|off`); return out(`Layers: ${KINDS.filter(k => this.layers[k]).join(' ') || 'none'}`);
      case 'labels': this.labels = onoff(lo, this.labels); return out(`Labels ${this.labels ? 'on' : 'off'}`);
      case 'sound': this.sound = onoff(lo, this.sound); return out(`Sound ${this.sound ? 'on' : 'off'}`);
      case 'clear': this.lines.length = 0; return;
      case 'quit': case 'exit': this.wantQuit = true; return out('Amps off first.');
      default: return out(`Unknown command "${cmd}". Try: help`);
    }
  }

  list(what) {
    const out = s => this.out(s), pad = (s, n) => String(s).padEnd(n);
    switch (what) {
      case '': case 'gear': this.gear.forEach((g, i) => out(`${pad(g.id, 8)}${this.powered(i) ? ' ' : '-'} ${pad(g.model, 26)} ${g.name}`)); return;
      case 'wires': this.wires.forEach((w, i) => out(`${String(i + 1).padStart(3)} ${w.on ? ' ' : '-'} ${this.wireText(w)}`)); return;
      case 'cams': case 'cameras': for (const [id, c] of Object.entries(this.cam)) out(`${pad(id, 8)} aim ${pad(c.aim, 6)} zoom ${c.zoom.toFixed(2)} rot ${c.rot.toFixed(0)}`); return;
      case 'screens': this.gear.forEach((g, i) => { if (g.cat === 'tv') out(this.screenText(i)); }); return;
      case 'speakers': return this.run('hear');
      case 'people':
        for (const p of this.m.people) out(`${pad(p.name, 8)} ${p.age}, ${p.build}`);
        for (let i = 0; i < this.cowgirls; i++) out(`${pad(COWGIRLS[i], 8)} cowgirl`);
        return;
      case 'mistakes': this.m.mistakes.forEach((f, i) => out(`${pad(f.id, 9)}${this.fault[i] ? '*' : ' '} ${f.title}`)); return;
      case 'configs': for (const c of this.m.configs) out(`${pad(c.id, 9)} ${c.about}`); return;
      case 'looks': for (const c of this.m.looks) out(`${pad(c.id, 10)} ${c.about}`); return;
      case 'venues': for (const v of this.m.venues) out(`${pad(v.id, 8)} ${v.name}`); return;
      case 'ideas': case 'parts': for (const x of this.m.ideas) out(`${x.part}: ${x.why}`); return;
      default: out('list gear|wires|cams|screens|speakers|people|mistakes|configs|looks|venues|ideas');
    }
  }

  // Each finding is [level, text]. Real electrical rules, not decoration.
  findings() {
    const f = [], G = this.gear;
    this.m.circuits.forEach((c, i) => {
      const w = this.load(i);
      if (this.trip[i]) f.push(['BAD', `Breaker ${c.id} is tripped.`]);
      else if (w > c.amps * 96) f.push(['WARN', `Circuit ${c.id} could reach ${w} W. Over ${c.amps * 96} W is too much to run for hours on a ${c.amps} A breaker, though music averages far less.`]);
    });
    this.fault.forEach((x, i) => { if (x) f.push(['BAD', `${this.m.mistakes[i].title}. ${this.m.mistakes[i].fix}`]); });
    for (const w of this.wires) {
      if (!w.on) continue;
      if (w.kind !== portKind(w.pb) && !(w.kind === 'ac' && w.pb === 'dc')) f.push(['BAD', `${this.wireText(w)} is the wrong kind of jack.`]);
      if (w.kind === 'lv24' && G[w.b].volts === '11dc') f.push(['BAD', `${G[w.b].name} needs 11 V DC. 24 V A/C will kill it.`]);
      if (w.kind === 'lv24' && G[w.b].volts === '24ac?') f.push(['WARN', `${G[w.b].name}: read the label before trusting it on 24 V A/C.`]);
    }
    const seen = new Set();
    for (const w of this.wires) {
      if (!w.on || w.kind !== 'video') continue;
      const key = w.a + '.' + w.pa;
      if (seen.has(key)) f.push(['WARN', `${G[w.a].id}.${w.pa} feeds two inputs. Use a distribution amp.`]);
      seen.add(key);
    }
    const hot = [1, 2, 3, 4].filter(c => { const l = []; this.audioIn(this.idx.mixer, 'ch' + c, this.fader[c] * 10, 0, l); return l.length; });
    if (hot.length > 1) f.push(['WARN', `Mixer channels ${hot.join(' and ')} are both up. You can only hear one thing at a time.`]);
    G.forEach((g, i) => {
      if (g.cat === 'tv') { const s = this.screen(i); if (s.off) f.push(['INFO', `${g.name} has no power.`]); else if (s.src < 0) f.push(['INFO', `${g.name} has no picture.`]); }
      if (g.ohms === 0 && this.into(i, 'spk', ['spk'])) f.push(['INFO', `${g.name}: impedance unknown. Meter it first.`]);
      if (g.src === 'add') f.push(['INFO', `${g.name} still has to be bought.`]);
    });
    return f;
  }
  check() {
    const f = this.findings(), bad = f.filter(x => x[0] === 'BAD');
    if (this.mode === 'ryan') { for (const x of bad) this.out(`${x[0]}  ${x[1]}`); return this.out(bad.length ? 'Eh. Fix that one.' : 'Looks rad. Ship it.'); }
    for (const x of f) this.out(`${x[0].padEnd(4)} ${x[1]}`);
    this.out(`${bad.length} bad, ${f.filter(x => x[0] === 'WARN').length} warnings, ${f.filter(x => x[0] === 'INFO').length} notes`);
  }
}
if (typeof module !== 'undefined') module.exports = { Rig, KINDS, KIND_LABEL, COWGIRLS, portKind };
