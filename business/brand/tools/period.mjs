// The goose as a real company of each decade would have had it made: few inks, type of the time, a mark that survives a rubber stamp.
// Writes ggsoft-period-40s-70s.png and ggsoft-period-80s-00s.png.
import { join } from 'node:path';
import { id, n2, grad, rect, rnd } from './eighties.mjs';

const W = 600, H = 380;
const P = (d, c, a = '') => `<path d="${d}" fill="${c}" ${a}/>`;
const S = (d, c, w, a = '') => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" ${a}/>`;
const at = (x, y, s, b, r = 0) => `<g transform="translate(${x} ${y}) rotate(${r}) scale(${s})">${b}</g>`;
const clip = (d, b) => { const n = id(); return `<clipPath id="${n}"><path d="${d}"/></clipPath><g clip-path="url(#${n})">${b}</g>`; };
// type: w fixes the width exactly, sp is letter spacing
const T = (s, x, y, size, font, c, o = {}) => `<text x="${x}" y="${y}" font-family="${font}" font-size="${size}" font-weight="${o.wt || 400}" ${o.it ? 'font-style="italic"' : ''} ${o.sp ? `letter-spacing="${o.sp}"` : ''} ${o.w ? `textLength="${o.w}" lengthAdjust="spacingAndGlyphs"` : ''} text-anchor="${o.an || 'start'}" fill="${c}" ${o.a || ''}>${s}</text>`;
const FG = 'Franklin Gothic Medium', HV = 'Liberation Sans, Arial', PAL = 'Palatino Linotype';
const circ = (x, y, r, c, a = '') => `<circle cx="${x}" cy="${y}" r="${r}" fill="${c}" ${a}/>`;
const egg = (x, y, r) => `M${x} ${n2(y - r * 1.3)}C${n2(x + r * .7)} ${n2(y - r * 1.3)} ${n2(x + r)} ${n2(y - r * .35)} ${n2(x + r)} ${n2(y + r * .12)}A${r} ${r} 0 0 1 ${n2(x - r)} ${n2(y + r * .12)}C${n2(x - r)} ${n2(y - r * .35)} ${n2(x - r * .7)} ${n2(y - r * 1.3)} ${x} ${n2(y - r * 1.3)}Z`;
// a stroke whose width changes along the way: [x, y, width]
const brush = q => {
  const L = [], R = [], N = 14, g = i => q[Math.max(0, Math.min(q.length - 1, i))], c = (a, b, d, e, t) => .5 * (2 * b + (d - a) * t + (2 * a - 5 * b + 4 * d - e) * t * t + (3 * b - a - 3 * d + e) * t ** 3), pt = [];
  for (let i = 0; i < q.length - 1; i++) for (let k = 0; k < N; k++) pt.push([0, 1, 2].map(m => c(g(i - 1)[m], g(i)[m], g(i + 1)[m], g(i + 2)[m], k / N))); pt.push(q[q.length - 1]);
  pt.forEach((p, i) => { const a = pt[Math.max(0, i - 1)], b = pt[Math.min(pt.length - 1, i + 1)], l = Math.hypot(b[0] - a[0], b[1] - a[1]) || 1, w = Math.max(0, p[2]) / 2, nx = -(b[1] - a[1]) / l * w, ny = (b[0] - a[0]) / l * w; L.push(n2(p[0] + nx) + ' ' + n2(p[1] + ny)); R.unshift(n2(p[0] - nx) + ' ' + n2(p[1] - ny)); });
  return 'M' + L.concat(R).join('L') + 'Z';
};
// block gothic capitals on a 5 x 7 grid, bent by map(x, y)
const s0 = 1.45, c0 = 1.1, BL = {
  O: [[[c0, 0], [5 - c0, 0], [5, c0], [5, 7 - c0], [5 - c0, 7], [c0, 7], [0, 7 - c0], [0, c0]], [[s0 + .35, s0], [s0, s0 + .4], [s0, 6.6 - s0], [s0 + .35, 7 - s0], [4.65 - s0, 7 - s0], [5 - s0, 6.6 - s0], [5 - s0, s0 + .4], [4.65 - s0, s0]]],
  G: [[[c0, 0], [5 - c0, 0], [5, c0], [5, 2.5], [5 - s0, 2.5], [5 - s0, s0 + .4], [4.65 - s0, s0], [s0 + .35, s0], [s0, s0 + .4], [s0, 6.6 - s0], [s0 + .35, 7 - s0], [4.65 - s0, 7 - s0], [5 - s0, 6.6 - s0], [5 - s0, 4.55], [2.75, 4.55], [2.75, 3.3], [5, 3.3], [5, 7 - c0], [5 - c0, 7], [c0, 7], [0, 7 - c0], [0, c0]]],
  S: [[[c0, 0], [5 - c0, 0], [5, c0], [5, 2.3], [5 - s0, 2.3], [5 - s0, s0 + .3], [4.7 - s0, s0], [s0 + .3, s0], [s0, s0 + .3], [s0, 2.45], [s0 + .3, 2.75], [5 - c0, 2.75], [5, 2.75 + c0], [5, 7 - c0], [5 - c0, 7], [c0, 7], [0, 7 - c0], [0, 4.7], [s0, 4.7], [s0, 6.7 - s0], [s0 + .3, 7 - s0], [4.7 - s0, 7 - s0], [5 - s0, 6.7 - s0], [5 - s0, 4.55], [4.7 - s0, 4.25], [c0, 4.25], [0, 4.25 - c0], [0, c0]]],
  F: [[[0, 0], [4.7, 0], [4.7, s0], [s0, s0], [s0, 2.8], [4.1, 2.8], [4.1, 4.2], [s0, 4.2], [s0, 7], [0, 7]]], T: [[[0, 0], [5, 0], [5, s0], [2.5 + s0 / 2, s0], [2.5 + s0 / 2, 7], [2.5 - s0 / 2, 7], [2.5 - s0 / 2, s0], [0, s0]]] };
