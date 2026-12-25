// The golden goose through seven decades, three logos each. Writes ggsoft-goose-40s-70s.png and ggsoft-goose-80s-00s.png.
import { join } from 'node:path';
import { pathToFileURL } from 'node:url';
import { id, n2, tx, grad, rect, glint, glow, outline, rnd, CHROME } from './eighties.mjs';

const FONTS = { JazzCellar: '22-art-deco', GrandLobby: '22-art-deco', Penthouse: '22-art-deco', Hardpoint: '01-action', Rampage: '01-action', SodaFountain: '20-script', LoveLetter: '20-script', FreshPaint: '20-script', Toybox: '10-platformer', CommonGround: '17-clean-sans', CornerOffice: '17-clean-sans', LongWeekend: '17-clean-sans',
  GrooveMachine: '14-rhythm', SlowSunday: '21-rounded', Marshmallow: '21-rounded', RubberDuck: '21-rounded', Voidrunner: '05-sci-fi', NebulaSoft: '05-sci-fi', QuasarGrid: '05-sci-fi', Ionframe: '05-sci-fi', HiScore: '15-retro-arcade', Megacorp: '06-cyberpunk', SundayPaper: '18-serif', VelvetRope: '18-serif' };
const W = 600, H = 380;
const bg = (c, r = 0) => rect(0, 0, W, H, c, r);
const cap = (s, x, y, size, sp, c, f = 'CornerOffice', anchor = 'middle', a = '') => `<text x="${x + (anchor === 'middle' ? sp / 2 : 0)}" y="${y}" font-family="${f}" font-size="${size}" letter-spacing="${sp}" text-anchor="${anchor}" fill="${c}" ${a}>${s}</text>`;
const at = (x, y, s, b, r = 0) => `<g transform="translate(${n2(x)} ${n2(y)}) rotate(${r}) scale(${s})">${b}</g>`;
const clip = (shape, b) => { const n = id(); return `<clipPath id="${n}">${shape}</clipPath><g clip-path="url(#${n})">${b}</g>`; };
const path = (d, c, a = '') => `<path d="${d}" fill="${c}" ${a}/>`;
const line = (d, c, w, a = '') => `<path d="${d}" fill="none" stroke="${c}" stroke-width="${w}" stroke-linecap="round" stroke-linejoin="round" ${a}/>`;
const egg = (x, y, r, c, a = '') => path(`M${n2(x)} ${n2(y - r * 1.25)}C${n2(x + r * .72)} ${n2(y - r * 1.25)} ${n2(x + r)} ${n2(y - r * .3)} ${n2(x + r)} ${n2(y + r * .15)}A${r} ${r} 0 0 1 ${n2(x - r)} ${n2(y + r * .15)}C${n2(x - r)} ${n2(y - r * .3)} ${n2(x - r * .72)} ${n2(y - r * 1.25)} ${n2(x)} ${n2(y - r * 1.25)}Z`, c, a);
const print = (k = .3) => { const n = id(); return `<filter id="${n}" x="0" y="0" width="100%" height="100%"><feTurbulence type="fractalNoise" baseFrequency=".75" numOctaves="3" seed="7"/><feColorMatrix values="0 0 0 0 .25  0 0 0 0 .17  0 0 0 0 .08  1.6 1.6 0 0 -1.45"/></filter><rect width="600" height="380" filter="url(#${n})" opacity="${k}"/>`; };

// ---- geese ----
// the goose from the picked logo, about 22..113 wide and 7..108 high
const GOOSE = 'M38 20C40 9 55 7 61 16C66 24 62 34 59 43C56 53 58 59 67 60C82 60 98 58 113 46C111 70 98 93 73 95C50 96 36 82 40 62C42 51 48 42 47 33L22 33C25 28 32 25 38 20Z';
const BEAK = 'M38 20C32 25 25 28 22 33L43 33C45 28 42 22 38 20Z';
const classic = o => (o.leg ? line('M64 94L62 107H52M78 94L77 107H67', o.leg, 3.6) : '') + (o.o ? path(GOOSE, o.o, `stroke="${o.o}" stroke-width="${o.ow || 5}" stroke-linejoin="round"`) : '') + path(GOOSE, o.b) + (o.beak ? path(BEAK, o.beak) : '') + `<circle cx="50" cy="20" r="2.7" fill="${o.eye || '#000'}"/>` + (o.w ? line('M62 70H98M65 77H93M70 84H86', o.w, 3, 'style="stroke-linecap:butt"') : '') + (o.egg ? egg(99, 100, 7.4, o.egg, o.o ? `stroke="${o.o}" stroke-width="2.4"` : '') : '');
// cartoon goose, about 10..200 wide and 20..248 high
const MB = 'M70 118C46 148 50 205 100 212C152 216 180 180 200 124C178 142 160 140 142 134C120 126 113 116 111 100L112 58C112 34 97 20 78 20C58 20 46 36 48 56C50 72 62 78 72 79C79 90 78 106 70 118Z';
const mascot = o => { const k = o.line, s = `stroke="${k}" stroke-width="${o.lw || 4}" stroke-linejoin="round"`;
  return line('M94 208V238M126 208V236', k, 12) + line('M94 208V238M126 208V236', o.beak, 5) + path('M98 236L62 248H106Z', o.beak, s) + path('M130 234L98 246H140Z', o.beak, s) + path(MB, o.b, s) + (o.sh ? clip(path(MB, '#000'), path('M50 176C80 206 150 200 205 118V230H40Z', o.sh)) + path(MB, 'none', s) : '') +
    path('M102 152C122 136 150 148 178 146C172 176 146 194 120 186C104 180 97 166 102 152Z', o.wing || o.b, s) + line('M128 170C140 172 150 168 158 162', k, 3) +
    (o.shut ? '' : path('M28 63C34 78 50 80 62 66Z', '#a8242a', s)) + path('M54 44C38 42 20 48 10 60C28 67 46 68 62 64Z', o.beak, s) + line('M34 53L40 52', k, 3) +
    (o.noeye ? '' : `<ellipse cx="66" cy="38" rx="8" ry="12" fill="#fff" ${s}/><ellipse cx="84" cy="38" rx="9" ry="13" fill="#fff" ${s}/><ellipse cx="64" cy="41" rx="4" ry="7" fill="${k}"/><ellipse cx="81" cy="41" rx="4.4" ry="7.5" fill="${k}"/>`) + (o.x || ''); };
