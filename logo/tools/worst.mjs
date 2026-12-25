// The worst logo ever, on request (goochie). Every mistake in here is on purpose.
import { join } from 'node:path';
import { root, shot, font, svg, f, R, C, E, P, K, T, at, clip, grad, radial, rng, range, line } from './lib.mjs';
import { word } from './glyph.mjs';

const J = 'stroke-linejoin="round" stroke-linecap="round"', ALL = ['#FF0000', '#FF7A00', '#FFF200', '#00FF2A', '#00E5FF', '#1A1AFF', '#C400FF', '#FF00A8'];
const rain = (x = 1, y = 0) => grad(ALL.map((c, i) => [i / 7, c]), x, y);
const burst = (x, y, r, n, c, m = '') => P(line(range(n * 2, i => { const a = i / n * Math.PI, k = i % 2 ? r * .78 : r; return [x + k * Math.cos(a), y + k * Math.sin(a)]; }), 1), c, m);
const F = { say: 'Elvensong-Bold', web: 'Heartstrings-Bold', bad: 'Bloodletter-Bold', plain: 'Letterhead-Regular', bold: 'Marrow-Bold' };

function logo() {
  const r1 = rain(), r2 = rain(0, 1), chrome = grad([[0, '#fff'], [.45, '#7FB2E8'], [.5, '#1B2B4A'], [.55, '#C9A66B'], [1, '#fff']]), sun = grad([[0, '#FFE600'], [1, '#FF0090']]), globe = radial([[0, '#C9F4FF'], [.6, '#1E7BFF'], [1, '#001A66']]), swoosh = grad([[0, '#FF6A00', 0], [.5, '#FF6A00'], [1, '#FFE600']], 1, 0), gloss = grad([[0, '#fff', .95], [1, '#fff', .1]]), fl = radial([[0, '#fff'], [.15, '#fff', .9], [.4, '#FFE9A0', .45], [1, '#FFB000', 0]]), fire = grad([[0, '#FFF200'], [.5, '#FF7A00'], [1, '#E00000']], 0, 1);
  let b = r1.d + r2.d + chrome.d + sun.d + globe.d + swoosh.d + gloss.d + fl.d + fire.d;
  // transparent background, saved with the squares in it, and a white box that almost covers them
  b += R(0, 0, 1600, 1200, '#fff') + range(24 * 32, i => (i % 32 + (i >> 5)) % 2 ? R(i % 32 * 50, (i >> 5) * 50, 50, 50, '#CBCBCB') : '').join('') + `<g transform="rotate(-1.6 800 600)">${R(70, 60, 1430, 1050, '#FFFFFF')}${R(70, 60, 1430, 1050, r1.u, 0, 'opacity=".2"')}</g>`;
  // the sun with the stripes
  b += clip('M480 80H1120V300H480ZM480 316H1120V352H480ZM480 372H1120V404H480ZM480 428H1120V452H480Z', C(800, 350, 262, sun.u));
  // flames
  b += range(13, i => { const x = 110 + i * 112, h = 210 + (i * 73 % 130); return P(`M${x - 70} 900C${x - 80} ${900 - h * .5} ${x - 10} ${900 - h * .6} ${x + (i % 2 ? 26 : -20)} ${900 - h}C${x + 34} ${900 - h * .55} ${x + 84} ${900 - h * .4} ${x + 70} 900Z`, fire.u, 'stroke="#000" stroke-width="5"'); }).join('');
  // the internet
  b += C(1290, 300, 170, globe.u, 'stroke="#fff" stroke-width="8"') + [-1, 0, 1].map(i => K(`M${1290 - (i ? 145 : 170)} ${300 + i * 88}H${1290 + (i ? 145 : 170)}`, '#fff', 5)).join('') + [60, 125].map(x => `<ellipse cx="1290" cy="300" rx="${x}" ry="170" fill="none" stroke="#fff" stroke-width="5"/>`).join('') + `<g transform="rotate(-22 1290 300)">${P('M1010 330C1080 460 1480 460 1580 250C1500 390 1130 400 1010 330Z', swoosh.u, 'stroke="#B33C00" stroke-width="4"')}</g>`;
  // the pro gamer hexagon
  b += at(275, 300, 1, P('M0 -190L165 -95V95L0 190L-165 95V-95Z', '#000', 'stroke="#FF5A00" stroke-width="22"') + P('M0 -152L132 -76V76L0 152L-132 76V-76Z', 'none', 'stroke="#FF5A00" stroke-width="5"') + P('M-110 -50L-22 -6L-34 26L-96 6ZM110 -50L22 -6L34 26L96 6Z', '#FF5A00') + P('M-70 62L-46 92L-24 66L0 98L24 66L46 92L70 62L46 122H-46Z', '#FF5A00') + P('M-34 -76L0 -30L34 -76L0 -58Z', '#FF5A00'), 8);
  // the name: a different font for every letter, and no plan for the width
  const L = [['CastIron-Bold', 'G', 0, 3.5, 4.4], ['Bloodletter-Bold', 'G', 385, 2.9, 4.1], ['Marrow-Bold', 'S', 690, 2.6, 3.7], ['PokerChip-Bold', 'O', 940, 1.9, 3.1], ['Runecarver-Bold', 'F', 1155, 1.5, 2.6], ['Stitchface-Bold', 'T', 1290, 1.0, 2.2]];
  const fills = [r2.u, chrome.u, r1.u, r2.u, '#00FF2A', r1.u], ds = L.map(([n, l, x, sx, sy], i) => word(n, l, { warp: (a, c) => { const X = 95 + x + a * sx; return [X, 460 + c * sy + [0, 40, -30, 60, 10, 90][i] + 26 * Math.sin(X / 90)]; } }).d);
  ds.forEach((d, i) => { b += range(15, k => at((15 - k) * (i % 2 ? -3 : 3), (15 - k) * 3.2, 1, P(d, k < 5 ? '#3B0066' : k < 10 ? '#8A00B8' : '#FF00A8'))).join('') + K(d, '#000', 20, J) + K(d, '#CCFF00', 11, J) + P(d, fills[i]); });
  b += clip(ds.join(''), range(60, i => R(0, 440 + i * 9, 1600, 3, '#000', 0, 'opacity=".25"')).join(''));
  // slogan, .com, burst, and every sign there is
  b += R(150, 955, 1080, 92, '#0000FF') + T(176, 1020, 60, "Inovative Sofware Solution's 4 You're Game's", F.say, '#FF0000', 'textLength="1030" lengthAdjust="spacingAndGlyphs"') + [[176, 370], [388, 610]].map(([a, z]) => K('M' + range(Math.floor((z - a) / 10), i => `${a + i * 10} ${1036 + i % 2 * 7}`).join('L'), '#FF0000', 3)).join('');
  b += R(1160, 1010, 380, 120, '#7ED321', 60, 'stroke="#3E7A00" stroke-width="5"') + R(1176, 1018, 348, 52, gloss.u, 26) + T(1196, 1096, 74, '.com.net', F.web, '#fff', 'stroke="#3E7A00" stroke-width="2" textLength="310" lengthAdjust="spacingAndGlyphs"');
  b += at(1430, 640, 1, burst(0, 0, 148, 18, '#FF0000', 'stroke="#FFF200" stroke-width="12"') + T(0, 4, 62, '110%', F.bold, '#FFF200', 'text-anchor="middle"') + T(0, 52, 38, 'LOGO', F.bold, '#FFF200', 'text-anchor="middle"'), 17);
  b += range(5, i => T(1050 + i * 42, 500 + i * 11, 44, ['™', '®', '©', '™', '™'][i], 'Arial', '#000')).join('');
  // a bulb, for ideas, and a gear, for technology
  b += at(110, 1010, 1, burst(0, 0, 92, 12, '#FFF200') + C(0, -10, 44, '#FFFBD0', 'stroke="#000" stroke-width="6"') + R(-19, 32, 38, 34, '#999', 5, 'stroke="#000" stroke-width="5"')) + at(760, 190, 1, range(8, i => at(0, 0, 1, R(-15, -98, 30, 40, '#8A8A8A'), i * 45)).join('') + C(0, 0, 70, '#8A8A8A') + C(0, 0, 30, '#fff') + T(0, 14, 40, 'e', F.bold, '#1A1AFF', 'text-anchor="middle"'));
  // lens flare, twice to be safe
  b += [[560, 520, 250], [1180, 200, 170]].map(([x, y, r]) => C(x, y, r, fl.u) + R(x - r * 1.7, y - 3, r * 3.4, 6, '#fff', 3, 'opacity=".8"') + C(x + r * .9, y + r * .7, r * .2, '#00FF2A', 'opacity=".35"') + C(x + r * 1.3, y + r * 1.0, r * .32, '#FF00A8', 'opacity=".3"')).join('');
  // left in by accident
  b += `<g transform="rotate(-24 800 600)" opacity=".3">${range(4, j => range(3, i => T(-40 + i * 640 + j % 2 * 200, 200 + j * 270, 84, 'UNPAID PREVIEW', F.bold, '#555')).join('')).join('')}</g>`;
  b += K('M400 440H680V900H400Z', '#1A8CFF', 4, 'stroke-dasharray="12 8"') + [[400, 440], [540, 440], [680, 440], [400, 670], [680, 670], [400, 900], [540, 900], [680, 900]].map(([x, y]) => R(x - 9, y - 9, 18, 18, '#fff', 0, 'stroke="#1A8CFF" stroke-width="4"')).join('') + at(690, 905, 2.6, P('M0 0V30L7 24L12 35L17 33L12 22H21Z', '#fff', 'stroke="#000" stroke-width="2"'));
  return b;
}

