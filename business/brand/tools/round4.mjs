// Round 4: everything grows out of B5 from round 3, square letters with a railed GG and a solid SOFT.
// Letters are center lines on a 100 high grid, drawn as strokes. Rails are nested strokes in one path, so junctions merge cleanly.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';

const INK = '#1D1C1A', PAPER = '#E8E3D3', RED = '#B3321F', BLUE = '#1E4A78', GREEN = '#1F5A4C', OCHRE = '#C98A1B', GRAY = '#B9BBB2', TEAL = '#1C6A70', BRICK = '#D9543A';
const T = 25, i = T / 2, e = 100 - i;
const line = (d, c, w) => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-miterlimit="4"/>`;
const rect = (x, y, w, h, c) => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}"/>`;
const at = (x, y, s, b) => `<g transform="translate(${x} ${y}) scale(${s})">${b}</g>`;

// widths alternate between line color and background
// background strokes run a little past the ends, or the edges leave a faint hairline there
const nest = (d, c, bg, ws, cap = 'square') => ws.map((w, n) => n % 2 ? `<g stroke-linecap="${cap}">${line(d, bg, w)}</g>` : line(d, c, w)).join('');
const R3 = [25, 15, 5], R2 = [25, 9], CORE = [25, 19, 11];
const tail = x => `V${e}H${x + 100 - i}V53H${x + 48}`;
const G = x => `M${x + 100 - i} 30V${i}H${x + i}${tail(x)}`;
const S = x => `M${x + 90} ${i}H${x + i}V50H${x + 90 - i}V${e}H${x}`;
const O = x => `M${x + i} ${i}H${x + 94 - i}V${e}H${x + i}Z`;
const F = x => `M${x + i} 100V${i}H${x + 86}M${x + i} 53H${x + 76}`;
const Tt = x => `M${x} ${i}H${x + 92}M${x + 46} ${i}V100`;
const SOFT = S(0) + O(98) + F(200) + Tt(294), SW = 386, SOF = S(0) + O(98) + F(200), GW = 208;
const soft = (x, y, k, c, d = SOFT) => at(x, y, k, line(d, c, T));

const base = ws => (g, s, bg) => ({ w: GW + 8 + SW, h: 100, b: nest(G(0) + G(108), g, bg, ws) + soft(GW + 8, 0, 1, s) });
const caps = (x, g) => rect(x + 75, 27, 25, 5, g) + rect(x + 46, 40.5, 5, 25, g);
const joined = `M${208 - i} 30V${i}H${i}${tail(0)}M${108 + i} ${i}${tail(108)}`;
const k = .64, X = GW + 10;

const L = [
  ['B5 cleaned up, every corner square', base(R3)],
  ['Closed ends, the outer rail is one loop', (g, s, bg) => { const o = base(R3)(g, s, bg); o.b += caps(0, g) + caps(108, g); return o; }],
  ['Thick middle rail', base(CORE)],
  ['Two fat rails', base(R2)],
  ['Both Gs share one top rail', (g, s, bg) => ({ w: GW + 8 + SW, h: 100, b: nest(joined, g, bg, R3) + soft(GW + 8, 0, 1, s) })],
  ['Three rails, two rails, solid', (g, s, bg) => ({ w: GW + 8 + SW, h: 100, b: nest(G(0), g, bg, R3) + nest(G(108), g, bg, R2) + soft(GW + 8, 0, 1, s) })],
  ['Rails run over the word', (g, s, bg) => { const W = X + SW * k; return { w: W, h: 100, b: nest(G(0) + `M${W} ${i}H${108 + i}${tail(108)}`, g, bg, R3) + soft(X, 36, k, s) }; }],
  ['Rails run over the word and become the T', (g, s, bg) => { const t = X + 286 * k + 8, W = t + 58; return { w: W, h: 100, b: nest(G(0) + `M${W} ${i}H${108 + i}${tail(108)}M${t + 20.5} ${i}V100`, g, bg, R3) + soft(X, 36, k, s, SOF) }; }],
  ['Rails run under the word', (g, s, bg) => { const W = X + SW * k; return { w: W, h: 100, b: nest(G(0) + G(108) + `M${208 - i} ${e}H${W}`, g, bg, R3) + soft(X, 0, k, s) }; }],
  ['Slanted', (g, s, bg) => { const o = base(R3)(g, s, bg), q = Math.tan(12 * Math.PI / 180); return { w: o.w + 100 * q, h: 100, b: `<g transform="matrix(1 0 ${-q} 1 ${100 * q} 0)">${o.b}</g>` }; }],
  ['Stacked block', (g, s, bg) => { const z = GW / SW; return { w: GW, h: 108 + 100 * z, b: nest(G(0) + G(108), g, bg, R3) + soft(0, 108, z, s) }; }],
  ['Plate', (g, s, bg) => { const m = GW + 36, W = m + SW + 36; return { w: W, h: 144, b: rect(0, 0, W, 144, g) + rect(m, 6, W - m - 6, 132, bg) + at(18, 22, 1, nest(G(0) + G(108), bg, g, R3)) + soft(m + 15, 22, 1, s) }; }],
];