// flying goose, about 6..240 wide and 0..106 high
const FB = 'M20 70C26 57 44 55 54 63C80 70 100 72 120 66C150 58 190 62 240 74C214 92 180 106 150 106C118 106 94 90 60 81C46 86 34 82 30 78L4 81C8 74 14 72 20 70Z';
const WING = 'M112 84C116 44 150 10 216 0C206 12 210 18 198 24C206 29 196 37 186 41C191 48 180 54 170 58C171 68 162 80 150 88C136 94 118 94 112 84Z';
const flyer = o => { const s = o.line ? `stroke="${o.line}" stroke-width="${o.lw || 4}" stroke-linejoin="round"` : ''; return `<g transform="translate(-26 -6)">${path(WING, o.far, s)}</g>` + path(FB, o.b, s) + path('M20 70C14 72 8 74 4 81L30 78C32 74 28 68 20 70Z', o.beak, s) + `<circle cx="40" cy="67" r="3.4" fill="${o.eye || '#111'}"/>` + path(WING, o.wing || o.b, s) + line('M136 74C142 52 158 34 178 24M148 78C154 62 164 52 174 46', o.feather || o.line || '#000', 3); };
const rays = (cx, cy, n, c1, c2, off = 0) => { let b = bg(c1); for (let i = 0; i < n; i++) { const a = (i + off) * 2 * Math.PI / n, d = Math.PI / n / 2; b += path(`M${cx} ${cy}L${n2(cx + 900 * Math.cos(a - d))} ${n2(cy + 900 * Math.sin(a - d))}L${n2(cx + 900 * Math.cos(a + d))} ${n2(cy + 900 * Math.sin(a + d))}Z`, c2); } return b; };
const star = (x, y, r, k, n, c, a0 = 0) => { const p = []; for (let i = 0; i < n * 2; i++) { const a = a0 + i * Math.PI / n, q = i % 2 ? r * k : r; p.push(n2(x + q * Math.cos(a)) + ' ' + n2(y + q * Math.sin(a))); } return path(`M${p.join('L')}Z`, c); };
const arcText = (s, cx, cy, r, size, sp, c, f, low) => { const n = id(); return `<path id="${n}" d="${low ? `M${cx - r} ${cy}A${r} ${r} 0 0 0 ${cx + r} ${cy}` : `M${cx - r} ${cy}A${r} ${r} 0 0 1 ${cx + r} ${cy}`}" fill="none"/><text font-family="${f}" font-size="${size}" letter-spacing="${sp}" fill="${c}" text-anchor="middle"><textPath href="#${n}" startOffset="50%">${s}</textPath></text>`; };

