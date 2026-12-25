// The worst logo ever, on request (goochie), made worse after a review (usbTypeF). Every mistake in here is on purpose.
import { spawnSync } from 'node:child_process';
import { join } from 'node:path';
import { root, obj, shot, font, svg, f, R, C, P, K, T, at, clip, grad, radial, rng, range, line } from './lib.mjs';
import { word } from './glyph.mjs';

const J = 'stroke-linejoin="round" stroke-linecap="round"', ALL = ['#FF0000', '#FF7A00', '#FFF200', '#00FF2A', '#00E5FF', '#1A1AFF', '#C400FF', '#FF00A8'];
const burst = (x, y, r, n, c, m = '') => P(line(range(n * 2, i => { const a = i / n * Math.PI, k = i % 2 ? r * .78 : r; return [x + k * Math.cos(a), y + k * Math.sin(a)]; }), 1), c, m);
const F = { say: 'Elvensong-Bold', web: 'Heartstrings-Bold', bad: 'Bloodletter-Bold', plain: 'Letterhead-Regular', bold: 'Marrow-Bold' }, FRAMES = 12;
// signs in our own font: a letter in a ring, or TM
const sign = (x, y, s) => s === 'TM' ? T(x, y, 24, 'TM', F.bold, '#000') : C(x + 17, y - 8, 17, 'none', 'stroke="#000" stroke-width="3"') + T(x + 17, y, 23, s, F.bold, '#000', 'text-anchor="middle"');

