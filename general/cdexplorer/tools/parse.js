// Reads the Cocaine Diesel source and pulls out every function, type, table and global, plus who uses whom.
// It leans on the code's own style: top level things start in column 0 and end with a } in column 0.
'use strict';
const fs = require('fs');
const path = require('path');

const SKIP_BODY = new Set(['client/renderer/blue_noise.cpp', 'client/renderer/rgb_noise.cpp']);
const EXT = /\.(cpp|h|hlsl|glsl)$/;

function walk(dir, out = []) {
  for (const e of fs.readdirSync(dir, { withFileTypes: true })) {
    const p = path.join(dir, e.name);
    if (e.isDirectory()) walk(p, out); else out.push(p);
  }
  return out;
}

// Same length text with comments (and optionally strings) blanked, so positions still line up.
function mask(src, strings) {
  const out = src.split('');
  let i = 0;
  const n = src.length;
  const blank = (a, b) => { for (let k = a; k < b; k++) if (out[k] !== '\n') out[k] = ' '; };
  while (i < n) {
    const c = src[i], d = src[i + 1];
    if (c === '/' && d === '/') { let j = src.indexOf('\n', i); if (j < 0) j = n; blank(i, j); i = j; }
    else if (c === '/' && d === '*') { let j = src.indexOf('*/', i + 2); j = j < 0 ? n : j + 2; blank(i, j); i = j; }
    else if (c === '"' && src[i - 1] === 'R' && d === '(') { let j = src.indexOf(')"', i); j = j < 0 ? n : j + 2; if (strings) blank(i + 1, j - 1); i = j; }
    else if (c === '"' || (c === "'" && !/[0-9a-fA-F]/.test(src[i - 1] || ''))) {
      let j = i + 1;
      while (j < n && src[j] !== c && src[j] !== '\n') j += src[j] === '\\' ? 2 : 1;
      if (strings) blank(i + 1, Math.min(j, n));
      i = j + 1;
    } else i++;
  }
  return out.join('');
}

const NOT_NAMES = new Set(['if', 'for', 'while', 'switch', 'return', 'sizeof', 'defined', 'STATIC_ASSERT', 'static_assert', 'decltype', 'alignas', 'TEST', 'consteval', 'constexpr', 'numthreads', '__declspec', 'gnu', 'extern', 'TracyZoneScoped']);

