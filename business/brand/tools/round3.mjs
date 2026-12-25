// Round 3: more scan lines, more tracks, more badges, in different letters.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { poly, circle } from './shapes.mjs';
import { letters } from './sets.mjs';

const INK = '#1D1C1A', PAPER = '#E8E3D3', RED = '#B3321F', BLUE = '#1E4A78', GREEN = '#1F5A4C', OCHRE = '#C98A1B';
const p = (d, c, ex = '') => `<path d="${d}" fill="${c}" ${ex}/>`;
const line = (d, c, w, ex = '') => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" ${ex}/>`;
const rect = (x, y, w, h, c, r = 0) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}" rx="${r}"/>`;
const at = (x, y, s, b) => `<g transform="translate(${x} ${y}) scale(${s})">${b}</g>`;
let id = 0;
const clip = (d, b) => { const n = 'k' + id++; return `<clipPath id="${n}"><path d="${d}"/></clipPath><g clip-path="url(#${n})">${b}</g>`; };

const block = letters(), wide = letters({ W: 150, V: 34, H: 22, R: 33, Ri: 10 }), ring = letters({ ring: true, V: 27, H: 21, R: 30, W: 100 }), oct = letters({ cut: true, R: 24, Ri: 8, V: 28 }),
  varsity = letters({ cut: true, R: 24, Ri: 8, V: 26, caps: true, slab: 10 }), slim = letters({ W: 66, V: 21, H: 17, R: 22, Ri: 7, gap: 8 }), fat = letters({ W: 122, V: 42, H: 19, R: 33, Ri: 11, gap: 7 }),
  slant = letters({ W: 122, V: 30, H: 21, R: 30, slant: 14, caps: true }), square = letters({ R: 0, Ri: 0, caps: true, W: 100 }), ringCaps = letters({ ring: true, V: 27, H: 21, R: 30, W: 100, caps: true });

const pair = (set, gap, deco) => (c, bg) => { const g = set('GG'), s = set('soft'), x = g.w - 100 * g.sk + gap; return { w: x + s.w, h: 100, b: deco(g, c, bg) + at(x, 0, 1, p(s.d, c, s.tf)) }; };
const bars = list => (g, c, bg) => p(g.d, c, g.tf) + list.map(([y, h]) => rect(-3, y, g.w + 6, h, bg)).join('');
const even = (n, h) => Array.from({ length: n }, (_, i) => [(i + 1) * (100 + h) / (n + 1) - h, h]);
const fade = Array.from({ length: 8 }, (_, i) => [8 + i * 11.4, 1.6 + i * .95]);
const low = [0, 1, 2, 3, 4].map(i => [51 + i * 10, 4]);
const slices = (g, c, bg) => p(g.d, c, g.tf) + Array.from({ length: 17 }, (_, i) => rect(4 + i * 12.6, -2, 7.4 - i * .37, 104, bg)).join('');
const inset = T => (g, c, bg) => p(g.d, c) + clip(g.d, line(g.d, bg, T * .8) + line(g.d, c, T * .4));

