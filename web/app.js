// Wires the page to the rig. Every control types a console command, so the
// console log doubles as a lesson in what to type.
{
  const $ = id => document.getElementById(id);
  const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); for (const k of kids) if (k != null) e.append(k); return e; };
  const rig = new Rig(RIG), video = new Video(rig), sound = new Sound(rig), draw = new Draw(rig, video, $('c'));
  const calm = matchMedia('(prefers-reduced-motion:reduce)');
  rig.lines.length = 0;
  rig.say('ANALOG DEMO COUSINS  1.0'); rig.say('Type help. Tab completes, up arrow repeats, ~ closes.');
  rig.selected = rig.idx.trin;

  const store = { get(k) { try { return localStorage.getItem(k); } catch { return null; } }, set(k, v) { try { localStorage.setItem(k, v); } catch { /* private window */ } } };
  const saved = store.get('cousins-look'); if (saved && LOOKS[saved]) rig.look = saved;

  // ---- top bar ----
  const segment = (box, items, cmd) => items.forEach(([id, label]) => box.append(el('button', { textContent: label, id: `${box.id}-${id}`, onclick: () => { rig.exec(cmd(id)); refresh(); } })));
  segment($('views'), [['room', 'Room'], ['plan', 'Plan'], ['wiring', 'Wiring']], id => `view ${id}`);
  segment($('modes'), [['off', 'Party'], ['larry', 'Larry'], ['ryan', 'Ryan'], ['carlton', 'Carlton']], id => `mode ${id}`);
  const fill = (sel, list, cmd) => { list.forEach(([v, t]) => sel.append(el('option', { value: v, textContent: t }))); sel.onchange = () => { rig.exec(`${cmd} ${sel.value}`); if (cmd === 'look') store.set('cousins-look', sel.value); refresh(); }; };
  fill($('venue'), RIG.venues.map(v => [v.id, v.id === 'house' ? 'House' : 'Airport hangar']), 'venue');
  fill($('look'), RIG.looks.map(v => [v.id, { party: 'Party', acad: 'AutoCAD', win31: 'Windows 3.1', chart: 'Sectional chart', blueprint: 'Blueprint', phosphor: 'Phosphor' }[v.id]]), 'look');
  $('config').append(el('option', { value: '', textContent: 'Choose' }));
  fill($('config'), RIG.configs.map(v => [v.id, v.id[0].toUpperCase() + v.id.slice(1)]), 'config');
  $('btn-sound').onclick = () => { sound.start(); rig.exec(`sound ${rig.sound ? 'off' : 'on'}`); refresh(); };

  // ---- console ----
  const con = $('console'), log = $('log'), cin = $('cin'), past = []; let at = 0, shown = 0;
  const toggle = open => { con.hidden = !open; $('btn-console').setAttribute('aria-expanded', open); if (open) { cin.focus(); log.scrollTop = log.scrollHeight; } else $('c').focus(); };
  $('btn-console').onclick = () => toggle(con.hidden);
  $('cform').onsubmit = e => {
    e.preventDefault(); const v = cin.value.trim(); cin.value = ''; if (!v) return;
    past.push(v); at = past.length;
    if (/^sound( on)?$/i.test(v)) sound.start();
    rig.exec(v); if (rig.wantQuit) { rig.wantQuit = false; toggle(false); }
    if (/^look /i.test(v)) store.set('cousins-look', rig.look);
    if (/^clear/i.test(v)) { log.textContent = ''; shown = 0; } refresh();
  };
  const words = ['help', 'list', 'info', 'trace', 'hear', 'power', 'check', 'route', 'aim', 'zoom', 'rot', 'gain', 'hue', 'fader', 'vol', 'hvol', 'avr', 'hcd', 'play', 'stop', 'plug', 'unplug', 'patch', 'on', 'off', 'mistakes', 'oops', 'fix', 'autofix', 'cowgirls', 'drones', 'rofl', 'quad', 'say', 'mode', 'checklist', 'next', 'skip', 'crew', 'jam', 'look', 'view', 'venue', 'config', 'layer', 'labels', 'sound', 'reset', 'clear', 'quit'];
  const args = { look: RIG.looks, venue: RIG.venues, config: RIG.configs, mode: RIG.modes, oops: RIG.mistakes, fix: RIG.mistakes, view: [{ id: 'room' }, { id: 'plan' }, { id: 'wiring' }], list: ['gear', 'wires', 'cams', 'screens', 'speakers', 'people', 'mistakes', 'configs', 'looks', 'venues', 'ideas'].map(id => ({ id })) };
  cin.onkeydown = e => {
    if (e.key === 'ArrowUp' && at > 0) { cin.value = past[--at]; e.preventDefault(); }
    if (e.key === 'ArrowDown') { cin.value = past[++at] || ''; at = Math.min(at, past.length); e.preventDefault(); }
    if (e.key === 'Tab' && cin.value) {
      e.preventDefault(); const t = cin.value.split(' '), last = t.pop(), pool = t.length ? (args[t[0]] || rig.gear).map(x => x.id) : words, hits = pool.filter(x => x.startsWith(last));
      if (hits.length === 1) cin.value = [...t, hits[0]].join(' ') + ' '; else if (hits.length) { rig.say(hits.join('  ')); }
    }
  };
  addEventListener('keydown', e => {
    if (e.key === '`' || e.key === '~') { e.preventDefault(); toggle(con.hidden); }
    else if (e.key === 'Escape' && !con.hidden) toggle(false);
  });
  const flushLog = () => {
    if (rig.lines.length < shown) { shown = 0; log.textContent = ''; }
    if (shown === rig.lines.length) return;
    const end = log.scrollHeight - log.scrollTop - log.clientHeight < 60;
    for (; shown < rig.lines.length; shown++) { const s = rig.lines[shown]; log.append(el('div', { textContent: s || ' ', className: s.startsWith('***') ? 'hit' : s.startsWith('+++') ? 'fix' : s.startsWith(']') ? 'cmd' : '' })); if (/^(\*\*\*|\+\+\+)/.test(s)) toast(s.slice(4), s[0] === '*'); }
    while (log.childElementCount > 700) log.firstChild.remove();
    if (end) log.scrollTop = log.scrollHeight;
  };
  let toastT = 0; const toast = (s, bad) => { $('toast').textContent = s; $('toast').className = 'on' + (bad ? ' bad' : ''); toastT = 6; };

  // ---- side panel ----
  const cmd = (text, label, on) => { const b = el('button', { textContent: label, onclick: () => { rig.exec(text); refresh(); } }); if (on != null) b.setAttribute('aria-pressed', on); return b; };
  const slider = (label, id, min, max, step, value, run, show = v => v) => {
    const o = el('output', { textContent: show(value) }), i = el('input', { type: 'range', id, min, max, step, value });
    i.setAttribute('aria-label', label); i.oninput = () => { rig.script([run(i.value)]); o.textContent = show(+i.value); }; i.onchange = () => rig.say(']' + run(i.value));
    return el('div', { className: 'row' }, el('span', { textContent: label }), i, o);
  };
  let pic = null;
  const gearPanel = () => {
    const box = $('gearbox'), i = rig.selected; pic = null; box.textContent = '';
    if (i < 0) { box.append(el('h2', { textContent: 'Nothing selected' }), el('p', { className: 'dim', textContent: 'Click any gear in the picture.' })); return; }
    const g = rig.gear[i], on = rig.powered(i);
    box.append(el('h2', { textContent: g.name }));
    if (g.cat === 'tv' || g.cat === 'cam') { pic = el('canvas', { className: 'pic', width: VW, height: VH }); box.append(pic); }
    if (g.cat === 'tv') box.append(el('p', { className: 'dim', textContent: rig.screenText(i) }));
    if (g.cat === 'cam') {
      const c = rig.cam[g.id], sel = el('select', { id: 'aim' }); for (const [v, t] of [['party', 'The party'], ...rig.gear.filter(x => x.cat === 'tv').map(x => [x.id, x.name])]) sel.append(el('option', { value: v, textContent: t, selected: v === c.aim }));
      sel.setAttribute('aria-label', 'Aim at'); sel.onchange = () => { rig.exec(`aim ${g.id} ${sel.value}`); refresh(); };
      const wide = rig.mode === 'ryan';
      box.append(el('div', { className: 'row', style: 'grid-template-columns:62px 1fr' }, el('span', { textContent: 'Aim at' }), sel), slider('Zoom', 'zoom-r', 0.3, wide ? 8 : 3, 0.01, c.zoom, v => `zoom ${g.id} ${v}`, v => (+v).toFixed(2)), slider('Tilt', 'rot-r', -180, 180, 1, c.rot, v => `rot ${g.id} ${v}`, v => v + '\u00b0'), slider('Gain', 'gain-r', 0, wide ? 3 : 1.6, 0.01, c.gain, v => `gain ${g.id} ${v}`, v => (+v).toFixed(2)));
      if (g.color) box.append(slider('Hue', 'hue-r', -180, 180, 1, c.hue, v => `hue ${g.id} ${v}`, v => v + '\u00b0'));
    }
    const feed = g.cat === 'tv' ? rig.screen(i).path.find(p => p.startsWith('sw.out')) : null, outs = g.cat === 'switch' ? ['A', 'B', 'C', 'D'] : feed ? [feed.slice(-1)] : [];
    if (outs.length) {
      const m = el('div', { className: 'matrix' }); for (const o of outs) { m.append(el('b', { textContent: o })); for (let n = 1; n <= 12; n++) { const w = rig.into(rig.idx.sw, 'in' + n, ['video']), b = cmd(`route ${o} ${n}`, n, rig.sel[o] === n); b.title = w ? rig.gear[w.a].name : 'empty'; m.append(b); } }
      box.append(el('p', { className: 'dim', textContent: 'Switcher inputs: 1 Pelco, 2 B/W, 3 Burle, 4 Philips, 5 camcorder, 6 VCR, 7 Toshiba, 8 Sony.' }), m);
    }
    if (g.cat === 'mixer') ['VCR', 'Toshiba', 'Camcorder', 'Mic'].forEach((n, k) => box.append(slider(n, `f${k + 1}`, 0, 10, 1, rig.fader[k + 1], v => `fader ${k + 1} ${v}`)));
    if (g.id === 'avr') box.append(slider('Volume', 'vol-r', 0, 98, 1, rig.vol, v => `vol ${v}`), el('div', { className: 'btns' }, ...Object.keys(AVR_INPUTS).map(k => cmd(`avr ${k}`, k.toUpperCase(), rig.avr === k))));
    if (g.id === 'hcd') box.append(slider('Volume', 'hvol-r', 0, 50, 1, rig.hvol, v => `hvol ${v}`), el('div', { className: 'btns' }, cmd('hcd opt', 'Optical', rig.hcd === 'opt'), cmd('hcd disc', 'Disc', rig.hcd === 'disc')));
    if (g.id in rig.play) box.append(el('div', { className: 'btns' }, cmd(`play ${g.id}`, 'Play', rig.play[g.id]), cmd(`stop ${g.id}`, 'Stop', !rig.play[g.id])));
    if (['spk', 'sub'].includes(g.cat)) box.append(el('p', { textContent: `Playing ${rig.hearText(i).split(': ')[1]}` }));
    if (!['wall', 'spk'].includes(g.cat)) box.append(el('div', { className: 'btns' }, cmd(`${rig.on[i] ? 'off' : 'on'} ${g.id}`, rig.on[i] ? 'Switch off' : 'Switch on')));
    box.append(el('p', { textContent: g.note }), el('p', { className: 'dim', textContent: `${g.maker ? g.maker + ' ' : ''}${g.model}. ${g.w} x ${g.d} x ${g.h} in${g.watts ? `, ${g.watts} W max` : ''}. ${on ? 'Has power.' : 'No power.'} Controls: ${g.controls}.` }));
    rig.wires.forEach(w => { if (w.a !== i && w.b !== i) return; const c = el('input', { type: 'checkbox', checked: w.on, onchange: () => { w.on = c.checked; rig.checkBreakers(); rig.say(`${w.on ? 'Plugged in' : 'Pulled'} ${rig.wireText(w)}`); refresh(); } }); box.append(el('label', { className: 'wire' }, c, el('span', { textContent: rig.wireText(w) }))); });
  };
  const modePanel = () => {
    const box = $('modebox'); box.textContent = '';
    if (rig.mode === 'larry') {
      const total = rig.minutesTotal(), left = rig.minutesLeft(), n = rig.nextStep(), s = RIG.checklist[n];
      box.append(el('div', { className: 'big', textContent: rig.hm(left) }), el('p', { className: 'dim', textContent: `left of ${rig.hm(total)} with a crew of ${rig.crew}. Times are estimates.` }));
      const bar = el('div', { className: 'bar' }, el('i')); bar.firstChild.style.width = `${100 - left / total * 100}%`; box.append(bar);
      if (s) box.append(el('p', { className: 'now-step', textContent: `${n + 1}. ${s.do}` }), el('p', { className: 'dim', textContent: s.why }), el('div', { className: 'btns' }, Object.assign(cmd('next', 'Do it and check'), { className: 'go' }), cmd('skip', 'Skip')));
      else box.append(el('p', { className: 'now-step', textContent: 'Checklist complete. Doors can open.' }));
      box.append(slider('Crew', 'crew-r', 1, 6, 1, rig.crew, v => `crew ${v}`)); box.lastChild.querySelector('input').addEventListener('change', refresh);
      const ol = el('ol', { className: 'check' }); let ph = '';
      RIG.checklist.forEach((c, i) => { if (c.phase !== ph) { ph = c.phase; ol.append(el('li', { className: 'ph', textContent: ph })); } const st = rig.stepState(i); ol.append(el('li', { className: i === n ? 'now' : st === 1 ? 'ok' : st === 2 ? 'no' : '' }, el('b', { textContent: st === 1 ? '\u2713' : st === 2 ? '!' : i === n ? '\u25b8' : '\u00b7' }), el('span', { textContent: c.do }), el('span', { textContent: `${rig.stepMinutes(c)} min` }))); });
      box.append(ol, el('p', { className: 'dim', textContent: 'Teardown runs backwards: amps off first.' })); return;
    }
    const wild = rig.mode === 'carlton', bad = rig.fault.filter(Boolean).length + rig.gremlin.filter(Boolean).length;
    if (rig.mode === 'ryan') { box.append(el('h2', { textContent: 'Just patch it' }), el('div', { className: 'btns' }, Object.assign(cmd('jam', 'Jam'), { className: 'go' }), cmd('quad', 'Quad damage'), cmd('rofl', 'Roflcopter'), cmd('config spiral', 'Spiral'), cmd('config madness', 'Madness')), el('p', { className: 'dim', textContent: 'Re-jams itself every 15 seconds. Cameras get wider zoom and gain. No checklist, no nagging.' })); return; }
    box.append(el('h2', { textContent: wild ? `${rig.oopsCount} thing${rig.oopsCount === 1 ? '' : 's'} broken so far` : rig.mistakes ? 'Carlton is helping' : 'Carlton is getting snacks' }));
    box.append(el('p', { className: 'dim', textContent: 'Tap a lamp to cause that failure, or to fix it.' }));
    const lamps = el('div', { className: 'lamps' });
    RIG.mistakes.forEach((f, i) => { const b = cmd(`${rig.fault[i] ? 'fix' : 'oops'} ${f.id}`, f.title); if (rig.fault[i]) b.className = 'on'; lamps.append(b); });
    if (wild) RIG.gremlins.forEach((f, i) => { const n = rig.gremlin[i], b = cmd('fix all', n ? `${f.title} (${n})` : f.title); if (n) b.className = 'amber'; lamps.append(b); });
    box.append(lamps, el('div', { className: 'btns' }, cmd('fix all', 'Fix everything'), cmd('oops', 'Break something'), cmd(`mistakes ${rig.mistakes ? 'off' : 'on'}`, rig.mistakes ? 'Mistakes off' : 'Mistakes on')));
    box.append(el('div', { className: 'btns' }, cmd(`cowgirls ${rig.cowgirls + 1}`, 'Add a cowgirl'), cmd(`drones ${rig.drones + 1}`, 'Add a drone'), cmd('rofl', 'Roflcopter')));
  };
  KINDS.forEach(k => { const c = el('input', { type: 'checkbox', id: `layer-${k}`, onchange: () => { rig.exec(`layer ${k} ${c.checked ? 'on' : 'off'}`); } }), sw = el('i'); $('layers').append(el('label', {}, c, sw, KIND_LABEL[k])); });

  // Rebuild the panel only when something it shows has changed.
  let sig = '';
  const refresh = () => {
    document.body.dataset.look = rig.look; document.body.dataset.mode = rig.mode; $('venue').value = RIG.venues[rig.venue].id; $('look').value = rig.look;
    for (const v of ['room', 'plan', 'wiring']) $(`views-${v}`).setAttribute('aria-pressed', rig.view === v);
    for (const m of ['off', 'larry', 'ryan', 'carlton']) $(`modes-${m}`).setAttribute('aria-pressed', (rig.mode || 'off') === m);
    $('btn-sound').setAttribute('aria-pressed', rig.sound);
    KINDS.forEach(k => { const c = $(`layer-${k}`); c.checked = rig.layers[k]; c.nextSibling.style.background = LOOKS[rig.look].wire[k]; });
    const y = document.querySelector('aside').scrollTop; modePanel(); gearPanel(); document.querySelector('aside').scrollTop = y; sig = signature();
  };
  const signature = () => JSON.stringify([rig.selected, rig.mode, rig.look, rig.view, rig.venue, rig.sound, rig.fault, rig.gremlin, rig.oopsCount, rig.mistakes, rig.done, rig.sel, rig.avr, rig.hcd, rig.play, rig.on, rig.trip, rig.crew, rig.layers, rig.wires.map(w => w.on), rig.cowgirls, rig.drones, Object.values(rig.cam).map(c => c.aim)]);

  // ---- mouse, touch, keys ----
  const cv = $('c'), ptr = new Map(); let moved = 0, grab = -1, pinch = 0;
  const xy = e => { const r = cv.getBoundingClientRect(); return [e.clientX - r.left, e.clientY - r.top]; };
  cv.onpointerdown = e => { cv.setPointerCapture(e.pointerId); ptr.set(e.pointerId, xy(e)); moved = 0; grab = rig.view === 'wiring' && ptr.size === 1 ? draw.pick(...xy(e)) : -1; pinch = 0; };
  cv.onpointermove = e => {
    const p = xy(e); draw.mouse = p;
    if (!ptr.has(e.pointerId)) { draw.hover = draw.pick(...p); cv.style.cursor = draw.hover >= 0 ? 'pointer' : 'grab'; return; }
    const o = ptr.get(e.pointerId), dx = p[0] - o[0], dy = p[1] - o[1]; ptr.set(e.pointerId, p); moved += Math.abs(dx) + Math.abs(dy);
    if (ptr.size === 2) { const [a, b] = [...ptr.values()], d = Math.hypot(a[0] - b[0], a[1] - b[1]); if (pinch) draw.zoom(d / pinch, (a[0] + b[0]) / 2, (a[1] + b[1]) / 2); pinch = d; draw.ox += dx / 2; draw.oy += dy / 2; } else if (grab >= 0) { const n = draw.node[rig.gear[grab].id]; n.x += dx / draw.scale; n.y += dy / draw.scale; } else { draw.ox += dx; draw.oy += dy; }
  };
  cv.onpointerup = cv.onpointercancel = e => { if (moved < 6 && e.type === 'pointerup') { const g = draw.pick(...xy(e)); if (g >= 0) { rig.selected = g; refresh(); } } ptr.delete(e.pointerId); pinch = 0; };
  cv.onpointerleave = () => { draw.hover = -1; draw.mouse = null; };
  cv.addEventListener('wheel', e => { e.preventDefault(); draw.zoom(Math.exp(-e.deltaY * 0.0015), ...xy(e)); }, { passive: false });
  cv.onkeydown = e => { const k = { ArrowLeft: [40, 0], ArrowRight: [-40, 0], ArrowUp: [0, 40], ArrowDown: [0, -40] }[e.key]; if (k) { draw.ox += k[0]; draw.oy += k[1]; e.preventDefault(); } if (e.key === '+' || e.key === '=') draw.zoom(1.2); if (e.key === '-') draw.zoom(1 / 1.2); if (e.key === '0') draw.fit(); };
  $('z-in').onclick = () => draw.zoom(1.3); $('z-out').onclick = () => draw.zoom(1 / 1.3); $('z-fit').onclick = () => draw.fit();

  // ---- main loop ----
  let last = performance.now(), slow = 0;
  const loop = now => {
    const dt = Math.min(0.1, (now - last) / 1000); last = now; slow += dt;
    rig.tick(dt); if (!calm.matches || slow > 0.4) { video.step(calm.matches ? 0.05 : dt); slow = 0; draw.frame(calm.matches ? 0 : dt); }
    sound.tick(); flushLog();
    if (toastT > 0 && (toastT -= dt) <= 0) $('toast').className = '';
    if (signature() !== sig) refresh();
    if (pic && rig.selected >= 0) pic.getContext('2d').putImageData(draw.tex[rig.gear[rig.selected].id].img, 0, 0);
    requestAnimationFrame(loop);
  };
  for (let i = 0; i < 90; i++) video.step(1 / 30); // let the tubes warm up
  refresh(); requestAnimationFrame(loop);
  window.demo = { rig, video, draw, refresh };
}