const css = `<style>${[...Object.values(F)].map(font).join('')}body{margin:0;overflow:hidden;background:#fff}svg{display:block}</style>`, own = (s, k) => s.replace(/id="i(\d+)"/g, `id="${k}$1"`).replace(/url\(#i(\d+)\)/g, `url(#${k}$1)`), art = logo(), dir = join(root, 'worst');
let n = 0; const pic = (w, h, more = '') => own(svg(1600, 1200, art, `width="${w}" height="${h}" preserveAspectRatio="none" ${more}`), 'z' + (++n) + '_');
shot(css + pic(1600, 1200), 1600, 1200, join(dir, 'worst-logo.png'));

// The guidelines keep a straight face.
const q = rng(4), h = (x, y, t, s) => `<div style="position:absolute;left:${x}px;top:${y}px;font:34px '${F.bold}';color:#111">${t}<div style="font:22px '${F.plain}';margin-top:6px;color:#444;width:560px">${s}</div></div>`, put = (x, y, b) => `<div style="position:absolute;left:${x}px;top:${y}px">${b}</div>`;
const sw = range(40, i => `<div style="float:left;width:56px;height:56px;background:hsl(${Math.floor(q() * 360)} 100% ${40 + Math.floor(q() * 25)}%)"></div>`).join('');
shot(css + `<div style="position:absolute;left:70px;top:48px;font:62px '${F.bold}'">GGSoft Brand Guidelines</div><div style="position:absolute;left:72px;top:126px;font:26px '${F.plain}';color:#444">final_FINAL_v7 (2) use this one.pdf</div>` +
  put(70, 200, pic(1000, 750)) + h(70, 975, 'Clear space', 'None. If you see an empty spot, please report it.') +
  h(1160, 200, 'Small sizes', 'Stays perfectly readable at 64, 32 and 16 pixels.') + put(1160, 305, pic(64, 64)) + put(1250, 337, pic(32, 32)) + put(1308, 353, pic(16, 16)) +
  h(1160, 430, 'One color', 'For stamps, engraving and fax.') + put(1160, 535, pic(300, 225, 'style="filter:brightness(0)"')) + h(1160, 800, 'Primary colors', 'Use all 40 at once, in any order.') + put(1160, 900, `<div style="width:560px">${sw}</div>`) +
  h(70, 1100, 'Correct use', 'Stretch to fit.') + put(70, 1200, pic(1000, 90)) + h(1160, 1215, 'Typography', 'Six letters, six fonts. A seventh is in development.'), 1800, 1350, join(dir, 'worst-guidelines.png'));
