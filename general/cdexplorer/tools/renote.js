// Applies a batch of changed review notes to notes/*.txt, then renames the batch so it only runs once.
//   node renote.js <cdexplorer folder>
// The batch is obj/renote.txt, written like a notes file:
//   @ client/cl_main.cpp            from here on, names belong to this file
//   CL_Frame | ? | new text         replaces the note, or adds it to the file's section if there was none
//   CL_Frame | - |                  removes the note, for code that is gone
'use strict';
const fs = require('fs');
const path = require('path');

const OUT = process.argv[2], batch = path.join(OUT, 'obj/renote.txt'), dir = path.join(OUT, 'notes');
if (!fs.existsSync(batch)) process.exit(0);
const read = (p) => fs.readFileSync(p, 'utf8').replace(/\r/g, '').replace(/^\uFEFF/, '');
const books = fs.readdirSync(dir).filter((f) => f.endsWith('.txt')).sort().map((f) => ({ f, lines: read(path.join(dir, f)).split('\n') }));
const isBox = (name) => /^(mod|sub|unit):/.test(name);

// Where a note is, or the last line of its file's section.
function locate(rel, name) {
  let end = null;
  for (const b of books) {
    let at = '';
    for (let i = 0; i < b.lines.length; i++) {
      const l = b.lines[i];
      if (l[0] === '@') at = l.slice(1).trim();
      const m = l.match(/^(.+?) \| [+=?!] \| /);
      if (m && m[1] === name && (isBox(name) || at === rel)) return { b, i, found: true };
      if (at === rel && (l[0] === '@' || (m && !isBox(m[1])))) end = { b, i };
    }
  }
  return end;
}

let rel = '', bad = 0;
const did = { changed: 0, added: 0, removed: 0 };
read(batch).split('\n').forEach((l, n) => {
  if (!l.trim() || l[0] === ';') return;
  if (l[0] === '@') { rel = l.slice(1).trim(); return; }
  const fail = (s) => { bad++; console.log('renote.txt:' + (n + 1) + ' ' + s); };
  const m = l.match(/^(.+?) \| ([+=?!-]) \|\s*(.*)$/);
  if (!m || (m[2] !== '-') !== !!m[3]) return fail('is not "name | verdict | text"');
  const at = locate(isBox(m[1]) ? null : rel, m[1]);
  if (!at) return fail('no place for ' + m[1] + ' in ' + rel);
  if (m[2] === '-') { if (!at.found) return fail('there is no note on ' + m[1] + ' in ' + rel); at.b.lines.splice(at.i, 1); did.removed++; }
  else if (at.found) { at.b.lines[at.i] = l; did.changed++; }
  else { at.b.lines.splice(at.i + 1, 0, l); did.added++; }
});
if (bad) process.exit(1);
for (const b of books) fs.writeFileSync(path.join(dir, b.f), b.lines.join('\n'));
fs.renameSync(batch, batch.replace('.txt', '_done.txt'));
console.log('renote: ' + did.changed + ' changed, ' + did.added + ' added, ' + did.removed + ' removed');
