// What an AI can do with the window. Every action goes through the real controls on the page, so it does exactly what a
// person's click would do, and every step is shown while it happens. The tools are described in tools.json.
import { $, S, WS, flags, api, clamp, log } from './state.js';
import { settled, output, showRoot, touchPos, touching } from './app.js';

const sleep = ms => new Promise(r => setTimeout(r, ms));
const TABS = { main: 'Main', vm: '2D Viewmodels', inv: 'Inventory Items', por: 'Portraits', fx: 'Effects', dst: 'Destruction' };
export const pace = { ms: 250 };

// ---------------------------------------------------------------- finding and naming the controls
const forTab = e => !e.dataset || !e.dataset.tabs || e.dataset.tabs.split(' ').includes(S.id);
const there = e => { for (let p = e; p && p !== document.body; p = p.parentElement) if (p.hidden || !forTab(p)) return false; return true; };
const raw = (n, top) => n.nodeType === 3 ? n.data : n.nodeType !== 1 || !top && n.matches('input,select,button') || !forTab(n) ? '' : [...n.childNodes].map(c => raw(c, false)).join('');
const text = n => n ? raw(n, true).replace(/\s+/g, ' ').trim() : '';
const key = s => s.toLowerCase().replace(/[^a-z0-9.#]+/g, '_').replace(/^_+|_+$/g, '') || 'x';
const BARS = { resBar: 'Game res', slotBar: 'Picture size', transport: 'Playback', touchBar: 'Touch up', animBar: 'Table', itemBar: 'Table', exprBar: 'Table', animPanel: 'Table', bakeBox: 'Bake' };
const LISTS = { layerList: [3, ['show', '', 'layer']], meshList: [1, ['show']], boneChips: [1, ['show again']] };

function describe(e) {
  const type = e.tagName === 'SUMMARY' ? 'group' : e.tagName === 'BUTTON' ? 'button' : e.tagName === 'SELECT' ? 'list' : { number: 'number', range: 'number', checkbox: 'check box', color: 'color', file: 'files' }[e.type] || 'text';
  const d = e.closest('details'), bar = e.closest(Object.keys(BARS).map(i => '#' + i).join()), row = e.closest('.row');
  const group = e.closest('#look') ? 'Settings' : d ? text(d.querySelector('summary')) : bar ? BARS[bar.id] : 'Tabs';
  const own = type === 'button' ? (/^x?$/.test(text(e)) ? e.title : text(e)) : type === 'group' ? text(e) : [...(e.labels || [])].map(text).find(Boolean) || '';
  let ref = e.id, label = own, m;
  const tr = e.closest('tbody tr');
  if (type === 'group') ref = 'group/' + key(text(e));
  else if (tr) {
    const cell = e.closest('td'), head = text(tr.closest('table').querySelectorAll('th')[cell.cellIndex]), named = tr.querySelector('input[type=text]');
    label = head || own; ref = `${tr.parentElement.id}/${tr.sectionRowIndex + 1}/${key(label)}`; label = `${named ? named.value : ''}: ${label}`;
  } else if ((m = e.closest('#lightList .row, #gearList .row'))) {
    const n = [...m.parentElement.children].indexOf(m) + 1, k = type === 'check box' ? 'on' : type === 'color' ? 'color' : e.classList.contains('pick') ? 'select' : 'remove';
    ref = `${m.parentElement.id}/${n}/${k}`; label = `${text(m.querySelector('.pick'))}: ${k}`;
  } else if (!e.id && (m = e.closest('#layerList, #meshList, #boneChips'))) {
    const [size, names] = LISTS[m.id], at = [...m.children].findIndex(c => c.contains(e)), n = Math.floor(at / size);
    ref = `${m.id}/${n + 1}/${key(names[at % size])}`; label = `${text(m.children[n * size + (size > 1 ? 1 : 0)]).replace(/\s+x$/, '')}: ${names[at % size]}`;
  } else {
    if (!label && row) label = [text(row.querySelector('label')), e.title.length < 24 ? e.title : ''].filter(Boolean).join(' ');
    if (!label) label = e.title || e.placeholder || e.id;
    if (!ref) ref = `${e.dataset.ws ? 'tab' : e.dataset.tool ? 'touch' : e.closest('#themes') ? 'theme' : e.closest('#lkSwatches') ? 'theme_color' : key(group)}/${key(e.dataset.ws || e.dataset.tool || e.dataset.light || own)}`;
  }
  return { e, ref, label, group, type };
}
export function controls() {
  const out = [], seen = new Set();
  for (const e of document.querySelectorAll('summary,input,select,button')) {
    if (e.closest('#ai') || !there(e)) continue; // the AI panel is for people only
    if (/R$/.test(e.id) && e.type === 'range' && $(e.id.slice(0, -1))) continue; // slider and number box are one setting
    if (e.id === 'openLook' || e.id === 'lkClose') continue;
    const c = describe(e); let r = c.ref, k = 2; while (seen.has(r)) r = c.ref + '_' + k++; c.ref = r; seen.add(r); out.push(c);
  }
  return out;
}
export function find(name) {
  const all = controls(), n = String(name).trim(), low = n.toLowerCase();
  const hit = all.find(c => c.ref === n) || all.find(c => c.ref.toLowerCase() === low); if (hit) return hit;
  if (/R$/.test(n) && all.some(c => c.ref === n.slice(0, -1))) return all.find(c => c.ref === n.slice(0, -1));
  const named = all.filter(c => c.label.toLowerCase() === low); if (named.length === 1) return named[0];
  const words = low.split(/[^a-z0-9]+/).filter(w => w.length > 1), near = all.map(c => [words.filter(w => (c.ref + ' ' + c.label + ' ' + c.group).toLowerCase().includes(w)).length, c]).filter(x => x[0]).sort((a, b) => b[0] - a[0]).slice(0, 6).map(x => x[1].ref);
  const other = $(n) && !$(n).closest('#ai') && $(n).matches('input,select,button') && !there($(n)) && n !== 'openLook';
  throw new Error(`There is no control "${n}" on the ${TABS[S.id]} tab right now.${other ? ' It exists, but only on another tab or after something else is switched on or selected.' : ''}${near.length ? ' Close matches: ' + near.join(', ') + '.' : ''} Use list_controls.`);
}
const optionsOf = e => [...e.options].filter(o => !o.hidden && forTab(o));
const read = c => c.type === 'group' ? String(c.e.parentElement.open) : c.type === 'check box' ? String(c.e.checked) : c.type === 'button' || c.type === 'files' ? '' : c.e.value;
function line(c, full) {
  const e = c.e, info = [c.label, c.type];
  if (c.type === 'number') { const a = e.min, b = e.max; if (a !== '' || b !== '') info.push(a !== '' && b !== '' ? `${a} to ${b}` : a !== '' ? `at least ${a}` : `at most ${b}`); }
  if (c.type === 'list') { const o = optionsOf(e), n = full ? 400 : 10; info.push('one of: ' + o.slice(0, n).map(x => !x.value || x.value === x.text ? x.text || '(empty)' : /^\d+$/.test(x.value) || x.value.toLowerCase() !== x.text.toLowerCase() ? `${x.value || '(empty)'} = ${x.text}` : x.value).join(' | ') + (o.length > n ? ` | ... ${o.length - n} more, search for ${c.ref} to see them` : '')); }
  if (c.type === 'group') info[1] = 'foldable group'; if (c.type === 'files') info.push('use load_files');
  if (e.disabled) info.push('not available right now');
  if (full) { const t = e.title || (e.closest('[title]') || {}).title; if (t && t !== c.label) info.push(t); }
  const v = read(c); return `${c.ref}${c.type === 'button' || c.type === 'files' ? '' : ' = ' + (v === '' ? '(empty)' : v)}  (${info.join('; ')})`;
}

// ---------------------------------------------------------------- showing what happens
let hit = null, hideT = 0;
export function hideCursor() { clearTimeout(hideT); const c = $('aiCursor'); if (c.matches(':popover-open')) c.hidePopover(); if (hit) hit.classList.remove('aihit'); hit = null; }
async function pointAt(x, y, caption, travel = true) {
  const c = $('aiCursor'); clearTimeout(hideT); hideT = setTimeout(hideCursor, 3500);
  c.style.transitionDuration = travel ? Math.min(400, pace.ms * 0.8) + 'ms' : '0s'; c.lastChild.textContent = caption; c.classList.toggle('flip', x > innerWidth - 260);
  if (!c.matches(':popover-open')) c.showPopover(); c.style.left = Math.round(x) + 'px'; c.style.top = Math.round(y) + 'px'; if (travel && pace.ms) await sleep(pace.ms);
}
async function show(c, caption) { // bring a control into view and point at it
  const e = c.e, look = $('look'); let opened = false;
  if (e.closest('#look')) { if (!look.open) { look.show(); opened = true; } } else if (look.open) look.close(); // not modal, so people can still press Stop
  const d = e.closest('details'); if (d && !d.open && c.type !== 'group') { d.open = true; opened = true; }
  let r = e.getBoundingClientRect(); const box = (e.closest('aside,#animPanel,#look') || document.body).getBoundingClientRect(), foot = e.closest('#right') && !e.closest('#bakeBox') ? $('bakeBox').offsetHeight + 8 : 0;
  if (opened || r.top < box.top + 20 || r.bottom > box.bottom - foot) e.scrollIntoView({ block: 'center', inline: 'nearest' });
  if (hit) hit.classList.remove('aihit'); hit = e; e.classList.add('aihit'); r = e.getBoundingClientRect();
  await pointAt(r.left + Math.min(r.width / 2, 60), r.top + r.height / 2, caption);
}

// ---------------------------------------------------------------- waiting for the app
const busy = () => flags.baking || flags.loading > 0 || flags.switching || flags.batch;
const progress = () => flags.baking ? $('progText').textContent || 'Baking ...' : flags.batch ? 'Batch: ' + $('batchInfo').textContent : flags.loading ? $('viewMsg').textContent.split('\n')[0] || 'Loading ...' : '';
async function finish(t, ms = 45000) { // true once the app is idle and the preview is up to date
  const t0 = performance.now(); await sleep(90); let last = '';
  for (;;) {
    t.check(); if (!busy()) { await settled(); if (!busy()) return true; }
    const p = progress(); if (p && p !== last) t.now(last = p);
    if (performance.now() - t0 > ms) return false; await sleep(120);
  }
}
async function ready(t) { if (busy() && !await finish(t)) throw new Error(`The app is still busy (${progress()}). Call wait, then try again.`); }
const later = () => `Still running: ${progress()} Call wait.`;
const mark = () => $('log').children.length, since = n => [...$('log').children].slice(n).map(d => d.textContent).slice(-30);
const report = (o, n) => { const l = since(n); if (l.length) o.log = l; return o; };
const fire = (e, ...types) => { for (const t of types) e.dispatchEvent(new Event(t, { bubbles: true })); };

// ---------------------------------------------------------------- one change
function parse(c, v) {
  const e = c.e, s = String(v).trim();
  if (c.type === 'check box' || c.type === 'group') { if (/^(true|1|on|yes|open)$/i.test(s)) return true; if (/^(false|0|off|no|closed)$/i.test(s)) return false; throw new Error(`${c.ref} needs true or false, not "${s}".`); }
  if (c.type === 'number') { const n = parseFloat(s); if (!/^[-+]?(\d|\.\d)/.test(s) || !isFinite(n)) throw new Error(`${c.ref} needs a number, not "${s}".`); return String(clamp(n, e.min === '' ? -Infinity : +e.min, e.max === '' ? Infinity : +e.max)); }
  if (c.type === 'color') { const h = /^#?([0-9a-f]{3}|[0-9a-f]{6})$/i.exec(s); if (!h) throw new Error(`${c.ref} needs a color like #ff8800, not "${s}".`); return '#' + (h[1].length === 3 ? [...h[1]].map(x => x + x).join('') : h[1]).toLowerCase(); }
  if (c.type === 'list') {
    const o = optionsOf(e), low = s.toLowerCase(), f = o.find(x => x.value === s) || o.find(x => x.value.toLowerCase() === low) || o.find(x => x.text.toLowerCase() === low) || (s === '(empty)' && o.find(x => !x.value)); if (f) return f.value;
    const some = o.filter(x => x.text.toLowerCase().includes(low)); if (low && some.length === 1) return some[0].value;
    throw new Error(`${c.ref} has no option "${s}". Options: ${o.slice(0, 40).map(x => x.value || x.text).join(', ')}${o.length > 40 ? ' ...' : ''}`);
  }
  return String(v);
}
async function change(name, value, t) {
  await ready(t); const c = find(name); if (c.type === 'button') throw new Error(`${c.ref} is a button; use click.`); if (c.type === 'files') throw new Error(`${c.ref} takes files; use load_files.`);
  if (c.e.disabled) throw new Error(`${c.ref} is not available right now.`);
  const v = parse(c, value), was = read(c), nice = x => c.type === 'list' ? (optionsOf(c.e).find(o => o.value === x) || {}).text || x : x;
  const word = `${c.label}: ${nice(was) || 'empty'} to ${nice(String(v)) || 'empty'}`; t.now(word); await show(c, word); t.check();
  if (c.type === 'group') { if (c.e.parentElement.open !== v) c.e.click(); } else { if (c.type === 'check box') c.e.checked = v; else c.e.value = v; fire(c.e, 'input', 'change'); }
  const done = await finish(t); let now = null; try { now = read(find(c.ref)); } catch { /* the change took it away */ }
  const o = { control: c.ref, value: now === null ? String(v) : now }; if (c.type === 'number' && parseFloat(value) !== parseFloat(v)) o.note = `limited to ${v}`; else if (now !== null && now !== String(v) && c.type !== 'number') o.note = 'the app corrected the value'; if (!done) o.note = later(); return o;
}

// ---------------------------------------------------------------- the mouse
const pointer = (cv, type, x, y, o) => cv.dispatchEvent(new PointerEvent(type, { clientX: x, clientY: y, pointerId: 77, pointerType: 'mouse', isPrimary: true, bubbles: true, cancelable: true, button: 0, ...o }));
async function stroke(cv, pts, o, caption, t) { // press at the first point, move along the others, let go
  cv.setPointerCapture = () => {}; // made-up pointers cannot be captured
  try {
    await pointAt(...pts[0], caption); pointer(cv, 'pointerdown', ...pts[0], o); let at = pts[0];
    try {
      for (const p of pts.slice(1)) { const n = pace.ms ? clamp(Math.ceil(Math.hypot(p[0] - at[0], p[1] - at[1]) / 14), 1, 24) : 2; for (let i = 1; i <= n; i++) { t.check(); const x = at[0] + (p[0] - at[0]) * i / n, y = at[1] + (p[1] - at[1]) * i / n; pointer(cv, 'pointermove', x, y, o); await pointAt(x, y, caption, false); await sleep(pace.ms ? 16 : 0); } at = p; }
    } finally { pointer(cv, 'pointerup', ...at, o); }
  } finally { delete cv.setPointerCapture; }
}

// ---------------------------------------------------------------- pictures
const shrink = (src, w, h, most, type = 'image/png', grow = false) => {
  let k = Math.min(1, most / Math.max(w, h)); if (grow) k = Math.max(1, Math.floor(512 / Math.max(w, h))) * k; const cv = document.createElement('canvas'); cv.width = Math.max(1, Math.round(w * k)); cv.height = Math.max(1, Math.round(h * k));
  const x = cv.getContext('2d'); x.imageSmoothingEnabled = k < 1; x.imageSmoothingQuality = 'high'; if (grow) { x.fillStyle = '#3c3c46'; x.fillRect(0, 0, cv.width, cv.height); } x.drawImage(src, 0, 0, cv.width, cv.height); return { mime: type, data: cv.toDataURL(type, 0.86).split(',')[1], scale: k };
};

// ---------------------------------------------------------------- the tools
const INTO = { model: 'inBase', animations: 'inAnims', textures: 'inExtra', items: 'inItems', gear: 'inGear', weapon: 'inWeapon', batch: 'inBatch', font: 'lkFile' };
const NOROOT = 'No output folder is chosen yet. Ask the person where the files should go, then call set_output_folder.';
function bakeResult(n) {
  const { folder, last } = output(); if (!last) { const e = new Error('Nothing was baked. ' + since(n).join(' / ')); throw e; }
  const m = last.meta, l = m.animations || m.items || m.portraits || [];
  return { ok: true, folder: (folder + '\\' + last.root).replace(/[\\/]+/g, '\\'), sheets: [...new Set(m.animations ? l.map(a => a.sheet) : [m.sheet])], pictures: m.animations ? l.reduce((s, a) => s + a.frames.length, 0) : l.length, quality: { errors: m.qc.errors || [], warnings: m.qc.warnings || [] } };
}
function state() {
  const P = S.P, o = { tab: S.id, tab_name: TABS[S.id], busy: busy(), output_folder: output().folder || null };
  if (busy()) o.doing = progress(); if (S.info) o.model = S.info.replace(/\n/g, ', '); else if (S.id !== 'fx') o.model = null;
  if (S.id === 'inv') o.items = S.items.map((i, k) => ({ row: k + 1, name: i.name, export: i.include }));
  else if (S.id === 'por') { o.expressions = S.exprs.map((e, k) => ({ row: k + 1, name: e.name, export: e.include, selected: k === S.exprSel })); }
  else { o.animations = S.anims.map((a, k) => ({ row: k + 1, name: a.name, export: a.include, frames: a.frames, loop: a.loop })); o.showing = { animation: $('pvAnim').selectedOptions[0] ? $('pvAnim').selectedOptions[0].text : null, frame: P.frame + 1, playing: P.playing }; }
  if (S.poses.length) o.poses = S.poses.map(p => p.name); if (S.gear.length) o.gear = S.gear.map(g => g.name); if (S.weapon) o.weapon = true;
  if (S.lights.length) o.lights = S.lights.map((l, k) => ({ row: k + 1, type: l.type, x: l.x, y: l.y, z: l.z, color: l.color, power: l.power, on: l.on, selected: k === S.lightSel }));
  if (P.finals) o.preview = { pictures: P.finals.length, width: P.finals[0].width, height: P.finals[0].height, names: P.names && (S.id === 'inv' || S.id === 'por') ? P.names : undefined };
  else o.preview = $('viewMsg').textContent.replace(/\n/g, ' ') || null;
  if (touching()) o.touch_up = 'on'; o.other_tabs_with_content = Object.values(WS).filter(w => w !== S && (w.model || w.items.length)).map(w => w.id); o.log = since(Math.max(0, mark() - 6)); return o;
}
const TOOLS = {
  async get_state() { return state(); },
  async list_controls({ search = '' }) {
    const q = String(search).trim().toLowerCase(), words = q.split(/\s+/).filter(Boolean), all = controls(), hay = c => `${c.ref} ${c.label} ${c.group} ${c.e.title || ''}`.toLowerCase();
    const l = q ? all.filter(c => words.every(w => hay(c).includes(w))) : all.filter(c => c.group !== 'Settings'); if (!l.length) return `Nothing on the ${TABS[S.id]} tab matches "${search}". Call list_controls without a search to see everything.`;
    const g = new Map(); for (const c of l) { if (!g.has(c.group)) g.set(c.group, []); g.get(c.group).push(line(c, !!q && l.length <= 40)); }
    return `${TABS[S.id]} tab\n` + [...g].map(([k, v]) => `\n[${k}]\n${v.join('\n')}`).join('\n');
  },
  async set_controls({ changes }, t) {
    if (!Array.isArray(changes) || !changes.length) throw new Error('changes must be a list like [{"control":"vmFov","value":"80"}].');
    const n = mark(), done = [], failed = []; for (const x of changes) { t.check(); try { if (!x || x.control === undefined || x.value === undefined) throw new Error('Every change needs control and value.'); done.push(await change(x.control, x.value, t)); } catch (e) { if (e.stop) throw e; failed.push({ control: x && x.control, error: e.message }); t.now(e.message, true); } }
    if (!done.length) { const e = new Error(failed.map(f => f.error).join('\n')); throw e; } return report({ now: done, ...(failed.length ? { failed } : {}) }, n);
  },
  async click({ control }, t) {
    await ready(t); if (control === 'openLook') { $('look').show(); return { ok: true, note: 'Settings is open.' }; } if (control === 'lkClose') { $('look').close(); return { ok: true }; }
    const c = find(control), n = mark();
    if (c.type === 'files') throw new Error('Files cannot be picked by clicking; use load_files.'); if (c.type === 'check box') return { now: [await change(control, String(!c.e.checked), t)] };
    if (c.type !== 'button' && c.type !== 'group') throw new Error(`${c.ref} is not a button; use set_controls.`);
    if (c.e.id === 'pickDir') throw new Error('Use set_output_folder instead; this button opens a window only a person can use.');
    if (['bakeDir', 'bakeZip', 'batchGo'].includes(c.e.id) && !output().folder) throw new Error(NOROOT);
    if (c.e.disabled) throw new Error(`${c.ref} is not available right now.`);
    t.now(c.label); await show(c, c.label); t.check(); c.e.click(); if (!await finish(t)) return report({ ok: true, note: later() }, n);
    if (c.e.id === 'bakeDir' || c.e.id === 'bakeZip') return bakeResult(n); return report({ ok: true }, n);
  },
  async switch_tab({ tab }, t) {
    if (!TABS[tab]) throw new Error('tab must be one of ' + Object.keys(TABS).join(', ')); await ready(t); if (tab === S.id) return state();
    const c = controls().find(x => x.e.dataset.ws === tab); t.now(TABS[tab]); await show(c, TABS[tab]); t.check(); c.e.click(); await finish(t); if (S.id !== tab) throw new Error('The tab could not be opened right now.'); return state();
  },
  async list_files({ path = '' }) { return JSON.parse(await (await api('ai/list?path=' + encodeURIComponent(path))).text()); },
  async load_files({ into, paths }, t) {
    if (typeof paths === 'string') paths = [paths]; if (!INTO[into]) throw new Error('into must be one of ' + Object.keys(INTO).join(', ')); if (!Array.isArray(paths) || !paths.length) throw new Error('paths must be a list of full Windows paths.');
    await ready(t); const e = $(INTO[into]); if (!there(e)) throw new Error(`The ${TABS[S.id]} tab does not take "${into}". ${S.id === 'inv' ? 'Use into=items.' : S.id === 'fx' ? 'It needs no files.' : 'Switch to another tab first.'}`);
    const list = new DataTransfer(), n = mark(), take = e.accept ? e.accept.split(',') : null; if (!e.multiple && paths.length > 1) throw new Error(`"${into}" takes one file at a time.`);
    for (const p of paths) { t.check(); const name = String(p).split(/[\\/]/).pop(); if (take && !take.some(x => name.toLowerCase().endsWith(x))) throw new Error(`"${into}" takes ${take.join(' ')} files, not ${name}.`); t.now('Reading ' + name); list.items.add(new File([await (await api('ai/read?path=' + encodeURIComponent(p))).arrayBuffer()], name)); }
    const c = controls().find(x => x.e === e); await show(c, `${c.label}: ${paths.length === 1 ? list.files[0].name : paths.length + ' files'}`); t.check(); e.files = list.files; fire(e, 'change'); const done = await finish(t);
    const bad = [...$('log').children].slice(n).filter(d => d.className === 'err').map(d => d.textContent); if (done && bad.length >= paths.length) throw new Error(bad.join('\n')); return report(done ? { ok: !bad.length, state: state() } : { ok: true, note: later() }, n);
  },
  async set_output_folder({ path }, t) { await ready(t); t.now(path); const p = await (await api('ai/outdir?path=' + encodeURIComponent(path || ''))).text(); showRoot(p); const c = find('pickDir'); await show(c, 'Save in ' + p); log(`Output folder: ${p}`); return { output_folder: p }; },
  async mouse({ on, x, y, to_x, to_y, shift = false, button = 'left', wheel = 0 }, t) {
    await ready(t); const cv = on === 'light_box' ? $('lbox') : on === 'preview' ? $('view') : null; if (!cv) throw new Error('on must be preview or light_box.'); if (![x, y].every(v => isFinite(v) && v >= 0 && v <= 1)) throw new Error('x and y must be fractions between 0 and 1.');
    if (on === 'light_box') { $('gLights').open = true; cv.scrollIntoView({ block: 'center' }); await sleep(60); } else if (['main', 'fx'].includes(S.id) && !touching()) throw new Error('The preview of this tab does not react to the mouse. Turn on Touch up to paint, or use the controls.');
    const r = cv.getBoundingClientRect(), at = (a, b) => [r.left + a * r.width, r.top + b * r.height], A = at(x, y), n = mark(), before = controls().map(c => [c.ref, read(c)]);
    if (wheel) { const k = clamp(Math.round(Math.abs(wheel)), 1, 40), what = `Wheel ${wheel > 0 ? 'up' : 'down'} ${k}`; t.now(what); await pointAt(...A, what); for (let i = 0; i < k; i++) { t.check(); cv.dispatchEvent(new WheelEvent('wheel', { deltaY: wheel > 0 ? -100 : 100, clientX: A[0], clientY: A[1], bubbles: true, cancelable: true })); await sleep(pace.ms ? 20 : 0); } }
    else { const drag = to_x !== undefined || to_y !== undefined, what = (drag ? 'Drag' : 'Click') + (shift ? ' with Shift' : ''); t.now(what); await stroke(cv, drag ? [A, at(clamp(+(to_x ?? x), -1, 2), clamp(+(to_y ?? y), -1, 2))] : [A], { shiftKey: !!shift, button: button === 'right' ? 2 : 0 }, what, t); }
    await finish(t); const old = new Map(before), changed = {}; for (const c of controls()) { const v = read(c); if (old.get(c.ref) !== v && c.type !== 'group') changed[c.ref] = v; } return report({ ok: true, changed }, n);
  },
  async paint({ strokes, tool = 'paint', color, size, picture }, t) {
    if (!Array.isArray(strokes) || !strokes.length) throw new Error('strokes must be a list of strokes, each a list of [x, y] points.'); if (typeof strokes[0][0] === 'number') strokes = [strokes];
    if (!strokes.every(s => Array.isArray(s) && s.length && s.every(p => Array.isArray(p) && p.length === 2 && p.every(isFinite)))) throw new Error('Every point must be [x, y].'); if (!['paint', 'erase', 'restore'].includes(tool)) throw new Error('tool must be paint, erase or restore.');
    await ready(t); if (!S.P.finals) throw new Error('There is no sprite to paint on yet.');
    if (!touching()) { const c = find('touchOn'); await show(c, 'Touch up'); c.e.click(); await finish(t); }
    if (picture !== undefined) { const n = S.P.finals.length; if (!(picture >= 1 && picture <= n)) throw new Error(`picture must be 1 to ${n}.`); $('tuCell').value = Math.round(picture) - 1; fire($('tuCell'), 'change'); }
    const c = find('touch/' + tool); await show(c, c.label); c.e.click(); if (color !== undefined) await change('tuColor', color, t); if (size !== undefined) await change('tuSize', size, t);
    for (const [i, s] of strokes.entries()) { t.check(); const what = `${c.label} ${i + 1}/${strokes.length}: ${s[0].join(', ')}${s.length > 1 ? ' to ' + s[s.length - 1].join(', ') : ''}`; t.now(what); await stroke($('view'), s.map(p => touchPos(Math.round(p[0]), Math.round(p[1]))), {}, what, t); }
    await finish(t); return { ok: true, strokes: strokes.length, sprite: { width: S.P.c.aw, height: S.P.c.ah } };
  },
  async screenshot({ what = 'preview', picture = 1 }, t) {
    if (!flags.baking) await settled(); let p, note;
    if (what === 'window') { hideCursor(); const b = await createImageBitmap(await (await api('ai/shot')).blob()); p = shrink(b, b.width, b.height, 1400, 'image/jpeg'); note = `The whole window, ${b.width}x${b.height}.`; }
    else if (what === 'light_box') { $('gLights').open = true; $('lbox').scrollIntoView({ block: 'center' }); await sleep(80); await settled(); p = shrink($('lbox'), $('lbox').width, $('lbox').height, 800); note = 'The light box.'; }
    else if (!S.P.finals) throw new Error('There is no picture yet: ' + $('viewMsg').textContent.replace(/\n/g, ' '));
    else if (what === 'sprite') { const f = S.P.finals[picture - 1], c = S.P.c; if (!f) throw new Error(`picture must be 1 to ${S.P.finals.length}.`); p = shrink(f, f.width, f.height, 1024, 'image/png', true); note = `Sprite ${picture} of ${S.P.finals.length}, ${f.width}x${f.height}, shown at ${+p.scale.toFixed(3)}x on gray. For paint it is ${c.aw}x${c.ah} pixels, so one of them is ${+(f.width * p.scale / c.aw).toFixed(2)} wide here.`; }
    else if (what === 'preview') { p = shrink($('view'), $('view').width, $('view').height, 1024); note = $('pvLabel').textContent || 'The preview.'; } else throw new Error('what must be preview, sprite, light_box or window.');
    t.now(note); return { picture: p, note };
  },
  async bake({ to = 'folder' }, t) { return TOOLS.click({ control: to === 'zip' ? 'bakeZip' : 'bakeDir' }, t); },
  async wait(_, t) { const n = mark(), was = flags.baking; const done = await finish(t); return done ? report(was ? bakeResult(n) : { ok: true, busy: false }, n) : { ok: true, busy: true, note: later() }; },
};
const TITLE = { get_state: () => 'Looks at the app', list_controls: a => a.search ? `Looks for "${a.search}"` : 'Reads the controls', set_controls: a => Array.isArray(a.changes) && a.changes.length > 1 ? `Changes ${a.changes.length} settings` : 'Changes a setting', click: () => 'Presses a button', switch_tab: a => `Opens ${TABS[a.tab] || a.tab}`, list_files: a => a.path ? `Looks into ${a.path}` : 'Looks for folders', load_files: a => `Loads ${Array.isArray(a.paths) ? a.paths.length : 1} file(s) as ${a.into}`, set_output_folder: () => 'Sets the output folder', mouse: a => `Mouse on the ${a.on === 'light_box' ? 'light box' : 'preview'}`, paint: () => 'Paints', screenshot: a => `Takes a picture (${(a.what || 'preview').replace('_', ' ')})`, bake: () => 'Bakes', wait: () => 'Waits' };

// ---------------------------------------------------------------- running them, one at a time
// view: { begin(who, title) -> step, line(step, text, bad), end(step, ok) } is the live feed; stopped() is the Stop button.
let chain = Promise.resolve();
const halt = m => Object.assign(new Error(m), { stop: true });
export function runTool(name, args, { who, view, stopped, signal, onLine }) {
  const job = chain.then(async () => {
    if (!TOOLS[name]) return { isError: true, content: [{ type: 'text', text: `Unknown tool "${name}". Tools: ${Object.keys(TOOLS).join(', ')}` }] };
    if (args === null || typeof args !== 'object' || Array.isArray(args)) args = {};
    const step = view.begin(who, String(TITLE[name](args)).slice(0, 200));
    const check = () => { if (stopped()) throw halt('The person pressed Stop. Do not continue until they ask you to.'); if (signal && signal.aborted) throw halt('Cancelled.'); };
    const t = { check, now: (s, bad) => { view.line(step, s, bad); if (onLine) onLine(s); } };
    try {
      check(); const r = await TOOLS[name](args, t); view.end(step, true);
      if (r && r.picture) return { content: [{ type: 'image', data: r.picture.data, mimeType: r.picture.mime }, { type: 'text', text: r.note }] };
      return { content: [{ type: 'text', text: typeof r === 'string' ? r : JSON.stringify(r) }] };
    } catch (e) { view.line(step, e.message, true); view.end(step, false); return { isError: true, content: [{ type: 'text', text: e.message }] }; }
  });
  chain = job.catch(() => {}); return job;
}
