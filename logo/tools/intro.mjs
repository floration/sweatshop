// VHS intro of round 3, concept 7 (Spotlights). Draws every frame and the sound in code, ffmpeg only packs them.
// Three lamps come on, each throws its letters out of focus, they slide together and lock into the logo.
import { spawn, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { once } from 'node:events';
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { root, obj, noise, rng } from './lib.mjs';
import { lay } from './round03/core.mjs';

const out = join(root, 'intro', 'ggsoft-vhs.mp4'), stamp = join(obj, 'intro.hash');
const hash = createHash('sha1').update(readFileSync(new URL(import.meta.url))).digest('hex');
if (existsSync(out) && existsSync(stamp) && readFileSync(stamp, 'utf8') === hash) process.exit(0);
if (spawnSync('ffmpeg', ['-version'], { stdio: 'ignore' }).error) { console.log('No ffmpeg, the intro was skipped.'); process.exit(0); }
mkdirSync(join(root, 'intro'), { recursive: true }); mkdirSync(obj, { recursive: true });

const W = 640, H = 480, N = W * H, FPS = 60, LEN = 8.6, LOCK = 4.0, STOP = 7.35, OFF = STOP + .5, ON = [1.0, 1.5, 2.0];
const COL = ['#E93A52', '#1F9E62', '#3F5BEA'].map(c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16) / 255)), BG = [15 / 255, 13 / 255, 22 / 255];
const cl = (v, a = 0, b = 1) => v < a ? a : v > b ? b : v, ease = t => { t = cl(t); return t < .5 ? 4 * t * t * t : 1 - Math.pow(2 - 2 * t, 3) / 2; };

// ---------- picture ----------
const CX = 320, CY = 212, FLOOR = 300;
const word = lay('GGSOFT', { s: 27, h: 104, gap: -17, w: { G: 114, S: 108, O: 112, F: 98, T: 108 } });
// the strokes of each lamp's letters as rectangles
const RECT = [[], [], []];
word.L.forEach((q, i) => { const h = 13.5; for (const [p, closed] of q.P) { const m = p.length; for (let k = 0; k < (closed ? m : m - 1); k++) { const a = p[k], b = p[(k + 1) % m], v = a[0] === b[0], e0 = !closed && k === 0 ? 0 : h, e1 = !closed && k === m - 2 ? 0 : h, s = Math.sign(v ? b[1] - a[1] : b[0] - a[0]), A = (v ? a[1] : a[0]) - s * e0, B = (v ? b[1] : b[0]) + s * e1, lo = Math.min(A, B), hi = Math.max(A, B); RECT[i % 3].push(v ? [q.x + a[0] - h, lo, q.x + a[0] + h, hi] : [q.x + lo, a[1] - h, q.x + hi, a[1] + h]); } } });

const tmp = new Float32Array(N);
function box(src, w, h, r) { // blurs in place
  r = Math.round(r); if (r < 1) return; const k = 1 / (2 * r + 1);
  for (let y = 0; y < h; y++) { let s = 0; const o = y * w; for (let x = -r; x <= r; x++) s += src[o + cl(x, 0, w - 1)]; for (let x = 0; x < w; x++) { tmp[o + x] = s * k; s += src[o + Math.min(w - 1, x + r + 1)] - src[o + Math.max(0, x - r)]; } }
  for (let x = 0; x < w; x++) { let s = 0; for (let y = -r; y <= r; y++) s += tmp[cl(y, 0, h - 1) * w + x]; for (let y = 0; y < h; y++) { src[y * w + x] = s * k; s += tmp[Math.min(h - 1, y + r + 1) * w + x] - tmp[Math.max(0, y - r) * w + x]; } }
}
const lamp = (i, t) => { const d = t - ON[i]; if (d < 0) return 0; if (d < .3) return [1.3, .1, .8, .05, .5, .9, .4, 1, .8][Math.floor(d * 30)] ?? 1; return 1; };
const layer = [0, 1, 2].map(() => new Float32Array(N)), img = [0, 1, 2].map(() => new Float32Array(N));
const w2 = W / 2, h2 = H / 2, n2 = w2 * h2, glow = [0, 1, 2].map(() => new Float32Array(n2)), ray = [0, 1, 2].map(() => new Float32Array(n2)), wide = [0, 1, 2].map(() => new Float32Array(n2)), rt = new Float32Array(n2);