function logo(n) { // n is the frame, everything loops after FRAMES
  const a = n / FRAMES * Math.PI * 2, on = n % 6 < 3, rain = (x, y) => grad(range(9, i => [i / 8, ALL[(i + Math.floor(n * 8 / FRAMES)) % 8]]), x, y);
  const r1 = rain(1, 0), r2 = rain(0, 1), chrome = grad([[0, '#fff'], [.45, '#7FB2E8'], [.5, '#1B2B4A'], [.55, '#C9A66B'], [1, '#fff']]), sun = grad([[0, '#FFE600'], [1, '#FF0090']]), globe = radial([[0, '#C9F4FF'], [.6, '#1E7BFF'], [1, '#001A66']]), swoosh = grad([[0, '#FF6A00', 0], [.5, '#FF6A00'], [1, '#FFE600']], 1, 0), gloss = grad([[0, '#fff', .95], [1, '#fff', .1]]), fl = radial([[0, '#fff'], [.15, '#fff', .9], [.4, '#FFE9A0', .45], [1, '#FFB000', 0]]), fire = grad([[0, '#FFF200'], [.5, '#FF7A00'], [1, '#E00000']], 0, 1);
  let b = [r1, r2, chrome, sun, globe, swoosh, gloss, fl, fire].map(g => g.d).join('');
  // transparent background, saved with the squares in it, and a white box that covers most of them
  b += R(0, 0, 1600, 1200, '#fff') + range(24 * 32, i => (i % 32 + (i >> 5)) % 2 ? R(i % 32 * 50, (i >> 5) * 50, 50, 50, '#CBCBCB') : '').join('') + `<g transform="rotate(-1.6 800 600)">${R(-40, 130, 1290, 900, '#FFFFFF')}${R(-40, 130, 1290, 900, r1.u, 0, 'opacity=".2"')}</g>`;
  // the sun with the stripes, behind something, off to one side
  b += clip('M280 0H920V200H280ZM280 216H920V252H280ZM280 272H920V304H280ZM280 328H920V352H280Z', C(560, 250, 262, sun.u));
  b += range(9, i => { const x = 60 + i * 97, h = 210 + (i * 73 % 130) + 45 * Math.sin(a * (1 + i % 2) + i * 2); return P(`M${x - 60} 930C${x - 70} ${f(930 - h * .5)} ${x - 10} ${f(930 - h * .6)} ${x + (i % 2 ? 26 : -20)} ${f(930 - h)}C${x + 34} ${f(930 - h * .55)} ${x + 74} ${f(930 - h * .4)} ${x + 60} 930Z`, fire.u, 'stroke="#000" stroke-width="5"'); }).join('');
  // the internet, turning
  b += C(1235, 345, 150, globe.u, 'stroke="#fff" stroke-width="8"') + [-1, 0, 1].map(i => K(`M${1235 - (i ? 128 : 150)} ${345 + i * 78}H${1235 + (i ? 128 : 150)}`, '#fff', 5)).join('') + range(3, i => `<ellipse cx="1235" cy="345" rx="${f(150 * Math.abs(Math.cos(a / 2 + i * Math.PI / 3)))}" ry="150" fill="none" stroke="#fff" stroke-width="5"/>`).join('') + `<g transform="rotate(-22 1290 300)">${P('M960 370C1030 500 1430 500 1530 290C1450 430 1080 440 960 370Z', swoosh.u, 'stroke="#B33C00" stroke-width="4"')}</g>`;
  // the pro gamer hexagon
  b += at(150, 215, 1, P('M0 -190L165 -95V95L0 190L-165 95V-95Z', '#000', 'stroke="#FF5A00" stroke-width="22"') + P('M0 -152L132 -76V76L0 152L-132 76V-76Z', 'none', 'stroke="#FF5A00" stroke-width="5"') + P('M-110 -50L-22 -6L-34 26L-96 6ZM110 -50L22 -6L34 26L96 6Z', on ? '#FF5A00' : '#FF0000') + P('M-70 62L-46 92L-24 66L0 98L24 66L46 92L70 62L46 122H-46Z', '#FF5A00') + P('M-34 -76L0 -30L34 -76L0 -58Z', '#FF5A00'), 8);
  // the name: a font per letter, no plan for the width, and the T did not make it
  const L = [['CastIron-Bold', 'G', 0, 3.5, 4.4], ['Bloodletter-Bold', 'G', 370, 2.9, 4.1], ['Marrow-Bold', 'S', 668, 2.5, 3.6], ['PokerChip-Bold', 'O', 915, 1.8, 2.9], ['Runecarver-Bold', 'F', 1190, 1.7, 2.4], ['Stitchface-Bold', 'T', 1385, 1.7, 2.0]];
  const fills = [r2.u, chrome.u, r1.u, r2.u, '#00FF2A', r1.u], ds = L.map(([m, l, x, sx, sy], i) => word(m, l, { warp: (p, c) => { const X = 30 + x + p * sx; return [X, 470 + c * sy + [0, 40, -30, 60, 110, 210][i] + 26 * Math.sin(X / 90) + 13 * Math.sin(a + i * 1.1)]; } }).d);
  ds.forEach((d, i) => { b += range(15, k => at((15 - k) * (i % 2 ? -3 : 3), (15 - k) * 3.2, 1, P(d, k < 5 ? '#3B0066' : k < 10 ? '#8A00B8' : '#FF00A8'))).join('') + K(d, '#000', 20, J) + K(d, '#CCFF00', 11, J) + P(d, fills[i]); });
  // slogan, the other slogan, and the company name, nearly
  b += R(20, 985, 1080, 92, '#0000FF') + T(46, 1050, 60, "Inovative Sofware Solution's 4 You're Game's", F.say, '#FF0000', 'textLength="1030" lengthAdjust="spacingAndGlyphs"') + [[46, 240], [258, 480]].map(([p, z]) => K('M' + range(Math.floor((z - p) / 10), i => `${p + i * 10} ${1066 + i % 2 * 7}`).join('L'), '#FF0000', 3)).join('');
  b += T(330, 1120, 40, 'YOUR SLOGAN HERE', F.bold, '#9A9A9A') + T(24, 1184, 25, 'Copyright 2009 GGSotf GmbH Ltd. LLC. All right reserved, all left too', F.plain, '#000');
  b += R(1190, 1040, 470, 120, '#7ED321', 60, 'stroke="#3E7A00" stroke-width="5"') + R(1206, 1048, 438, 52, gloss.u, 26) + T(1226, 1126, 74, '.com.net.biz', F.web, '#fff', 'stroke="#3E7A00" stroke-width="2" textLength="470" lengthAdjust="spacingAndGlyphs"');
  b += at(1475, 120, on ? 1 : 1.1, burst(0, 0, 165, 18, on ? '#FF0000' : '#FF00A8', 'stroke="#FFF200" stroke-width="12"') + T(0, 4, 66, '110%', F.bold, '#FFF200', 'text-anchor="middle"') + T(0, 54, 42, 'LOGO', F.bold, '#FFF200', 'text-anchor="middle"'), 17);
  b += ['TM', 'R', 'C', 'TM', 'TM'].map((s, i) => sign(1040 + i * 46, 560 + i * 9, s)).join('');
  // a smiley somebody found in 1999, 16 pixels wide, made bigger
  b += at(820, 60, 15, range(256, i => { const x = i % 16, y = i >> 4, d = Math.hypot(x - 7.5, y - 7.5); if (d > 7.9) return ''; const gl = y >= 5 && y <= 7 && x > 1 && x < 14 && !(y > 5 && (x === 7 || x === 8)), mo = y === 10 && (x === 4 || x === 11) || y === 11 && x > 4 && x < 11; return R(x, y, 1.03, 1.03, d > 6.9 || gl || mo ? '#000' : (x * 7 + y * 5) % 11 === 0 ? '#D9C400' : '#FFE600'); }).join(''));
  b += at(1130, 1120, 1, burst(0, 0, 76, 12, on ? '#FFF200' : '#FFFBD0') + C(0, -10, 36, on ? '#FFFBD0' : '#8A8A8A', 'stroke="#000" stroke-width="6"') + R(-16, 24, 32, 30, '#999', 5, 'stroke="#000" stroke-width="5"')) + at(690, 200, 1, range(8, i => at(0, 0, 1, R(-15, -98, 30, 40, '#8A8A8A'), i * 45 + n * 45 / FRAMES)).join('') + C(0, 0, 70, '#8A8A8A') + C(0, 0, 30, '#fff') + T(0, 14, 40, 'e', F.bold, '#1A1AFF', 'text-anchor="middle"'));
  // lens flare, twice to be safe
  b += [[430 + 120 * Math.sin(a), 540, 250], [1130, 250, 170]].map(([x, y, r]) => C(x, y, r, fl.u) + R(x - r * 1.7, y - 3, r * 3.4, 6, '#fff', 3, 'opacity=".8"') + C(x + r * .9, y + r * .7, r * .2, '#00FF2A', 'opacity=".35"') + C(x + r * 1.3, y + r * 1.0, r * .32, '#FF00A8', 'opacity=".3"')).join('');
  // left in by accident
  b += `<g transform="rotate(-24 800 600)" opacity=".26">${range(4, j => range(3, i => T(-240 + i * 860 + j % 2 * 300, 200 + j * 270, 84, 'UNPAID PREVIEW', F.bold, '#555')).join('')).join('')}</g>`;
  const cx = 670 + 16 * Math.sin(a), cy = 900 + 12 * Math.cos(a); b += K(`M400 450H${f(cx)}V${f(cy)}H400Z`, '#1A8CFF', 4, 'stroke-dasharray="12 8"') + [[400, 450], [(400 + cx) / 2, 450], [cx, 450], [400, (450 + cy) / 2], [cx, (450 + cy) / 2], [400, cy], [(400 + cx) / 2, cy], [cx, cy]].map(([x, y]) => R(x - 9, y - 9, 18, 18, '#fff', 0, 'stroke="#1A8CFF" stroke-width="4"')).join('') + at(cx + 6, cy + 4, 2.6, P('M0 0V30L7 24L12 35L17 33L12 22H21Z', '#fff', 'stroke="#000" stroke-width="2"'));
  return b;
}