const rails = (d, c, bg, T, n) => { const b = T / (2 * n - 1); let o = ''; for (let i = 0; i < n; i++) { const w = T - 4 * i * b; if (w > .1) o += line(d, c, w) + (w > 2 * b ? line(d, bg, w - 2 * b) : ''); } return o; };
const open = pts => poly(pts).slice(0, -1);
const Gsk = (x, i, r, W = 104) => open([[x + W - i, 30], [x + W - i, i, r], [x + i, i, r], [x + i, 100 - i, r], [x + W - i, 100 - i, r], [x + W - i, 53], [x + W * .48, 53]]);
const Goct = (x, i, k, W = 104) => open([[W - i, 32], [W - i, i + k], [W - i - k, i], [i + k, i], [i, i + k], [i, 100 - i - k], [i + k, 100 - i], [W - i - k, 100 - i], [W - i, 100 - i - k], [W - i, 54], [W * .48, 54]].map(([a, b]) => [a + x, b]));
const Gring = (x, i) => { const r = 50 - i; return `M${x + 50 + Math.sqrt(r * r - 289)} 33A${r} ${r} 0 1 0 ${x + 50 + Math.sqrt(r * r - 25)} 55H${x + 46}`; };
const railed = (d, w, set, n = 3) => (c, bg) => { const s = set('soft'); return { w: w + s.w, h: 100, b: rails(d, c, bg, 25, n) + at(w, 0, 1, p(s.d, c, s.tf)) }; };
const roof = (c, bg) => { // the top rails of the second G run on over the word
  const i = 12.5, x = 112, s = block('soft'), W = x + 116 + s.w * .64;
  const d = Gsk(0, i, 18) + open([[W, i], [x + i, i, 18], [x + i, 100 - i, 18], [x + 104 - i, 100 - i, 18], [x + 104 - i, 53], [x + 50, 53]]);
  return { w: W, h: 100, b: rails(d, c, bg, 25, 3) + at(x + 116, 36, .64, p(s.d, c)) };
};
const track = (c, bg) => { // like roof, but the rails also close under the first G: one long loop
  const i = 12.5, s = block('soft'), k = .64, X = 228, W = X + s.w * k;
  const d = Gsk(0, i, 18) + open([[112 + 104 - i, 30], [112 + 104 - i, i, 18], [112 + i, i, 18], [112 + i, 100 - i, 18], [W, 100 - i]]) + `M${112 + 50} 53H${112 + 104}`;
  return { w: W, h: 100, b: rails(d, c, bg, 25, 3) + at(X, 0, k, p(s.d, c)) };
};

const S = [
  ['Wide', pair(wide, 9, bars(even(7, 4)))],
  ['Round, lines get thicker', pair(ring, 9, bars(fade))],
  ['Cut corners, lower half only', pair(varsity, 9, bars(low))],
  ['Slanted', pair(slant, 9, bars(even(6, 4.5)))],
  ['Narrow', pair(slim, 8, bars(even(9, 3.4)))],
  ['Upright lines, fading in', pair(fat, 7, slices)],
];
const T = [
  ['Round', railed(Gring(0, 12.5) + Gring(106, 12.5), 215, ring)],
  ['Cut corners', railed(Goct(0, 12.5, 15) + Goct(112, 12.5, 15), 226, oct)],
  ['Two fat rails', railed(Gsk(0, 12.5, 18) + Gsk(112, 12.5, 18), 226, block, 2)],
  ['Rails run over the word', roof],
  ['Square', railed(Gsk(0, 12.5, 0) + Gsk(112, 12.5, 0), 226, square)],
  ['Wide', railed(Gsk(0, 12.5, 18, 150) + Gsk(158, 12.5, 18, 150), 318, wide)],
];