function scene(t) {
  // the letters creep, then speed up all the way into the lock, and the logo recoils from the hit
  const k = (1 - .2 * cl((t - 1) / 3)) * (1 - Math.pow(cl((t - 2.2) / (LOCK - 2.2)), 3.2)), after = Math.max(0, t - LOCK), kick = t >= LOCK ? Math.exp(-after * 6) : 0, push = 1 + .02 * after + .075 * kick * Math.cos(after * 20), shake = 6 * kick * Math.sin(after * 58), hit = t >= LOCK ? Math.exp(-after * 2.6) : 0, flash = t >= LOCK ? .6 * Math.exp(-after * 13) : 0;
  const I = [0, 1, 2].map(i => lamp(i, t) * (1 - .3 * k));
  for (let i = 0; i < 3; i++) { const L = layer[i]; L.fill(0); if (!I[i]) continue;
    const s = .88 * push * (1 + k * [.12, .42, .2][i]), ox = CX + k * ([-18, 24, 6][i] + 14 * Math.sin(t * 1.3 + i * 2)), oy = CY + shake + k * ([42, -62, -4][i] + 9 * Math.sin(t * 1.7 + i));
    for (const [a, b, c, d] of RECT[i]) { const x0 = ox + (a - word.w / 2) * s, x1 = ox + (c - word.w / 2) * s, y0 = oy + (b - 52) * s, y1 = oy + (d - 52) * s;
      for (let y = Math.max(0, Math.floor(y0)); y < Math.min(H, Math.ceil(y1)); y++) { const cy = Math.min(y + 1, y1) - Math.max(y, y0); for (let x = Math.max(0, Math.floor(x0)); x < Math.min(W, Math.ceil(x1)); x++) { const v = cy * (Math.min(x + 1, x1) - Math.max(x, x0)), j = y * W + x; if (v > L[j]) L[j] = v; } } }
    box(L, W, H, k * 9); box(L, W, H, k * 7); }
  // the logo itself: light on light gets brighter
  const gl = -140 + ease((t - 4.75) / 1.0) * 900, glintOn = t > 4.75 && t < 5.75;
  for (let c = 0; c < 3; c++) { const o = img[c]; for (let j = 0; j < N; j++) { let v = 1; for (let i = 0; i < 3; i++) v *= 1 - COL[i][c] * I[i] * layer[i][j]; o[j] = 1 - v; } }
  if (glintOn) for (let y = 120; y < 300; y++) for (let x = 0; x < W; x++) { const j = y * W + x, m = Math.max(layer[0][j], layer[1][j], layer[2][j]), g = (x + .6 * (y - CY) - gl) / 17, a = m * .85 * Math.exp(-g * g); for (let c = 0; c < 3; c++) img[c][j] += a * (1 - img[c][j]); }
  // glow and light rays, at half size
  for (let c = 0; c < 3; c++) { const a = glow[c], s = img[c], r = ray[c], b = wide[c];
    for (let y = 0; y < h2; y++) for (let x = 0; x < w2; x++) { const j = 2 * y * W + 2 * x; a[y * w2 + x] = (s[j] + s[j + 1] + s[j + W] + s[j + W + 1]) / 4; }
    r.set(a); for (let q = 0; q < 6; q++) { const z = 1 / (1 + .011 * (1 << q)); rt.set(r); for (let y = 0; y < h2; y++) for (let x = 0; x < w2; x++) { const u = cl(w2 / 2 + (x - w2 / 2) * z, 0, w2 - 1.01), v = cl(CY / 2 + (y - CY / 2) * z, 0, h2 - 1.01), ix = u | 0, iy = v | 0, fx = u - ix, fy = v - iy, j = iy * w2 + ix; r[y * w2 + x] = .5 * rt[y * w2 + x] + .5 * ((rt[j] * (1 - fx) + rt[j + 1] * fx) * (1 - fy) + (rt[j + w2] * (1 - fx) + rt[j + w2 + 1] * fx) * fy); } }
    b.set(a); box(a, w2, h2, 4); box(a, w2, h2, 4); box(b, w2, h2, 22); box(b, w2, h2, 22); }
  // beams through haze, about as wide as the letters they throw; the glow stays off the letters, or their colors wash out
  const rk = .22 + .5 * k + 1.15 * hit, beamI = .30 * k + .24 + .2 * hit;
  const S = [[110, -26], [320, -40], [530, -26]], B = S.map(([x, y], i) => { const sweep = k * [.07, -.06, -.07][i] * Math.sin(t * 1.5 + i * 2) + (1 - k) * [.2, .12, -.2][i] * Math.sin(after * .9), aim = Math.atan2(CX + k * [-18, 24, 6][i] - x, CY + k * [42, -62, -4][i] - y) + sweep; return [x, y, Math.sin(aim), Math.cos(aim), I[i] * beamI]; });
  for (let y = 0; y < h2; y++) for (let x = 0; x < w2; x++) { const X = x * 2, Y = y * 2, j = y * w2 + x, hz = .35 + .75 * noise(X / 95 + t * .35, Y / 60 - t * .12) + .45 * noise(X / 34 - t * .5, Y / 26 + t * .2); const add = [0, 0, 0];
    for (let i = 0; i < 3; i++) { const [sx, sy, dx, dy, p] = B[i]; if (!p) continue; const vx = X - sx, vy = Y - sy, al = vx * dx + vy * dy; if (al < 0) continue; const pe = (vx * dy - vy * dx) / (9 + al * .62), v = p * hz * Math.exp(-pe * pe * pe * pe * 2.2) * (2.3 / (1 + al / 85)); for (let c = 0; c < 3; c++) add[c] += v * COL[i][c]; }
    for (let c = 0; c < 3; c++) glow[c][j] = glow[c][j] * .16 + wide[c][j] * (.55 + .9 * hit) + ray[c][j] * rk + add[c]; }
  for (let c = 0; c < 3; c++) { const o = img[c], g = glow[c];
    for (let y = 0; y < H; y++) { const v = Math.min(y / 2, h2 - 1.01), iy = v | 0, fy = v - iy; for (let x = 0; x < W; x++) { const u = Math.min(x / 2, w2 - 1.01), ix = u | 0, fx = u - ix, j = iy * w2 + ix, a = (g[j] * (1 - fx) + g[j + 1] * fx) * (1 - fy) + (g[j + w2] * (1 - fx) + g[j + w2 + 1] * fx) * fy, q = y * W + x, m = Math.max(layer[0][q], layer[1][q], layer[2][q]); o[q] = 1 - (1 - o[q]) * (1 - cl(BG[c] + a * .8 * (1 - .8 * m), 0, .98)); } }    // shiny stage floor
    for (let y = H - 1; y >= FLOOR; y--) { const d = y - FLOOR, f = .5 * Math.max(0, 1 - d / 175) * Math.min(1, d / 5); for (let x = 0; x < W; x++) { const sx = cl(Math.round(x + (1.6 * Math.sin(y * .16 + t * 2.4) + 1.1 * Math.sin(y * .07 - t * 1.7)) * d / 40), 0, W - 1), sy = FLOOR - d; const s = sy > 1 ? (o[sy * W + sx] + o[(sy - 1) * W + sx] + o[(sy + 1) * W + sx]) / 3 : 0; o[y * W + x] = cl(o[y * W + x] * .45 + [.036, .031, .055][c] + s * f); } }
    if (flash > .004) for (let j = 0; j < N; j++) o[j] += (1 - o[j]) * flash * .8;
  }
}