const css = `<style>${Object.values(F).map(font).join('')}body{margin:0;overflow:hidden;background:#fff}svg{display:block}</style>`, own = (s, k) => s.replace(/id="i(\d+)"/g, `id="${k}$1"`).replace(/url\(#i(\d+)\)/g, `url(#${k}$1)`), dir = join(root, 'worst'), tmp = join(obj, 'worst');
let c = 0; const pic = (art, w, h, more = '') => own(svg(1600, 1200, art, `width="${w}" height="${h}" preserveAspectRatio="none" ${more}`), 'z' + (++c) + '_').replace(/\n/g, '');
// ids count up from frame to frame, so number them per frame or the pictures are drawn again every time
const still = logo(0), frames = range(FRAMES, i => { const s = i ? logo(i) : still; const m = new Map(); return s.replace(/(id="|url\(#)i(\d+)/g, (_, p, k) => { if (!m.has(k)) m.set(k, m.size); return p + 'i' + m.get(k); }); });
shot(css + pic(still, 1600, 1200), 1600, 1200, join(tmp, 'still.png'));
c = 100; frames.forEach((s, i) => { c = 100; shot(css + pic(s, 640, 480), 640, 480, join(tmp, `f${String(i).padStart(2, '0')}.png`)); });
const ff = a => { const r = spawnSync('ffmpeg', ['-y', '-loglevel', 'error', ...a], { stdio: 'inherit' }); if (r.error) console.log('No ffmpeg, the JPEG and the GIF were skipped.'); else if (r.status) process.exit(1); };
// saved as a small JPEG, opened, made bigger and saved as a JPEG again
ff(['-i', join(tmp, 'still.png'), '-vf', 'scale=800:-1', '-q:v', '14', join(tmp, 'small.jpg')]);
ff(['-i', join(tmp, 'small.jpg'), '-vf', 'scale=1600:-1:flags=bilinear', '-q:v', '12', join(dir, 'worst-logo.jpg')]);
ff(['-framerate', '8', '-i', join(tmp, 'f%02d.png'), '-vf', 'split[a][b];[a]palettegen=max_colors=48[p];[b][p]paletteuse=dither=bayer:bayer_scale=2', '-loop', '0', join(dir, 'worst-logo.gif')]);

// The guidelines keep a straight face.
c = 200; const q = rng(4), h = (x, y, t, s, w = 560) => `<div style="position:absolute;left:${x}px;top:${y}px;font:34px '${F.bold}';color:#111">${t}<div style="font:22px '${F.plain}';letter-spacing:.6px;margin-top:6px;color:#444;width:${w}px">${s}</div></div>`, put = (x, y, b) => `<div style="position:absolute;left:${x}px;top:${y}px">${b}</div>`, P1 = (w, z, m) => pic(frames[0], w, z, m);
const sw = range(40, () => `<div style="float:left;width:56px;height:56px;background:hsl(${Math.floor(q() * 360)} 100% ${40 + Math.floor(q() * 25)}%)"></div>`).join('');
shot(css + `<div style="position:absolute;left:70px;top:48px;font:62px '${F.bold}'">GGSotf Brand Guidelines</div><div style="position:absolute;left:72px;top:126px;font:26px '${F.plain}';letter-spacing:1px;color:#444">final_FINAL_v8 (3) use this one instead . pdf</div>` +
  put(70, 200, P1(1000, 750)) + h(70, 975, 'Clear space', 'None. If you see an empty spot, please report it.', 480) + h(610, 975, 'Motion', 'Always. Please do not pause the logo.', 460) +
  h(1160, 200, 'Small sizes', 'Stays perfectly readable at 64, 32 and 16 pixels.') + put(1160, 305, P1(64, 64)) + put(1250, 337, P1(32, 32)) + put(1308, 353, P1(16, 16)) +
  h(1160, 430, 'One color', 'For stamps, engraving and fax.') + put(1160, 535, P1(300, 225, 'style="filter:brightness(0)"')) + h(1160, 800, 'Primary colors', 'Use all 40 at once, in any order.') + put(1160, 900, `<div style="width:560px">${sw}</div>`) +
  h(70, 1100, 'Correct use', 'Stretch to fit.') + put(70, 1200, P1(1000, 90)) + h(1160, 1215, 'Typography', 'Six letters, six fonts. A seventh is in development.'), 1800, 1350, join(dir, 'worst-guidelines.png'));
