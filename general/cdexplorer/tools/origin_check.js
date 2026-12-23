// Second opinion on origin.json that does not use blame: does the same line of code, ignoring spaces, exist
// in the last qfusion version Cocaine Diesel took over? Common one-liners match by chance, so this comes
// out a bit higher than blame, but the two should agree on most lines.
//   node origin_check.js <cdhistory> <qfusion> <cdexplorer folder>
'use strict';
const fs = require('fs');
const path = require('path');
const { execFileSync, spawnSync } = require('child_process');
const [, , CD, QF, OUT] = process.argv;
if (![CD, QF].every((d) => fs.existsSync(path.join(d, '.git')) || fs.existsSync(path.join(d, 'HEAD')))) { console.log('no history clones, skipping the double check of origin.json'); process.exit(0); }
const git = (d, a) => execFileSync('git', ['-C', d, ...a], { encoding: 'utf8', maxBuffer: 1 << 30 });
const { commit, files } = JSON.parse(fs.readFileSync(path.join(OUT, 'origin.json'), 'utf8'));
const mine = new Set(git(CD, ['rev-list', commit]).split('\n'));
const last = git(QF, ['rev-list', 'HEAD']).trim().split('\n').find((h) => mine.has(h));
console.log('last shared version:', git(QF, ['log', '-1', '--date=short', '--format=%h %ad %s', last]).trim());
const read = (c) => {
  const list = git(CD, ['ls-tree', '-r', c]).trim().split('\n').map((l) => l.match(/^\d+ blob (\w+)\t(.*)$/)).filter((m) => m && /\.(c|cpp|h|glsl|hlsl|lua)$/.test(m[2]) && !/(^|\/)libs\/|libsrcs|third-party/.test(m[2]));
  const r = spawnSync('git', ['-C', CD, 'cat-file', '--batch'], { input: list.map((m) => m[1]).join('\n') + '\n', maxBuffer: 1 << 30, env: Object.assign({}, process.env, { GIT_NO_LAZY_FETCH: '1' }) }).stdout;
  let at = 0; const out = new Map();
  for (const m of list) { const e = r.indexOf(10, at), head = r.slice(at, e).toString(), n = +head.split(' ')[2]; if (!n && !/ 0$/.test(head)) throw new Error('missing ' + m[2]); out.set(m[2], r.slice(e + 1, e + 1 + n).toString('utf8')); at = e + 2 + n; }
  return out;
};
const norm = (l) => l.replace(/\/\/.*$/, '').replace(/\s+/g, '');
const old = new Set();
for (const t of read(last).values()) for (const l of t.split('\n')) old.add(norm(l));
const now = read(commit);
let both = 0, blameOnly = 0, textOnly = 0, neither = 0;
const per = {};
for (const [f, runs] of Object.entries(files)) {
  const t = now.get('source/' + f) || now.get('base/' + f); if (!t) throw new Error('no ' + f);
  const own = [...runs.matchAll(/([qc])(\d+)/g)].map((m) => m[1].repeat(+m[2])).join('');
  t.split('\n').forEach((l, i) => {
    const s = norm(l); if ((s.match(/\w/g) || []).length < 12 || /^#include|^\*|^\/\*/.test(s)) return;
    const q = own[i] === 'q', x = old.has(s), p = per[f] = per[f] || [0, 0, 0]; p[0]++; if (q) p[1]++; if (x) p[2]++;
    if (q && x) both++; else if (q) blameOnly++; else if (x) textOnly++; else neither++;
  });
}
const all = both + blameOnly + textOnly + neither, P = (n) => (100 * n / all).toFixed(1) + '%';
console.log('lines compared', all, '| blame says qfusion', P(both + blameOnly), '| same text in old qfusion', P(both + textOnly), '| the two agree on', P(both + neither));
console.log('biggest differences:', Object.entries(per).sort((a, b) => Math.abs(b[1][2] - b[1][1]) - Math.abs(a[1][2] - a[1][1])).slice(0, 12).map(([f, p]) => f + ' ' + p.join('/')).join(', '));