// ---------- tape ----------
const F5 = { P: '1E11111E101010', L: '1010101010101F', A: '0E11111F111111', Y: '11110A04040404', S: '0F10100E01011E', 0: '0E11131519110E', 1: '040C040404040E', 2: '0E11010204081F', 3: '1F02040201110E', ':': '00040400040400', '>': '10181C1E1C1810', ' ': '00000000000000', T: '1F040404040404', O: '0E11111111110E', '#': '1F1F1F1F1F1F1F' };
function osd(Y, text, x0, y0, s, a) { [...text].forEach((ch, n) => { const g = F5[ch]; for (let r = 0; r < 7; r++) { const row = parseInt(g.slice(r * 2, r * 2 + 2), 16); for (let c = 0; c < 5; c++) if (row >> (4 - c) & 1) for (let y = 0; y < s; y++) for (let x = 0; x < s; x++) { const px = x0 + (n * 6 + c) * s + x, py = y0 + r * s + y; Y[py * W + px] += (.95 - Y[py * W + px]) * a; } } }); }
const Yb = new Float32Array(N), Ib = new Float32Array(N), Qb = new Float32Array(N), ln = new Float32Array(W), byte = Buffer.alloc(N * 3); let R;
function tape(t) {
  // things move 60 times a second like on video, the noise changes 30 times, which leaves enough data for the grain
  const seed = Math.floor(t * 30 + .01); R = rng(1988 + seed * 7919);
  // how badly the tape is tracking: at the start, a kick at the lock, and when it is stopped
  const live = t < OFF, bad = !live ? 0 : cl(Math.max(1 - (t - .35) / .5, .42 * Math.exp(-Math.abs(t - LOCK - .05) * 9), .3 * Math.exp(-Math.abs(t - 2.72) * 14), .22 * Math.exp(-Math.abs(t - 6.1) * 12), (t - STOP) / .5));
  const snow = live ? cl(Math.max(.9 - (t - .3) / .35, (t - STOP - .2) * 1.4)) : 0, roll = t < .85 ? Math.round(Math.pow(1 - t / .85, 2) * 900) : t > STOP + .12 ? Math.round(Math.pow(t - STOP - .12, 2) * 2400) : 0;
  const bandY = ((t * 190) % (H + 160)) - 80;
  for (let y = 0; y < H; y++) { const sy = ((y + roll) % (H + 24)); let near = Math.exp(-Math.pow((y - bandY) / 26, 2)), head = y > H - 11 ? (y - H + 11) / 11 : 0;
    const dx = .55 * (R() - .5) + 1.1 * (noise(y / 38, t * 5) - .5) + .9 * Math.sin(y / 90 + t * 2.2) + bad * (46 * (noise(y / 15, seed * 3.7) - .5) + 60 * near * (R() - .3)) + near * 2.4 * (R() - .5) + head * (24 + 22 * noise(y / 3, seed * 1.9)), o = y * W;
    for (let x = 0; x < W; x++) { const u = cl(x + dx, 0, W - 1.01), ix = u | 0, fx = u - ix; let r = .016, g = .016, b = .02; if (live && sy < H) { const j = sy * W + ix; r = img[0][j] * (1 - fx) + img[0][j + 1] * fx; g = img[1][j] * (1 - fx) + img[1][j + 1] * fx; b = img[2][j] * (1 - fx) + img[2][j + 1] * fx; }
      Yb[o + x] = .299 * r + .587 * g + .114 * b; Ib[o + x] = .596 * r - .274 * g - .322 * b; Qb[o + x] = .211 * r - .523 * g + .312 * b; } }
  const show = t < 2.9 ? cl((2.9 - t) / .15) : 0; if (t > .25 && show) { osd(Yb, 'PLAY >', 44, 40, 4, show); osd(Yb, 'SP 0:00:0' + Math.floor(t), 44, 412, 3, show); } if (!live) osd(Yb, 'STOP #', 44, 40, 4, 1);
  // color is far blurrier than brightness, sits a bit to the right and drags down
  for (const [B, amp] of [[Ib, 1.22], [Qb, 1.22]]) { for (let y = 0; y < H; y++) { const o = y * W; for (let p = 0, r = 6; p < 2; p++) { let s = 0; for (let x = -r; x <= r; x++) s += B[o + cl(x, 0, W - 1)]; for (let x = 0; x < W; x++) { ln[x] = s / (2 * r + 1); s += B[o + Math.min(W - 1, x + r + 1)] - B[o + Math.max(0, x - r)]; } for (let x = 0; x < W; x++) B[o + x] = ln[x]; }
      let nz = 0; const lineN = (R() - .5) * .03; for (let x = W - 1; x >= 0; x--) B[o + x] = B[o + Math.max(0, x - 4)] * amp; for (let x = 0; x < W; x++) { nz += (R() - .5) * .034 - nz * .045; B[o + x] += nz * .55 + lineN; } }
    for (let y = H - 1; y > 1; y--) for (let x = 0; x < W; x++) B[y * W + x] = .4 * B[y * W + x] + .35 * B[(y - 1) * W + x] + .25 * B[(y - 2) * W + x]; }
  for (let y = 0; y < H; y++) { const o = y * W; let lp = Yb[o], gn = 0; const near = Math.exp(-Math.pow((y - bandY) / 26, 2)), scan = y & 1 ? .95 : 1.02, vy = (y / H - .5) * 2, fl = 1 + .025 * Math.sin(seed * 2.1) + .02 * (noise(seed * .7, 3) - .5);
    // streaks where the tape lost its coating
    // some long, some short, some only a dark scuff
    let drop = 0; const dropAt = R() < .005 + near * .03 + bad * .12 ? Math.floor(R() * W) : -1, dropTo = R() < .25 ? -.35 : .25 + .6 * R(), fade = .82 + .165 * R(), head = y > H - 11;
    for (let x = 0; x < W; x++) { const v = Yb[o + x]; lp += (v - lp) * .5; ln[x] = lp; }
    let far = ln[0]; for (let x = 0; x < W; x++) { far += (ln[x] - far) * .16; let v = ln[x] + (ln[x] - far) * .42;
      gn = gn * .45 + (R() - .5) * .8; const g = gn * (.24 - .1 * cl(v)); if (x === dropAt) drop = 1; v = v * fl + .028 + g; if (drop > .02) { v += drop * dropTo; drop *= fade; }
      const sn = Math.max(snow, head ? .5 * R() : 0, bad * near * .8); let i = Ib[o + x], q = Qb[o + x]; if (sn > 0) { const s = R(); v = v * (1 - sn) + sn * (s * s * 1.05); i *= 1 - sn; q *= 1 - sn; }
      const vx = (x / W - .5) * 2, vg = 1 - .2 * (vx * vx * vx * vx + vy * vy * vy * vy) - .08 * (vx * vx + vy * vy); v *= vg * scan; i *= vg; q *= vg;
      const j = (o + x) * 3; byte[j] = cl(v + .956 * i + .621 * q) * 255; byte[j + 1] = cl(v - .272 * i - .647 * q) * 255; byte[j + 2] = cl(v - 1.106 * i + 1.703 * q + .012) * 255; } }
}