// ---- the logos ----
const ERAS = {
  '40s': [
    function enamel() {
      const navy = '#152a4c', cream = '#f1e4c6', red = '#b3261e', c = (r, f) => `<circle cx="300" cy="184" r="${r}" fill="${f}"/>`;
      return bg('#d9c69c') + c(172, navy) + c(166, cream) + c(159, red) + c(153, cream) + c(149, navy) + c(100, cream) + c(96, '#6f9fb0') + clip('<circle cx="300" cy="184" r="96"/>', rect(190, 218, 220, 80, '#3f6b3a')) + arcText('GOLDEN GOOSE', 300, 184, 114, 30, 5, cream, 'JazzCellar') +
        at(228, 100, 1.1, classic({ b: '#fff8e6', beak: '#e9a021', eye: navy, w: navy, leg: '#e9a021', o: navy, ow: 4 })) + star(176, 210, 9, .4, 5, '#e9b23c', -Math.PI / 2) + star(424, 210, 9, .4, 5, '#e9b23c', -Math.PI / 2) +
        path('M62 252L112 240V300L62 312L78 280Z', '#7d1712') + path('M538 252L488 240V300L538 312L522 280Z', '#7d1712') + path('M96 236H504V294H96Z', red, `stroke="${cream}" stroke-width="4"`) + tx('Penthouse', 'GGSOFT', 172, 283, 256, 36, `fill="${cream}"`) + egg(138, 266, 13, '#f0b733') + egg(462, 266, 13, '#f0b733') +
        cap('FINEST GAMES', 300, 313, 11, 1.5, cream, 'JazzCellar') + print(.35);
    },
    function noseart() {
      const cream = '#f2e6c4', k = '#1b1a14'; let b = bg('#5d6444') + rect(0, 0, 600, 74, '#545b3d') + path('M0 73H600M0 304H600M438 74V304', 'none', 'stroke="#3d432c" stroke-width="2.5"') + path('M0 76H600M0 307H600M441 74V304', 'none', 'stroke="#79815a" stroke-width="1.5"');
      for (let i = 0; i < 40; i++) for (const y of [64, 85, 294, 316]) b += `<circle cx="${8 + i * 15.2}" cy="${y}" r="2.2" fill="#424930"/><circle cx="${7.4 + i * 15.2}" cy="${y - .7}" r="1.2" fill="#8b936a"/>`;
      let tally = ''; for (let i = 0; i < 8; i++) tally += egg(50 + i * 27, 40, 8.5, '#eab33a', `stroke="${k}" stroke-width="2"`);
      return b + tally + cap('LITTLE GOLDEN GOOSE', 412, 48, 19, 3, cream, 'CornerOffice') + at(60, 92, 1.12, flyer({ b: '#f7f1df', far: '#c4bfa8', beak: '#e88e1e', line: k, lw: 4 }), -5) +
        '<g transform="translate(76 34)">' + egg(388, 206, 26, '#f0b62f', `stroke="${k}" stroke-width="4"`) + path('M374 180L366 156L388 168L410 156L402 180Z', '#b3261e', `stroke="${k}" stroke-width="4" stroke-linejoin="round"`) + line('M377 200C377 192 381 186 386 184', '#fff3c0', 4) + line('M368 142V122M388 146V114M408 142V122', cream, 4) + '</g>' +
        `<g transform="translate(4 5)">${tx('Hardpoint', 'GGSOFT', 40, 286, 330, 58, `fill="${k}"`)}</g>` + tx('Hardpoint', 'GGSOFT', 40, 286, 330, 58, 'fill="#f0b62f"') + cap('LAYING THEM SINCE 1943', 300, 350, 19, 5, cream) + print(.45);
    },
    function crate() {
      const navy = '#14284f', red = '#c22a1c', cream = '#fff0cb', t = a => tx('JazzCellar', 'GGSOFT', 284, 158, 280, 72, a), s = a => `<g transform="rotate(-4 424 220)">${tx('LoveLetter', 'Golden Goose', 292, 222, 262, 44, a)}</g>`;
      return rays(150, 230, 22, '#f6c244', '#ee9a2c') + path('M0 292C90 250 230 256 330 286C430 312 520 300 600 280V380H0Z', '#3d7a3c') + path('M0 312C120 276 240 292 340 312C440 328 540 316 600 306V380H0Z', '#2a5a31') +
        at(-10, 36, 2.42, classic({ b: '#fffaf0', beak: '#e8781c', eye: navy, w: navy, leg: '#e8781c', o: navy, ow: 3.4, egg: '#ffc928' })) + `<g transform="translate(5 6)">${t(outline(navy, 10))}</g>` + t(outline(cream, 9)) + t(`fill="${red}"`) + s(outline(cream, 9)) + s(`fill="${navy}"`) +
        rect(0, 322, 600, 58, navy) + rect(0, 322, 600, 4, '#f6c244') + cap('HAND PICKED ELECTRONIC AMUSEMENTS', 300, 354, 17, 2.4, '#f6c244', 'JazzCellar') + rect(9, 9, 582, 362, 'none', 0, `stroke="${cream}" stroke-width="5"`) + print(.35);
    },
  ],
  '50s': [
    function atomic() {
      const teal = '#1f8a8c', k = '#2b2622', cols = ['#e2583e', '#e2583e', teal, '#e0a526', '#7a9a3a', k]; let b = bg('#f4ead0') + path('M-20 60C120 10 170 110 330 40C300 150 210 130 150 210C100 270 70 330 -20 330Z', '#f3c9a5') + star(510, 78, 46, .16, 8, '#e0a526', .2) + star(556, 142, 18, .16, 8, teal) + star(436, 52, 14, .16, 8, '#e2583e', .3);
      b += line('M136 236L112 318M176 232L196 318', k, 5) + `<circle cx="112" cy="320" r="8" fill="#e2583e"/><circle cx="196" cy="320" r="8" fill="#e2583e"/>`;
      b += path('M96 176C60 130 122 92 92 62C84 54 76 58 72 66L30 80L74 86C86 92 82 104 74 118C54 154 66 236 146 242C214 246 248 184 268 92C214 148 158 132 124 170C112 182 104 184 96 176Z', teal) + path('M72 66L30 80L74 86C78 80 78 72 72 66Z', '#e0a526') + '<circle cx="86" cy="72" r="4.5" fill="#f4ead0"/>' + path('M130 206C160 200 196 184 224 146C214 200 180 226 146 222C134 220 126 212 130 206Z', '#f4ead0');
      const orb = r => `<ellipse cx="256" cy="282" rx="42" ry="14" fill="none" stroke="${k}" stroke-width="2.5" transform="rotate(${r} 256 282)"/>`; b += egg(256, 282, 13, '#e0a526') + orb(20) + orb(80) + orb(140);
      [...'GGSOFT'].forEach((q, i) => { const x = 322 + i * 45; b += `<g transform="rotate(${i % 2 ? 6 : -6} ${x} 206)">${path(`M${x - 23} ${172 + i % 2 * 4}L${x + 21} 168L${x + 24} 242L${x - 20} 246Z`, cols[i])}${tx('CommonGround', q, x - 15, 226, 30, 38, 'fill="#f4ead0"')}</g>`; });
      return b + tx('LoveLetter', 'Golden Goose', 322, 300, 226, 36, `fill="${k}"`) + print(.25);
    },
    function hood() {
      const [d, c] = grad(178, 262, [[0, '#ffffff'], [.35, '#c3d2d8'], [.5, '#4e6068'], [.56, '#f6fbff'], [1, '#93a5ad']]), [e, f] = grad(0, 106, [[0, '#ffffff'], [.4, '#d3dfe4'], [.62, '#5a6c74'], [.7, '#f8fcff'], [1, '#8fa1a9']]), [g, h] = grad(0, 380, [[0, '#5cc9c0'], [1, '#1c837f']]), t = a => `<g transform="rotate(-5 300 230)">${tx('LoveLetter', 'GGsoft', 118, 262, 370, 96, a)}</g>`;
      const under = 'M112 306C250 268 400 262 520 232C440 280 270 296 150 316Z';
      return d + e + g + bg(h) + path('M0 250C200 214 430 214 600 150V380H0Z', '#fbf3df') + line('M0 250C200 214 430 214 600 150', '#40565c', 9) + line('M0 249C200 213 430 213 600 149', '#eef6f8', 5) +
        `<g opacity=".35" transform="translate(5 8)">${at(172, 44, .98, flyer({ b: '#06302e', far: '#06302e', beak: '#06302e', eye: '#06302e', feather: '#06302e' }), -4)}</g>` + at(172, 40, .98, flyer({ b: f, far: '#8a9ca4', beak: '#f0b62f', line: '#33474d', lw: 2.6, feather: '#5a6c74' }), -4) +
        `<g opacity=".4" transform="translate(5 8)">${t(outline('#06302e', 6))}${path(under, '#06302e')}</g>` + t(outline('#33474d', 8)) + t(`fill="${c}"`) + path(under, '#e9f1f4', 'stroke="#33474d" stroke-width="3"') + cap('GOLDEN GOOSE DELUXE', 300, 350, 18, 8, '#1c6d6a') + glint(196, 190, 26) + glint(462, 196, 18) + glint(300, 60, 16);
    },
    function telly() {
      const k = '#2a1c18', cream = '#fbf0d5', red = '#d8432f'; let dots = ''; for (let i = 0; i < 20; i++) for (let j = 0; j < 13; j++) dots += `<circle cx="${i * 32 + j % 2 * 16}" cy="${j * 32}" r="4" fill="#5fb7b0"/>`;
      const hat = `<g transform="rotate(-10 80 20)">${path('M46 22H116V14H46Z', k, `stroke="${k}" stroke-width="5" stroke-linejoin="round"`)}${rect(58, -30, 46, 46, k, 3)}${rect(58, 2, 46, 9, red)}</g>` + path('M90 100L68 86V116ZM90 100L114 86V116Z', red, `stroke="${k}" stroke-width="4" stroke-linejoin="round"`) + `<circle cx="91" cy="101" r="7" fill="${red}" stroke="${k}" stroke-width="4"/>`;
      return bg('#79cbc3') + dots + line('M160 30L190 2M222 30L236 -6', k, 6) + path('M42 40Q166 20 292 40Q312 44 314 66Q326 190 314 312Q312 336 292 340Q166 358 42 340Q22 336 20 312Q8 190 20 66Q22 44 42 40Z', red, `stroke="${k}" stroke-width="6"`) + path('M56 56Q166 40 278 56Q294 58 296 76Q304 190 296 304Q294 322 278 324Q166 338 56 324Q40 322 38 304Q30 190 38 76Q40 58 56 56Z', cream, `stroke="${k}" stroke-width="5"`) +
        at(68, 98, .87, mascot({ b: '#fff', sh: '#dbe6e2', beak: '#f2a122', line: k, lw: 5, x: hat })) + `<g transform="rotate(-6 450 130)">${path('M344 84Q450 62 562 80Q570 130 560 178Q450 194 344 180Q336 130 344 84Z', cream, `stroke="${k}" stroke-width="6"`)}${tx('Toybox', 'GGSOFT', 360, 152, 186, 46, `fill="${red}"`)}</g>` +
        tx('LoveLetter', 'Every egg', 366, 254, 178, 42, `fill="${k}"`) + tx('LoveLetter', 'a winner!', 378, 304, 172, 42, `fill="${k}"`) + egg(350, 292, 16, '#f2b52c', `stroke="${k}" stroke-width="4"`) + print(.22);
    },
  ],
  '60s': [
    function swiss() { // only circles, quarters and squares
      const k = '#151311', w = '#f6f1e6', o = '#e6461d';
      return bg(o) + `<g transform="translate(300 36)">${path('M40 60A30 30 0 0 1 100 60V150H40Z', w) + path('M40 40V74H0A40 34 0 0 1 40 40Z', k) + path('M40 150H240A100 100 0 0 1 40 150Z', w) + path('M240 150V90A60 60 0 0 0 180 150Z', w) + path('M110 150H210A50 50 0 0 1 110 150Z', k)}<circle cx="68" cy="58" r="7" fill="${k}"/><circle cx="224" cy="236" r="16" fill="#ffc62e"/></g>` + rect(300, 302, 264, 4, k) +
        tx('CommonGround', 'ggsoft', 34, 306, 236, 62, `fill="${w}"`) + cap('golden goose', 36, 60, 21, 0, k, 'CommonGround', 'start') + cap('programme', 36, 84, 21, 0, k, 'CommonGround', 'start') + cap('1964', 36, 108, 21, 0, w, 'CommonGround', 'start') + print(.12);
    },
    function trip() {
      const C = ['#ff5a1f', '#ffb000', '#e0127d', '#5b1a8c']; let b = bg('#5b1a8c'); const [gx, gy] = [168, -4];
      for (let i = 22; i > 0; i--) b += at(gx, gy, 1.95, path(GOOSE, C[i % 4], `stroke="${C[i % 4]}" stroke-width="${i * 13}" stroke-linejoin="round"`));
      b += at(gx, gy, 1.95, classic({ b: '#fff2c4', beak: '#ff5a1f', eye: '#5b1a8c', egg: '#ffd21f' })); const fl = (x, y, r, c) => { let p = ''; for (let i = 0; i < 6; i++) p += `<circle cx="${n2(x + r * Math.cos(i * Math.PI / 3))}" cy="${n2(y + r * Math.sin(i * Math.PI / 3))}" r="${n2(r * .62)}" fill="${c}"/>`; return p + `<circle cx="${x}" cy="${y}" r="${n2(r * .55)}" fill="#ffd21f"/>`; };
      b += fl(314, 134, 13, '#e0127d') + fl(350, 122, 8, '#ff5a1f') + fl(290, 158, 8, '#5b1a8c');
      const t = a => [...'GGSOFT'].map((q, i) => { const u = (i - 2.5) / 2.5, h = 78 + 62 * u * u, x = 34 + i * 90; return `<g transform="rotate(${n2(u * -3)} ${x + 40} 350)">${tx('GrooveMachine', q, x, 354 - 8 * (1 - u * u), 84, h, a)}</g>`; }).join('');
      return b + t(outline('#5b1a8c', 16)) + t(outline('#ffb000', 7)) + t('fill="#e0127d"') + print(.2);
    },
    function lines() { // one line repeated around everything
      let b = bg('#f7f4ea'); const all = a => at(14, 62, 1.72, path(GOOSE, 'none', a(1.72)) + line('M64 94L62 107H52M78 94L77 107H67', 'x', 1, a(1.72))) + tx('LongWeekend', 'GGSOFT', 250, 226, 288, 72, a(1));
      const m = (w, c) => all(s => `style="fill:${c};stroke:${c};stroke-width:${n2(w / s)};stroke-linejoin:round;stroke-linecap:round"`).replace(/(<path d="M64[^>]*)fill:[^;]+/g, '$1fill:none');
      for (let i = 10; i > 0; i--) b += m(i * 13 + 5, i % 2 ? '#f7f4ea' : '#14120f');
      b += m(6, '#14120f') + at(14, 62, 1.72, `<circle cx="50" cy="20" r="3" fill="#f7f4ea"/>` + line('M62 70H98M65 77H93M70 84H86', '#f7f4ea', 3)) + egg(192, 236, 14, '#e8a80c'); return b;
    },
  ],
  '70s': [
    function stripes() {
      const C = ['#5a2412', '#a8381a', '#dc6a22', '#efa233', '#f4cf73'], bw = 15; let b = '';
      const cx = 190, cy = 196, hx = 82, hy = 104; // body turn and head turn
      C.forEach((c, i) => { const r = 88 - i * bw, x = cx - r, R = x - hx; b += `<path d="M620 ${cy + r}H${cx}A${r} ${r} 0 0 1 ${x} ${cy}V${hy}A${R} ${R} 0 0 0 ${hx} ${hy - R}H${hx - 6}" fill="none" stroke="${c}" stroke-width="${bw + .6}"/>`; });
      const low = hy - (cx - 88 - hx) + bw / 2;
      return bg('#f7ead0') + clip('<path d="M122 0V17C96 18 78 32 77 54V380H620V0Z"/>', b) + path(`M77 52C58 56 44 ${low - 20} 16 ${low - 6}C40 ${low + 3} 60 ${low + 1} 77 ${low}Z`, '#dc6a22') + `<circle cx="104" cy="58" r="7.5" fill="#5a2412"/>` + egg(230, 336, 18, '#efa233') +
        tx('SlowSunday', 'GGSOFT', 214, 178, 346, 72, 'fill="#5a2412"') + cap('GOLDEN GOOSE LEISURE PRODUCTS', 262, 344, 15, .4, '#5a2412', 'CornerOffice', 'start') + print(.25);
    },
    function disco() {
      const k = '#1d0a18', pk = '#ff4f9a', or = '#ff8a1e', ye = '#ffd23a'; let tiles = ''; const ex = 474, ey = 118, r = 62;
      for (let j = 0; j < 13; j++) { const y = ey - r * 1.25 + j * 11.2; for (let i = -7; i < 7; i++) { const a = i / 7 * Math.PI / 2, a2 = (i + 1) / 7 * Math.PI / 2, x = ex + r * Math.sin(a), q = rnd(i * 13 + j * 31), l = .35 + .65 * Math.max(0, Math.cos((a + a2) / 2 + .5)) * (1 - j / 22); tiles += rect(x, y, r * (Math.sin(a2) - Math.sin(a)) - 1.2, 10, q > .9 ? '#fffbe0' : `rgb(${Math.round(255 * Math.min(1, l * (.75 + q * .4)))},${Math.round(190 * l * (.75 + q * .4))},${Math.round(50 * l)})`); } }
      const n = id(), eg = egg(ex, ey, r, '#5a3205'), t = a => [...'GGsoft'].map((q, i) => tx('Marshmallow', q, [216, 280, 340, 400, 458, 502][i], 312, [66, 66, 58, 60, 44, 48][i], 70, a)).join('');
      const fx = `<g>${[[50, 12], [66, -6], [90, -12], [112, -2], [124, 18], [122, 42], [44, 22], [84, 10], [106, 24]].map(p => `<circle cx="${p[0]}" cy="${p[1]}" r="19" fill="#6a2a12"/>`).join('')}</g>` + star(62, 42, 17, .5, 5, ye, -Math.PI / 2) + star(92, 42, 17, .5, 5, ye, -Math.PI / 2) + star(62, 42, 11, .5, 5, k, -Math.PI / 2) + star(92, 42, 11, .5, 5, k, -Math.PI / 2) + line('M74 40H80', ye, 4) + line('M76 100C84 112 100 112 110 100', ye, 5) + `<circle cx="93" cy="116" r="9" fill="${ye}"/>`;
      let beams = ''; [[-220, '#7a1a5c'], [-90, '#8c2a3c'], [60, '#7a1a5c'], [190, '#8c2a3c']].forEach(([x, c]) => beams += path(`M${ex} ${ey}L${ex + x - 60} 400H${ex + x + 40}Z`, c, 'opacity=".75"'));
      return bg('#3a0f33') + beams + `<ellipse cx="120" cy="346" rx="118" ry="16" fill="#200718"/>` + line(`M${ex} 0V44`, '#caa24a', 3) + `<clipPath id="${n}">${eg}</clipPath>` + eg + `<g clip-path="url(#${n})">${tiles}</g>` + glint(448, 84, 34) + glint(506, 146, 20) + glint(476, 60, 14) + at(8, 72, 1.08, mascot({ b: '#fff6e0', sh: '#f0c9b0', beak: or, line: k, lw: 4, noeye: 1, x: fx })) +
        t(outline(k, 30)) + t(outline(ye, 24)) + t(outline(or, 16)) + t(outline(pk, 9)) + t('fill="#fff6e0"') + cap('GOLDEN GOOSE FEVER', 388, 356, 16, 4, ye);
    },
    function corp() {
      const k = '#53301c', b0 = '#e3d2a8', d = 'M26 78C22 36 82 26 86 66C88 100 40 112 40 160C40 204 78 222 122 222C186 222 220 180 226 118C190 156 150 122 120 150C100 172 114 190 134 188';
      return bg(b0) + at(28, 32, 1, path('M12 82L-2 122L40 92Z', '#c9791c', 'stroke="#c9791c" stroke-width="5" stroke-linejoin="round"') + line(d, k, 34) + line(d, b0, 22) + line(d, k, 11)) + egg(228, 262, 17, '#c9791c') +
        tx('RubberDuck', 'GGSOFT', 284, 180, 276, 56, `fill="${k}"`).replace('RubberDuck', 'Ionframe') + rect(284, 200, 276, 5, '#c9791c') + cap('GOLDEN GOOSE', 285, 232, 20, 3, k, 'CornerOffice', 'start') + cap('DATA CORPORATION', 285, 258, 20, 1.2, k, 'CornerOffice', 'start') + rect(0, 336, 600, 44, k) + cap('MINICOMPUTERS  /  SOFTWARE  /  EGGS', 300, 364, 15, 4, b0) + print(.2);
    },
  ],
  '80s': [
    function airbrush() {
      let g = ''; for (let i = -16; i <= 16; i++) g += `M${300 + i * 15} 252L${300 + i * 70} 380`; for (let i = 0; i < 9; i++) g += `M0 ${n2(252 + 128 * (i / 8) ** 2)}H600`;
      const [s, sc] = grad(0, 252, [[0, '#05020f'], [.6, '#26094a'], [1, '#c2247f']]), [d, c] = grad(7, 95, CHROME), [d2, c2] = grad(258, 328, CHROME), tri = 'M300 14L452 250H148Z', t = a => tx('Voidrunner', 'GGSOFT', 84, 330, 432, 72, a); let st = ''; for (let i = 0; i < 50; i++) st += rect(rnd(i) * 600, rnd(i + 90) * 170, 1.8, 1.8, '#fff');
      return s + d + d2 + bg(sc) + st + rect(0, 252, 600, 128, '#0a0218') + line(g, '#c22fff', 1.6) + rect(0, 250, 600, 3, '#ffd7f4') + glow(8, line(tri, '#19e0ff', 9)) + line(tri, '#c8fbff', 3.5) +
        at(158, 22, 2.05, path(GOOSE, '#0b1c52', 'stroke="#0b1c52" stroke-width="5" stroke-linejoin="round"') + path(GOOSE, c, 'stroke="#eaf6ff" stroke-width="1.4"') + path(BEAK, '#ffb52a') + '<circle cx="50" cy="20" r="2.8" fill="#0b1c52"/>' + line('M62 70H98M65 77H93M70 84H86', '#0b1c52', 2.6)) + egg(394, 226, 18, '#ffc02a') + glint(388, 212, 22) + glint(262, 44, 34) + t(outline('#ff4fc0', 15)) + t(outline('#12083a', 10)) + t(`fill="${c2}"`) + glint(110, 262, 24) + cap('GOLDEN GOOSE VIDEO', 300, 366, 15, 9, '#9ff2ff');
    },
    function loader() {
      const P = ['.....WWWW...........', '....WWWWWW..........', '....WKWWWW..........', '.OOOWWWWWW..........', 'OOOOWWWWWW..........', '.....WWWWW..........', '......WWWW..........', '......WWWW........W.', '......WWWW.......WW.', '.....WWWWWW.....WWW.', '....WWWWWWWWWWWWWWW.', '...WWWWWCCCCCCCWWW..', '...WWWWWWWCCCCCWW...', '...WWWWWWWWCCCWWW...', '....WWWWWWWWWWWW....', '.....WWWWWWWWWW.....', '.......WWWWWW...YY..', '........O..O...YYYY.', '.......OO.OO...YYYY.', '......OOOOOO...YYYY.'], C = { W: '#fff', K: '#000', O: '#ff8a00', C: '#00d7ff', Y: '#ffee00' };
      let b = '', y = 0, i = 0; const S = ['#0000d8', '#ffee00', '#00d7ff', '#d80000']; while (y < 380) { const h = 3 + Math.floor(rnd(i) * 3) * 3; b += rect(0, y, 600, h, S[(i % 2) + (rnd(i >> 3) > .5 ? 2 : 0)]); y += h; i++; }
      b += rect(42, 36, 516, 308, '#000'); P.forEach((r, j) => [...r].forEach((q, k) => { if (C[q]) b += rect(66 + k * 11, 62 + j * 11, 11.2, 11.2, C[q]); }));
      return b + tx('HiScore', 'GGSOFT', 304, 158, 226, 54, 'fill="#fff"') + ['#d80000', '#ffee00', '#00d700', '#00d7ff'].map((c, k) => path(`M${304 + k * 24} 190L${316 + k * 24} 174H${340 + k * 24}L${328 + k * 24} 190Z`, c)).join('') + tx('HiScore', 'GOLDEN GOOSE', 304, 226, 226, 18, 'fill="#ffee00"') + tx('HiScore', 'PRESS ANY EGG', 304, 280, 200, 14, 'fill="#00d7ff"') + rect(512, 266, 14, 14, '#00d7ff');
    },
    function memphis() {
      const k = '#16130f', n = id(), m = id(), pk = '#ff5f8f', tl = '#1fb8a8', ye = '#ffcb1f', bl = '#2a5bd8', s = `stroke="${k}" stroke-width="5" stroke-linejoin="round"`; let b = `<pattern id="${n}" width="16" height="16" patternUnits="userSpaceOnUse" patternTransform="rotate(45)"><rect width="16" height="16" fill="#fff"/><rect width="7" height="16" fill="${k}"/></pattern><pattern id="${m}" width="18" height="18" patternUnits="userSpaceOnUse"><rect width="18" height="18" fill="${ye}"/><circle cx="5" cy="5" r="3" fill="${k}"/><circle cx="14" cy="14" r="3" fill="${k}"/></pattern>` + bg('#fbe3dc');
      const sq = (x, y, c, r) => at(x, y, 1, line('M0 0L12 -14L24 0L36 -14L48 0L60 -14', c, 6, 'style="stroke-linejoin:miter;stroke-linecap:butt"'), r); b += sq(318, 60, tl, 12) + sq(26, 330, bl, -10) + sq(500, 336, pk, -14) + star(548, 66, 27, .5, 3, ye, .4) + `<circle cx="450" cy="48" r="15" fill="none" stroke="${bl}" stroke-width="7"/>` + rect(24, 40, 30, 30, tl, 0, 'transform="rotate(20 39 55)"');
      for (let i = 0; i < 44; i++) if (rnd(i + 3) > .53 && (rnd(i + 70) < .32 || rnd(i + 70) > .78)) b += at(rnd(i + 3) * 600, rnd(i + 70) * 380, 1, line('M0 0L9 5', k, 3), rnd(i) * 180);
      b += `<g transform="translate(8 8)" opacity="1">${path('M96 176H290A97 97 0 0 1 96 176Z', k)}</g>` + line('M170 268V326H146M214 268V326H190', k, 7) + path('M290 176V110L224 176Z', tl, s) + rect(96, 84, 52, 96, `url(#${m})`, 0, s) + path('M96 176H290A97 97 0 0 1 96 176Z', pk, s) + path('M160 192H262A51 51 0 0 1 160 192Z', `url(#${n})`, s) + `<circle cx="122" cy="74" r="38" fill="${bl}" ${s}/>` + path('M88 58L34 86L90 94Z', '#ff8a1e', s) + `<circle cx="116" cy="66" r="11" fill="#fff" ${s}/><circle cx="114" cy="67" r="3.5" fill="${k}"/>` + egg(272, 304, 20, ye, s);
      const F = [pk, tl, ye, bl, '#ff8a1e', pk]; [...'GGSOFT'].forEach((q, i) => { const x = 318 + i * 43, y = 216 + [0, 8, -6, 6, -4, 4][i], t = a => tx('Megacorp', q, x, y, 38, 62, a), r = [-6, 4, -3, 5, -5, 6][i]; b += `<g transform="rotate(${r} ${x + 19} ${y - 30})"><g transform="translate(6 6)">${t(outline(k, 5))}</g>${t(outline(k, 7))}${t(`fill="${F[i]}"`)}</g>`; });
      return b + rect(322, 250, 246, 34, k) + cap('GOLDEN GOOSE', 445, 274, 20, 5, '#fff');
    },
  ],
  '90s': [
    function lowpoly() {
      const V = { a: [20, 34], b: [38, 19], c: [50, 7], d: [63, 18], e: [46, 34], f: [59, 44], g: [42, 57], h: [68, 60], i: [37, 74], j: [92, 57], k: [115, 44], l: [106, 73], m: [76, 96], n: [50, 91], p: [66, 76], q: [90, 73] };
      const T = [['abe', 1, 1], ['bcd', 1], ['bde', .86], ['dfe', .66], ['efg', .8], ['fhg', .6], ['ghp', .76], ['gpi', .94], ['ipn', .82], ['npm', .58], ['hjp', .98], ['jqp', .84], ['jkq', 1], ['klq', .7], ['qlm', .5], ['pqm', .64]];
      const tri = (p, c) => `<path d="M${p.map(v => v.join(' ')).join('L')}Z" fill="${c}" stroke="${c}" stroke-width=".5" stroke-linejoin="round"/>`; let g = '', leg = ''; T.forEach(([s, l, o]) => g += tri([...s].map(v => V[v]), o ? '#ff9a1e' : `rgb(${Math.round(236 * l)},${Math.round(244 * l)},${Math.round(255 * (l * .75 + .25))})`));
      for (const x of [62, 77]) leg += tri([[x - 1.6, 90], [x + 2, 90], [x + .6, 106]], '#c9630c') + tri([[x, 101], [x - 12, 109], [x + 4, 109]], '#ff9a1e');
      const e = [[99, 88], [108, 100], [105, 108], [93, 108], [90, 100], [100, 101]], eg = [[0, 1, 5, '#ffcf3a'], [1, 2, 5, '#c07a08'], [2, 3, 5, '#a05f04'], [3, 4, 5, '#e09a12'], [4, 0, 5, '#fff09a']].map(q => tri([e[q[0]], e[q[1]], e[q[2]]], q[3])).join('');
      const [s, sc] = grad(0, 380, [[0, '#0a1038'], [.62, '#2c3f9c'], [.63, '#123a34'], [1, '#04100e']]); let fl = ''; for (let i = -12; i <= 12; i++) fl += `M${300 + i * 34} 238L${300 + i * 130} 380`; for (let i = 0; i < 7; i++) fl += `M0 ${n2(238 + 142 * (i / 6) ** 1.8)}H600`;
      const t = a => tx('QuasarGrid', 'GGSOFT', 268, 170, 292, 62, a); let ex = ''; for (let i = 14; i > 0; i--) ex += `<g transform="translate(${n2(i * .7)} ${i})">${t(`fill="rgb(${120 - i * 5},${40 - i * 2},${10})"`)}</g>`; const [d, c] = grad(108, 170, [[0, '#ffe98a'], [.5, '#ff9a1e'], [1, '#e23a10']]);
      return s + d + bg(sc) + line(fl, '#2aa58c', 1.4, 'opacity=".6"') + '<ellipse cx="140" cy="300" rx="112" ry="17" fill="#020a08" opacity=".7"/>' + at(-14, 48, 2.32, leg + g + eg + tri([[48, 18], [53, 19], [50, 23]], '#111')) + ex + t(`fill="${c}"`) + cap('GOLDEN GOOSE INTERACTIVE', 416, 214, 15, 2.6, '#dfe8ff') + cap('NOW WITH 26 POLYGONS', 416, 354, 14, 3, '#7fe8cf');
    },
    function tude() {
      const k = '#160a24', gr = '#8cf01e', t = a => `<g transform="rotate(-7 410 210)">${tx('Rampage', 'GGSOFT', 236, 252, 334, 92, a)}</g>`, [d, c] = grad(160, 252, [[0, '#fff04a'], [.5, '#ff9a12'], [1, '#f0202a']]);
      let sp = ''; const p = []; for (let i = 0; i < 26; i++) { const a = i * Math.PI / 13, r = i % 2 ? 120 + rnd(i) * 24 : 176 + rnd(i + 5) * 60; p.push([300 + r * 1.5 * Math.cos(a), 190 + r * .92 * Math.sin(a)]); } sp = 'M' + p.map((q, i) => { const r = p[(i + 1) % 26]; return `${i ? '' : n2((q[0] + p[25][0]) / 2) + ' ' + n2((q[1] + p[25][1]) / 2)}Q${n2(q[0])} ${n2(q[1])} ${n2((q[0] + r[0]) / 2)} ${n2((q[1] + r[1]) / 2)}`; }).join('') + 'Z';
      const x = path('M44 24C46 -2 104 -10 116 20L118 30L46 32Z', '#e0202a', `stroke="${k}" stroke-width="5" stroke-linejoin="round"`) + path('M112 18L146 22C150 30 146 34 138 34L116 32Z', '#a01420', `stroke="${k}" stroke-width="5" stroke-linejoin="round"`) + path('M42 34L104 34C106 50 98 58 88 56C80 56 78 48 74 46C70 54 64 58 56 56C46 54 42 46 42 34Z', k, `stroke="${k}" stroke-width="4" stroke-linejoin="round"`) + line('M52 40L62 40M84 40L94 40', '#7fe8ff', 4) + line('M80 118C90 128 102 126 110 114', '#ffd23a', 6);
      return d + bg('#5a22b0') + [0, 1, 2, 3, 4, 5, 6].map(i => path(`M${i * 110 - 60} 0H${i * 110 - 10}L${i * 110 - 90} 380H${i * 110 - 140}Z`, '#4a1896')).join('') + `<g transform="translate(8 10)">${path(sp, k)}</g>` + path(sp, gr, `stroke="${k}" stroke-width="6"`) + at(26, 62, 1.16, mascot({ b: '#fff', sh: '#a9c4f0', beak: '#ff9a12', line: k, lw: 5, noeye: 1, x }), -4) +
        `<g transform="translate(8 10)">${t(outline(k, 22))}</g>` + t(outline(k, 22)) + t(outline('#fff', 11)) + t(`fill="${c}" stroke="${k}" stroke-width="2"`) + `<g transform="rotate(-7 410 290)">${rect(292, 278, 236, 30, k)}${cap('2 MUCH GOOSE!', 410, 300, 20, 3, '#fff04a')}</g>`;
    },
    function cdrom() {
      const [d, c] = grad(142, 210, [[0, '#fffbe0'], [.45, '#ffcf4a'], [.5, '#b06a08'], [1, '#ffe08a']]), [s, sc] = grad(0, 380, [[0, '#01060f'], [1, '#0a4a6e']]), [g, gc] = grad(7, 95, [[0, '#fff6c0'], [.5, '#f0a81a'], [1, '#8a4a04']]), n = id(); let w = ''; for (let i = 0; i < 120; i++) { const a = i * Math.PI / 60, b = a + .06, l = 62 + 26 * Math.cos(2 * a - .8); w += path(`M150 170L${n2(150 + 150 * Math.cos(a))} ${n2(170 + 150 * Math.sin(a))}L${n2(150 + 150 * Math.cos(b))} ${n2(170 + 150 * Math.sin(b))}Z`, `hsl(${i * 9 % 360} 62% ${n2(l)}%)`); }
      const t = a => tx('SundayPaper', 'GGSOFT', 262, 212, 312, 72, a), ci = (r, f, a = '') => `<circle cx="150" cy="170" r="${r}" fill="${f}" ${a}/>`;
      return d + s + g + bg(sc) + `<filter id="${n}"><feGaussianBlur stdDeviation="5"/></filter>` + ci(143, '#000', 'opacity=".5" transform="translate(9 11)"') + clip('<circle cx="150" cy="170" r="140"/>', `<g filter="url(#${n})">${w}</g>`) + ci(139, 'none', 'stroke="#eef6ff" stroke-width="2.5"') + ci(120, 'none', 'stroke="#fff" stroke-width="1" opacity=".5"') +
        `<g opacity=".45">${at(26, 72, 1.86, path(GOOSE, '#000'))}</g>` + at(20, 64, 1.86, path(GOOSE, gc, 'stroke="#fff6c0" stroke-width="1.4"') + '<circle cx="50" cy="20" r="2.7" fill="#3a1c02"/>' + line('M62 70H98M65 77H93M70 84H86', '#6a3804', 3)) +
        path('M40 300C220 330 440 300 566 96C500 270 300 372 40 300Z', '#e02a2a') + path('M40 300C220 324 430 296 566 96C470 280 260 344 40 300Z', '#ff8a5a') + `<g transform="translate(5 6)" opacity=".7">${t('fill="#000"')}</g>` + t(outline('#5a3204', 5)) + t(`fill="${c}"`) + cap('Golden Goose Multimedia', 418, 246, 21, .5, '#fff', 'SundayPaper', 'middle', 'stroke="#03263c" stroke-width="5" stroke-linejoin="round" style="paint-order:stroke"') + cap('256 COLORS  ·  2X SPEED  ·  1 GOOSE', 300, 360, 14, 2, '#9fd8f0') + glint(216, 66, 30);
    },
  ],
  '00s': [
    function beta() {
      const [d, c] = grad(56, 236, [[0, '#7fd4ff'], [.5, '#1c8fe8'], [.51, '#0a6fd0'], [1, '#3ab8ff']]), [e, f] = grad(134, 204, [[0, '#a6e02a'], [1, '#4c9a0a']]), [g, h] = grad(134, 204, [[0, '#5a6470'], [1, '#22282e']]), [m, mc] = grad(238, 330, [[0, '#fff'], [1, '#000']]), n = id();
      const logo = rect(40, 56, 180, 180, c, 38, 'stroke="#0a5cae" stroke-width="2"') + at(30, 58, 1.52, path(GOOSE, '#fff') + '<circle cx="50" cy="20" r="2.8" fill="#0a6fd0"/>' + line('M62 70H98M65 77H93M70 84H86', '#1c8fe8', 3) + line('M64 94L62 107H52M78 94L77 107H67', '#fff', 3.6) + egg(99, 100, 7.4, '#ffd23a')) + path('M46 146V94Q46 62 78 62H182Q214 62 214 94V126Q130 124 46 146Z', '#fff', 'opacity=".34"') + tx('NebulaSoft', 'gg', 248, 204, 132, 70, `fill="${f}"`) + tx('NebulaSoft', 'soft', 388, 204, 176, 70, `fill="${h}"`);
      return d + e + g + m + bg('#fff') + `<radialGradient id="${n}r"><stop offset="0" stop-color="#e2f2fc"/><stop offset="1" stop-color="#fff"/></radialGradient>` + rect(0, 0, 600, 380, `url(#${n}r)`) + `<mask id="${n}"><rect width="600" height="380" fill="${mc}"/><rect width="600" height="239" fill="#000"/></mask><g mask="url(#${n})"><g transform="matrix(1 0 0 -1 0 478)" opacity=".32">${logo}</g></g>` + logo +
        star(530, 88, 46, .86, 18, '#ff7a12') + star(530, 88, 41, .86, 18, '#ff9a2a') + `<g transform="rotate(12 530 88)">${cap('BETA', 530, 96, 22, 1, '#fff')}</g>` + cap('share your eggs.', 392, 230, 15, 0, '#7a848e', 'CommonGround', 'start');
    },
    function y2k() {
      const [d, c] = grad(0, 380, [[0, '#f4f6f8'], [1, '#aab3bb']]), [g, h] = grad(7, 95, [[0, '#ffffff'], [.3, '#c2ccd6'], [.46, '#3c4854'], [.6, '#e8f0f6'], [.8, '#8a98a6'], [1, '#fff']]), or = '#ff5a0a', k = '#1c2228'; let b = d + g + bg(c);
      for (const y of [26, 146, 262, 302, 362]) b += rect(-30, y, 660, 1.2, '#fff'); for (let i = 0; i < 34; i++) b += rect(462 + i * 3.2, 316, .8 + rnd(i) * 1.8, 34, k);
      b += path('M150 40H470A56 56 0 0 1 526 96V104H640V130H500A56 56 0 0 1 444 74V66H150Z', or) + '<ellipse cx="152" cy="180" rx="146" ry="140" fill="#fff"/>' + `<ellipse cx="152" cy="180" rx="138" ry="132" fill="${or}"/><ellipse cx="152" cy="180" rx="112" ry="107" fill="#20262c"/><ellipse cx="152" cy="180" rx="112" ry="107" fill="none" stroke="#fff" stroke-width="3"/>`;
      b += at(38, 88, 1.7, path(GOOSE, '#0a0e12', 'stroke="#0a0e12" stroke-width="7" stroke-linejoin="round"') + path(GOOSE, h, 'stroke="#fff" stroke-width="3.4" stroke-linejoin="round"') + path(GOOSE, h) + '<circle cx="50" cy="20" r="3" fill="#ff5a0a"/>') + `<ellipse cx="104" cy="98" rx="48" ry="16" fill="#fff" opacity=".3" transform="rotate(-24 104 98)"/>` + egg(252, 290, 24, '#ffb21a', 'stroke="#fff" stroke-width="5"') + `<ellipse cx="245" cy="278" rx="7" ry="10" fill="#fff" opacity=".75" transform="rotate(24 245 278)"/>`;
      return b + tx('Megacorp', 'GGSOFT', 312, 214, 256, 50, `fill="${k}"`) + rect(312, 228, 256, 24, or, 12) + cap('GOLDEN:GOOSE_2001', 440, 246, 15, 2, '#fff') + ['+', '+', '+'].map((q, i) => rect(318 + i * 26, 276, 14, 3.4, k) + rect(323.3 + i * 26, 270.7, 3.4, 14, k)).join('') + cap('digital egg system', 312, 341, 14, 0, k, 'CornerOffice', 'start') + `<circle cx="556" cy="280" r="9" fill="none" stroke="${k}" stroke-width="3"/><circle cx="530" cy="280" r="9" fill="${k}"/>`;
    },
    function earbuds() {
      const k = '#0b0b0b', w = '#fff', b0 = mascot({ b: k, beak: k, line: k, lw: 5, noeye: 1, shut: 1 });
      return bg('#b4e61e') + `<ellipse cx="190" cy="352" rx="124" ry="10" fill="#93c20e"/>` + at(78, 26, 1.3, b0 + path('M112 152C136 120 168 104 206 98C200 112 204 118 194 126C200 132 188 142 178 146C176 164 144 178 122 172Z', k) + `<circle cx="88" cy="46" r="7" fill="${w}"/>` + line('M88 50V64', w, 4.5) + line('M88 64C92 110 60 128 84 156C102 176 120 150 150 164', w, 3) + `<g transform="rotate(-14 168 162)">${rect(150, 142, 32, 50, w, 5)}${rect(154, 146, 24, 17, '#9aa4a8', 2)}<circle cx="166" cy="177" r="9" fill="#d5dadc"/><circle cx="166" cy="177" r="3.4" fill="#fff"/></g>`, -5) +
        tx('CommonGround', 'GGsoft', 356, 262, 204, 44, `fill="${w}"`) + cap('1,000 golden eggs', 358, 296, 20, 0, k, 'CommonGround', 'start') + cap('under your wing.', 358, 320, 20, 0, k, 'CommonGround', 'start');
    },
  ],
};

export default function (shot, root) {
  const css = Object.entries(FONTS).map(([n, d]) => `@font-face{font-family:${n};src:url("${pathToFileURL(join(root, '../../fonts/ttf', d, n + '-Bold.ttf')).href}")}`).join('');
  let no = 0;
  for (const [file, keys] of [['ggsoft-goose-40s-70s.png', ['40s', '50s', '60s', '70s']], ['ggsoft-goose-80s-00s.png', ['80s', '90s', '00s']]]) {
    const SW = 130 + 3 * 616, SH = 16 + keys.length * 396; let b = '';
    keys.forEach((k, r) => { b += cap(k, 66, 16 + r * 396 + 206, 44, 0, '#f1ead8', 'CommonGround');
      ERAS[k].forEach((f, i) => { const n = ++no; b += `<g transform="translate(${130 + i * 616} ${16 + r * 396})">${clip(rect(0, 0, W, H, '#000', 6), f())}<circle cx="${W - 20}" cy="20" r="15" fill="#161412"/>${cap(n, W - 20, 25.5, 15, 0, '#fff')}</g>`; }); });
    shot(`<style>${css}body{margin:0;background:#161412}svg{display:block}</style><svg xmlns="http://www.w3.org/2000/svg" width="${SW}" height="${SH}"><rect width="100%" height="100%" fill="#161412"/>${b}</svg>`, SW, SH, join(root, file));
  }
}
