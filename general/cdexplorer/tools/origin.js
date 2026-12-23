// Works out who wrote every line: qfusion (the engine Cocaine Diesel was forked from) or the CD devs.
// Uses git blame over the full shared history and saves the answer in origin.json, so this only runs
// again when commit.txt changes.
//   node origin.js <blobless clone of cocainediesel> <blobless clone of qfusion> <cdexplorer folder>
'use strict';
const fs = require('fs');
const os = require('os');
const path = require('path');
const { execFile, execFileSync, spawnSync } = require('child_process');
const [, , CD, QF, OUT] = process.argv;
const commit = fs.readFileSync(path.join(OUT, 'commit.txt'), 'utf8').trim();
const dest = path.join(OUT, 'origin.json');
if (fs.existsSync(dest) && JSON.parse(fs.readFileSync(dest, 'utf8')).commit === commit) { console.log('origin.json is up to date'); process.exit(0); }
if (!fs.existsSync(CD) || !fs.existsSync(QF)) {
  console.log('origin.json is missing or old. Clone both histories next to build.bat first:');
  console.log('  git clone --filter=blob:none --no-checkout --single-branch https://github.com/mikejsavage/cocainediesel cdhistory');
  console.log('  git clone --filter=blob:none --no-checkout --single-branch https://github.com/Qfusion/qfusion qfusion');
  process.exit(1);
}
try { os.setPriority(os.constants.priority.PRIORITY_LOW); } catch (e) {}
const git = (d, a, o) => execFileSync('git', ['-C', d, ...a], Object.assign({ encoding: 'utf8', maxBuffer: 1 << 30 }, o));

// 1. Get every version of every code file in one go. Blame would otherwise fetch them one by one.
const CODE = /\.(c|cc|cpp|h|hpp|glsl|hlsl|lua|as|asc|metal)$/;
const isCode = (p) => CODE.test(p) && !/(^|\/)libs\/|libsrcs|third-party/.test(p);
const want = new Set();
for (const l of git(CD, ['log', '--raw', '--no-abbrev', '--no-renames', '-m', '--root', '--format=', commit]).split('\n')) {
  const m = l.match(/^:\d+ \d+ ([0-9a-f]{40}) ([0-9a-f]{40}) \w+\t(.*)$/);
  if (!m || !isCode(m[3])) continue;
  for (const h of [m[1], m[2]]) if (!/^0+$/.test(h)) want.add(h);
}
const have = new Set(git(CD, ['cat-file', '--batch-all-objects', '--batch-check=%(objectname)']).split('\n'));
const need = [...want].filter((h) => !have.has(h));
console.log('file versions', want.size, 'to fetch', need.length);
for (let i = 0; i < need.length; i += 8000) {
  const r = spawnSync('git', ['-C', CD, '-c', 'fetch.negotiationAlgorithm=noop', 'fetch', 'origin', '--no-tags', '--no-write-fetch-head', '--recurse-submodules=no', '--filter=blob:none', '--stdin'], { input: need.slice(i, i + 8000).join('\n') + '\n', encoding: 'utf8', maxBuffer: 1 << 28 });
  if (r.status) { console.log(r.stderr.slice(-800)); process.exit(1); }
  console.log('fetched', Math.min(need.length, i + 8000));
}

// 2. A commit is qfusion's if it is in their repository, or if their author's work was copied over by hand.
const theirs = new Set(git(QF, ['rev-list', 'HEAD']).trim().split('\n'));
const people = new Set(git(QF, ['log', '--format=%an']).trim().split('\n'));
const ours = git(CD, ['log', '--format=%H|%an', commit]).trim().split('\n').map((l) => l.split('|'));
let picked = 0;
for (const [h, a] of ours) if (!theirs.has(h) && people.has(a)) { theirs.add(h); picked++; }
console.log('copied over by hand', picked, 'commits');

