// Contact sheet for tuning the symbol and checking every letter.
import { nut, word } from './shapes.mjs';

const svg = (d, w, h, x = -1) => `<svg viewBox="${x} -1 ${w + 2} 102" height="${h}"><path d="${d}" fill="currentColor"/></svg>`;
const opts = [
  ['1', {}], ['2 heavier bolt', { hole: 34, R: 25, r: 9, k: 6, bt: 3, bh: 10, xb: -1 }], ['3 bigger slot', { hole: 35, R: 24, r: 10, k: 7.5, bt: 2.5, bh: 11 }],
  ['4 open', { hole: 36, R: 25, r: 12, k: 8, bt: 2, bh: 12 }], ['5 thick nut', { hole: 31, R: 21, r: 8.5, k: 7, bt: 2.5, bh: 12 }],
];
const words = [['G', 'G', 's', 'o', 'ft'], [...'GGpaint'], [...'GGtracker'], [...'GGsculpt'], [...'GGtexture'], [...'GGshaders'], [...'GGcanvas'], [...'GGmusic'], [...'GGdice'], [...'GGdesk']];
export default `<body style="margin:0;background:#e9ebe4;color:#17191b;font:15px Arial;padding:30px;box-sizing:border-box">
<div style="display:grid;grid-template-columns:repeat(5,1fr);gap:20px">${opts.map(([n, o]) => { const d = nut({ cx: 44, cy: 50, ...o });
  return `<div>${svg(d, 88, 230)}<div style="margin:10px 0;display:flex;gap:14px;align-items:end">${[64, 48, 32, 24, 16].map(h => svg(d, 88, h)).join('')}</div>${n}</div>`; }).join('')}</div>
<div style="margin-top:30px;display:grid;grid-template-columns:1fr 1fr;gap:26px">${words.map(l => { const w = word(l); return svg(w.d, w.w, 78); }).join('')}</div></body>`;
