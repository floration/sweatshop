// Round 2: GG is the mark, "soft" is set differently. Eight directions on one sheet.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { poly, word, ringG, circle } from './shapes.mjs';

const INK = '#1D1C1A', PAPER = '#E8E3D3', RED = '#B3321F', BLUE = '#1E4A78', GREEN = '#1F5A4C', OCHRE = '#C98A1B';
const p = (d, c, ex = '') => `<path d="${d}" fill="${c}" ${ex}/>`;
const line = (d, c, w, ex = '') => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" ${ex}/>`;
const open = pts => (x, y = 0, s = 1) => poly(pts, x, y, s).slice(0, -1);
const at = (x, y, s, body) => `<g transform="translate(${x} ${y}) scale(${s})">${body}</g>`;
const SOFT = ['s', 'o', 'ft'];

// center lines, for thin and multi-line versions
const skel = i => ({ // i = half the stroke
  G: open([[104 - i, 30], [104 - i, i, 32 - i], [i, i, 32 - i], [i, 100 - i, 32 - i], [104 - i, 100 - i, 32 - i], [104 - i, 53], [50, 53]]),
  s: open([[86, i], [i, i, 24], [i, 50, 24], [86 - i, 50, 24], [86 - i, 100 - i, 24], [0, 100 - i]]),
  o: (x, y = 0) => poly([[i, i, 26], [96 - i, i, 26], [96 - i, 100 - i, 26], [i, 100 - i, 26]], x, y),
  f: open([[52, i], [12 + i, i, 20], [12 + i, 100]]),
  t: open([[78 + i, 0], [78 + i, 100 - i, 20], [122, 100 - i]]),
});
const thin = (w, c, x0 = 0, g = 16) => {
  const k = skel(w / 2); let x = x0, d = k.s(x); x += 86 + g; d += k.o(x); x += 96 + g; d += k.f(x) + k.t(x) + `M${x} 42H${x + 122}`;
  return { b: line(d, c, w), w: x + 122 };
};
// G made of parallel tracks
const tracks = (x, c, bg, T, n) => {
  const d = skel(T / 2).G(x), band = T / (2 * n - 1);
  let b = '';
  for (let i = 0; i < n; i++) { const w = T - 4 * i * band; if (w > 0) b += line(d, c, w) + (w - 2 * band > .1 ? line(d, bg, w - 2 * band) : ''); }
  return b;
};
const link = (() => { // two Gs sharing the middle wall
  const w = 27, h = 21, r = 30, i = 9, S = 98, W = S + w, T = S + 104;
  return poly([[0, 0, r], [S - 7, 0, 22], [S - 7, 34], [S - 7 - w, 34], [S - 7 - w, h, i], [w, h, i], [w, 100 - h, i], [S, 100 - h, i], [S, 64], [54, 64], [54, 44], [S, 44], [S, 0, 22],
    [T, 0, r], [T, 34], [T - w, 34], [T - w, h, i], [W, h, i], [W, 100 - h, i], [T - w, 100 - h, i], [T - w, 64], [S + 52, 64], [S + 52, 44],
    [T, 44], [T, 100, r], [0, 100, r]]);
})();
const GG = word(['G', 'G'], 9).d, soft = (x, y = 0, s = 1) => word(SOFT, 9, x, y, s);
const sw = word(SOFT, 9).w;
const coil = (cx, c) => [[50, 42], [37, 29], [24, 16]].map(([R, r]) => p(ringG(cx, 50, R, r, 8, 3, 8, 6), c)).join('');

