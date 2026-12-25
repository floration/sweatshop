// Product pictures: draws the box art and logo mask, then lets Blender render them (products.py).
// Only runs when brand/obj/products.req exists. Its text is "scenes percent samples", for example "mice,box,wear,range 100 256".
import { join } from 'node:path';
import { existsSync, readFileSync, rmSync, mkdirSync } from 'node:fs';
import { spawnSync } from 'node:child_process';
import { pathToFileURL } from 'node:url';
import { INK, PAPER, RED, BLUE, OCHRE, rect, at } from './round4.mjs';
import { plate, PW } from './plate.mjs';

const BLENDER = 'C:/Program Files/Blender Foundation/Blender 5.3/blender.exe';

export default function (shot, root) {
  const obj = join(root, 'obj'), req = join(obj, 'products.req');
  if (!existsSync(req)) return;
  const [scenes = 'mice,box,wear,range', pct = '100', spp = '256'] = readFileSync(req, 'utf8').trim().split(/\s+/);
  rmSync(req);
  const url = f => pathToFileURL(f).href, font = url(join(root, '../../fonts/ttf/17-clean-sans/CornerOffice-Bold.ttf'));
  const save = (b, w, h, name, bg) => shot(`<style>@font-face{font-family:CO;src:url("${font}")}body{margin:0}svg{display:block}text{font-family:CO}</style><svg xmlns="http://www.w3.org/2000/svg" width="${w}" height="${h}">${rect(0, 0, w, h, bg)}${b}</svg>`, w, h, join(obj, name + '.png'));
  const txt = (x, y, s, c, t, ex = '') => `<text x="${x}" y="${y}" font-size="${s}" fill="${c}" ${ex}>${t}</text>`;
  const logo = (x, y, w, p, s) => at(x, y, w / PW, plate(p, s));
  const bands = (w, y, s, g) => [0, 10, 20].map(q => rect(0, y + q * s, w, 5 * s, g)).join('');
  const run = what => {
    const r = spawnSync(BLENDER, ['-b', '-t', '10', '--python-exit-code', '1', '-P', join(root, 'tools/products.py'), '--', obj, join(root, 'products'), what, pct, spp], { encoding: 'utf8', maxBuffer: 1 << 28 });
    const say = (r.stdout + r.stderr).split('\n').filter(l => /Error|Traceback|File "|line \d|RENDERED|Warning: P/.test(l)).join('\n');
    console.log(say);
    if (r.status) { console.log('Blender failed'); process.exit(1); }
  };
  mkdirSync(join(root, 'products'), { recursive: true });

  // logo mask: the plate in red, SOFT in green
  save(logo(0, 0, 2010, '#f00', '#0f0'), 2010, 420, 'mask_plate', '#000');
  run('cutout'); // the mouse alone, for the box front

  // mouse box, 80 pixels per cm: front 15 x 20, side 7 x 20, top 15 x 7
  const cut = url(join(obj, 'cutout.png'));
  for (const [n, bg, g, sft] of [['red', RED, PAPER, PAPER], ['blue', BLUE, OCHRE, PAPER], ['black', INK, RED, PAPER]]) {
    save(logo(76, 88, 1048, g, sft) + rect(0, 396, 1200, 924, PAPER) + `<image href="${cut}" x="40" y="398" width="1120" height="920"/>` +
      txt(76, 1428, 74, sft, 'GG-1') + txt(76, 1500, 40, sft, 'GAMING MOUSE') + txt(1124, 1428, 40, sft, 'WIRED', 'text-anchor="end"') + txt(1124, 1500, 40, sft, '1000 HZ', 'text-anchor="end"'), 1200, 1600, 'box_front_' + n, bg);
    save(txt(56, 470, 74, sft, 'GG-1') + ['GAMING MOUSE', 'WIRED, 1000 HZ', '6 BUTTONS', '2 M CABLE'].map((t, k) => rect(56, 520 + k * 84, 448, 4, sft) + txt(56, 574 + k * 84, 34, sft, t)).join('') +
      rect(56, 856, 448, 4, sft) + logo(56, 1382, 448, g, sft) + txt(56, 1530, 26, sft, 'SOLID TECHNOLOGY'), 560, 1600, 'box_side_' + n, bg);
    save(logo(150, 186, 900, g, sft), 1200, 560, 'box_top_' + n, bg);
  }

  // shirt box lid 24 x 32, 50 pixels per cm, its 5 cm sides, and the tag 5 x 9
  for (const [n, bg, g, sft] of [['blue', BLUE, OCHRE, PAPER], ['red', RED, PAPER, PAPER]]) {
    save(logo(100, 520, 1000, g, sft) + bands(1200, 1180, 5, g) + txt(100, 1460, 54, sft, 'GAMERWEAR') + txt(1100, 1460, 54, sft, 'T-SHIRT', 'text-anchor="end"'), 1200, 1600, 'lid_' + n, bg);
    save(bands(250, 1180, 5, g), 250, 1600, 'lid_side_' + n, bg);
  }
  save(logo(50, 330, 400, PAPER, PAPER) + bands(500, 610, 3, PAPER) + txt(50, 800, 44, PAPER, 'T-SHIRT') + txt(450, 800, 44, PAPER, 'L', 'text-anchor="end"'), 500, 900, 'tag', RED);
  run(scenes);
}
