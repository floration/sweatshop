// The picked logo: the plate, with the T rounded on the left. Real filled outlines, gaps are truly see-through.
// Writes svg/, png/ and the overview ggsoft-plate.png.
import { join } from 'node:path';
import { writeFileSync, mkdirSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
import { INK, PAPER, RED, BLUE, GREEN, OCHRE, GRAY, TEAL, BRICK, rect, at } from './round4.mjs';
import { word } from './round5.mjs';

const box = (x, y, w, h) => `M${x} ${y}H${x + w}V${y + h}H${x}Z`;
// a square-cornered line, moved sideways by d
const shift = (p, d) => p.map(([x, y], k) => {
  const n = (a, b) => { const l = Math.hypot(b[0] - a[0], b[1] - a[1]); return [-(b[1] - a[1]) / l, (b[0] - a[0]) / l]; };
  const a = k ? n(p[k - 1], p[k]) : [0, 0], b = k < p.length - 1 ? n(p[k], p[k + 1]) : [0, 0];
  return [x + d * (a[0] + b[0]), y + d * (a[1] + b[1])];
});
const rail = (p, d, w) => 'M' + [...shift(p, d - w / 2), ...shift(p, d + w / 2).reverse()].map(q => q.map(v => +v.toFixed(2)).join(' ')).join('L') + 'Z';
const G = (x, y) => [[87.5, 30], [87.5, 12.5], [12.5, 12.5], [12.5, 87.5], [87.5, 87.5], [87.5, 53], [48, 53]].map(q => [q[0] + x, q[1] + y]);
const RAILS = { 3: [[-10, 5], [0, 5], [10, 5]], 2: [[-8, 9], [8, 9]],
  even: [[-8.33, 8.34], [8.33, 8.34]], fat: [[-7.25, 10.5], [7.25, 10.5]], thin: [[-9.5, 6], [9.5, 6]], heavy: [[-10, 5], [6, 13]] }; // two rails, see tworail.mjs
const gee = (x, y, n, skip) => RAILS[n].filter((q, k) => k !== skip).map(([d, w]) => rail(G(x, y), d, w)).join('');

// everything sits 20 from the outer edge, the frame is 6 thick
export const PW = 670, PH = 140;
const M0 = 248;
export const plateD = (n = 3, skip) => box(0, 0, PW, PH) + gee(20, 20, n, skip) + gee(128, 20, n, skip) + box(M0, 6, PW - M0 - 6, PH - 12);
export const softD = word(M0 + 14, 20, 'left');
export const plate = (p, s, n, skip) => `<path fill-rule="evenodd" d="${plateD(n, skip)}" fill="${p}"/><path fill-rule="evenodd" d="${softD}" fill="${s}"/>`;
// one rail (0 inside, 1 middle, 2 outside) half filled in with the plate color. To drop a rail completely use skip instead.
export const mute = (p, k, a, xs = [20, 128]) => `<path d="${xs.map(x => rail(G(x, 20), ...RAILS[3][k])).join('')}" fill="${p}" fill-opacity="${a}"/>`;
export const icon = (c, n = 3, skip) => `<path fill-rule="evenodd" d="${box(0, 0, 140, 140)}${gee(20, 20, n, skip)}" fill="${c}"/>`;

export default function (shot, root) {
  for (const d of ['svg', 'png']) mkdirSync(join(root, d), { recursive: true });
  const svg = (w, h, b, sw = w, sh = h) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${w} ${h}" width="${sw}" height="${sh}">${b}</svg>`;
  const zero = '<style>body{margin:0}svg{display:block}</style>';
  const out = (name, w, h, b, pw) => {
    writeFileSync(join(root, 'svg', name + '.svg'), svg(w, h, b) + '\n');
    const ph = Math.round(h * pw / w); shot(zero + svg(w, h, b, pw, ph), pw, ph, join(root, 'png', name + '.png'));
  };
  for (const [n, p, s] of [['black', INK, INK], ['cream', PAPER, PAPER], ['red', RED, RED], ['blue', BLUE, BLUE], ['red-black', RED, INK], ['ochre-cream', OCHRE, PAPER]]) out('ggsoft-plate-' + n, PW, PH, plate(p, s), 2010);
  out('ggsoft-plate-small-black', PW, PH, plate(INK, INK, 2), 335);
  out('ggsoft-plate-small-cream', PW, PH, plate(PAPER, PAPER, 2), 335);
  for (const [n, c] of [['red', RED], ['blue', BLUE], ['black', INK]]) out('ggsoft-icon-' + n, 140, 140, rect(1, 1, 138, 138, PAPER) + icon(c), 512);
  out('ggsoft-icon-small-red', 140, 140, rect(1, 1, 138, 138, PAPER) + icon(RED, 2), 48);

  shot(zero + svg(1920, 1080, rect(0, 0, 1920, 1080, INK) + at(460, 435.5, 1000 / PW, plate(PAPER, PAPER))), 1920, 1080, join(root, 'png/ggsoft-splash-1080p.png'));

  // overview
  const W = 1800, u = pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf')).href, k = 1500 / PW, t = (x, y, s) => `<text x="${x}" y="${y}" font-size="20">${s}</text>`;
  let b = at(150, 90, k, plate(INK, INK));
  b += rect(50, 490, 1700, 4, INK) + t(50, 530, 'SMALL SIZES, TWO RAILS SO THEY STAY SHARP') + t(1120, 530, 'ICON');
  let x = 50; for (const w of [420, 240, 140, 90]) { b += at(x, 566, w / PW, plate(INK, INK, w > 300 ? 3 : 2)); x += w + 40; }
  x = 1120; for (const [w, c, n] of [[150, RED, 3], [150, BLUE, 3], [96, RED, 3], [48, RED, 2], [32, RED, 2], [16, RED, 2]]) { b += at(x, 566, w / 140, icon(c, n)); x += w + 30; }
  [[RED, PAPER, PAPER], [PAPER, RED, INK], [BLUE, OCHRE, PAPER], [OCHRE, INK, INK], [GREEN, PAPER, PAPER], [INK, BRICK, PAPER], [TEAL, PAPER, PAPER], [PAPER, BLUE, BLUE], [GRAY, RED, INK]].forEach(([bg, p, s], n) => {
    const X = n % 3 * 600, Y = 770 + Math.floor(n / 3) * 250; b += rect(X, Y, 601, 251, bg) + at(X + 60, Y + 125 - PH * 480 / PW / 2, 480 / PW, plate(p, s)); });
  shot(`<style>@font-face{font-family:CO;src:url("${u}")}body{margin:0}svg{display:block}text{font-family:CO;fill:${INK}}</style>` + svg(W, 1520, rect(0, 0, W, 1520, PAPER) + b), W, 1520, join(root, 'ggsoft-plate.png'));
}