// each option returns drawing and size in units where a letter is 100 high
const opts = [
  ['Solid and outline', (c, bg) => ({ w: 226 + sw, h: 100, b: p(GG, c) + `<clipPath id="o1"><path d="${soft(226).d}" clip-rule="nonzero"/></clipPath>` + line(soft(226).d, c, 11, 'clip-path="url(#o1)"') })],
  ['Plate', (c, bg) => ({ w: 288 + sw, h: 148, b: `<rect width="265" height="148" rx="16" fill="${c}"/>` + at(24, 24, 1, p(GG, bg)) + at(288, 24, 1, p(soft(0).d, c)) })],
  ['Scan lines', (c, bg) => ({ w: 226 + sw, h: 100, b: p(GG, c) + [0, 1, 2, 3, 4, 5, 6].map(i => `<rect x="-2" y="${10.6 + i * 12.8}" width="221" height="3.6" fill="${bg}"/>`).join('') + p(soft(226).d, c) })],
  ['Three tracks', (c, bg) => ({ w: 226 + sw, h: 100, b: tracks(0, c, bg, 25, 3) + tracks(112, c, bg, 25, 3) + p(soft(226).d, c) })],
  ['Heavy and light', (c, bg) => { const t = thin(11, c, 238); return { w: t.w, h: 100, b: p(GG, c) + t.b }; }],
  ['Linked', (c, bg) => ({ w: 202, h: 157, b: p(link, c) + `<rect y="108" width="202" height="6" fill="${c}"/>` + at(0, 121, .36, p(soft(0).d, c)) + `<rect x="${sw * .36 + 9}" y="121" width="${202 - sw * .36 - 9}" height="36" fill="${c}"/>` })],
  ['Reels', (c, bg) => ({ w: 218 + sw, h: 100, b: coil(50, c) + coil(154, c) + p(soft(218).d, c) })],
  ['Badge', (c, bg) => ({ w: 190, h: 190, b: `<path fill-rule="evenodd" fill="${c}" d="${circle(95, 95, 95)}${circle(95, 95, 88)}"/>` +
    `<clipPath id="o8"><path d="${circle(95, 95, 82)}"/></clipPath><g clip-path="url(#o8)"><rect y="10" width="190" height="98" fill="${c}"/>${at(36.4, 41, .54, p(GG, bg))}` +
    [0, 1, 2, 3].map(i => `<rect y="${153 + i * 7}" width="190" height="${5 - i}" fill="${c}"/>`).join('') + `</g>` + at(95 - sw * .165, 115, .33, p(soft(0).d, c)) })],
];

export default function (shot, root) {
  const f = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href;
  const W = 1600, cw = 730, M = 60, ch = 330;
  const fit = (o, x, y, w, h) => { const s = Math.min(w / o.w, h / o.h); return at(x + (w - o.w * s) / 2, y + (h - o.h * s) / 2, s, o.b); };
  let b = `<text x="${M}" y="76" font-size="24">GGSOFT, ROUND 2</text><text x="${W - M}" y="76" font-size="24" text-anchor="end">PICK A NUMBER</text>`;
  opts.forEach(([n, fn], i) => {
    const x = M + (i % 2) * (cw + 20), y = 110 + Math.floor(i / 2) * ch;
    b += `<rect x="${x}" y="${y}" width="${cw}" height="4" fill="${INK}"/><text x="${x}" y="${y + 38}" font-size="24">${i + 1}</text><text x="${x + 34}" y="${y + 38}" font-size="18">${n}</text>`;
    b += fit(fn(INK, PAPER), x + 40, y + 70, cw - 80, n === 'Badge' ? 235 : n === 'Linked' ? 215 : 135);
  });
  const y0 = 110 + 4 * ch + 20, tw = W / 4;
  [[RED, PAPER], [BLUE, PAPER], [GREEN, PAPER], [OCHRE, INK], [PAPER, RED], [PAPER, BLUE], [PAPER, GREEN], [INK, PAPER]].forEach(([bg, c], i) => {
    const x = (i % 4) * tw, y = y0 + Math.floor(i / 4) * 200;
    b += `<rect x="${x}" y="${y}" width="${tw + 1}" height="201" fill="${bg}"/>` + fit(opts[i][1](c, bg), x + 50, y + 35, tw - 100, 130).replace(/o([18])"/g, `o$1b"`).replace(/#o([18])\)/g, '#o$1b)');
  });
  const H = y0 + 400;
  shot(`<style>@font-face{font-family:CO;src:url("${f}")}body{margin:0}svg{display:block}text{font-family:CO;fill:${INK}}</style>
<svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}"><rect width="100%" height="100%" fill="${PAPER}"/>${b}</svg>`, W, H, join(root, 'ggsoft-round2.png'));
}