// ---------- sound: one note per lamp, together they are the chord ----------
function sound() {
  const SR = 48000, n = Math.floor(LEN * SR), dry = [new Float32Array(n), new Float32Array(n)], r = rng(7), TAU = Math.PI * 2;
  const saw = p => 2 * (p - Math.floor(p)) - 1;
  const pad = (hz, t0, t1, amp, cut, pan) => { const ph = [r(), r(), r()], det = [.996, 1, 1.0045]; let a = 0, b = 0, c = 0, d = 0; for (let i = Math.floor(t0 * SR); i < Math.min(n, t1 * SR); i++) { const t = i / SR, k = 1 - Math.exp(-TAU * cut(t) / SR), g = amp * cl((t - t0) * 30) * cl((t1 - t) * 3); let l = 0, m = 0; for (let v = 0; v < 3; v++) { ph[v] += hz * det[v] / SR; const s = saw(ph[v]); l += s * [1, .7, .3][v]; m += s * [.3, .7, 1][v]; } a += (l - a) * k; b += (a - b) * k; c += (m - c) * k; d += (c - d) * k; dry[0][i] += b * g * (1 - pan * .5); dry[1][i] += d * g * (1 + pan * .5); } };
  const bell = (hz, t0, amp, pan) => { for (let i = Math.floor(t0 * SR); i < Math.min(n, (t0 + 3) * SR); i++) { const t = i / SR - t0, s = Math.sin(TAU * hz * t + 2.6 * Math.exp(-t * 5) * Math.sin(TAU * hz * 3.5 * t)) * Math.exp(-t * 1.9) * amp * cl(t * 400); dry[0][i] += s * (1 - pan); dry[1][i] += s * (1 + pan); } };
  const boom = (t0, amp, f0, f1, dec, click, ping = 1870) => { let p = 0, lp = 0; for (let i = Math.floor(t0 * SR); i < Math.min(n, (t0 + 2) * SR); i++) { const t = i / SR - t0; p += (f1 + (f0 - f1) * Math.exp(-t * 26)) / SR; lp += ((r() * 2 - 1) - lp) * .3; const s = amp * (Math.sin(TAU * p) * Math.exp(-t * dec) + lp * click * Math.exp(-t * 55) + click * .22 * Math.sin(TAU * ping * t) * Math.exp(-t * 38)); dry[0][i] += s; dry[1][i] += s; } };
  // bright enough that a laptop or phone, which plays nothing under 200 Hz, still has the chord
  const rise = t => t < LOCK ? 850 + 3600 * Math.pow(cl((t - 2.2) / 1.8), 2.4) : 850;
  [[73.42, -.5], [110, 0], [185, .5]].forEach(([hz, pan], i) => { boom(ON[i], .55, 150, 58, 13, 1.1, [1870, 1490, 2290][i]); pad(hz, ON[i] + .03, LOCK, .105, rise, pan); pad(hz * 2, ON[i] + .03, LOCK, .07, rise, -pan); pad(hz * 4, ON[i] + .03, LOCK, .035, rise, pan); });
  { let lp = 0; for (let i = Math.floor(2.5 * SR); i < LOCK * SR; i++) { const k = Math.pow((i / SR - 2.5) / 1.5, 3); lp += ((r() * 2 - 1) - lp) * (.03 + .3 * k); dry[0][i] += lp * k * .4; dry[1][i] += lp * k * .4; } }
  boom(LOCK, .7, 220, 55, 3.4, 1.6); const fall = t => 1100 + 5200 * Math.exp(-(t - LOCK) * 1.1);
  [[36.71, 0, .06], [73.42, -.2, .085], [146.83, -.4, .08], [220, .5, .075], [293.66, -.6, .07], [369.99, .6, .07], [440, -.3, .05], [659.26, .3, .035], [739.99, 0, .03]].forEach(([hz, pan, a]) => pad(hz, LOCK, LEN, a, fall, pan));
  [[587.33, 0, .12, -.4], [880, .17, .11, .3], [1479.98, .34, .1, -.2], [1318.51, .75, .07, .4], [1174.66, 1.0, .08, 0]].forEach(([hz, d, a, p]) => bell(hz, LOCK + d, a, p));
  // room
  const wet = dry.map((x, ch) => { const o = new Float32Array(n); for (const [d, g] of [[1687, .8], [1931, .79], [2293, .775], [2677, .76]]) { const D = d + ch * 37, b = new Float32Array(D); let q = 0, lp = 0; for (let i = 0; i < n; i++) { const y = b[q]; lp += (y - lp) * .45; b[q] = x[i] + lp * g; o[i] += y * .25; q = (q + 1) % D; } } for (const d of [347, 113]) { const D = d + ch * 11, b = new Float32Array(D); let q = 0; for (let i = 0; i < n; i++) { const y = b[q], v = o[i] + y * .6; b[q] = v; o[i] = y - v * .6; q = (q + 1) % D; } } return o; });
  // the tape: wow and flutter, dull top end, hiss, hum, and the motor stopping
  const pcm = Buffer.alloc(44 + n * 4), lp = [0, 0], l2 = [0, 0]; let hs = 0, peak = 0; const mix = [new Float32Array(n), new Float32Array(n)];
  for (let i = 0; i < n; i++) { const t = i / SR, s = Math.max(0, t - STOP), T = s ? STOP + (s < .55 ? s - s * s / 1.1 : .275) : t, pos = cl((T + .0011 * Math.sin(TAU * .8 * t) + .00016 * Math.sin(TAU * 6.7 * t)) * SR, 0, n - 2), j = pos | 0, fr = pos - j, g = s ? cl(1 - s / .5) : 1;
    const sn = t < .8 ? cl((.72 - t) * 7) * cl(t * 60) : 0, u = t - OFF, clunk = u > 0 ? .3 * Math.sin(TAU * 140 * u) * Math.exp(-u * 32) + .3 * (r() - .5) * Math.exp(-u * 70) : 0; // the deck lets go of the tape
 for (let c = 0; c < 2; c++) { const a = dry[c], b = wet[c]; let v = (a[j] * (1 - fr) + a[j + 1] * fr + .34 * (b[j] * (1 - fr) + b[j + 1] * fr)) * g; lp[c] += (Math.tanh(v * 1.5) - lp[c]) * .62; l2[c] += (lp[c] - l2[c]) * .7; const w = r() * 2 - 1, h = w - hs; hs = w; const on = u < 0 ? 1 : 0; mix[c][i] = l2[c] + clunk + on * (h * .0085 + .006 * Math.sin(TAU * 60 * t) + .003 * Math.sin(TAU * 180 * t)) + sn * w * .13; peak = Math.max(peak, Math.abs(mix[c][i])); } }
  for (let i = 0; i < n; i++) for (let c = 0; c < 2; c++) pcm.writeInt16LE(Math.round(mix[c][i] / peak * .85 * 32767), 44 + i * 4 + c * 2);
  pcm.write('RIFF', 0); pcm.writeUInt32LE(36 + n * 4, 4); pcm.write('WAVEfmt ', 8); pcm.writeUInt32LE(16, 16); pcm.writeUInt16LE(1, 20); pcm.writeUInt16LE(2, 22); pcm.writeUInt32LE(SR, 24); pcm.writeUInt32LE(SR * 4, 28); pcm.writeUInt16LE(4, 32); pcm.writeUInt16LE(16, 34); pcm.write('data', 36); pcm.writeUInt32LE(n * 4, 40);
  writeFileSync(join(obj, 'intro.wav'), pcm);
}

