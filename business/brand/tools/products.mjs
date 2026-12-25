// Product pictures: draws the box art and logo masks, then lets Blender render them (products.py).
// Only runs when brand/obj/products.req exists. Its text is "scenes percent samples", for example "mice,box,wear,range 100 256".
import { join } from 'node:path';
import { existsSync, readFileSync, rmSync, mkdirSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { pathToFileURL } from 'node:url';
import { INK, PAPER, RED, BLUE, OCHRE, rect, at, nest, R3, i, tail, G } from './round4.mjs';
import { soft, plain, stack, over } from './round5.mjs';

const BLENDER = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe';

export default function (shot, root) {
  const obj = join(root, 'obj'), req = join(obj, 'products.req');
  if (!existsSync(req)) return;
  const [scenes = 'mice,box,wear,range', pct = '100', spp = '256'] = readFileSync(req, 'utf8').trim().split(/\s+/);
  rmSync(req);
  const url = f => pathToFileURL(f).href, font = url(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf'));
  const save = (b, w, h, name, bg) => shot(`<style>@font-face{font-family:CO;src:url("${font}")}body{margin:0}svg{display:block}text{font-family:CO}</style><svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}">${rect(0, 0, w, h, bg)}${b}</svg>`, w, h, join(obj, name + '.png'));
  const txt = (x, y, s, c, t, ex = '') => `<text x="${x}" y="${y}" font-size="${s}" fill="${c}" ${ex}>${t}</text>`;
  const run = what => {
    const r = spawnSync(BLENDER, ['-b', '-t', '10', '--python-exit-code', '1', '-P', join(root, 'tools/products.py'), '--', obj, join(root, 'products'), what, pct, spp], { encoding: 'utf8', maxBuffer: 1 << 28 });
    const say = (r.stdout + r.stderr).split('\n').filter(l => /Error|Traceback|File "|line \d|RENDERED|Warning: P/.test(l)).join('\n');
    console.log(say);
    if (r.status) { console.log('Blender failed'); process.exit(1); }
  };
  mkdirSync(join(root, 'products'), { recursive: true });

  // logo masks: GG in red, SOFT in green
  for (const [n, f] of [['plain', plain('right')], ['stack', stack('right')], ['over', over('right')]]) {
    const o = f('#f00', '#0f0', '#000'), s = 1600 / o.w; save(at(0, 0, s, o.b), 1600, Math.round(o.h * s), 'mask_' + n, '#000');
  }
  run('cutout'); // the mouse alone, for the box front

  // mouse box, 80 pixels per cm: front 15 x 20, side 7 x 20, top 15 x 7. The rails run off the front and around the side.
  const cut = url(join(obj, 'cutout.png'));
  const rails = (x, y, s, end, g, sft, bg) => at(x, y, s, nest(G(0) + `M${(end - x) / s} ${i}H${108 + i}${tail(108)}`, g, bg, R3, 'butt') + soft(218, 36, .64, sft, 'right'));
  const bands = (w, y, s, g) => [0, 10, 20].map(q => rect(0, y + q * s, w, 5 * s, g)).join('');
  for (const [n, bg, g, sft] of [['red', RED, PAPER, PAPER], ['blue', BLUE, OCHRE, PAPER], ['black', INK, RED, PAPER]]) {
    const s = 2.25, y = 84;
    save(rails(76, y, s, 1202, g, sft, bg) + rect(0, 396, 1200, 924, PAPER) + `<image href="${cut}" x="40" y="398" width="1120" height="920"/>` +
      txt(76, 1428, 74, sft, 'GG-1') + txt(76, 1500, 40, sft, 'GAMING MOUSE') + txt(1124, 1428, 40, sft, 'WIRED', 'text-anchor="end"') + txt(1124, 1500, 40, sft, '1000 HZ', 'text-anchor="end"'), 1200, 1600, 'box_front_' + n, bg);
    save(bands(560, y, s, g) + txt(56, 470, 74, sft, 'GG-1') + ['GAMING MOUSE', 'WIRED, 1000 HZ', '6 BUTTONS', '2 M CABLE'].map((t, k) => rect(56, 520 + k * 84, 448, 4, sft) + txt(56, 574 + k * 84, 34, sft, t)).join('') +
      rect(56, 856, 448, 4, sft) + at(56, 1284, 1.12, stack('right')(g, sft, bg).b) + txt(56, 1530, 26, sft, 'SOLID TECHNOLOGY'), 560, 1600, 'box_side_' + n, bg);
    const o = plain('right')(g, sft, bg); save(at(150, 280 - 50 * 900 / o.w, 900 / o.w, o.b), 1200, 560, 'box_top_' + n, bg);
  }

  // shirt box lid 24 x 32, 50 pixels per cm, its 5 cm sides, and the tag 5 x 9
  for (const [n, bg, g, sft] of [['blue', BLUE, OCHRE, PAPER], ['red', RED, PAPER, PAPER]]) {
    const s = 4.4;
    save(at((1200 - 208 * s) / 2, 330, s, stack('right')(g, sft, bg).b) + bands(1200, 1180, 5, g) + txt(142, 1460, 54, sft, 'GAMERWEAR') + txt(1058, 1460, 54, sft, 'T-SHIRT', 'text-anchor="end"'), 1200, 1600, 'lid_' + n, bg);
    const o = plain('right')(g, sft, bg); save(at(70, 75, 1, o.b) + txt(1130, 142, 46, sft, 'T-SHIRT, BLACK, L', 'text-anchor="end"'), 1200, 250, 'lid_long_' + n, bg);
    save(bands(250, 1180, 5, g), 250, 1600, 'lid_side_' + n, bg);
  }
  save(at(76, 250, 2.4 * .725, stack('right')(PAPER, PAPER, RED).b) + bands(500, 610, 3, PAPER) + txt(68, 800, 44, PAPER, 'T-SHIRT') + txt(432, 800, 44, PAPER, 'L', 'text-anchor="end"'), 500, 900, 'tag', RED);
  run(scenes);
}
