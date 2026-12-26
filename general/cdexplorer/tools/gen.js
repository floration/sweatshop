// Builds cdexplorer/index.html: parse the source, find the connections, lay out the map, pack it into one page.
//   node gen.js <cocainediesel checkout> <cdexplorer folder>
'use strict';
const fs = require('fs');
const path = require('path');
const zlib = require('zlib');
const { parseAll, walk, mask } = require('./parse');
const { TREE, LINKS, TOURS } = require('./atlas');

const [, , ROOT, OUT] = process.argv;
const problems = [];
const problem = (s) => problems.push(s);

// ---------- source files ----------
const files = parseAll(ROOT);
{
  // hud.lua is the one script that matters as much as the C++.
  const text = fs.readFileSync(path.join(ROOT, 'base/hud/hud.lua'), 'utf8').replace(/\r/g, '');
  const lines = text.split('\n');
  const syms = [];
  lines.forEach((l, a) => {
    const m = l.match(/^(?:local\s+)?function\s+([\w.]+)/) || (/^return function/.test(l) && [0, 'DrawHUD (main)']);
    if (!m) return;
    let b = a;
    while (b < lines.length - 1 && !/^end/.test(lines[b])) b++;
    syms.push({ kind: 'func', name: m[1], a, b, file: 'hud/hud.lua', sig: l.trim() });
  });
  files.push({ rel: 'hud/hud.lua', text, bytes: text.length, count: lines.length, syms, lua: true,
    lines: lines.map((l) => l.replace(/--.*$/, '').replace(/"[^"]*"/g, (s) => '"' + ' '.repeat(s.length - 2) + '"')), strs: lines.map((l) => l.replace(/--.*$/, '')) });
}
const fileBy = new Map(files.map((f, i) => [f.rel, Object.assign(f, { i })]));

// ---------- nodes ----------
const nodes = [];
const node = (o) => { o.i = nodes.length; o.kids = []; if (o.p != null) nodes[o.p].kids.push(o.i); nodes.push(o); return o; };
const unitOf = new Map(); // file rel -> unit node
const assetStem = new Map(); // 'loadout/deagle/fire' -> node
const assetFolder = new Map();
const libs = new Map();
const EXTS = ['.cpp', '.h', '.hlsl', '.glsl', '.lua'];

function docFor(f, a) {
  const L = f.text.split('\n');
  let k = a - 1, out = [];
  if (k >= 0 && /\*\/\s*$/.test(L[k])) {
    while (k >= 0) { out.unshift(L[k]); if (/\/\*/.test(L[k])) break; k--; }
  } else while (k >= 0 && /^\s*\/\//.test(L[k])) out.unshift(L[k--]);
  const s = out.map((l) => l.replace(/^\s*(\/\/+|\/\*+|\*+\/|\*+)\s?/, '').replace(/\*+\/\s*$/, '').trim()).filter((l) => l && !/^[=\-*~]+$/.test(l)).join(' ').trim();
  return s.length > 260 || /copyright|GNU|^\w+$/i.test(s) ? '' : s;
}

let mod, sub;
const baseFiles = walk(path.join(ROOT, 'base')).map((p) => path.relative(path.join(ROOT, 'base'), p).replace(/\\/g, '/'));
const usedAssets = new Set();
function assetUnit(dir, desc) {
  const own = baseFiles.filter((f) => path.posix.dirname(f) === dir || (dir.split('/').length > 1 && f.startsWith(dir + '/')));
  if (!own.length) return problem('empty asset folder ' + dir);
  const u = node({ k: 'unit', p: sub.i, id: 'base/' + dir, n: dir.split('/').slice(1).join('/') || dir, d: desc, asset: 1 });
  assetFolder.set(dir, u);
  const stems = new Map();
  for (const f of own) {
    if (usedAssets.has(f)) continue;
    usedAssets.add(f);
    const cut = f.lastIndexOf('/') + 1, dot = f.indexOf('.', cut + 1);
    const stem = dot < 0 ? f : f.slice(0, dot), ext = dot < 0 ? '' : f.slice(dot);
    if (!stems.has(stem)) stems.set(stem, []);
    stems.get(stem).push([ext, fs.statSync(path.join(ROOT, 'base', f)).size]);
  }
  for (const [stem, ex] of stems) {
    assetStem.set(stem, node({ k: 'file', p: u.i, id: 'base/' + stem, n: stem.slice(dir.length + 1), x: ex.map((e) => e[0]).join(' '), size: ex.reduce((s, e) => s + e[1], 0), paths: ex.map((e) => stem + e[0]) }));
  }
}
for (const raw of TREE.split('\n')) {
  const l = raw.trim();
  if (!l) continue;
  const c = l.slice(l[0] === '@' || l[0] === '#' || l[0] === '*' ? 1 : 0).split('|').map((s) => s.trim());
  if (l[0] === '@') mod = node({ k: 'mod', p: null, id: c[0], n: c[1], row: +c[2], aspect: +c[3], d: c[4] });
  else if (l[0] === '#') sub = node({ k: 'sub', p: mod.i, id: c[0], n: c[1], d: c[2] });
  else if (l[0] === '*' && mod.id === 'libs') libs.set(c[0], node({ k: 'unit', p: sub.i, id: 'libs/' + c[0], n: c[0], d: c[1], lib: 1 }));
  else if (l[0] === '*') {
    if (c[0].endsWith('/*')) {
      const top = c[0].slice(0, -2);
      const dirs = [...new Set(baseFiles.filter((f) => f.startsWith(top + '/') && f.split('/').length > 2).map((f) => f.split('/').slice(0, 2).join('/')))].sort();
      dirs.forEach((d) => assetUnit(d, c[1]));
    } else assetUnit(c[0], c[1]);
  } else {
    let [id, list] = c[0].split('=').map((s) => s.trim());
    list = (list || id).split(/\s+/);
    const own = [];
    for (const s of list) for (const e of EXTS) if (fileBy.has(s + e)) own.push(fileBy.get(s + e));
    if (!own.length) { problem('atlas: no files for ' + id); continue; }
    const u = node({ k: 'unit', p: sub.i, id, n: id.split('/').pop(), d: c[1], files: own.map((f) => f.i), lines: own.reduce((s, f) => s + f.count, 0) });
    for (const f of own) { if (unitOf.has(f.rel)) problem('atlas: ' + f.rel + ' is listed twice'); unitOf.set(f.rel, u); }
  }
}
for (const f of files) if (!unitOf.has(f.rel)) problem('atlas: no home for ' + f.rel);
if (problems.length) { console.log(problems.join('\n')); process.exit(1); }

const sideOf = (rel) => rel.split('/')[0];
const VARIANT = { macos: 5, metal_backend: 5, linux: 4, unix: 3, livepp: 0 };
const variantCost = (rel) => { for (const k in VARIANT) if (rel.split('/').pop().startsWith(k)) return VARIANT[k]; return 0; };
const byName = new Map();
const KIND = { func: 0, type: 1, data: 2 };
const symNodes = [];
for (const kind of ['func', 'type', 'data']) for (const f of files) for (const s of f.syms) {
  if (s.kind !== kind) continue;
  const n = node({ k: kind, p: unitOf.get(f.rel).i, n: s.name, id: f.rel + ':' + s.name, f: f.i, a: s.a, b: s.b, more: s.more, d: docFor(f, s.a), s });
  symNodes.push(n);
  const key = s.name.split('::').pop();
  // X::X is a constructor. A plain X in the code should lead to the type instead.
  if (!/^(\w+)::~?\1$/.test(s.name)) { if (!byName.has(key)) byName.set(key, []); byName.get(key).push(n); }
  n.stat = !!s.stat; n.rel = f.rel;
}
// Several pieces of a class can share a name (constructors); find() wants the function first.
const find = (name) => {
  if (name.startsWith('unit:')) return nodes.find((n) => n.k === 'unit' && n.id === name.slice(5));
  if (name.startsWith('mod:')) return nodes.find((n) => n.k === 'mod' && n.id === name.slice(4));
  const c = byName.get(name);
  return c && c.slice().sort((a, b) => (KIND[a.k] - KIND[b.k]) || variantCost(a.rel) - variantCost(b.rel) || (a.rel === 'server/server.cpp') - (b.rel === 'server/server.cpp'))[0];
};

// ---------- connections ----------
const edges = new Map();
function edge(a, b, kind, label, count = 1) {
  if (!a || !b || a.i === b.i) return;
  const k = a.i + '>' + b.i + ':' + kind;
  const e = edges.get(k);
  if (e) e[3] += count; else edges.set(k, [a.i, b.i, kind, count, label || '']);
}
const SHORT_OK = new Set(['cl', 'cls', 'sv', 'svs', 'svc', 'cg', 'cgs', 'pm', 'pml', 'cge', 'bomb', 'chat', 'game']);
const isShader = (rel) => rel.includes('/hlsl/');
function resolve(name, from, called) {
  let c = byName.get(name);
  if (!c) return null;
  const here = from.rel, unit = from.p;
  let best = null, cost = 1e9;
  for (const n of c) {
    if (isShader(n.rel) !== isShader(here) && !(isShader(here) && n.rel.endsWith('shader_shared.h'))) continue;
    if (n.rel.endsWith('.lua') !== here.endsWith('.lua')) continue;
    if (n.rel.startsWith('tools/') && sideOf(here) !== 'tools') continue;
    const same = n.rel === here, sameUnit = n.p === unit;
    if (n.stat && !same && !sameUnit) continue;
    if (n.rel.startsWith('client/') && sideOf(here) === 'gameshared') continue;
    if (called && n.k === 'data') continue;
    let v = (same ? 0 : sameUnit ? 1 : sideOf(n.rel) === sideOf(here) ? 3 : 4) + variantCost(n.rel) * 0.2;
    if (n.rel === 'server/server.cpp' && !same) v += 5;
    if (/metal_backend/.test(here) && /metal_backend/.test(n.rel)) v = 0;
    if (isShader(here) && !same && !n.rel.includes('/include/') && !n.rel.endsWith('.h')) continue;
    if (v < cost) { cost = v; best = n; }
  }
  return best;
}
const cge = {}, gametype = {}, cdlib = {};
{
  const grab = (rel, name) => { const f = fileBy.get(rel); const s = f.syms.find((x) => x.name === name); return f.lines.slice(s.a, s.b + 1).join('\n'); };
  for (const m of grab('cgame/cg_syscalls.cpp', 'GetCGameAPI').matchAll(/globals\.(\w+)\s*=\s*(\w+)/g)) cge[m[1]] = m[2];
  for (const [rel, fn] of [['game/gt_bomb.cpp', 'GetBombGametype'], ['game/gt_gladiator.cpp', 'GetGladiatorGametype']])
    for (const m of grab(rel, fn).matchAll(/\.?(\w+)\s*=\s*((?:Bomb|Gladiator)_\w+)/g)) (gametype[m[1]] = gametype[m[1]] || []).push(m[2]);
  for (const m of fileBy.get('cgame/cg_hud.cpp').strs.join('\n').matchAll(/\{\s*"(\w+)",\s*(\w+)\s*\}/g)) cdlib[m[1]] = m[2];
  if (Object.keys(cge).length < 8 || Object.keys(gametype).length < 6 || Object.keys(cdlib).length < 18) problem('function tables came out short');
}
const cvars = [], cmds = [];
const assetKeys = (s) => s.replace(/^\//, '').replace(/\.(cd\w+|mp3|ogg|wav|glb|png|jpg|dds|lua|msdf|zst)(\.zst)?$/, '');
for (const n of symNodes) {
  const f = files[n.f];
  for (const [a, b] of [[n.a, n.b], ...(n.more || [])]) {
    const code = f.lines.slice(a, b + 1).join('\n');
    const strs = f.strs.slice(a, b + 1).join('\n');
    const re = /[A-Za-z_]\w*/g;
    let m;
    while ((m = re.exec(code))) {
      const id = m[0];
      if (!byName.has(id) || id === n.n) continue;
      const pre = code.slice(Math.max(0, m.index - 3), m.index).trimEnd();
      const post = code.slice(m.index + id.length, m.index + id.length + 40);
      if (/(\.|->)$/.test(pre)) continue;
      const called = /^\s*(<[^;(){}]*>)?\s*\(/.test(post);
      const t = resolve(id, n, called);
      if (!t) continue;
      if (t.k === 'data') {
        if (id.length <= 4 && !(SHORT_OK.has(id) && /^\s*(\.|->)/.test(post))) continue;
        if (n.k === 'func' && new RegExp('[\\w>*&]\\s+[*&]?' + id + '\\s*[=;,)\\[{:]').test(code) && !new RegExp('(return|=|,|\\()\\s*' + id + '\\b').test(code.split(new RegExp('\\w\\s+[*&]?' + id + '\\b'))[0])) continue;
        edge(n, t, 'data');
      } else if (t.k === 'type') edge(n, t, 'type');
      else if (called) edge(n, t, 'call');
      else if (id.length > 4 && !/^(format|value|state|layout|noise)$/.test(id) && t.rel !== undefined && /[A-Z_]/.test(id)) edge(n, t, 'ref');
    }
    for (const x of code.matchAll(/\bcge->(\w+)/g)) if (cge[x[1]]) edge(n, find(cge[x[1]]), 'link', 'through the client game table');
    for (const x of code.matchAll(/level\.gametype\.(\w+)\s*\(/g)) for (const g of gametype[x[1]] || []) edge(n, find(g), 'link', 'through the game mode table');
    if (f.lua) for (const x of code.matchAll(/\bcd\.(\w+)/g)) if (cdlib[x[1]]) edge(n, find(cdlib[x[1]]), 'link', 'Lua calls C++');
    for (const x of strs.matchAll(/"([^"\n]{3,90})"/g)) {
      const s = assetKeys(x[1]);
      if (assetStem.has(s)) edge(n, assetStem.get(s), 'asset');
      else if (/^\w+\/.*\{\}/.test(s)) {
        const top = s.split('/')[0];
        const u = [...assetFolder].find(([d]) => d.split('/')[0] === top);
        if (u) edge(n, nodes[u[1].p], 'asset', 'by name: "' + s + '"');
      }
    }
  }
}
for (const f of files) {
  const u = unitOf.get(f.rel);
  const all = f.strs.join('\n');
  const inside = (pos) => { const line = all.slice(0, pos).split('\n').length - 1; return symNodes.find((n) => n.f === f.i && n.k === 'func' && n.a <= line && n.b >= line); };
  for (const x of all.matchAll(/#include\s+[<"]([^>"]+)[>"]/g)) {
    const inc = x[1];
    const lib = libs.get(inc.split('/')[0]) || (/^vulkan/.test(inc) && libs.get('vulkan-headers')) || (/^(Metal|Foundation|QuartzCore)\//.test(inc) && libs.get('metal-cpp')) || (/^SDL3?/.test(inc) && libs.get('sdl')) || (/freetype|ft2build/.test(inc) && libs.get('freetype'));
    if (lib) edge(u, lib, 'include');
    if (isShader(f.rel)) { const t = [...unitOf].find(([rel]) => rel.endsWith('/' + inc.replace(/^(\.\.\/)+/, '')) && (isShader(rel) || /shader_shared/.test(rel))); if (t) edge(u, t[1], 'include'); else problem('shader include not found: ' + inc); }
  }
  for (const x of all.matchAll(/NewCvar\(\s*"([^"]+)"\s*,\s*("([^"]*)"|[^,]+)/g)) { const n = inside(x.index); cvars.push([x[1], x[3] != null ? x[3] : x[2].trim(), (n || u).i]); }
  for (const x of all.matchAll(/\bAddCommand\(\s*"([^"]+)"\s*,\s*(\w+)?/g)) { const t = x[2] && resolve(x[2], { rel: f.rel, p: u.i }, true); cmds.push([x[1], (t || inside(x.index) || u).i]); }
  if (f.rel.endsWith('shader_variants.h')) {
    const v = symNodes.find((n) => n.n === 'VisitShaderDescriptors');
    const names = new Set([...all.matchAll(/"(\w+)"/g)].map((x) => x[1]));
    for (const s of names) { const t = unitOf.get('client/renderer/hlsl/' + s + '.hlsl'); if (t) edge(v, t, 'link', 'builds this shader'); }
  }
}
for (const b of baseFiles) {
  if (!/\.(cdsfx|cdvfx|cdmaterial)$/.test(b)) continue;
  const from = assetStem.get(b.slice(0, b.indexOf('.', b.lastIndexOf('/') + 2)));
  if (!from) continue;
  for (const x of fs.readFileSync(path.join(ROOT, 'base', b), 'utf8').matchAll(/[\w\-]+(?:\/[\w\-.]+)+/g)) { const t = assetStem.get(assetKeys(x[0])); if (t) edge(from, t, 'asset'); }
}
for (const l of LINKS.split('\n')) {
  const m = l.match(/^(\S+) > (\S+) : (.*)$/);
  if (!m) { if (l.trim()) problem('bad link line ' + l); continue; }
  const a = find(m[1]), b = find(m[2]);
  if (!a || !b) { problem('link target missing: ' + l); continue; }
  edge(a, b, 'link', m[3]);
}
const tours = TOURS.map((t) => ({ title: t.title, text: t.text, steps: t.steps.map(([w, s]) => { const n = find(w); if (!n) problem('tour stop missing: ' + w); return [n ? n.i : 0, s]; }) }));

// ---------- layout ----------
const lens = (n) => n.b - n.a + 1 + (n.more || []).reduce((s, m) => s + m[1] - m[0] + 1, 0);
function pack(list, aspect, gap) {
  let area = 0, wide = 0;
  for (const n of list) { area += (n.w + gap) * (n.h + gap); wide = Math.max(wide, n.w); }
  let best = null;
  for (let t = 0.8; t < 1.7; t += 0.08) {
    const W = Math.max(wide, Math.sqrt(area * aspect) * t);
    let x = 0, y = 0, row = 0, right = 0;
    const pos = [], rows = [[]];
    for (const n of list) {
      if (x > 0 && x + n.w > W) { y += row + gap; x = 0; row = 0; rows.push([]); }
      pos.push([x, y]); rows[rows.length - 1].push(pos.length - 1);
      x += n.w + gap; right = Math.max(right, x - gap); row = Math.max(row, n.h);
    }
    const H = y + row;
    const score = right * H / area + Math.abs(Math.log(right / H / aspect)) * 0.5;
    if (!best || score < best.score) best = { score, pos, w: right, h: H, rows };
  }
  // Spread each row out so the right edges line up.
  for (const r of best.rows) {
    const end = best.pos[r[r.length - 1]][0] + list[r[r.length - 1]].w, slack = best.w - end;
    if (r.length > 1 && slack < best.w * 0.4) r.forEach((k, j) => { best.pos[k][0] += slack * j / (r.length - 1); });
  }
  return best;
}
let seed = 7;
const rnd = () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff;
const up = nodes.map((n) => { const a = []; for (let p = n.i; p != null; p = nodes[p].p) a.push(p); return a.reverse(); });
function arrange(list, aspect, gap, depth) {
  // Try swaps and keep the ones that shorten the wires between siblings.
  const idx = new Map(list.map((n) => [n.i, n]));
  const wires = new Map();
  for (const e of edges.values()) {
    const a = up[e[0]][depth], b = up[e[1]][depth];
    if (a !== b && idx.has(a) && idx.has(b)) { const k = a < b ? a + ',' + b : b + ',' + a; wires.set(k, (wires.get(k) || 0) + e[3]); }
  }
  const W = [...wires].map(([k, v]) => [...k.split(',').map(Number), Math.sqrt(v)]);
  let order = list.slice().sort((a, b) => b.h - a.h), cur = pack(order, aspect, gap);
  const cost = (o, p) => {
    const at = new Map(o.map((n, i) => [n.i, [p.pos[i][0] + n.w / 2, p.pos[i][1] + n.h / 2]]));
    let c = 0, tot = 0;
    for (const [a, b, v] of W) { const A = at.get(a), B = at.get(b); c += v * Math.hypot(A[0] - B[0], A[1] - B[1]); tot += v; }
    return (tot ? c / tot / Math.sqrt(p.w * p.h) : 0) + p.score * 1.2;
  };
  let best = cost(order, cur);
  if (list.length > 2) for (let k = 0; k < 900; k++) {
    const o = order.slice(), i = Math.floor(rnd() * o.length), j = Math.floor(rnd() * o.length);
    if (i === j) continue;
    if (rnd() < 0.5) [o[i], o[j]] = [o[j], o[i]]; else o.splice(j, 0, o.splice(i, 1)[0]);
    const p = pack(o, aspect, gap), c = cost(o, p);
    if (c < best) { best = c; order = o; cur = p; }
  }
  return { order, p: cur };
}
function box(n, order, p, pad, head) {
  n.w = p.w + pad * 2; n.h = p.h + pad + head; n.head = head;
  order.forEach((c, i) => { c.rx = pad + p.pos[i][0]; c.ry = head + p.pos[i][1]; });
}
for (const n of nodes) if (KIND[n.k] !== undefined) { const q = Math.sqrt(lens(n)); n.w = Math.round(Math.min(460, 130 + 15 * q + Math.min(60, n.n.length * 3))); n.h = Math.round(Math.min(260, 40 + 11 * q)); }
else if (n.k === 'file') { n.w = 96; n.h = 28; }
const kidsOf = (n) => n.kids.map((i) => nodes[i]);
for (const u of nodes) if (u.k === 'unit') {
  if (!u.kids.length) { u.w = 520; u.h = 240; u.head = 0; continue; }
  const k = kidsOf(u), p = pack(k, 1.5, u.asset ? 9 : 16);
  const head = Math.max(u.asset ? 40 : 70, 0.075 * Math.max(p.w, p.h));
  box(u, k, p, u.asset ? 12 : 24, head);
  u.w = Math.max(u.w, u.asset ? 230 : 420);
}
for (const s of nodes) if (s.k === 'sub') { const { order, p } = arrange(kidsOf(s), 1.45, /^a_/.test(s.id) ? 50 : 90, 2); box(s, order, p, 70, Math.max(150, 0.075 * Math.max(p.w, p.h))); }
for (const m of nodes) if (m.k === 'mod') { const { order, p } = arrange(kidsOf(m), m.aspect, 170, 1); box(m, order, p, 130, Math.max(300, 0.085 * Math.max(p.w, p.h))); }
const mods = nodes.filter((n) => n.k === 'mod');
// Small modules matter as much as big ones, so blow them up until their text fits on the first screen.
const grow = (n, f) => { for (const k of ['w', 'h', 'head', 'rx', 'ry']) if (n[k]) n[k] *= f; n.kids.forEach((c) => grow(nodes[c], f)); };
for (const m of mods) grow(m, Math.max(1, Math.min(2.1, Math.sqrt(2.7e7 / (m.w * m.h)))));
const GAP = 1500;
const ORDER = ['tools', 'assets', 'shaders', 'libs', 'client', 'cgame', 'renderer', 'audio', 'server', 'game', 'shared', 'core', 'platform'];
const rows = [...new Set(mods.map((m) => m.row))].sort().map((r) => mods.filter((m) => m.row === r).sort((a, b) => ORDER.indexOf(a.id) - ORDER.indexOf(b.id)));
const rowW = rows.map((r) => r.reduce((s, m) => s + m.w, 0));
const worldW = Math.max(...rows.map((r, i) => rowW[i] + GAP * (r.length - 1)));
let y = 0;
rows.forEach((r, i) => {
  const h = Math.max(...r.map((m) => m.h));
  const gap = Math.min(GAP * 2.4, r.length > 1 ? (worldW - rowW[i]) / (r.length - 1) : 0);
  let x = (worldW - rowW[i] - gap * (r.length - 1)) / 2;
  for (const m of r) { m.X = x; m.Y = y + (h - m.h) / 2; x += m.w + gap; }
  y += h + GAP;
});
const place = (n) => { for (const c of kidsOf(n)) { c.X = n.X + c.rx; c.Y = n.Y + c.ry; place(c); } };
mods.forEach(place);
// Nothing may stick out of its parent or sit on a sibling.
for (const n of nodes) {
  const k = kidsOf(n);
  for (const c of k) if (c.X < n.X - 1 || c.Y < n.Y + n.head - 1 || c.X + c.w > n.X + n.w + 1 || c.Y + c.h > n.Y + n.h + 1) problem('layout: ' + c.id + ' sticks out of ' + n.id);
  for (let i = 0; i < k.length; i++) for (let j = i + 1; j < k.length; j++) { const a = k[i], b = k[j]; if (a.X < b.X + b.w - 1 && b.X < a.X + a.w - 1 && a.Y < b.Y + b.h - 1 && b.Y < a.Y + a.h - 1) problem('layout: ' + a.id + ' overlaps ' + b.id); }
}
if (problems.length) { console.log([...new Set(problems)].slice(0, 40).join('\n')); process.exit(1); }

// ---------- who wrote it ----------
// Counts lines with actual code on them: no blank lines, comments, lone braces or bare string lists.
const origin = JSON.parse(fs.readFileSync(path.join(OUT, 'origin.json'), 'utf8')).files;
for (const f of files) {
  const runs = origin[f.rel];
  if (!runs) { if (!/_noise\.cpp$/.test(f.rel)) problem('origin.json has nothing on ' + f.rel); continue; }
  f.own = [];
  for (const m of runs.matchAll(/([qc])(\d+)/g)) for (let k = 0; k < +m[2]; k++) f.own.push(m[1]);
  const n = f.text.replace(/\n$/, '').split('\n').length;
  if (Math.abs(f.own.length - n) > 1) problem('origin.json does not line up with ' + f.rel + ': ' + f.own.length + ' against ' + n);
}
const tally = (f, ranges) => { const o = [0, 0]; if (f.own) for (const [a, b] of ranges) for (let k = a; k <= b; k++) if (/\w/.test(f.lines[k] || '') && f.own[k]) o[f.own[k] === 'q' ? 0 : 1]++; return o; };
for (const n of nodes) {
  if (n.f != null) n.o = tally(files[n.f], [[n.a, n.b], ...(n.more || [])]);
  else if (n.files) n.o = n.files.map((i) => tally(files[i], [[0, files[i].lines.length - 1]])).reduce((s, o) => [s[0] + o[0], s[1] + o[1]], [0, 0]);
}
for (const k of ['sub', 'mod']) for (const n of nodes) if (n.k === k) n.o = kidsOf(n).reduce((s, c) => c.o ? [s[0] + c.o[0], s[1] + c.o[1]] : s, [0, 0]);
if (problems.length) { console.log(problems.slice(0, 40).join('\n')); process.exit(1); }
const pct = (o) => (100 * o[0] / Math.max(1, o[0] + o[1])).toFixed(1) + '%';
console.log('still qfusion:', pct(mods.reduce((s, m) => [s[0] + m.o[0], s[1] + m.o[1]], [0, 0])), mods.filter((m) => m.o[0] + m.o[1]).map((m) => m.id + ' ' + pct(m.o)).join(', '));

// ---------- review notes ----------
require('./notes').pinNotes(nodes, files, OUT, problem);
if (problems.length) { console.log(problems.slice(0, 60).join('\n')); process.exit(1); }

// ---------- output ----------
const KK = ['mod', 'sub', 'unit', 'func', 'type', 'data', 'file'];
const EK = ['call', 'ref', 'type', 'data', 'include', 'asset', 'link'];
const R = Math.round;
const read = (p) => fs.readFileSync(path.join(OUT, p));
const labels = [''];
const lab = (s) => { let i = labels.indexOf(s); if (i < 0) i = labels.push(s) - 1; return i; };
const data = {
  commit: read('commit.txt').toString().trim(),
  // kind, parent, name, x, y, w, h, header, description, file, first line, last line, extra
  n: nodes.map((n) => {
    const x = n.more ? { more: n.more } : {};
    if (n.k === 'mod' || n.k === 'sub') x.id = n.id;
    if (n.k === 'unit') { x.id = n.id; if (n.files) x.files = n.files; if (n.lines) x.lines = n.lines; if (n.lib) x.lib = 1; if (n.asset) x.asset = 1; }
    if (n.k === 'file') { x.ext = n.x; x.size = n.size; x.paths = n.paths; }
    if (n.s && n.s.sub) x.sub = n.s.sub;
    if (n.o && n.o[0] + n.o[1]) x.o = n.o;
    if (n.note) x.t = n.note;
    return [KK.indexOf(n.k), n.p == null ? -1 : n.p, n.n, R(n.X), R(n.Y), R(n.w), R(n.h), R(n.head || 0), n.d || '', n.f == null ? -1 : n.f, n.a || 0, n.b || 0, Object.keys(x).length ? x : 0];
  }),
  e: [...edges.values()].map((e) => [e[0], e[1], EK.indexOf(e[2]), e[3], lab(e[4])]),
  labels, cvars, cmds, tours,
  files: files.map((f) => [f.rel, f.count, f.text, origin[f.rel] || '']),
};
const kindCount = {};
for (const e of data.e) kindCount[EK[e[2]]] = (kindCount[EK[e[2]]] || 0) + 1;
data.stats = { files: files.length, lines: files.reduce((s, f) => s + f.count, 0), funcs: symNodes.filter((n) => n.k === 'func').length, types: symNodes.filter((n) => n.k === 'type').length, data: symNodes.filter((n) => n.k === 'data').length, edges: data.e.length };
const gz = zlib.gzipSync(Buffer.from(JSON.stringify(data)), { level: 9 }).toString('base64');
const html = read('src/page.html').toString()
  .replace('/*STYLE*/', () => read('src/style.css').toString())
  .replace('/*APP*/', () => read('src/app.js').toString())
  .replace('MAPDATA', () => gz);
fs.writeFileSync(path.join(OUT, 'index.html'), html);
console.log(JSON.stringify(data.stats), JSON.stringify(kindCount));
console.log('world', R(worldW), R(y - GAP), mods.map((m) => m.id + ' ' + R(m.w) + 'x' + R(m.h)).join(', '));
console.log('cvars', cvars.length, 'commands', cmds.length, 'page', (html.length / 1048576).toFixed(2), 'MB');
fs.writeFileSync(path.join(OUT, 'obj/edges.txt'), data.e.map((e) => nodes[e[0]].id + ' -> ' + nodes[e[1]].id + ' ' + EK[e[2]] + ' ' + e[3]).join('\n'));
