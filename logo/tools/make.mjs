// Renders the current round: logo.svg, icon.svg, banner.png and board.png for each concept, four sheets and the overview.
import { mkdirSync, writeFileSync, existsSync } from 'node:fs';
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { root, shot, font, capHeight, svg, contrast, f } from './lib.mjs';

const ROUND = '02';
const dir = join(root, 'rounds', ROUND);
const { default: concepts } = await import(`./round${ROUND}/index.mjs`);

const mono = (ink, paper) => new Proxy({}, { get: (_, k) => k === 'mono' ? true : k === 'bg' || k === 'hole' ? paper : ink });
const pad = n => String(n).padStart(2, '0');
const xml = s => `<?xml version="1.0" encoding="UTF-8"?>\n${s}\n`;
const inBox = (o, w, h, more = '') => { const s = Math.min(w / o.w, h / o.h); return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${f(o.w)} ${f(o.h)}" width="${f(o.w * s)}" height="${f(o.h * s)}" ${more}>${o.b}</svg>`; };
const url = p => pathToFileURL(p).href;

function board(c, bannerFile) {
  const p = c.C, hc = capHeight(c.H), at = (x, y, w, h, s, b) => `<div style="position:absolute;left:${x}px;top:${y}px;width:${w}px;height:${h}px;${s}">${b}</div>`;
  const mid = 'display:flex;align-items:center;justify-content:center;', H = `font-family:'${c.H}';`, up = c.caps ? 'text-transform:uppercase;' : '';
  const panel = c.panel || { bg: p.text, text: p.bg, C: null };
  const ts = c.toolSize || 60, gg = c.gg(panel.C || mono(panel.text, panel.bg));
  const ggs = `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${f(gg.w)} ${f(gg.h)}" style="height:${f(ts * hc * (c.ggScale || 1))}px;width:${f(ts * hc * (c.ggScale || 1) * gg.w / gg.h)}px;margin-right:${c.ggGap ?? 6}px;overflow:visible${c.ggDrop ? `;margin-bottom:${c.ggDrop}px` : ''}">${gg.b}</svg>`;
  const sw = c.pal.map(([n, hex, job], i) => { const w = 501 / c.pal.length; return at(540 + i * w, 868, w, 172, `background:${hex};` + (hex === p.bg ? `box-shadow:inset 0 0 0 2px ${p.text};` : ''), '') + at(540 + i * w, 1050, w - 7, 80, 'font-size:14px;line-height:19px;white-space:pre', `${job}\n${hex}\n${n}`).replace('<div', '<div class="fit" data-g="sw"'); }).join('');
  // Text that is too wide for its place gets smaller. Everything in one group keeps one size.
  const fitJs = `<script>document.fonts.ready.then(()=>{const g={};document.querySelectorAll('.fit').forEach((e,i)=>{const k=e.dataset.g||i;(g[k]=g[k]||[]).push(e)});for(const k in g){const s=Math.min(1,...g[k].map(e=>e.clientWidth/e.scrollWidth));if(s<1)for(const e of g[k])e.style.fontSize=parseFloat(getComputedStyle(e).fontSize)*s*.985+'px'}})</script>`;
  return `<style>${[c.H, c.T].map(font).join('')}body{margin:0;background:${p.bg};color:${p.text};width:1600px;height:1200px;overflow:hidden;position:relative;font-family:'${c.T}'}svg{display:inline-block}</style>` +
    at(56, 40, 200, 130, (c.numFont ? `font-family:'${c.numFont}';` : H) + 'font-size:132px;line-height:130px;white-space:nowrap', c.n) +
    at(c.n > 9 ? 286 : 186, 52, 820, 50, H + up + 'font-size:42px;line-height:50px;white-space:nowrap', c.name + (c.from ? `<span style="font:400 22px '${c.T}';text-transform:none;margin-left:22px">${c.from}</span>` : '')) +
    at(c.n > 9 ? 288 : 188, 108, 820, 70, 'font-size:22px;line-height:30px', c.idea) +
    at(60, 208, 1000, 270, 'display:flex;align-items:center', inBox(c.logo(p), 1000, 262)) +
    at(1180, 56, 300, 300, '', svg(160, 160, c.icon(300), `width="300" height="300" style="outline:1.5px solid ${p.text}44"`)) +
    [[64, 1180], [32, 1272], [16, 1332]].map(([s, x]) => at(x, 380, s, s, '', svg(160, 160, c.icon(s), `width="${s}" height="${s}" style="outline:1px solid ${p.text}44"`))).join('') +
    at(60, 508, 981, 327, `background:url('${url(bannerFile)}') 0 0/981px 327px;`, '') +
    at(1064, 508, 476, 157, `background:${c.light};` + (c.light === p.bg ? `box-shadow:inset 0 0 0 1.5px ${p.text}55;` : '') + mid, inBox(c.logo(mono(c.inkOn, c.light)), 390, 100)) +
    at(1064, 678, 476, 157, `background:${c.dark};` + (c.dark === p.bg ? `box-shadow:inset 0 0 0 1.5px ${p.text}55;` : '') + mid, inBox(c.logo(mono(c.paperOn, c.dark)), 390, 100)) +
    at(60, 856, 460, 60, H + 'font-size:46px;line-height:56px;white-space:nowrap', c.H.split('-')[0].replace(/([a-z])([A-Z])/g, '$1 $2')).replace('<div', '<div class="fit"') +
    at(60, 914, 460, 84, H + `font-size:${c.abc || 23}px;line-height:27px;white-space:nowrap`, c.caps ? 'ABCDEFGHIJKLMNOPQRSTUVWXYZ<br>0123456789 &amp;?!' : 'ABCDEFGHIJKLMNOPQRSTUVWXYZ<br>abcdefghijklmnopqrstuvwxyz<br>0123456789').replace('<div', '<div class="fit"') +
    at(60, 1004, 460, 150, 'font-size:20px;line-height:27px', `${c.T.split('-')[0].replace(/([a-z])([A-Z])/g, '$1 $2')}: ABCDEFGHIJKLMNOPQRSTUVWXYZ abcdefghijklmnopqrstuvwxyz 0123456789<br>${c.say}`) + sw +
    at(1064, 868, 476, 126, `background:${panel.bg};color:${panel.text};` + mid + H + up + `font-size:${ts}px;`, `<span style="white-space:nowrap;line-height:1">${ggs}${c.tool}</span>`) +
    at(1064, 1006, 476, 126, `background:${c.gamePanel?.bg || p.main};color:${c.gamePanel?.text || p.bg};` + mid + 'flex-direction:column;', `<div class="fit" style="${H}width:410px;text-align:center;font-size:${c.gameSize || 50}px;line-height:1.1;white-space:nowrap">${c.game}</div><div style="font-size:19px;margin-top:8px">a game by GGSoft</div>`) + fitJs;
}

const boards = [];
for (const c of concepts) {
  const d = join(dir, pad(c.n)); mkdirSync(d, { recursive: true });
  const bad = (a, b, w) => { const k = contrast(a, b); if (k < 4.5) { console.log(`CONTRAST ${c.n} ${w} ${k.toFixed(2)}`); process.exitCode = 1; } };
  bad(c.C.text, c.C.bg, 'text'); bad(c.panel?.text || c.C.bg, c.panel?.bg || c.C.text, 'panel'); bad(c.gamePanel?.text || c.C.bg, c.gamePanel?.bg || c.C.main, 'game');
  const l = c.logo(c.C);
  writeFileSync(join(d, 'logo.svg'), xml(svg(l.w, l.h, l.b)));
  writeFileSync(join(d, 'icon.svg'), xml(svg(160, 160, c.icon(300))));
  const bf = join(d, 'banner.png');
  const k = shot(`<style>${[c.H, c.T].map(font).join('')}body{margin:0;overflow:hidden}svg{display:block}</style>` + svg(1500, 500, c.banner(), 'width="1500" height="500"'), 1500, 500, bf);
  boards.push([c, join(d, 'board.png'), shot(board(c, bf), 1600, 1200, join(d, 'board.png'), k)]);
}
for (let s = 0; s < 4; s++) {
  const four = boards.slice(s * 4, s * 4 + 4); if (!four.length) break;
  shot(`<style>body{margin:0;width:2400px;height:1800px;display:flex;flex-wrap:wrap;background:#000}img{width:1200px;height:900px;display:block}</style>` + four.map(b => `<img src="${url(b[1])}">`).join(''), 2400, 1800, join(dir, `sheet-${s + 1}.png`), four.map(b => b[2]).join());
}
const cell = c => { const o = c.logo(c.C); return `<div style="width:600px;height:400px;background:${c.C.bg};color:${c.C.text};position:relative;display:flex;align-items:center;justify-content:center"><b style="position:absolute;left:24px;top:14px;font:400 44px '${c.numFont || c.H}'">${c.n}</b>${inBox(o, 470, 210)}</div>`; };
shot(`<style>${[...new Set(concepts.map(c => c.numFont || c.H))].map(font).join('')}body{margin:0;width:2400px;height:1600px;display:flex;flex-wrap:wrap}</style>` + concepts.map(cell).join(''), 2400, 1600, join(dir, 'overview.png'));
// the same in gray at thumbnail size, only to check that they can be told apart
shot(`<style>${[...new Set(concepts.map(c => c.numFont || c.H))].map(font).join('')}body{margin:0;width:1200px;height:800px;overflow:hidden}div.a{zoom:.5;width:2400px;height:1600px;display:flex;flex-wrap:wrap;filter:grayscale(1)}</style><div class="a">` + concepts.map(cell).join('') + '</div>', 1200, 800, join(root, 'obj', 'gray.png'));
// all icons large, 32 and 16, blown up without smoothing
shot(`<style>body{margin:0;background:#888;width:1600px;height:500px;display:flex;flex-wrap:wrap}div{width:200px;height:250px;position:relative}svg{position:absolute}</style>` + concepts.map(c => `<div>${svg(160, 160, c.icon(150), 'width="150" height="150" style="left:20px;top:16px"')}${svg(160, 160, c.icon(32), 'width="32" height="32" style="left:20px;top:184px"')}${svg(160, 160, c.icon(16), 'width="16" height="16" style="left:70px;top:184px"')}</div>`).join(''), 1600, 500, join(root, 'obj', 'icons.png'));
