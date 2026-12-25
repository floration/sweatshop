// Contact sheet of our own fonts saying GGSOFT, to obj/fonts.png. Only for choosing.
import { join } from 'node:path';
import { readdirSync } from 'node:fs';
import { pathToFileURL } from 'node:url';
export default function (shot, root) {
  const dir = join(root, '../../fonts/ttf'), list = [];
  for (const d of ['05-sci-fi', '06-cyberpunk', '07-racing', '01-action', '10-platformer', '15-retro-arcade', '16-western', '18-serif', '20-script', '21-rounded', '22-art-deco', '14-rhythm', '17-clean-sans'])
    for (const f of readdirSync(join(dir, d))) if (f.endsWith('-Bold.ttf')) list.push([f.replace('-Bold.ttf', ''), pathToFileURL(join(dir, d, f)).href]);
  const css = list.map(([n, u]) => `@font-face{font-family:"${n}";src:url("${u}")}`).join('');
  shot(`<style>${css}body{margin:0;background:#fff;width:1900px;display:grid;grid-template-columns:repeat(8,1fr);font:12px Arial}div{height:80px;overflow:hidden}b{display:block;font-weight:400;font-size:32px;white-space:nowrap;line-height:32px}</style>` +
    list.map(([n]) => `<div>${n}<b style="font-family:'${n}'">GGSOFT<br>GGsoft</b></div>`).join(''), 1900, Math.ceil(list.length / 8) * 80, join(root, 'obj/fonts.png'));
}