sound();
// how loud it is, all of it and only what small speakers can play
const level = file => { const b = readFileSync(file), n = (b.length - 44) / 4, part = (t0, t1) => { let lp = 0, l2 = 0, a = 0, h = 0, m = 0; const k = 1 - Math.exp(-2 * Math.PI * 200 / 48000); for (let i = Math.floor(t0 * 48000); i < Math.min(n, t1 * 48000); i++, m++) { const v = (b.readInt16LE(44 + i * 4) + b.readInt16LE(46 + i * 4)) / 65536; lp += (v - lp) * k; const x = v - lp; l2 += (x - l2) * k; a += v * v; h += (x - l2) ** 2; } const db = v => (10 * Math.log10(v / m)).toFixed(1); return `${db(a)} / ${db(h)} dB`; }; return `lamps ${part(1, 4)}, logo ${part(4, 7)}`; };
console.log('sound, all / above 200 Hz: ' + level(join(obj, 'intro.wav')) + (existsSync(join(obj, 'intro-v1.wav')) ? '   before: ' + level(join(obj, 'intro-v1.wav')) : ''));
const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', `${W}x${H}`, '-r', String(FPS), '-i', '-', '-i', join(obj, 'intro.wav'), '-c:v', 'ffv1', '-c:a', 'copy', join(obj, 'intro.mkv')], { stdio: ['pipe', 'inherit', 'inherit'] });
const done = once(ff, 'close');
// The very first frame is the finished logo, a leftover on the tape. Discord and others use it as the preview picture.
for (let i = 0; i < Math.round(LEN * FPS); i++) { const t = i ? i / FPS : 6.6; scene(t); tape(t); if (!ff.stdin.write(Buffer.from(byte))) await once(ff.stdin, 'drain'); }
ff.stdin.end(); const [code] = await done; if (code) { console.log('FAILED intro'); process.exit(1); }
// two passes, so the grain gets its share everywhere and the file still fits under Discord's 8 MB
for (const pass of [1, 2]) { const r = spawnSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', join(obj, 'intro.mkv'), '-vf', 'scale=960:720:flags=bicubic,format=yuv420p', '-c:v', 'libx264', '-preset', 'slow', '-tune', 'grain', '-b:v', '6700k', '-maxrate', '14000k', '-bufsize', '14000k', '-threads', '6', '-pass', String(pass), '-passlogfile', join(obj, 'intro-pass'), ...(pass === 1 ? ['-an', '-f', 'null', '-'] : ['-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', out])], { stdio: 'inherit' }); if (r.status) { console.log('FAILED intro'); process.exit(1); } }
// frames and sound to look at while working
spawnSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', out, '-filter_complex', '[0:a]asplit[a][b];[a]showwavespic=s=1600x300[w];[b]showspectrumpic=s=1600x500:legend=0:stop=12000,scale=1600:500[s];[w][s]vstack', '-frames:v', '1', join(obj, 'intro-sound.png')], { stdio: 'inherit' });
spawnSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', out, '-vf', "select='not(mod(n,21))',scale=480:-1,tile=5x5", '-frames:v', '1', join(obj, 'intro-frames.png')], { stdio: 'inherit' });
spawnSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', out, '-vf', "select='between(n,228,266)*not(mod(n,2))',scale=480:-1,tile=5x4", '-frames:v', '1', join(obj, 'intro-lock.png')], { stdio: 'inherit' });
spawnSync('ffmpeg', ['-y', '-loglevel', 'error', '-ss', '6.6', '-i', out, '-frames:v', '1', join(root, 'intro', 'ggsoft-vhs-still.png')], { stdio: 'inherit' });
writeFileSync(stamp, hash); console.log('wrote intro');