const block = (map, gap = .7) => { let d = '', x = 0; const tot = 30 + 5 * gap; for (const q of 'GGSOFT') { for (const p of BL[q]) { const o = []; p.forEach((a, i) => { const b = p[(i + 1) % p.length]; for (let k = 0; k < 10; k++) { const m = map((x + a[0] + (b[0] - a[0]) * k / 10) / tot, (a[1] + (b[1] - a[1]) * k / 10) / 7); o.push(n2(m[0]) + ' ' + n2(m[1])); } }); d += 'M' + o.join('L') + 'Z'; } x += 5 + gap; } return d; };

// ---- the bird, properly proportioned, facing left, 200 x 190 ----
const BIRD = 'M17 39L41 24C47 13 64 11 71 23C78 36 72 50 68 63C64 77 66 87 79 90C104 87 132 90 156 99C170 105 183 107 197 103C191 116 178 124 165 128C150 146 127 157 104 157C74 157 52 139 48 112C46 92 54 77 55 61C55 51 50 45 42 43L20 44Z';
const FEET = 'M91 154L90 178L69 188H99L100 156ZM112 154L113 176L94 186H122L122 153Z';
const engraved = (k, w, heavy = 1) => { // pen and ink: outline, shade strokes from below, wing feathers
  let b = P(FEET, w, `stroke="${k}" stroke-width="3" stroke-linejoin="round"`) + P(BIRD, w, `stroke="${k}" stroke-width="${3.4 * heavy}" stroke-linejoin="round"`), h = '';
  for (let i = 0; i < 26; i++) { const x = 44 + i * 5.1, len = 26 + 9 * rnd(i) + (i < 7 ? 12 : 0), y = 168 - Math.abs(i - 11) * .5; h += P(brush([[x, y, 3.6 * heavy], [x + 1 - len * .1, y - len * .55, 2.3 * heavy], [x + 5, y - len, .2]]), k); }
  for (let i = 0; i < 17; i++) { const y = 27 + i * 4.4, x = 80 - Math.sin(i * .22) * 5; h += P(brush([[x, y + 3, 2.6 * heavy], [x - 9, y + 2.5, 1.5 * heavy], [x - 17 - 3 * rnd(i + 40), y - 1, .2]]), k); }
  for (let r = 0; r < 4; r++) for (let i = 0; i < 4; i++) { const x = 54 + i * 7 + r % 2 * 3.5, y = 98 + r * 9; h += S(`M${x} ${y}q3.4 5 7 0`, k, 1.5 * heavy); }
  b += clip(BIRD, h) + P(brush([[41, 25, 1], [44, 33, 2.4], [42, 43, 1]]), k) + P(brush([[20, 41, .6], [32, 37.5, 1.6], [42, 37, .6]]), k) + circ(54, 26, 3.4, k) + circ(53, 25, 1, w);
  const wing = 'M80 101C104 93 142 98 192 107C172 122 142 138 114 134C92 130 80 117 80 101Z'; let f = '';
  for (let i = 0; i < 6; i++) f += P(brush([[190 - i * 11, 108 + i * 4.4, 2.6 * heavy], [150 - i * 5, 109 + i * 4.6, 2.1 * heavy], [112 - i * 1.5, 104 + i * 5.4, .3]]), k);
  for (let r = 0; r < 3; r++) for (let i = 0; i < 4; i++) f += S(`M${88 + r * 9} ${102 + i * 6.6 + r}q6 1.6 5 6.6`, k, 1.6 * heavy);
  return b + P(wing, w, `stroke="${k}" stroke-width="${2.4 * heavy}" stroke-linejoin="round"`) + clip(wing, f);
};