export { INK, PAPER, RED, BLUE, GREEN, OCHRE, GRAY, TEAL, BRICK, line, rect, at, nest, R3, R2, i, e, tail, G };

// icons on a 160 tile
const ICON = [
  (c, bg) => rect(0, 0, 160, 160, bg) + at(25, 25, 1.1, nest(G(0), c, bg, R3)),
  (c, bg) => rect(0, 0, 160, 160, bg) + at(25, 25, 1.1, nest(G(0), c, bg, R2)),
  (c, bg) => rect(0, 0, 160, 160, bg) + at(14.8, 48.6, .627, nest(joined, c, bg, R2)),
  (c, bg) => rect(0, 0, 160, 160, bg) + at(20, 24, .577, nest(G(0) + G(108), c, bg, R2)) + soft(20, 96, 120 / SW, c) + rect(20, 134, 120, 4, c),
  (c, bg) => rect(0, 0, 160, 160, bg) + at(25, 25, 1.1, nest(`M122.8 ${i}H${i}${tail(0)}`, c, bg, R3, 'butt')),
];

export default function (shot, root) {
  const W = 1800, M = 50, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href;
  const fit = (o, x, y, w, h) => { const s = Math.min(w / o.w, h / o.h); return at(x + (w - o.w * s) / 2, y + (h - o.h * s) / 2, s, o.b); };
  const save = (b, H, file) => shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}" fill="${INK}">${rect(0, 0, W, H, PAPER)}${b}</svg>`, W, H, join(root, file));

  // sheet 1: shapes
  const cw = 820, ch = 262;
  let b = `<text x="${M}" y="66" font-size="26">GGSOFT, ROUND 4: FROM B5</text><text x="${W - M}" y="66" font-size="26" text-anchor="end">PICK A NUMBER</text>`;
  L.forEach(([t, f], n) => { const x = M + (n % 2) * (cw + 60), y = 92 + (n >> 1) * ch;
    b += rect(x, y, cw, 4, INK) + `<text x="${x}" y="${y + 40}" font-size="28">${n + 1}</text><text x="${x + 50}" y="${y + 39}" font-size="18">${t}</text>` + fit(f(INK, INK, PAPER), x + 40, y + 62, cw - 80, 172); });
  const y0 = 92 + 6 * ch;
  b += rect(M, y0, W - 2 * M, 44, INK) + `<text x="${M + 16}" y="${y0 + 31}" font-size="24" style="fill:${PAPER}">ICONS, BIG AND AT 48 AND 24 PIXELS</text>`;
  ICON.forEach((f, n) => { const x = M + n * 350; b += `<text x="${x}" y="${y0 + 80}" font-size="22">${'ABCDE'[n]}</text>` + at(x, y0 + 94, 1.3, f(PAPER, INK)) + at(x + 220, y0 + 94, .3, f(PAPER, INK)) + at(x + 220, y0 + 154, .15, f(PAPER, INK)); });
  save(b, y0 + 350, 'ggsoft-round4.png');

  // sheet 2: colors, [background, GG, SOFT]
  const C = [[RED, PAPER, PAPER], [PAPER, RED, INK], [BLUE, PAPER, PAPER], [OCHRE, INK, INK], [GREEN, OCHRE, PAPER], [INK, BRICK, PAPER], [BLUE, OCHRE, PAPER], [PAPER, BLUE, INK], [GRAY, RED, INK], [INK, PAPER, PAPER], [TEAL, PAPER, PAPER], [PAPER, GREEN, GREEN]];
  const tw = 600, th = 300, one = 236;
  b = '';
  C.forEach(([bg, g, s], n) => { const x = (n % 3) * tw, y = Math.floor(n / 3) * th; b += rect(x, y, tw + 1, th + 1, bg) + `<text x="${x + 22}" y="${y + 38}" font-size="22" style="fill:${s}">${n + 1}</text>` + fit(L[n][1](g, s, bg), x + 56, y + 58, tw - 112, th - 116); });
  // the same icon through the palette
  [[RED, PAPER], [BLUE, PAPER], [GREEN, OCHRE], [OCHRE, INK], [INK, BRICK], [GRAY, RED], [TEAL, PAPER]].forEach(([bg, c], n) => { b += at(M + n * 251.6, 4 * th + 38, 1.19, ICON[n % 5](c, bg)); });
  save(b, 4 * th + one + 30, 'ggsoft-round4-colors.png');
}