// badges: a word drawn to a given width, centered
const put = (set, t, cx, y, w, c) => { const g = set(t), s = w / g.w; return { b: at(cx - w / 2, y, s, p(g.d, c, g.tf)), h: 100 * s }; };
const hoop = (R, r, c) => `<path fill-rule="evenodd" d="${circle(100, 100, R)}${circle(100, 100, r)}" fill="${c}"/>`;
const B = [
  ['Round letters, lined top', (c, bg) => ({ w: 200, h: 200, b: hoop(100, 93, c) + clip(circle(100, 100, 87), rect(0, 52, 200, 80, c) + [0, 1, 2, 3].map(i => rect(0, 44 - i * 9, 200, 5.4 - i, c)).join('')) +
    put(ring, 'GG', 100, 63, 122, bg).b + put(ring, 'soft', 100, 142, 90, c).b })],
  ['Oval', (c, bg) => { const e = (a, b2, q) => `<ellipse cx="150" cy="86" rx="${a}" ry="${b2}" fill="${q}"/>`;
    return { w: 300, h: 172, b: e(150, 86, c) + e(143, 79, bg) + e(138, 74, c) + put(varsity, 'GG', 150, 32, 124, bg).b + rect(34, 98, 232, 3, bg) + put(varsity, 'soft', 150, 109, 118, bg).b }; }],
  ['Three-rail stamp', (c, bg) => ({ w: 200, h: 200, b: `<circle cx="100" cy="100" r="100" fill="${c}"/>` + hoop(95, 92, bg) + hoop(67, 65, bg) + at(100 - 108 * .52, 74, .52, rails(Gsk(0, 12.5, 18) + Gsk(112, 12.5, 18), bg, c, 25, 3)) +
    `<path id="tp" d="M27 100A73 73 0 0 1 173 100" fill="none"/><path id="bt" d="M16 100A84 84 0 0 0 184 100" fill="none"/><text font-size="17" fill="${bg}" letter-spacing="6" text-anchor="middle"><textPath href="#tp" startOffset="50%">GGSOFT</textPath></text><text font-size="13" fill="${bg}" letter-spacing="2.4" text-anchor="middle"><textPath href="#bt" startOffset="50%">SOLID SOFTWARE</textPath></text>` +
    `<circle cx="20" cy="100" r="3.5" fill="${bg}"/><circle cx="180" cy="100" r="3.5" fill="${bg}"/>` })],
  ['Machine plate', (c, bg) => { const W = 240, i = 24, a = put(wide, 'GG', W / 2, 24, W - 2 * i, bg), s = wide('soft'), k = .25, sw = s.w * k, y = 24 + a.h + 12;
    return { w: W, h: y + 49, b: rect(0, 0, W, y + 49, c, 16) + rect(5, 5, W - 10, y + 39, bg, 12) + rect(9, 9, W - 18, y + 31, c, 9) + a.b + at(i, y, k, p(s.d, bg)) + [0, 1, 2, 3].map(n => rect(i + sw + 10, y + n * 6.8, W - 2 * i - sw - 10, 4.6, bg)).join('') }; }],
  ['Scan line disc', (c, bg) => { let l = ''; for (const y of [18, 27, 36, 45, 162, 171, 180]) l += rect(0, y, 200, 4.6, c);
    return { w: 200, h: 200, b: hoop(100, 92, c) + clip(circle(100, 100, 86), l + rect(0, 54, 200, 72, c)) + put(oct, 'GG', 100, 61, 125, bg).b + put(oct, 'soft', 100, 132, 78, c).b }; }],
  ['Split pill', (c, bg) => { const g = block('GG'), s = block('soft'), k = .8, m = g.w * k + 44, W = m + s.w * k + 32;
    return { w: W, h: 124, b: rect(0, 0, W, 124, c, 30) + p(poly([[m, 7], [W - 7, 7, 23], [W - 7, 117, 23], [m, 117]]), bg) + at(28, 22, k, p(g.d, bg)) + at(m + 11, 22, k, p(s.d, c)) }; }],
];

export default function (shot, root) {
  const W = 1800, M = 50, G = 40, cw = (W - 2 * M - 2 * G) / 3, ch = 262;
  const fit = (o, x, y, w, h) => { const s = Math.min(w / o.w, h / o.h); return at(x + (w - o.w * s) / 2, y + (h - o.h * s) / 2, s, o.b); };
  let b = `<text x="${M}" y="66" font-size="26">GGSOFT, ROUND 3</text><text x="${W - M}" y="66" font-size="26" text-anchor="end">PICK A LETTER AND A NUMBER</text>`;
  [['A', 'SCAN LINES', S], ['B', 'TRACKS', T], ['C', 'BADGES', B]].forEach(([l, n, list], k) => {
    const x = M + k * (cw + G);
    b += rect(x, 92, cw, 44, INK) + `<text x="${x + 16}" y="123" font-size="24" style="fill:${PAPER}">${n}</text>`;
    list.forEach(([t, f], i) => { const y = 146 + i * ch;
      b += (i ? rect(x, y, cw, 3, INK) : '') + `<text x="${x}" y="${y + 34}" font-size="24">${l}${i + 1}</text><text x="${x + 48}" y="${y + 34}" font-size="16">${t}</text>` +
        fit(f(INK, PAPER), x + 14, y + 48, cw - 28, k === 2 ? 200 : 170); });
  });
  const y0 = 146 + 6 * ch + 14, tw = W / 6;
  [[S[0], RED, PAPER], [T[3], BLUE, PAPER], [B[3], PAPER, GREEN], [S[1], GREEN, PAPER], [T[1], OCHRE, INK], [B[4], PAPER, RED]].forEach(([o, bg, c], i) => { b += rect(i * tw, y0, tw + 1, 230, bg) + fit(o[1](c, bg), i * tw + 26, y0 + 25, tw - 52, 180); });
  const H = y0 + 230, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href;
  shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" fill="${INK}">${rect(0, 0, W, H, PAPER)}${b}</svg>`, W, H, join(root, 'ggsoft-round3.png'));
}
