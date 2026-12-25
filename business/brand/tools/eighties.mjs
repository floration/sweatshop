// GGsoft as sixteen made-up 80s game publishers. Letters come from our own fonts or are drawn here.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';

const FONTS = { Voidrunner: '05-sci-fi', Starlane: '05-sci-fi', TurboGrid: '07-racing', ApexLine: '07-racing', Megacorp: '06-cyberpunk', Marshmallow: '21-rounded', SodaFountain: '20-script', HighNoon: '16-western', RailroadSpike: '16-western',
  JazzCellar: '22-art-deco', Rampage: '01-action', SundayPaper: '18-serif', CornerOffice: '17-clean-sans', Netrunner: '06-cyberpunk', SkyWriter: '20-script', GrooveMachine: '14-rhythm' };
const CW = 470, CH = 330;
let uid = 0;
const id = () => 'e' + uid++;
const n2 = v => +v.toFixed(2);
// text with capitals h high, squeezed or stretched to exactly w wide
const tx = (f, s, x, y, w, h, a = '') => `<text x="${x}" y="${y}" font-family="${f}" font-size="${n2(h / .74)}" textLength="${w}" lengthAdjust="spacingAndGlyphs" ${a}>${s}</text>`;
const small = (s, y, c, size = 14, sp = 5, a = '') => `<text x="${CW / 2 + sp / 2}" y="${y}" font-family="CornerOffice" font-size="${size}" letter-spacing="${sp}" text-anchor="middle" fill="${c}" ${a}>${s}</text>`;
const grad = (y1, y2, stops, x1 = 0, x2 = 0) => { const n = id(); return [`<linearGradient id="${n}" gradientUnits="userSpaceOnUse" x1="${x1}" x2="${x2}" y1="${y1}" y2="${y2}">${stops.map(([o, c]) => `<stop offset="${o}" stop-color="${c}"/>`).join('')}</linearGradient>`, `url(#${n})`]; };
const rect = (x, y, w, h, c, r = 0, a = '') => `<rect x="${n2(x)}" y="${n2(y)}" width="${n2(w)}" height="${n2(h)}" fill="${c}" rx="${r}" ${a}/>`;
const glint = (x, y, r) => { const k = r * .07, p = []; for (let i = 0; i < 8; i++) { const a = i * Math.PI / 4, q = i % 2 ? k * 1.4 : r; p.push(n2(x + q * Math.cos(a)) + ' ' + n2(y + q * Math.sin(a))); } return `<circle cx="${x}" cy="${y}" r="${r * .32}" fill="#fff" opacity=".25"/><path d="M${p.join('L')}Z" fill="#fff"/>`; };
const glow = (r, b) => { const n = id(); return `<filter id="${n}" x="-30%" y="-60%" width="160%" height="220%"><feGaussianBlur stdDeviation="${r}"/></filter><g filter="url(#${n})">${b}</g>`; };
const outline = (c, w) => `fill="${c}" stroke="${c}" stroke-width="${w}" stroke-linejoin="round"`;
const rnd = k => { const v = Math.sin(k * 127.1 + 11.7) * 43758.5453; return v - Math.floor(v); };
const CHROME =[[0, '#1b3f9c'], [.28, '#7fc4ff'], [.47, '#ffffff'], [.5, '#2a1408'], [.62, '#a3561b'], [.82, '#ffd98a'], [1, '#fffbe8']];