// Following moved code makes blame open every file in a commit, models and sounds included. So replay the
// whole history as a copy with nothing but code in it, and remember which copy belongs to which commit.
const tmp = path.join(OUT, 'obj');
const mk = (n) => path.join(tmp, n);
git(CD, ['tag', '-f', 'mapped', commit]);
const stream = execFileSync('git', ['-C', CD, 'fast-export', '--no-data', '--reencode=yes', '--export-marks=' + mk('marks_old.txt'), 'refs/tags/mapped'], { maxBuffer: 1 << 30 }).toString('latin1');
const keep = [];
let at = 0, dropped = 0;
while (at < stream.length) {
  let e = stream.indexOf('\n', at); if (e < 0) e = stream.length;
  const l = stream.slice(at, e);
  if (l.startsWith('data ')) { const n = +l.slice(5); keep.push(l + '\n' + stream.slice(e + 1, e + 1 + n)); at = e + 1 + n; continue; }
  at = e + 1;
  const m = l.match(/^(?:M \d+ \S+|D) (.*)$/);
  if (m && !isCode(m[1].replace(/^"|"$/g, ''))) { dropped++; continue; }
  keep.push(l + '\n');
}
const imp = spawnSync('git', ['-C', CD, 'fast-import', '--force', '--quiet', '--export-marks=' + mk('marks_new.txt')], { input: Buffer.from(keep.join('').replace(/refs\/tags\/mapped/g, 'refs/heads/codeonly'), 'latin1'), maxBuffer: 1 << 28 });
if (imp.status) { console.log(String(imp.stderr).slice(0, 1500)); process.exit(1); }
const marks = (n) => new Map(fs.readFileSync(mk(n), 'utf8').trim().split('\n').map((l) => l.split(' ')));
const oldBy = marks('marks_old.txt'), newBy = marks('marks_new.txt'), original = new Map();
for (const [m, h] of newBy) original.set(h, oldBy.get(m));
const tip = git(CD, ['rev-parse', 'refs/heads/codeonly']).trim();
if (original.get(tip) !== commit) { console.log('the code-only history does not end at ' + commit); process.exit(1); }
if (git(CD, ['rev-parse', tip + ':source/game']).trim() !== git(CD, ['rev-parse', commit + ':source/game']).trim()) { console.log('the code-only history came out different'); process.exit(1); }
console.log('code-only history', newBy.size, 'commits, left out', dropped, 'other file changes');

// 3. Blame, ignoring whitespace and following code that moved within or between files.
const files = git(CD, ['ls-tree', '-r', '--name-only', commit, 'source', 'base/hud/hud.lua']).trim().split('\n')
  .filter((f) => /\.(cpp|h|hlsl|glsl|lua)$/.test(f) && !/_noise\.cpp$/.test(f));
const out = {};
let next = 0, done = 0;
const t0 = Date.now();
function work() {
  if (next >= files.length) return Promise.resolve();
  const f = files[next++];
  return new Promise((ok, no) => execFile('git', ['-C', CD, 'blame', '-s', '-l', '--root', '-w', '-M', '-C', '-C', tip, '--', f], { encoding: 'utf8', maxBuffer: 1 << 28, env: Object.assign({}, process.env, { GIT_NO_LAZY_FETCH: '1' }) }, (e, s) => {
    if (e) return no(new Error(f + ': ' + String(e.message).slice(0, 400)));
    // Stored as run lengths: q12c30 is 12 qfusion lines, then 30 by the CD devs.
    let r = '', last = '', n = 0;
    for (const l of s.replace(/\n$/, '').split('\n')) { const k = theirs.has(original.get(l.slice(0, 40))) ? 'q' : 'c'; if (k === last) n++; else { if (n) r += last + n; last = k; n = 1; } }
    out[f.replace(/^(source|base)\//, '')] = r + last + n;
    if (++done % 40 === 0) console.log('blamed', done, 'of', files.length, Math.round((Date.now() - t0) / 1000) + ' s');
    ok();
  })).then(work);
}
Promise.all(Array.from({ length: 8 }, work)).then(() => {
  const sorted = {}; for (const k of Object.keys(out).sort()) sorted[k] = out[k];
  fs.writeFileSync(dest, JSON.stringify({ commit, files: sorted }, null, 0).replace(/","/g, '",\n"'));
  console.log('wrote origin.json,', files.length, 'files');
}, (e) => { console.log(e.message); process.exit(1); });