function parseFile(rel, src) {
  const syms = [];
  const code = mask(src, true);
  const lines = code.split('\n');
  const start = [0];
  for (const l of lines) start.push(start[start.length - 1] + l.length + 1);
  const closeLine = (from) => { for (let k = from; k < lines.length; k++) if (/^\}/.test(lines[k])) return k; return lines.length - 1; };
  const add = (kind, name, a, b, extra) => syms.push(Object.assign({ kind, name, a, b, file: rel }, extra));
  let i = 0;
  let tmpl = -1;
  while (i < lines.length) {
    const l = lines[i];
    if (!/^[A-Za-z_\[]/.test(l)) { i++; continue; }
    if (/^template\b/.test(l) && !/[({;]/.test(l.replace(/<.*>/, ''))) { tmpl = i; i++; continue; }
    if (/^\[\[[^\]]*\]\]\s*$/.test(l) || /^\[numthreads/.test(l)) { if (tmpl < 0) tmpl = i; i++; continue; }
    if (/^(using|namespace|public|private|default|case)\b/.test(l) || /^extern\s+"/.test(l)) { tmpl = -1; i++; continue; }
    // Gather the statement up to its first { or ; outside parentheses.
    let j = i, depth = 0, head = '', end = '';
    outer: for (; j < Math.min(lines.length, i + 60); j++) {
      const t = lines[j];
      if (j > i && /^#/.test(t)) continue;
      for (let k = 0; k < t.length; k++) {
        const c = t[k];
        if (c === '(') depth++; else if (c === ')') depth--;
        else if (depth <= 0 && (c === '{' || c === ';')) { end = c; head += t.slice(0, k); break outer; }
      }
      head += t + ' ';
    }
    const a = tmpl >= 0 ? tmpl : i;
    tmpl = -1;
    if (!end) { i++; continue; }
    head = head.replace(/\[\[.*?\]\]/g, ' ').replace(/\s+/g, ' ').trim();
    let last = j;
    if (end === '{') {
      const from = lines[j].indexOf('{', 0);
      let bal = 0;
      for (const c of lines[j].slice(from)) bal += c === '{' ? 1 : c === '}' ? -1 : 0;
      last = bal <= 0 ? j : closeLine(j + 1);
    }
    const type = head.replace(/^template\s*<.*?>\s*(?=struct|class|union|enum)/, '').match(/^(?:typedef\s+)?(struct|class|union|enum(?:\s+class)?)\s+(?:alignas\([^)]*\)\s*)?(\w+)?/);
    const eq = head.search(/=(?!=)/), par = head.indexOf('(');
    if (end === '{' && /^((static|const|constexpr)\s+)*(struct|enum|union)\s*(:.*)?$/.test(head)) {
      // An unnamed struct: the variable's name comes after the closing brace.
      const tail = lines[last].match(/^\}\s*(\w+)/);
      if (tail) {
        if (/\{\s*$/.test(lines[last])) last = closeLine(last + 1);
        add('data', tail[1], a, last, { table: true });
      }
    } else if (end === '{' && eq < 0 && /^static\s+struct\s+\w+$/.test(head)) {
      const tail = lines[last].match(/^\}\s*(\w+)/);
      add('data', tail ? tail[1] : head.split(' ').pop(), a, last, { table: true, stat: true });
    } else if (type && end === '{' && (par < 0 || /^(typedef\s+)?(struct|class|union|enum)\s+\w*\s*(:.*)?$/.test(head) || /alignas/.test(head)) && eq < 0) {
      let name = type[2];
      const tail = lines[last].match(/^\}\s*(\w+)\s*;/);
      if (!name && tail) name = tail[1];
      if (name) add('type', name, a, last, { sub: type[1].split(' ')[0] });
    } else if (end === '{' && par >= 0 && (eq < 0 || eq > par || /operator/.test(head))) {
      const m = head.match(/(operator\s*[^\s(]+|~?\w+(?:<[^>]*>)?(?:::~?\w+)*)\s*\(/);
      if (m && !NOT_NAMES.has(m[1]) && !/^operator/.test(m[1])) {
        const name = m[1].replace(/<[^>]*>/, '');
        const twin = syms.find((s) => s.kind === 'func' && s.name === name && !/^(main)$/.test(name));
        if (twin) (twin.more = twin.more || []).push([a, last]);
        else add('func', name, a, last, { sig: head, stat: /^static\b/.test(head.replace(/^template\s*<.*?>\s*/, '')) });
      }
    } else if (end === '{' && eq >= 0 || (end === '{' && par < 0)) {
      const m = (eq >= 0 ? head.slice(0, eq) : head).match(/(\w+)\s*(?:\[[^\]]*\]\s*)*$/);
      if (m && !/^(else|do|try)$/.test(m[1])) add('data', m[1], a, last, { table: true, stat: /^(static|constexpr|const)\b/.test(head) });
    } else if (end === ';' && !/^(extern|typedef|struct|class|enum|union|friend|return|goto|else)\b/.test(head) && (par < 0 || (eq >= 0 && eq < par))) {
      const m = (eq >= 0 ? head.slice(0, eq) : head).match(/^(.*[\s*&>])(\w+)\s*(?:\[[^\]]*\]\s*)*$/);
      if (m && !/^(static\s+)?constexpr\b/.test(head)) add('data', m[2], a, j, { stat: /^static\b/.test(head), decl: head });
    }
    i = Math.max(last, j) + 1;
  }
  return { syms, code, lines };
}

function parseAll(root) {
  const src = path.join(root, 'source');
  const files = [];
  for (const p of walk(src)) {
    const rel = path.relative(src, p).replace(/\\/g, '/');
    if (!EXT.test(rel)) continue;
    let text = fs.readFileSync(p, 'utf8').replace(/\r/g, '').replace(/^\uFEFF/, '');
    const bytes = text.length, count = text.split('\n').length;
    if (SKIP_BODY.has(rel)) text = text.slice(0, 900).replace(/\n[^\n]*$/, '') + '\n\t// ... thousands more noise values, left out of the explorer\n};\n';
    const r = parseFile(rel, text);
    files.push({ rel, text, bytes, count, lines: r.lines, strs: mask(text, false).split('\n'), syms: r.syms });
  }
  return files;
}

module.exports = { parseAll, walk, mask };
