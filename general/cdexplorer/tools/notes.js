// Reads the review notes in notes/*.txt and pins them to the boxes on the map.
//   mod:client | + | text          a module, sub:c_core a group, unit:client/cl_main a file or folder
//   @ client/cl_main.cpp           from here on, plain names belong to this file
//   CL_Frame | ? | text            a function, type or data. The second one of the same name in a file is Name#2
// Verdicts: + good, = fine, ? questionable, ! problem
'use strict';
const fs = require('fs');
const path = require('path');

const VERDICTS = '=+?!';

exports.pinNotes = (nodes, files, out, problem) => {
  const keys = new Map(), seen = new Map();
  for (const n of nodes) {
    let k = null;
    if (n.k === 'mod' || n.k === 'sub' || n.k === 'unit') k = n.k + ':' + n.id;
    else if (n.f != null) { const c = (seen.get(n.id) || 0) + 1; seen.set(n.id, c); k = c > 1 ? n.id + '#' + c : n.id; }
    if (k) { if (keys.has(k)) problem('notes: two boxes called ' + k); keys.set(k, n); n.key = k; }
  }
  const dir = path.join(out, 'notes'), texts = new Map();
  for (const f of fs.existsSync(dir) ? fs.readdirSync(dir).filter((f) => f.endsWith('.txt')).sort() : []) {
    let rel = '';
    fs.readFileSync(path.join(dir, f), 'utf8').replace(/\r/g, '').replace(/^\uFEFF/, '').split('\n').forEach((l, i) => {
      const at = 'notes/' + f + ':' + (i + 1) + ' ';
      if (!l.trim() || l[0] === ';') return;
      if (l[0] === '@') { rel = l.slice(1).trim(); if (!files.some((x) => x.rel === rel)) problem(at + 'no file called ' + rel); return; }
      const m = l.match(/^(.+?) \| ([+=?!]) \| (.+)$/);
      if (!m) return problem(at + 'is not "name | verdict | text"');
      const n = keys.get(/^(mod|sub|unit):/.test(m[1]) ? m[1] : rel + ':' + m[1]);
      if (!n) return problem(at + 'no box called ' + m[1] + ' in ' + rel);
      if (n.note) return problem(at + m[1] + ' already has a note');
      const t = m[3].trim();
      if (t.length < 12 || t.length > 900) problem(at + 'the note is ' + t.length + ' letters long');
      n.note = [VERDICTS.indexOf(m[2]), t];
      texts.set(t, (texts.get(t) || []).concat(m[1]));
    });
  }
  for (const [t, who] of texts) if (who.length > 3) problem('notes: the same text on ' + who.length + ' boxes: ' + t.slice(0, 60));

  // What is still without a note, one list per module, for whoever writes the next batch.
  const todo = path.join(out, 'obj/todo');
  fs.mkdirSync(todo, { recursive: true });
  const count = {};
  for (const m of nodes) {
    if (m.k !== 'mod') continue;
    const L = [], c = count[m.id] = [0, 0, 0];
    const tick = (n) => { c[0]++; if (n.note) c[1]++; };
    tick(m); if (!m.note) L.push(m.key);
    for (const s of m.kids.map((i) => nodes[i])) {
      tick(s); L.push('', '# ' + s.key + (s.note ? ' (done)' : ''));
      for (const u of s.kids.map((i) => nodes[i])) {
        tick(u);
        const left = [];
        for (const i of u.files || []) {
          const own = u.kids.map((k) => nodes[k]).filter((n) => n.f === i);
          own.forEach(tick); own.forEach((n) => { c[2] += n.b - n.a + 1; });
          const miss = own.filter((n) => !n.note).sort((a, b) => a.a - b.a);
          if (miss.length) left.push('@ ' + files[i].rel, ...miss.map((n) => n.key.slice(files[i].rel.length + 1) + '   ' + n.k + ' ' + (n.a + 1) + '-' + (n.b + 1) + (n.more ? ' and ' + n.more.map((r) => (r[0] + 1) + '-' + (r[1] + 1)).join(', ') : '')));
        }
        if (left.length || !u.note) L.push(u.key + (u.note ? ' (done)' : '') + (u.asset ? '   folder, ' + u.kids.length + ' assets' : ''), ...left);
      }
    }
    fs.writeFileSync(path.join(todo, m.id + '.txt'), L.join('\n') + '\n');
  }
  const all = Object.values(count).reduce((s, c) => [s[0] + c[0], s[1] + c[1]], [0, 0]);
  console.log('notes: ' + all[1] + ' of ' + all[0] + ' boxes. Boxes, with a note, lines: ' + Object.entries(count).map(([k, c]) => k + ' ' + c.join('/')).join(', '));
  const v = [0, 0, 0, 0];
  for (const n of nodes) if (n.note) v[n.note[0]]++;
  console.log('verdicts: ' + v[1] + ' good, ' + v[0] + ' fine, ' + v[2] + ' questionable, ' + v[3] + ' problems');
};