const cream = '#f4eedf';
const ERAS = {
  '40s': [
    ['pen and ink trade mark, one ink', () => { const k = '#1c1a18', ov = 'M300 30C398 30 452 82 452 146S398 262 300 262S148 210 148 146S202 30 300 30Z'; let l = ''; for (let i = 0; i < 40; i++) l += rect(140, 28 + i * 6, 320, n2(4.6 - i * .085), k);
      l += P('M140 232C200 218 400 220 460 230V270H140Z', cream) + Array.from({ length: 34 }, (_, i) => P(brush([[170 + i * 8, 252 + 5 * rnd(i), 2.6], [172 + i * 8, 243, 1.8], [175 + i * 8 + 3 * rnd(i + 9), 234 + 4 * rnd(i + 5), .2]]), k)).join('');
      return rect(0, 0, W, H, cream) + clip(ov, l + at(202, 48, 1.02, engraved(k, cream))) + S(ov, k, 3) + `<ellipse cx="300" cy="146" rx="159" ry="123" fill="none" stroke="${k}" stroke-width="1.4"/>` + T('TRADE', 84, 152, 17, 'Times New Roman', k, { sp: 3, an: 'middle' }) + T('MARK', 516, 152, 17, 'Times New Roman', k, { sp: 3, an: 'middle' }) +
        T('GGSOFT', 302, 326, 56, FG, k, { an: 'middle', sp: 5 }) + T('REG. U.S. PAT. OFF.', 300, 350, 11.5, 'Times New Roman', k, { sp: 2, an: 'middle' }); }],
    ['hand-lettered to fill a diamond', () => { const r = '#a3221c', d = q => `M300 ${190 - 160 * q}L${300 + 270 * q} 190L300 ${190 + 160 * q}L${300 - 270 * q} 190Z`;
      const m = (u, v) => { const x = 300 + (u - .5) * 418, h = 46 + 88 * (1 - Math.abs(u - .5) * 2); return [x, 190 + (v - .5) * h]; };
      return rect(0, 0, W, H, cream) + P(d(1), r) + S(d(.945), cream, 3) + P(block(m), cream, 'fill-rule="evenodd"') + at(264, 55, .35, P(BIRD, cream) + P(FEET, cream) + circ(54, 26, 4, r)) + T('GOLDEN', 300, 274, 17, FG, cream, { an: 'middle', sp: 2 }) + T('GOOSE', 300, 294, 17, FG, cream, { an: 'middle', sp: 2 }); }],
    ['grocery brand, black and red', () => { const k = '#1c1a18', r = '#b32a1e';
      return rect(0, 0, W, H, cream) + `<ellipse cx="300" cy="190" rx="252" ry="150" fill="${k}"/><ellipse cx="300" cy="190" rx="243" ry="141" fill="${cream}"/><ellipse cx="300" cy="190" rx="236" ry="134" fill="${r}"/>` + clip('M64 190A236 134 0 0 1 536 190V200H64Z', '') + at(222, 60, .7, P(BIRD, cream, `stroke="${k}" stroke-width="4" stroke-linejoin="round"`) + P(FEET, cream, `stroke="${k}" stroke-width="4" stroke-linejoin="round"`) + circ(54, 26, 4, k) + S('M84 102C104 96 140 100 186 108C164 124 136 136 112 132M150 112H104M140 122H112', k, 4)) +
        P('M36 196H564V262H36Z', k) + P('M42 202H558V256H42Z', cream) + T('GGSOFT', 306, 250, 59, 'Georgia', k, { wt: 700, an: 'middle', sp: 13 }) + T('GOLDEN GOOSE BRAND', 300, 288, 18, FG, cream, { an: 'middle', sp: 2 }); }],
  ],
  '50s': [
    ['cut-paper shapes, black plus one color', () => { const k = '#191817', y = '#d9a21b';
      return rect(0, 0, W, H, cream) + P('M74 70L262 54L276 250L62 262Z', y) + at(60, 48, 1.12, P('M14 44L48 28C52 14 72 12 78 28C84 46 66 62 66 84C104 64 160 74 212 50C204 122 160 168 108 168C62 168 40 136 48 98C52 76 62 62 56 48Z', k) + circ(60, 30, 4, cream) + S('M84 104C120 100 160 100 196 74M82 118C116 118 150 116 184 98M84 132C112 134 138 130 166 118', cream, 3.4, 'stroke-linecap="round"') + S('M100 168V204M124 166V204', k, 4) + S('M84 205H102M108 205H126', k, 4)) +
        T('GGsoft', 312, 186, 76, FG, k, { sp: -1 }) + rect(314, 206, 224, 3, k) + T('Golden Goose Software Company', 313, 230, 15.6, 'Georgia', k, { it: 1 }); }],
    ['white line in a solid disc', () => { const g = '#1d5a4a';
      return rect(0, 0, W, H, cream) + circ(300, 142, 112, g) + S('M214 118L240 106C244 84 274 82 276 106C278 130 252 142 254 172C256 206 288 222 320 218C356 214 380 184 386 140C356 160 330 144 304 158C290 168 292 186 308 190C326 192 344 182 354 170', cream, 7, 'stroke-linejoin="round" stroke-linecap="round"') + circ(259, 104, 4.4, cream) + T('GGSOFT', 305, 320, 44, FG, g, { an: 'middle', sp: 15 }); }],
    ['German works mark, solid as a stamping', () => { const k = '#181818'; // all arcs and straights, wing cut out of the body
      return rect(0, 0, W, H, cream) + S('M300 26A112 112 0 1 0 300.1 26Z', k, 13) + P('M212 100L252 78A27 27 0 0 1 304 88V112A22 22 0 0 0 326 134H396A84 84 0 0 1 312 214H304A56 56 0 0 1 252 158V112Z', k) + circ(277, 88, 5.5, cream) + S('M296 158H374M302 174H362M314 190H342', cream, 6) +
        T('GGSOFT', 304, 326, 60, 'Bahnschrift', k, { wt: 700, an: 'middle', sp: 8 }); }],
  ],
  '60s': [
    ['two necks around one egg, compass and ruler', () => { const b = '#0b4ea2', p = 'M0 118V90A90 90 0 0 1 90 0H146L196 38H90A52 52 0 0 0 38 90V118Z';
      return rect(0, 0, W, H, '#fff') + `<g transform="translate(200 40)">${P(p, b)}<g transform="rotate(180 100 100)">${P(p, b)}</g>${circ(100, 100, 37, b)}</g>` + T('GGsoft', 300, 320, 58, HV, '#111', { wt: 700, an: 'middle', sp: -2.6 }); }],
    ['the egg is the shape, the goose is the gap', () => { const k = '#111';
      return rect(0, 0, W, H, '#fff') + P(egg(160, 210, 108), k) + at(70, 90, .94, P('M14 66L52 48A30 30 0 0 1 110 62V96A26 26 0 0 0 136 122H186A66 66 0 0 1 120 186H112A60 60 0 0 1 52 126V78Z', '#fff') + circ(76, 58, 6.5, k)) + T('ggsoft', 300, 254, 94, HV, k, { wt: 700, sp: -5 }); }],
    ['flight reduced to four pieces, one red', () => { const r = '#d3202a';
      return rect(0, 0, W, H, '#fff') + `<g transform="translate(150 60)">${P('M0 136L66 112H282L236 136Z', r)}${P('M92 100L172 0H212L132 100Z', r)}${P('M144 100L224 0H264L184 100Z', r)}${P('M196 100L236 50H276L236 100Z', r)}</g>` + T('GGSOFT', 300, 284, 74, HV, '#111', { wt: 700, it: 1, an: 'middle', sp: -3 }); }],
  ],
  '70s': [
    ['equal lines, equal gaps, one ink', () => { const b = '#0a3f8f', cx = 190, cy = 160, hx = 92, hy = 88; let s = ''; // four bands turn twice
      for (let i = 0; i < 4; i++) { const r = 86 - i * 19, x = cx - r, R = x - hx + 6; s += S(`M306 ${cy + r}H${cx}A${r} ${r} 0 0 1 ${x} ${cy}V${hy}A${R} ${R} 0 0 0 ${x - R} ${hy - R}`, b, 13); }
      const y1 = hy - 18 + 6.5, y0 = hy - 75 - 6.5; s += P(`M80 ${y0}V${y1}L24 ${y1}Z`, b);
      let L = ''; const G = x => `M${x + 74} 18A42 42 0 1 0 ${x + 84} 46H${x + 48}`; L = G(0) + G(90) + 'M232 16C224 -4 184 0 188 24C192 46 236 38 236 62C236 90 192 90 184 66' + 'M288 0A42 42 0 1 0 288.1 0ZM344 92V0H378M344 42H374M374 0H424M400 0V92';
      return rect(0, 0, W, H, '#fff') + at(164, 20, .84, s) + at(130, 268, .8, S(L, b, 15, 'stroke-linejoin="miter"')); }],
    ['the name as one bent tube, no picture', () => { const r = '#c8301c', G = x => `M${x + 74} 0H${x + 28}A28 28 0 0 0 ${x} 28V56A28 28 0 0 0 ${x + 28} 84H${x + 74}V44H${x + 38}`;
      return rect(0, 0, W, H, '#fff') + at(48, 148, .99, S(G(0) + G(97) + 'M266 0H214A21 21 0 0 0 214 42H246A21 21 0 0 1 246 84H193' + 'M316 0H336A28 28 0 0 1 364 28V56A28 28 0 0 1 336 84H316A28 28 0 0 1 288 56V28A28 28 0 0 1 316 0Z' + 'M446 0H414A28 28 0 0 0 386 28V94M386 46H438' + 'M448 0H512M482 0V94', r, 20)); }],
    ['a G that looks at itself, tight type', () => { const o = '#5b2b17';
      return rect(0, 0, W, H, '#fff') + S('M228.6 118.5A84 84 0 1 0 250 196', o, 42) + clip('M166.5 72A105 105 0 1 0 166.6 72Z', P('M271 222V175H184L138 200L184 222Z', o)) + circ(196, 194, 6.5, '#fff') + T('GG', 306, 180, 104, HV, o, { wt: 700, sp: -7 }) + T('soft', 304, 258, 104, HV, o, { wt: 700, sp: -6 }); }],
  ],
  '80s': [
    ['drawn with lines so it survives a fax', () => { const n = '#12305e'; let a = '', b = ''; for (let i = 0; i < 20; i++) { const y = 52 + i * 14; a += rect(40, y + 3.6, 240, 3, n); b += rect(40, y - .2, 240, 10.6, n); }
      return rect(0, 0, W, H, '#fff') + clip(egg(160, 196, 108), a + clip('M78 118L108 98C116 82 142 82 150 100C158 122 142 136 144 158C168 168 204 166 236 148C234 206 204 252 158 252C116 252 96 218 106 182C112 160 124 146 118 128Z', b)) + T('GGsoft', 304, 232, 118, 'Times New Roman', '#111', { w: 236 }); }],
    ['software house logotype, cut by lines', () => { const k = '#111', r = '#d2232a', m = (u, v) => [44 + u * 482 + (1 - v) * 34, 118 + v * 104]; let c = ''; for (let i = 0; i < 6; i++) c += rect(0, n2(166 + i * 9.6), 600, n2(1.4 + i * 1), '#fff');
      return rect(0, 0, W, H, '#fff') + P(block(m, .5), k, 'fill-rule="evenodd"') + c + P('M76 100L78 94H556L554 100Z', r) + P('M40 240L42 234H522L520 240Z', r) + T('GOLDEN GOOSE SOFTWARE LTD', 44, 270, 19.5, HV, k, { it: 1, w: 470 }); }],
    ['facets with hairline gaps, wide capitals', () => { const m = '#6e1f35', g = '#8d9196', q = (p, c) => `<polygon points="${p}" fill="${c}" stroke="#fff" stroke-width="3" stroke-linejoin="miter"/>`;
      return rect(0, 0, W, H, '#fff') + at(190, 36, 1.08, q('10,46 48,20 48,46', g) + q('48,20 78,20 78,46 48,46', m) + q('48,46 78,46 78,104 48,82', m) + q('48,82 78,104 78,170 48,130', g) + q('78,104 146,104 78,170', m) + q('146,104 204,62 146,170', g) + q('146,104 146,170 78,170', m)) + rect(80, 254, 440, 1.2, '#111') + T('GGSOFT', 312, 304, 42, PAL, '#111', { an: 'middle', sp: 24 }) + rect(80, 326, 440, 1.2, '#111'); }],
  ],
  '90s': [
    ['the engraving comes back, on a color block', () => { const k = '#1d1b26', o = '#c98a2b', p = '#4a3f7a';
      return rect(0, 0, W, H, '#fff') + rect(212, 34, 158, 176, o) + rect(226, 48, 158, 176, p) + clip('M219 41H377V217H219Z', rect(219, 41, 158, 176, '#efe3c6') + at(196, 36, 1.78, engraved(k, '#fffaf0', .72))) + S('M219 41H377V217H219Z', k, 2) + T('G G', 0, 0, 1, PAL, 'none') + `<text x="306" y="292" text-anchor="middle" font-family="${PAL}" fill="${k}" letter-spacing="11"><tspan font-size="56">GG</tspan><tspan font-size="42">SOFT</tspan></text>` + rect(150, 310, 300, 1, k) + T('Golden Goose Software', 300, 336, 19, PAL, k, { it: 1, an: 'middle', sp: 1 }); }],
    ['four loose brush strokes', () => { const r = '#c8281e', b = '#1f4fa0', y = '#eeb01c', k = '#222'; let dry = ''; for (let i = 0; i < 9; i++) dry += P(brush([[128 + rnd(i) * 30, 150 + i * 3.2, .3], [168, 142 + i * 2.6 - 6, 1.7], [206, 104 + i * 1.6, 2.2]]), '#fff');
      return rect(0, 0, W, H, '#fff') + at(182, 24, 1.08, P(brush([[42, 58, 5], [56, 36, 17], [78, 46, 22], [74, 80, 15], [58, 118, 19], [86, 156, 32], [142, 150, 29], [200, 98, 7]]), r) + dry + P(brush([[96, 122, 4], [128, 124, 15], [160, 104, 12], [186, 70, 2]]), b) + P(brush([[45, 52, 13], [28, 60, 10], [6, 66, 2]]), y) + P('M190 172C186 156 196 142 210 144C224 147 228 164 221 175C213 186 193 184 190 172Z', y)) + T('GGsoft', 300, 304, 62, 'Segoe UI', k, { an: 'middle', wt: 400, sp: 1 }); }],
    ['1998: everybody gets a swoosh', () => { const n = '#14286e', g = '#f0a010';
      return rect(0, 0, W, H, '#fff') + at(70, 72, 1.62, P(brush([[0, 86, .5], [60, 122, 10], [140, 126, 19], [216, 94, 19], [246, 46, 12], [240, 18, 10], [256, 5, 13], [270, 12, 12]]), g) + P('M266 5L294 15L268 19Z', n) + circ(265, 9.5, 1.8, '#fff')) + T('GGsoft', 68, 226, 98, 'Verdana', n, { wt: 700, it: 1, w: 352 }) + T('www.ggsoft.com', 0, 0, 1, HV, 'none'); }],
  ],
  '00s': [
    ['2002: see-through overlaps, gray lowercase', () => { const e = (x, y, a, b, r, c) => `<ellipse cx="${x}" cy="${y}" rx="${a}" ry="${b}" fill="${c}" transform="rotate(${r} ${x} ${y})" style="mix-blend-mode:multiply"/>`;
      return rect(0, 0, W, H, '#fff') + `<g style="isolation:isolate">${e(312, 162, 96, 46, -14, '#a8cf38')}${e(344, 142, 84, 26, -28, '#5fb9e6')}${e(238, 112, 22, 74, 10, '#f7a13a')}${e(234, 52, 27, 22, -12, '#f7a13a')}${e(200, 62, 24, 8, -18, '#e8582c')}</g>` + circ(232, 48, 3.6, '#fff') + T('ggsoft', 300, 296, 78, 'Trebuchet MS', '#6b7075', { an: 'middle', sp: -1 }); }],
    ['2005: puffy, lit from the top left', () => { const n = id(), m = id(), q = id(), G = 'M66 142L100 122C110 104 138 104 146 124C154 146 136 162 138 184C164 192 204 188 238 162C238 218 206 254 160 254C116 254 92 224 100 188C106 168 118 160 114 148Z';
      return `<radialGradient id="${n}" cx=".34" cy=".26" r=".85"><stop offset="0" stop-color="#ffe9a2"/><stop offset=".45" stop-color="#f8b21c"/><stop offset="1" stop-color="#c96a06"/></radialGradient><linearGradient id="${m}" x1="0" y1="0" x2="1" y2="1"><stop offset="0" stop-color="#fff"/><stop offset=".55" stop-color="#fff"/><stop offset="1" stop-color="#f3cf86"/></linearGradient><filter id="${q}" x="-20%" y="-20%" width="140%" height="140%"><feGaussianBlur stdDeviation="4"/></filter>` + rect(0, 0, W, H, '#fff') +
        `<ellipse cx="164" cy="312" rx="76" ry="7" fill="#000" opacity=".2" filter="url(#${q})"/>` + P(egg(160, 192, 104), `url(#${n})`) + clip(egg(160, 192, 104), `<g opacity=".35" filter="url(#${q})" transform="translate(4 6)">${at(24, 28, .86, P(G, '#7a3c00'))}</g>`) + at(24, 28, .86, P(G, `url(#${m})`) + circ(122, 126, 4.8, '#c96a06')) + P('M84 110C96 76 128 62 164 62C140 76 108 88 92 116Z', '#fff', 'opacity=".45"') +
        `<text x="296" y="230" font-family="Segoe UI" font-size="92" letter-spacing="-3"><tspan font-weight="700" fill="#e08a0a">gg</tspan><tspan font-weight="300" fill="#5a5f66">soft</tspan></text>`; }],
    ['2003: a silhouette with the name knocked out', () => { const g = '#2f6f3a';
      return rect(0, 0, W, H, '#fff') + at(78, 22, 1.78, P('M8 47L42 27C48 12 70 10 76 26C82 42 72 54 70 68C69 78 74 84 84 85C122 80 176 88 246 64C240 118 204 158 146 160H104C66 158 42 136 44 104C45 84 56 72 56 58C56 52 52 50 46 50Z', g) + circ(57, 29, 3.4, '#fff') + T('GGsoft', 65, 136, 45, FG, '#fff', { w: 142 })); }],
  ],
};

export default function (shot, root) {
  let no = 0;
  for (const [file, keys] of [['ggsoft-period-40s-70s.png', ['40s', '50s', '60s', '70s']], ['ggsoft-period-80s-00s.png', ['80s', '90s', '00s']]]) {
    const SW = 104 + 3 * 616, SH = 16 + keys.length * 424; let b = '';
    keys.forEach((k, r) => { b += T(k, 52, 16 + r * 424 + 204, 34, FG, '#2b2b2b', { an: 'middle' });
      ERAS[k].forEach(([note, f], i) => { b += `<g transform="translate(${104 + i * 616} ${16 + r * 424})">${clip(`M0 0H${W}V${H}H0Z`, f())}${T(`${++no}.`, 0, 402, 17, FG, '#2b2b2b')}${T(note, 34, 402, 17, HV, '#4a4a4a')}</g>`; }); });
    shot(`<style>body{margin:0;background:#cfcdc8}svg{display:block}</style><svg xmlns="http://www.w3.org/2000/svg" width="${SW}" height="${SH}"><rect width="100%" height="100%" fill="#cfcdc8"/>${b}</svg>`, SW, SH, join(root, file));
  }
}
