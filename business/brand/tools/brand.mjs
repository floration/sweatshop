// Writes the final GGsoft files: SVG and PNG logos, icons, splash screen and the brand sheet.
import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { nut, word, poly, circle } from './shapes.mjs';

export const INK = '#17191B', PAPER = '#E6EADF', ORANGE = '#FF4B12', STEEL = '#A9B0A8';
const MARK = { hole: 36, R: 25, r: 12, k: 8, bt: 2, bh: 12 };
const NW = 86.6;
const p = (d, c) => `<path d="${d}" fill="${c}"/>`;
const sym = (x, y, h, c) => p(nut({ ...MARK, cx: x + NW * h / 200, cy: y + h / 2, s: h / 100 }), c);
const SOFT = ['G', 'G', 's', 'o', 'ft'];
const split = n => n === 'soft' ? SOFT : ['G', 'G', ...n];
const wlen = (n, h) => word(split(n)).w * h / 100;
// Word with the GG in its own color.
const wm = (n, x, y, h, c, gg = c) => {
  const s = h / 100, l = split(n);
  return p(word(['G', 'G'], 9, x, y, s).d, gg) + p(word(l.slice(2), 9, x + 226 * s, y, s).d, c);
};
const LS = 1.42; // symbol height against letter height in the horizontal logo
const hor = (x, y, h, c, sc = c) => sym(x, y, h * LS, sc) + wm('soft', x + (NW * LS / 100 + .3) * h, y + h * (LS - 1) / 2, h, c);
const horW = h => (NW * LS / 100 + .3) * h + wlen('soft', h);
const stack = (cx, y, h, c, sc = c) => sym(cx - NW * h * 2.6 / 200, y, h * 2.6, sc) + wm('soft', cx - wlen('soft', h) / 2, y + h * 3, h, c);
const doc = (w, h, body, bg) => `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${+w.toFixed(2)} ${+h.toFixed(2)}">${bg ? `<rect width="100%" height="100%" fill="${bg}"/>` : ''}${body}</svg>\n`;
const page = (svg, w, h, css = '') => `<style>${css}body{margin:0}svg{display:block;width:${w}px;height:${h}px}</style>${svg}`;

