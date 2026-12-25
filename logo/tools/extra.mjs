// Renders the newest extra batch (change both 02s below for the next one; posted batches stay as they are): icon and wordmark of each mark as SVG, three sheets, and all icons and all words on one page.
import { mkdirSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { root, shot, font, svg, f } from './lib.mjs';
import marks from './extra02/marks.mjs';

const dir = join(root, 'rounds', 'extra-02'), xml = s => `<?xml version="1.0" encoding="UTF-8"?>\n${s}\n`, HF = 'Letterhead-Bold', TF = 'Letterhead-Regular';
// every copy on a page needs its own ids, or they all use the first one's filters
let n = 0; const own = s => { const k = 'u' + (++n) + '_'; return s.replace(/id="i(\d+)"/g, `id="${k}$1"`).replace(/url\(#i(\d+)\)/g, `url(#${k}$1)`); };
const M = marks.map(m => ({ ...m, ic: m.icon(), tx: m.text() }));
const icon = (m, z) => own(svg(400, 400, m.ic, `width="${z}" height="${z}"`)), text = (m, w, h) => { const s = Math.min(w / m.tx.w, h / m.tx.h); return own(svg(m.tx.w, m.tx.h, m.tx.b, `width="${f(m.tx.w * s)}" height="${f(m.tx.h * s)}"`)); };
const css = `<style>${font(HF)}${font(TF)}body{margin:0;overflow:hidden}svg{display:block;overflow:visible}.c{position:relative;display:flex;align-items:center;justify-content:center;float:left}.c b{position:absolute;left:28px;top:18px;font:400 50px '${HF}'}.c i{position:absolute;font:400 27px '${TF}'}</style>`;
const cell = (m, w, h, b, id = 1) => `<div class="c" style="width:${w}px;height:${h}px;background:${m.bg};color:${m.ink}">${id ? `<b>${m.id}</b>` : ''}${b}</div>`;

for (const m of M) { const d = join(dir, m.id); mkdirSync(d, { recursive: true }); writeFileSync(join(d, 'icon.svg'), xml(svg(400, 400, m.ic).replace('0 0 400 400', '-14 -14 428 428'))); writeFileSync(join(d, 'text.svg'), xml(svg(m.tx.w, m.tx.h, m.tx.b))); }
for (let s = 0; s < 3; s++) shot(css + M.slice(s * 4, s * 4 + 4).map(m => cell(m, 640, 600, icon(m, 460)) + cell(m, 1760, 600, text(m, 1460, 330) + `<i style="left:150px;bottom:34px">${m.name}. ${m.say}</i>`, 0)).join(''), 2400, 2400, join(dir, `sheet-${s + 1}.png`));
shot(css + M.map(m => cell(m, 600, 600, `<div style="margin-top:-40px">${icon(m, 400)}</div><div style="position:absolute;right:26px;bottom:22px;display:flex;gap:16px;align-items:flex-end">${icon(m, 64)}${icon(m, 32)}</div>`)).join(''), 2400, 1800, join(dir, 'icons.png'));
shot(css + M.map(m => cell(m, 800, 450, text(m, 620, 210))).join(''), 2400, 1800, join(dir, 'text.png'));