const L = {
  chrome() {
    const [d, c] = grad(108, 190, CHROME), [d2, c2] = grad(212, 224, CHROME), t = a => tx('Voidrunner', 'GGSOFT', 38, 190, 396, 82, a);
    return d + d2 + t(outline('#e9f3ff', 17)) + t(outline('#14255e', 11)) + t(`fill="${c}"`) + `<path d="M22 212H452L446 224H16Z" fill="${c2}"/><path d="M14 230H444L441 235H11Z" fill="${c2}"/>` + glint(112, 112, 34) + glint(398, 186, 20) + small('ENTERTAINMENT SYSTEMS', 262, '#9cc8ff', 13, 7);
  },
  tunnel() { // letters pulled out of a vanishing point
    const t = a => tx('Megacorp', 'GGSOFT', 45, 158, 380, 70, a), vx = 235, vy = 330; let o = '';
    const [r, rc] = grad(0, 0, [[0, '#ff2d2d'], [.2, '#ffa51f'], [.4, '#ffee3a'], [.6, '#2fd64a'], [.8, '#2a6cff'], [1, '#b23cff']], 0, 470);
    for (let k = 170; k > 0; k--) { const s = 1 - k * .0033, l = 1 - k / 172; o += `<g transform="translate(${n2(vx * (1 - s))} ${n2(vy * (1 - s))}) scale(${s.toFixed(4)})">${t(`fill="rgb(${Math.round(5 + 23 * l)},${Math.round(8 + 192 * l * l)},${Math.round(7 + 73 * l)})"`)}</g>`; }
    const n = id(); o = `<clipPath id="${n}">${rect(21, 59, 428, 196, '#000', 11)}</clipPath><g clip-path="url(#${n})">${o}</g>`;
    return r + rect(14, 52, 442, 210, rc, 16) + rect(21, 59, 428, 196, '#050807', 11) + o + t('fill="#06140c" stroke="#c9ffd9" stroke-width="3" stroke-linejoin="round"') + glint(66, 90, 22);
  },
  gold() {
    const [d, c] = grad(96, 226, [[0, '#fff3b0'], [.18, '#e0a021'], [.5, '#fbe07a'], [.52, '#a8650c'], [.8, '#e9b133'], [1, '#6f3d05']]), [e, k] = grad(116, 206, [[0, '#7a4206'], [1, '#d9992a']]), [f, m] = grad(124, 198, [[0, '#fffbe0'], [.48, '#ffd95a'], [.52, '#b3700f'], [1, '#ffe89a']]);
    const t = a => tx('HighNoon', 'GG SOFT', 56, 194, 358, 66, a);
    let b = d + e + f + rect(18, 92, 434, 138, '#3b1f02', 22) + rect(20, 92, 430, 134, c, 20) + rect(34, 106, 402, 106, k, 10);
    for (const x of [27, 443]) for (const y of [120, 160, 200]) b += `<circle cx="${x}" cy="${y}" r="4" fill="#5c3203"/><circle cx="${x - 1}" cy="${y - 1}" r="2.6" fill="#ffe9a0"/>`;
    return b + `<g transform="translate(3 4)">${t(outline('#3b1f02', 5))}</g>` + t(outline('#5c3203', 5)) + t(`fill="${m}"`) + glint(74, 98, 26) + small('24 KARAT SOFTWARE', 258, '#f0c040', 14, 6);
  },
  tube() { // a TV screen of colored lines
    const cols = ['#3f58c9', '#5a4fc0', '#8644ad', '#b03c91', '#d23c6c', '#ea4a45', '#f56d2d', '#fb9322', '#fdb927', '#fbd840'], n = id(); let s = '';
    cols.forEach((c, i) => s += rect(100, 28 + i * 21, 270, 19 - i * 1.35, c));
    return `<clipPath id="${n}"><path d="M122 40Q235 18 348 40Q366 44 368 62Q380 135 368 208Q366 226 348 230Q235 252 122 230Q104 226 102 208Q90 135 102 62Q104 44 122 40Z"/></clipPath><g clip-path="url(#${n})">${s}</g>` +
      tx('JazzCellar', 'GG', 142, 214, 186, 104, outline('#000', 16)) + tx('JazzCellar', 'GG', 142, 214, 186, 104, 'fill="#fff"') + tx('JazzCellar', 'SOFTWARE', 112, 284, 246, 22, 'fill="#fff"');
  },
  candy() {
    const C = [['#ff8a7a', '#e0141c'], ['#ffd35a', '#f07800'], ['#fff48a', '#e8b800'], ['#a8f07a', '#149a2c'], ['#8ad0ff', '#1450d8'], ['#e0a0ff', '#8a1cc0']], X = [30, 104, 178, 246, 316, 366], W = [80, 80, 70, 76, 54, 62], A = ['G', 'G', 's', 'o', 'f', 't'];
    let a = '', b = '', c = '', d = '';
    A.forEach((q, i) => { const [g, u] = grad(100, 200, [[0, C[i][0]], [.45, C[i][1]], [1, C[i][1]]]), y = 196 + [0, -5, 3, -2, 2, -4][i], t = s => tx('Marshmallow', q, X[i], y, W[i], 92, s); d += g;
      a += `<g transform="translate(6 8)">${t(outline('#39424e', 14))}</g>`; b += t(outline('#fff', 14)); c += t(`fill="${u}" stroke="#1a1a1a" stroke-width="2"`); });
    return d + a + b + c + tx('CornerOffice', 'VERY SENSIBLE GAMES', 64, 252, 342, 17, 'fill="#c8d0da"');
  },
  neon() {
    const t = a => `<g transform="rotate(-7 235 160)">${tx('SodaFountain', 'GGsoft', 62, 184, 340, 88, a)}</g>`, u = c => `<path d="M64 232C150 208 270 196 418 190C330 208 250 220 196 240" fill="none" stroke="${c}" stroke-linecap="round" stroke-linejoin="round" `;
    return glow(14, t(outline('#ff1f8f', 10))) + glow(5, t(outline('#ff4fb0', 5))) + t('fill="#1a0010" stroke="#ff7cc8" stroke-width="5" stroke-linejoin="round"') + t('fill="none" stroke="#fff" stroke-width="1.8" stroke-linejoin="round"') +
      glow(9, u('#19c8ff') + 'stroke-width="9"/>') + u('#5fe0ff') + 'stroke-width="5"/>' + u('#fff') + 'stroke-width="1.8"/>' + small('OPEN ALL NIGHT', 284, '#5fe0ff', 13, 7);
  },
  speed() {
    const n = id(); let m = ''; for (let i = 0; i < 9; i++) m += `<path d="M-10 ${n2(104 + i * 10.6)}H${n2(330 - i * 12)}L${n2(326 - i * 12)} ${n2(107.6 + i * 10.6)}H-10Z" fill="#000"/>`;
    let s = ''; for (let i = 0; i < 9; i++) s += rect(14 + (i * 37) % 46, 108 + i * 10.6, 60, 6.4, '#e3202b');
    return `<mask id="${n}"><rect width="470" height="330" fill="#fff"/>${m}</mask><g mask="url(#${n})">${tx('TurboGrid', 'GGSOFT', 66, 194, 380, 90, 'fill="#e3202b"')}</g>` + s.replace(/<rect/g, '<rect opacity=".55"') + small('SIMULATED EXCITEMENT', 232, '#e3202b', 15, 5);
  },
  dusk() { // a joystick on a hill
    const n = id(), P = ['#ff5fa8', '#ff79b4', '#ff97c4', '#f0a9dc', '#cdb0ee', '#a3b9f6', '#7cc6f6', '#58d2ee', '#3ccfdc']; let s = ''; P.forEach((c, i) => s += rect(100, 26 + i * 21.5, 270, 20.5 - i * 1.2, c));
    return `<clipPath id="${n}"><path d="M105 212A130 186 0 0 1 365 212Z"/></clipPath><g clip-path="url(#${n})">${s}<circle cx="296" cy="92" r="20" fill="#fff" opacity=".9"/><path d="M90 214C140 190 170 176 200 174H270C300 176 330 190 380 214Z" fill="#000"/></g>` +
      `<path d="M186 178L200 152H270L284 178Z" fill="#000"/><path d="M227 156L230 96H240L243 156Z" fill="#000"/><circle cx="235" cy="84" r="19" fill="#000"/><circle cx="229" cy="78" r="5" fill="#ff9ccb"/>${rect(252, 143, 14, 10, '#000', 3)}` +
      `<path d="M235 178C250 190 214 196 236 206C246 210 240 212 238 216H224C222 206 206 200 222 192C232 187 228 182 226 178Z" fill="#ff5fa8"/>` + tx('CornerOffice', 'GGSOFT', 108, 262, 254, 28, 'fill="#ff6fb2"') + small('OF DISTINCTION', 288, '#58d2ee', 13, 8);
  },
  goose() {
    const c = '#a99cf0'; return `<rect x="26" y="66" width="174" height="174" fill="none" stroke="${c}" stroke-width="3"/><g transform="translate(20 62) scale(1.5)"><path d="M38 20C40 9 55 7 61 16C66 24 62 34 59 43C56 53 58 59 67 60C82 60 98 58 113 46C111 70 98 93 73 95C50 96 36 82 40 62C42 51 48 42 47 33L22 33C25 28 32 25 38 20Z" fill="${c}"/><circle cx="50" cy="20" r="2.6" fill="#000"/>` +
      `<path d="M62 70H98M65 77H93M70 84H86" stroke="#000" stroke-width="3" fill="none"/><path d="M64 94L62 107H52M78 94L77 107H67" stroke="${c}" stroke-width="3.4" fill="none"/><ellipse cx="99" cy="101" rx="7" ry="8" fill="#f2c230"/></g>` +
      tx('Netrunner', 'GGSOFT', 216, 200, 228, 96, `fill="${c}"`) + tx('CornerOffice', 'GOLDEN GOOSE LTD', 218, 238, 224, 15, `fill="${c}"`);
  },
  grid() {
    let g = ''; for (let i = -14; i <= 14; i++) g += `M${235 + i * 13} 186L${235 + i * 74} 330`; for (let i = 0; i < 9; i++) { const y = n2(186 + 144 * (i / 8) ** 2.1); g += `M0 ${y}H470`; }
    const n = id(), t = a => tx('ApexLine', 'GGSOFT', 40, 168, 388, 78, a), ln = (c, w) => `<path d="${g}" stroke="${c}" stroke-width="${w}" fill="none"/>`;
    const [d, c] = grad(186, 90, [[0, '#ff2fd0'], [1, '#22e6ff']]); let st = ''; for (let i = 0; i < 46; i++) st += rect(rnd(i) * 466, rnd(i + 200) * 170, 1.6, 1.6, '#cfe8ff');
    return d + `<clipPath id="${n}"><rect width="470" height="318" y="8"/></clipPath><g clip-path="url(#${n})">${st}${glow(3, ln('#7a2cff', 3))}${ln('#b06cff', 1.3)}</g>` + glow(7, t(`fill="none" stroke="${c}" stroke-width="8"`)) + t(`fill="#07021a" stroke="${c}" stroke-width="3.4" stroke-linejoin="round"`) + `<path d="M0 186H470" stroke="#fff" stroke-width="2"/>`;
  },
  fire() {
    const a = id(), b = id(), t = (h, s) => tx('Rampage', 'GGSOFT', 44, 214, 382, h, s), [d, c] = grad(130, 214, [[0, '#fff7a0'], [.45, '#ffb01c'], [1, '#d81e05']]);
    const f = (n, sc, bl, sd) => `<filter id="${n}" x="-20%" y="-80%" width="140%" height="220%"><feTurbulence type="fractalNoise" baseFrequency=".035 .014" numOctaves="3" seed="${sd}"/><feDisplacementMap in="SourceGraphic" scale="${sc}" xChannelSelector="R" yChannelSelector="G" result="q"/><feGaussianBlur in="q" stdDeviation="${bl}"/></filter>`;
    return d + f(a, 84, 3, 4) + f(b, 60, 1.4, 9) + `<g filter="url(#${a})">${t(146, outline('#b01005', 12))}</g><g filter="url(#${b})">${t(122, outline('#ff6a00', 4))}</g><g filter="url(#${b})">${t(100, 'fill="#ffc21f"')}</g>` + t(80, outline('#1a0200', 9)) + t(80, `fill="${c}"`) + small('NOW TOO HOT TO LOAD', 258, '#ff7a1a', 14, 6);
  },
  wire() {
    const G = x => `M${x + 54} 0H${x}V70H${x + 52}V38H${x + 28}`;
    const d = `M-34 86H22` + G(0) + G(70) + 'M182 32H146V50H182V70H140' + 'M198 32H238V70H198Z' + 'M288 0H262V104M246 32H284M306 8V70H336M292 32H332M-34 86H330';
    return `<g transform="translate(96 112) skewX(-16)"><path d="${d}" fill="none" stroke="#fff" stroke-width="5" stroke-linejoin="round" stroke-linecap="square"/></g>` + small('HOME COMPUTER PEOPLE', 262, '#fff', 13, 6);
  },
  relief() { // ruled lines that rise over a hidden GG
    const inG = (x, y, o) => { x -= o; if (x < 0 || x > 62 || y < 0 || y > 92) return 0; return y < 20 || y > 72 || x < 20 || (x > 42 && y > 46) || (x > 30 && y > 44 && y < 60) ? 1 : 0; };
    const h = (x, y) => { let s = 0; for (let i = -3; i <= 3; i++) for (let j = -3; j <= 3; j++) s += Math.max(inG(x + i * 2, y + j * 2, 14), inG(x + i * 2, y + j * 2, 88)); return s / 49; };
    let b = rect(146, 16, 178, 292, '#fff') + rect(152, 22, 166, 214, '#fff', 0, 'stroke="#000" stroke-width="1.5"');
    for (let k = 0; k <= 36; k++) { const y = 46 + k * 5.15; const up = [], dn = []; // the lines get thick and bulge where the letters are
      for (let x = 0; x <= 164; x += 1) { const q = h(x, y - 82), m = y - 5 * q - .7 * Math.sin(x * .09 + k * .7), w = .55 + 1.5 * q; up.push(n2(153 + x) + ' ' + n2(m - w)); dn.unshift(n2(153 + x) + ' ' + n2(m + w)); }
      b += `<path d="M${up.concat(dn).join('L')}Z" fill="#000"/>`; }
    return b + rect(146, 237, 178, 71, '#fff') + rect(152, 242, 166, 60, '#000') + tx('CornerOffice', 'GGSOFT', 162, 271, 146, 21, 'fill="#fff"') + tx('CornerOffice', 'COUSINS', 162, 294, 146, 15, 'fill="#fff"');
  },
  cubes() {
    const P = ['.### .### .### .##. #### #####', '#... #... #... #..# #... ..#..', '#.## #.## .##. #..# ###. ..#..', '#..# #..# ...# #..# #... ..#..', '.### .### ###. .##. #... ..#..'], u = [13.2, 3], v = 21, w = [9, -8], X = 32, Y = 78;
    const on = (r, c) => P[r] && P[r][c] === '#', q = (a, c) => `<path d="M${a.map(p => n2(p[0]) + ' ' + n2(p[1])).join('L')}Z" fill="${c}" stroke="#000" stroke-width="1" stroke-linejoin="round"/>`; let back = '', front = '';
    for (let r = 4; r >= 0; r--) for (let c = 0; c < P[0].length; c++) if (on(r, c)) { const p = [X + c * u[0], Y + c * u[1] + r * v], a = (x, y) => [p[0] + x, p[1] + y], gg = c < 9;
      if (!on(r - 1, c)) back += q([a(0, 0), a(...u), a(u[0] + w[0], u[1] + w[1]), a(...w)], gg ? '#ffe94a' : '#aef4ff');
      if (!on(r, c + 1)) back += q([a(...u), a(u[0] + w[0], u[1] + w[1]), a(u[0] + w[0], u[1] + w[1] + v), a(u[0], u[1] + v)], gg ? '#a01860' : '#1c3aa8');
      front += q([a(0, 0), a(...u), a(u[0], u[1] + v), a(0, v)], gg ? '#ff4f8e' : '#2f8cff'); }
    return back + front + small('BLOCK BY BLOCK', 296, '#ffe94a', 14, 7);
  },
  planet() {
    const n = id(), k = id(), m = id(); let st = ''; for (let i = 0; i < 60; i++) st += `<circle cx="${n2(114 + rnd(i + 400) * 242)}" cy="${n2(30 + rnd(i + 600) * 190)}" r="${.5 + i % 3 * .45}" fill="#fff"/>`;
    const ring = (c, w) => `<ellipse cx="235" cy="118" rx="106" ry="25" fill="none" stroke="${c}" stroke-width="${w}"/>`;
    return `<radialGradient id="${n}" cx=".35" cy=".3" r=".8"><stop offset="0" stop-color="#fff2c8"/><stop offset=".35" stop-color="#ff9a4a"/><stop offset=".75" stop-color="#a01f5c"/><stop offset="1" stop-color="#22063c"/></radialGradient><radialGradient id="${k}"><stop offset="0" stop-color="#2b56b8"/><stop offset="1" stop-color="#050a2a"/></radialGradient><clipPath id="${m}"><rect x="90" y="118" width="300" height="60"/></clipPath>` +
      rect(104, 20, 262, 272, '#fff') + rect(110, 26, 250, 200, `url(#${k})`) + st + `<g transform="rotate(-18 235 118)">${ring('#cfe0ff', 9)}${ring('#1a2c6c', 2)}</g><circle cx="235" cy="118" r="60" fill="url(#${n})"/><g transform="rotate(-18 235 118)" clip-path="url(#${m})">${ring('#f4f8ff', 9)}${ring('#1a2c6c', 2)}</g>` +
      glint(198, 76, 30) + tx('SundayPaper', 'GGSOFT', 118, 272, 234, 34, 'fill="#0a1440"');
  },
  marquee() {
    const [d, c] = grad(116, 200, [[0, '#fff2a0'], [.5, '#ff9a1a'], [1, '#d01818']]), t = a => tx('RailroadSpike', 'GGSOFT', 76, 200, 318, 82, a); let b = rect(24, 72, 422, 176, '#ffcf3a', 26) + rect(30, 78, 410, 164, '#8a0f14', 21) + rect(50, 98, 370, 124, '#1a0508', 8);
    const bulb = (x, y, k) => `<circle cx="${n2(x)}" cy="${n2(y)}" r="${k % 2 ? 4.4 : 5.4}" fill="${k % 2 ? '#ffb52a' : '#fffbe0'}"/>`; let k = 0, bl = '';
    for (let i = 0; i < 20; i++) bl += bulb(50 + i * 19.47, 88, k++); for (let i = 1; i < 8; i++) bl += bulb(430, 88 + i * 18, k++); for (let i = 19; i >= 0; i--) bl += bulb(50 + i * 19.47, 232, k++); for (let i = 7; i > 0; i--) bl += bulb(40, 88 + i * 18, k++);
    return d + `<path d="M150 74L180 40H290L320 74Z" fill="#ffcf3a"/><path d="M162 74L184 47H286L308 74Z" fill="#8a0f14"/>` + `<text x="237" y="68" font-family="CornerOffice" font-size="14" letter-spacing="4" text-anchor="middle" fill="#ffe9a0">TONIGHT</text>` + b + glow(4, bl) + bl + `<g transform="translate(4 5)">${t(outline('#5a0a0a', 6))}</g>` + t(outline('#fff', 5)) + t(`fill="${c}"`);
  },
};

export { id, n2, tx, grad, rect, glint, glow, outline, rnd, CHROME };

export default function (shot, root) {
  const css = Object.entries(FONTS).map(([n, d]) => `@font-face{font-family:${n};src:url("${pathToFileURL(join(root, '../../fonts/ttf', d, n + '-Bold.ttf')).href}")}`).join('');
  const W = 4 * CW + 40, H = 4 * CH + 30; let b = '';
  Object.values(L).forEach((f, i) => { b += `<g transform="translate(${20 + i % 4 * CW} ${15 + (i >> 2) * CH})">${f()}<text x="8" y="24" font-family="CornerOffice" font-size="16" fill="#8a8a8a">${i + 1}</text></g>`; });
  shot(`<style>${css}body{margin:0;background:#000}svg{display:block}</style><svg xmlns="http://www.w3.org/2000/svg" width="${W}" height="${H}"><rect width="100%" height="100%" fill="#000"/>${b}</svg>`, W, H, join(root, 'ggsoft-80s.png'));
}