export default async function (shot, root) {
  const font = n => pathToFileURL(join(root, '../../fonts/ttf/17-clean-sans', n)).href;
  const css = `@font-face{font-family:CO;src:url("${font('CornerOffice-Regular.ttf')}")}@font-face{font-family:CO;font-weight:700;src:url("${font('CornerOffice-Bold.ttf')}")}text{font-family:CO;font-weight:700}`;
  mkdirSync(join(root, 'svg'), { recursive: true });
  const hw = horW(100), sw = wlen('soft', 100);
  const logos = {
    symbol: [NW, 100, c => sym(0, 0, 100, c)],
    wordmark: [sw, 100, c => wm('soft', 0, 0, 100, c)],
    logo: [hw, 100 * LS, (c, s) => hor(0, 0, 100, c, s)],
    'logo-stacked': [sw, 400, (c, s) => stack(sw / 2, 0, 100, c, s)],
  };
  for (const [n, [w, h, f]] of Object.entries(logos))
    for (const [cn, c, s] of [['black', INK, INK], ['light', PAPER, PAPER], ['orange', ORANGE, ORANGE], ['color', INK, ORANGE], ['color-on-dark', PAPER, ORANGE]]) {
      if (cn.startsWith('color') && !n.startsWith('logo')) continue;
      const svg = doc(w, h, f(c, s));
      writeFileSync(join(root, 'svg', `ggsoft-${n}-${cn}.svg`), svg);
      const W = n.includes('stacked') || n === 'symbol' ? 1000 : 2000, H = Math.ceil(W * h / w);
      shot(page(svg, W, H), W, H, join(root, 'png', `ggsoft-${n}-${cn}.png`));
    }

  const tools = ['paint', 'tracker', 'canvas', 'sculpt', 'texture', 'shaders', 'scapes', 'dice', 'music', 'instruments', 'desk', 'text'];
  for (const t of tools) writeFileSync(join(root, 'svg', `gg${t}.svg`), doc(wlen(t, 100), 100, wm(t, 0, 0, 100, INK, ORANGE)));

  // Icons: square orange tile, dark symbol. Small sizes get a larger symbol.
  for (const z of [1024, 256, 64, 32, 16]) {
    const h = z < 48 ? 84 : 70, body = `<rect width="100" height="100" rx="${z < 48 ? 14 : 18}" fill="${ORANGE}"/>` + sym(50 - NW * h / 200, 50 - h / 2, h, INK);
    const svg = doc(100, 100, body);
    if (z === 1024) writeFileSync(join(root, 'svg', 'ggsoft-icon.svg'), svg);
    // Edge refuses tiny windows, so small icons sit in the corner of a bigger page
    if (z >= 256) shot(page(svg, z, z), z, z, join(root, 'png', `ggsoft-icon-${z}.png`));
  }
  shot(page(doc(100, 100, sym(50 - NW * .31, 19, 62, INK), ORANGE), 1000, 1000), 1000, 1000, join(root, 'png', 'ggsoft-avatar.png'));

  const T = (x, y, z, s, c = INK, a = 'start', ex = '') => `<text x="${x}" y="${y}" font-size="${z}" fill="${c}" text-anchor="${a}" ${ex}>${s}</text>`;
  const R = (x, y, w, h, c, r = 0, ex = '') => `<rect x="${x}" y="${y}" width="${w}" height="${h}" fill="${c}" rx="${r}" ${ex}/>`;

  // Start screen for games
  shot(page(doc(1920, 1080, hor(960 - horW(150) / 2, 540 - 75 * LS, 150, PAPER, ORANGE) + T(960, 1000, 24, 'SOLID SOFTWARE', STEEL, 'middle', 'letter-spacing="8"'), INK), 1920, 1080, css),
    1920, 1080, join(root, 'png', 'ggsoft-splash-1080p.png'));

  // ---- brand sheet ----
  const W = 1600, Hh = 2560, M = 70;
  let b = '';
  b += T(M, 78, 20, 'GGSOFT IDENTITY') + T(W - M, 78, 20, 'SHEET 1 / 2026', INK, 'end') + R(M, 98, W - 2 * M, 6, INK);
  { const h = (W - 2 * M) / (horW(100) / 100); b += hor(M, 190, h, INK, ORANGE); b += T(M, 190 + h * LS + 84, 34, 'Solid software.') + T(W - M, 190 + h * LS + 84, 20, 'A NUT, A BOLT, BOTH A G', INK, 'end'); }
  // four color versions
  const y1 = 640, cw = W / 4, ch = 330;
  [[INK, PAPER, PAPER], [ORANGE, INK, INK], [STEEL, INK, INK], [INK, PAPER, ORANGE]].forEach(([bg, c, s], i) => { b += R(i * cw, y1, cw + 1, ch, bg) + stack(i * cw + cw / 2, y1 + 60, 52, c, s); });
  // product family
  const y2 = y1 + ch + 70;
  b += T(M, y2, 20, 'ONE LETTER SET FOR EVERY TOOL') + R(M, y2 + 20, W - 2 * M, 6, INK);
  tools.forEach((t, i) => { b += wm(t, M + (i % 3) * 500, y2 + 70 + Math.floor(i / 3) * 98, t === 'instruments' ? 34 : 46, INK, ORANGE); });

  // in use
  const y3 = y2 + 520;
  b += R(0, y3 - 40, W, 640, '#CDD3C8');
  // software box: front and side
  const bx = 120, by = y3 + 20, bw = 360, bh = 480;
  b += `<g transform="translate(${bx} ${by}) skewY(24)">${R(-64, 0, 64, bh, '#C93607')}${`<g transform="translate(-18 ${bh - 30}) rotate(-90)">${wm('paint', 0, -28, 28, PAPER)}</g>`}</g>`;
  b += `<clipPath id="bx"><rect x="${bx}" y="${by}" width="${bw}" height="${bh}"/></clipPath><g clip-path="url(#bx)">${R(bx, by, bw, bh, ORANGE)}${sym(bx + 62, by + 96, 440, INK)}</g>`;
  b += wm('paint', bx + 26, by + 28, 40, PAPER);
  // floppy disk
  const fx = 590, fy = y3 + 50, fz = 400;
  b += p(poly([[0, 0, 14], [fz - 26, 0], [fz, 26], [fz, fz, 14], [0, fz, 14]], fx, fy), INK) + R(fx + 104, fy, 200, 122, STEEL, 4) + R(fx + 232, fy + 16, 44, 88, INK, 3);
  b += R(fx + 38, fy + 160, fz - 76, 240, PAPER) + R(fx + 38, fy + 160, fz - 76, 18, ORANGE) + hor(fx + 60, fy + 204, 37, INK, ORANGE);
  [300, 332, 364].forEach(v => { b += R(fx + 60, fy + v, fz - 120, 2, STEEL); });
  b += T(fx + 60, fy + 293, 16, 'DISK 1 OF 1') + R(fx + 14, fy + fz - 34, 14, 14, '#CDD3C8');
  // machine plate
  const px = 1070, py = y3 + 20;
  b += R(px, py, 440, 270, INK, 16) + `<rect x="${px + 8}" y="${py + 8}" width="424" height="254" rx="10" fill="none" stroke="${STEEL}" stroke-width="2"/>`;
  [[26, 26], [414, 26], [26, 244], [414, 244]].forEach(([u, v]) => { b += p(circle(px + u, py + v, 6), STEEL); });
  b += hor(px + 50, py + 38, 45, PAPER, ORANGE);
  [['MODEL', 'GGsculpt'], ['TYPE', 'Windows / Vulkan'], ['SERIAL', '000001']].forEach(([k, v], i) => { const y = py + 146 + i * 36; b += T(px + 50, y, 15, k, STEEL) + T(px + 160, y, 19, v, PAPER) + R(px + 50, y + 10, 340, 1.5, '#4A504C'); });
  // card
  b += R(px, py + 310, 440, 210, PAPER) + R(px, py + 310, 18, 210, ORANGE) + hor(px + 50, py + 344, 36, INK, ORANGE) + T(px + 50, py + 470, 19, 'Games and tools for Windows') + T(px + 50, py + 494, 15, 'Solid software.', '#5C635E');

  // colors, type, small sizes
  const y4 = y3 + 660;
  [[INK, 'INK', PAPER], [PAPER, 'PAPER', INK], [ORANGE, 'SIGNAL', INK], [STEEL, 'STEEL', INK]].forEach(([c, n, t], i) => {
    b += R(M + i * 172, y4, 172, 190, c, 0, c === PAPER ? `stroke="${INK}" stroke-width="2"` : '') + T(M + i * 172 + 16, y4 + 34, 18, n, t) + T(M + i * 172 + 16, y4 + 172, 16, c, t); });
  b += T(820, y4 + 48, 58, 'Corner Office') + T(820, y4 + 88, 20, 'ABCDEFGHIJKLMNOPQRSTUVWXYZ 0123456789') + T(820, y4 + 120, 20, 'abcdefghijklmnopqrstuvwxyz', INK, 'start', 'style="font-weight:400"');
  let sx = 820; for (const h of [48, 32, 24, 16]) { b += sym(sx, y4 + 190 - h, h, INK); sx += h + 14; }
  b += hor(sx + 16, y4 + 190 - 22 * LS, 22, INK, ORANGE);
  b += R(M, Hh - 62, W - 2 * M, 6, INK);
  shot(page(doc(W, Hh, b, PAPER), W, Hh, css), W, Hh, join(root, 'ggsoft-brand-sheet.png'));
}
