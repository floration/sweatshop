// The Spotlights intro without the tape: same animation as intro.mjs, drawn sharp at 1440x1080, with a clean sound.
// No static, grain, color bleed, scan lines, on-screen text, hiss or wobble. It fades in and out instead.
import { spawn, spawnSync } from 'node:child_process';
import { createHash } from 'node:crypto';
import { once } from 'node:events';
import { existsSync, mkdirSync, readFileSync, writeFileSync } from 'node:fs';
import { join } from 'node:path';
import { root, obj, noise, rng } from './lib.mjs';
import { lay } from './round03/core.mjs';

const out = join(root, 'intro', 'ggsoft-clean.mp4'), still = join(root, 'intro', 'ggsoft-clean-still.png'), stamp = join(obj, 'intro-clean.hash');
const hash = createHash('sha1').update(readFileSync(new URL(import.meta.url))).digest('hex');
if (existsSync(out) && existsSync(stamp) && readFileSync(stamp, 'utf8') === hash) process.exit(0);
if (spawnSync('ffmpeg', ['-version'], { stdio: 'ignore' }).error) { console.log('No ffmpeg, the clean intro was skipped.'); process.exit(0); }
mkdirSync(join(root, 'intro'), { recursive: true }); mkdirSync(obj, { recursive: true });

// Everything is laid out in the 640x480 units of intro.mjs, Z makes it bigger. The clock is the same too, it only starts later.
const Z = 2.25, W = 640 * Z, H = 480 * Z, N = W * H, FPS = 60, FROM = .75, FADE = 7.5, END = 8.4, LOCK = 4.0, ON = [1.0, 1.5, 2.0];
const COL = ['#E93A52', '#1F9E62', '#3F5BEA'].map(c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16) / 255)), BG = [15 / 255, 13 / 255, 22 / 255];
const cl = (v, a = 0, b = 1) => v < a ? a : v > b ? b : v, ease = t => { t = cl(t); return t < .5 ? 4 * t * t * t : 1 - Math.pow(2 - 2 * t, 3) / 2; };

// ---------- picture ----------
const CX = 320, CY = 212, FLOOR = 300;
const word = lay('GGSOFT', { s: 27, h: 104, gap: -17, w: { G: 114, S: 108, O: 112, F: 98, T: 108 } });
// the strokes of each lamp's letters as rectangles
const RECT = [[], [], []];
word.L.forEach((q, i) => { const h = 13.5; for (const [p, closed] of q.P) { const m = p.length; for (let k = 0; k < (closed ? m : m - 1); k++) { const a = p[k], b = p[(k + 1) % m], v = a[0] === b[0], e0 = !closed && k === 0 ? 0 : h, e1 = !closed && k === m - 2 ? 0 : h, s = Math.sign(v ? b[1] - a[1] : b[0] - a[0]), A = (v ? a[1] : a[0]) - s * e0, B = (v ? b[1] : b[0]) + s * e1, lo = Math.min(A, B), hi = Math.max(A, B); RECT[i % 3].push(v ? [q.x + a[0] - h, lo, q.x + a[0] + h, hi] : [q.x + lo, a[1] - h, q.x + hi, a[1] + h]); } } });
// where one stroke only touches another it goes in a little, or a hairline shows between them
for (const L of RECT) for (const r of L) for (const s of L) { if (r === s) continue; const near = (a, b) => Math.abs(a - b) < .01;
  if (r[0] >= s[0] - .01 && r[2] <= s[2] + .01) { if (near(r[1], s[3])) r[1] -= 3; else if (near(r[3], s[1])) r[3] += 3; }
  if (r[1] >= s[1] - .01 && r[3] <= s[3] + .01) { if (near(r[0], s[2])) r[0] -= 3; else if (near(r[2], s[0])) r[2] += 3; } }

const tmp = new Float32Array(N);
function box(src, w, h, r) { // blurs in place, a fraction of a pixel counts too, so focusing is smooth
  if (r < .05) return; const R = Math.floor(r), f = r - R, k = 1 / (2 * r + 1);
  for (let y = 0; y < h; y++) { let s = 0; const o = y * w; for (let x = -R; x <= R; x++) s += src[o + cl(x, 0, w - 1)]; for (let x = 0; x < w; x++) { const a = src[o + Math.min(w - 1, x + R + 1)]; tmp[o + x] = (s + f * (a + src[o + Math.max(0, x - R - 1)])) * k; s += a - src[o + Math.max(0, x - R)]; } }
  for (let x = 0; x < w; x++) { let s = 0; for (let y = -R; y <= R; y++) s += tmp[cl(y, 0, h - 1) * w + x]; for (let y = 0; y < h; y++) { const a = tmp[Math.min(h - 1, y + R + 1) * w + x]; src[y * w + x] = (s + f * (a + tmp[Math.max(0, y - R - 1) * w + x])) * k; s += a - tmp[Math.max(0, y - R) * w + x]; } }
}
const lamp = (i, t) => { const d = t - ON[i]; if (d < 0) return 0; if (d < .3) return [1.3, .1, .8, .05, .5, .9, .4, 1, .8][Math.floor(d * 30)] ?? 1; return 1; };
const layer = [0, 1, 2].map(() => new Float32Array(N)), img = [0, 1, 2].map(() => new Float32Array(N)), mask = new Float32Array(N);
// glow, rays and beams are soft, a quarter of the size is plenty
const Q = 4, w2 = W / Q, h2 = H / Q, n2 = w2 * h2, U = Q / Z, G = U / 2, glow = [0, 1, 2].map(() => new Float32Array(n2)), ray = [0, 1, 2].map(() => new Float32Array(n2)), wide = [0, 1, 2].map(() => new Float32Array(n2)), rt = new Float32Array(n2);

function scene(t) {
  const k = (1 - .2 * cl((t - 1) / 3)) * (1 - Math.pow(cl((t - 2.2) / (LOCK - 2.2)), 3.2)), after = Math.max(0, t - LOCK), kick = t >= LOCK ? Math.exp(-after * 6) : 0, push = 1 + .02 * after + .075 * kick * Math.cos(after * 20), shake = 6 * kick * Math.sin(after * 58), hit = t >= LOCK ? Math.exp(-after * 2.6) : 0, flash = t >= LOCK ? .6 * Math.exp(-after * 13) : 0;
  const I = [0, 1, 2].map(i => lamp(i, t) * (1 - .3 * k));
  for (let i = 0; i < 3; i++) { const L = layer[i]; L.fill(0); if (!I[i]) continue;
    const s = .88 * push * (1 + k * [.12, .42, .2][i]), ox = CX + k * ([-18, 24, 6][i] + 14 * Math.sin(t * 1.3 + i * 2)), oy = CY + shake + k * ([42, -62, -4][i] + 9 * Math.sin(t * 1.7 + i));
    for (const [a, b, c, d] of RECT[i]) { const x0 = Z * (ox + (a - word.w / 2) * s), x1 = Z * (ox + (c - word.w / 2) * s), y0 = Z * (oy + (b - 52) * s), y1 = Z * (oy + (d - 52) * s);
      for (let y = Math.max(0, Math.floor(y0)); y < Math.min(H, Math.ceil(y1)); y++) { const cy = Math.min(y + 1, y1) - Math.max(y, y0); for (let x = Math.max(0, Math.floor(x0)); x < Math.min(W, Math.ceil(x1)); x++) { const v = cy * (Math.min(x + 1, x1) - Math.max(x, x0)), j = y * W + x; if (v > L[j]) L[j] = v; } } }
    box(L, W, H, k * 9 * Z); box(L, W, H, k * 7 * Z); }
  for (let j = 0; j < N; j++) mask[j] = Math.min(1, Math.max(layer[0][j] * I[0], layer[1][j] * I[1], layer[2][j] * I[2]));
  // the logo itself: light on light gets brighter
  const gl = -140 + ease((t - 4.75) / 1.0) * 900, glintOn = t > 4.75 && t < 5.75;
  for (let c = 0; c < 3; c++) { const o = img[c]; for (let j = 0; j < N; j++) { let v = 1; for (let i = 0; i < 3; i++) v *= 1 - COL[i][c] * I[i] * layer[i][j]; o[j] = 1 - v; } }
  if (glintOn) for (let y = Math.round(120 * Z); y < 300 * Z; y++) for (let x = 0; x < W; x++) { const j = y * W + x, m = mask[j]; if (!m) continue; const g = (x / Z + .6 * (y / Z - CY) - gl) / 17, a = m * .85 * Math.exp(-g * g); for (let c = 0; c < 3; c++) img[c][j] += a * (1 - img[c][j]); }
  // glow and light rays
  const cy2 = CY / U;
  for (let c = 0; c < 3; c++) { const a = glow[c], s = img[c], r = ray[c], b = wide[c];
    for (let y = 0; y < h2; y++) for (let x = 0; x < w2; x++) { let v = 0; for (let q = 0; q < Q; q++) { const j = (Q * y + q) * W + Q * x; for (let p = 0; p < Q; p++) v += s[j + p]; } a[y * w2 + x] = v / (Q * Q); }
    r.set(a); for (let q = 0; q < 6; q++) { const z = 1 / (1 + .011 * (1 << q)); rt.set(r); for (let y = 0; y < h2; y++) for (let x = 0; x < w2; x++) { const u = cl(w2 / 2 + (x - w2 / 2) * z, 0, w2 - 1.01), v = cl(cy2 + (y - cy2) * z, 0, h2 - 1.01), ix = u | 0, iy = v | 0, fx = u - ix, fy = v - iy, j = iy * w2 + ix; r[y * w2 + x] = .5 * rt[y * w2 + x] + .5 * ((rt[j] * (1 - fx) + rt[j + 1] * fx) * (1 - fy) + (rt[j + w2] * (1 - fx) + rt[j + w2 + 1] * fx) * fy); } }
    box(r, w2, h2, 9 / U); box(r, w2, h2, 9 / U);
    b.set(a); box(a, w2, h2, 8 / U); box(a, w2, h2, 8 / U); box(b, w2, h2, 44 / U); box(b, w2, h2, 44 / U); }
  // beams through haze, about as wide as the letters they throw
  const rk = .22 + .5 * k + 1.15 * hit, beamI = .30 * k + .24 + .2 * hit;
  const S = [[110, -26], [320, -40], [530, -26]], B = S.map(([x, y], i) => { const sweep = k * [.07, -.06, -.07][i] * Math.sin(t * 1.5 + i * 2) + (1 - k) * [.2, .12, -.2][i] * Math.sin(after * .9), aim = Math.atan2(CX + k * [-18, 24, 6][i] - x, CY + k * [42, -62, -4][i] - y) + sweep; return [x, y, Math.sin(aim), Math.cos(aim), I[i] * beamI]; });
  for (let y = 0; y < h2; y++) for (let x = 0; x < w2; x++) { const X = x * U + G, Y = y * U + G, j = y * w2 + x, hz = .35 + .75 * noise(X / 95 + t * .35, Y / 60 - t * .12) + .45 * noise(X / 34 - t * .5, Y / 26 + t * .2); const add = [0, 0, 0];
    for (let i = 0; i < 3; i++) { const [sx, sy, dx, dy, p] = B[i]; if (!p) continue; const vx = X - sx, vy = Y - sy, al = vx * dx + vy * dy; if (al < 0) continue; const pe = (vx * dy - vy * dx) / (9 + al * .62), v = p * hz * Math.exp(-pe * pe * pe * pe * 2.2) * (2.3 / (1 + al / 85)); for (let c = 0; c < 3; c++) add[c] += v * COL[i][c]; }
    for (let c = 0; c < 3; c++) glow[c][j] = glow[c][j] * .16 + wide[c][j] * (.55 + .9 * hit) + ray[c][j] * rk + add[c]; }
  const F = Math.round(FLOOR * Z);
  for (let c = 0; c < 3; c++) { const o = img[c], g = glow[c];
    for (let y = 0; y < H; y++) { const v = cl((y + .5) / Q - .5, 0, h2 - 1.01), iy = v | 0, fy = v - iy; for (let x = 0; x < W; x++) { const u = cl((x + .5) / Q - .5, 0, w2 - 1.01), ix = u | 0, fx = u - ix, j = iy * w2 + ix, a = (g[j] * (1 - fx) + g[j + 1] * fx) * (1 - fy) + (g[j + w2] * (1 - fx) + g[j + w2 + 1] * fx) * fy, q = y * W + x; o[q] = 1 - (1 - o[q]) * (1 - cl((BG[c] + a * .8) * (1 - .96 * mask[q]), 0, .98)); } }
    // shiny stage floor, the reflection gets softer further down
    for (let y = H - 1; y >= F; y--) { const d = (y - F) / Z, Y = y / Z, f = .5 * Math.max(0, 1 - d / 175) * Math.min(1, d / 5), sh = (1.6 * Math.sin(Y * .16 + t * 2.4) + 1.1 * Math.sin(Y * .07 - t * 1.7)) * d / 110 * Z, sy = 2 * F - y, st = 1 + d / 30; for (let x = 0; x < W; x++) { const u = cl(x + sh, 0, W - 1.01), ix = u | 0, fx = u - ix; let s = 0; for (let q = -2; q <= 2; q++) { const j = cl(Math.round(sy + q * st), 0, F - 1) * W + ix; s += o[j] * (1 - fx) + o[j + 1] * fx; } const p = y * W + x; o[p] = cl(o[p] * .45 + [.036, .031, .055][c] + s / 5 * f); } }
    if (flash > .004) for (let j = 0; j < N; j++) o[j] += (1 - o[j]) * flash * .8;
  }
}

// Half a step of noise when rounding, far too little to see, but without it the dark glow turns into rings.
const byte = Buffer.alloc(N * 3), dither = new Float32Array(65536), dr = rng(5); for (let i = 0; i < 65536; i++) dither[i] = dr() + dr() - .5;
function pack(t) {
  const f = 255 * ease((t - FROM) / .25) * (1 - ease((t - FADE) / (END - .1 - FADE)));
  for (let c = 0; c < 3; c++) { const o = img[c]; for (let j = 0; j < N; j++) { const v = o[j] * f; byte[j * 3 + c] = v <= 0 ? 0 : cl(v + dither[(j * 7 + c * 21001) & 65535], 0, 255); } }
}

// ---------- sound: the notes of intro.mjs, straight from the desk ----------
function sound() {
  const SR = 48000, n = Math.floor(END * SR), dry = [new Float32Array(n), new Float32Array(n)], r = rng(7), TAU = Math.PI * 2;
  const saw = p => 2 * (p - Math.floor(p)) - 1;
  const pad = (hz, t0, t1, amp, cut, pan) => { const ph = [r(), r(), r()], det = [.996, 1, 1.0045]; let a = 0, b = 0, c = 0, d = 0; for (let i = Math.floor(t0 * SR); i < Math.min(n, t1 * SR); i++) { const t = i / SR, k = 1 - Math.exp(-TAU * cut(t) / SR), g = amp * cl((t - t0) * 30) * cl((t1 - t) * 3); let l = 0, m = 0; for (let v = 0; v < 3; v++) { ph[v] += hz * det[v] / SR; const s = saw(ph[v]); l += s * [1, .7, .3][v]; m += s * [.3, .7, 1][v]; } a += (l - a) * k; b += (a - b) * k; c += (m - c) * k; d += (c - d) * k; dry[0][i] += b * g * (1 - pan * .5); dry[1][i] += d * g * (1 + pan * .5); } };
  const bell = (hz, t0, amp, pan) => { for (let i = Math.floor(t0 * SR); i < Math.min(n, (t0 + 3) * SR); i++) { const t = i / SR - t0, s = Math.sin(TAU * hz * t + 2.6 * Math.exp(-t * 5) * Math.sin(TAU * hz * 3.5 * t)) * Math.exp(-t * 1.9) * amp * cl(t * 400); dry[0][i] += s * (1 - pan); dry[1][i] += s * (1 + pan); } };
  const boom = (t0, amp, f0, f1, dec, click, ping = 1870) => { let p = 0, lp = 0; for (let i = Math.floor(t0 * SR); i < Math.min(n, (t0 + 2) * SR); i++) { const t = i / SR - t0; p += (f1 + (f0 - f1) * Math.exp(-t * 26)) / SR; lp += ((r() * 2 - 1) - lp) * .3; const s = amp * (Math.sin(TAU * p) * Math.exp(-t * dec) + lp * click * Math.exp(-t * 55) + click * .22 * Math.sin(TAU * ping * t) * Math.exp(-t * 38)); dry[0][i] += s; dry[1][i] += s; } };
  const rise = t => t < LOCK ? 850 + 3600 * Math.pow(cl((t - 2.2) / 1.8), 2.4) : 850;
  [[73.42, -.5], [110, 0], [185, .5]].forEach(([hz, pan], i) => { boom(ON[i], .55, 150, 58, 13, 1.1, [1870, 1490, 2290][i]); pad(hz, ON[i] + .03, LOCK, .105, rise, pan); pad(hz * 2, ON[i] + .03, LOCK, .07, rise, -pan); pad(hz * 4, ON[i] + .03, LOCK, .035, rise, pan); });
  { let lp = 0; for (let i = Math.floor(2.5 * SR); i < LOCK * SR; i++) { const k = Math.pow((i / SR - 2.5) / 1.5, 3); lp += ((r() * 2 - 1) - lp) * (.03 + .3 * k); dry[0][i] += lp * k * .4; dry[1][i] += lp * k * .4; } }
  boom(LOCK, .7, 220, 55, 3.4, 1.6); const fall = t => 1100 + 5200 * Math.exp(-(t - LOCK) * 1.1);
  [[36.71, 0, .06], [73.42, -.2, .085], [146.83, -.4, .08], [220, .5, .075], [293.66, -.6, .07], [369.99, .6, .07], [440, -.3, .05], [659.26, .3, .035], [739.99, 0, .03]].forEach(([hz, pan, a]) => pad(hz, LOCK, END, a, fall, pan));
  [[587.33, 0, .12, -.4], [880, .17, .11, .3], [1479.98, .34, .1, -.2], [1318.51, .75, .07, .4], [1174.66, 1.0, .08, 0]].forEach(([hz, d, a, p]) => bell(hz, LOCK + d, a, p));
  // room
  const wet = dry.map((x, ch) => { const o = new Float32Array(n); for (const [d, g] of [[1687, .8], [1931, .79], [2293, .775], [2677, .76]]) { const D = d + ch * 37, b = new Float32Array(D); let q = 0, lp = 0; for (let i = 0; i < n; i++) { const y = b[q]; lp += (y - lp) * .45; b[q] = x[i] + lp * g; o[i] += y * .25; q = (q + 1) % D; } } for (const d of [347, 113]) { const D = d + ch * 11, b = new Float32Array(D); let q = 0; for (let i = 0; i < n; i++) { const y = b[q], v = o[i] + y * .6; b[q] = v; o[i] = y - v * .6; q = (q + 1) % D; } } return o; });
  const from = Math.floor(FROM * SR), m = n - from, pcm = Buffer.alloc(44 + m * 4), mix = [new Float32Array(m), new Float32Array(m)]; let peak = 0;
  for (let i = 0; i < m; i++) { const t = (i + from) / SR, g = 1 - ease((t - FADE + .2) / (END - FADE + .15)); for (let c = 0; c < 2; c++) { const v = Math.tanh((dry[c][i + from] + .34 * wet[c][i + from]) * 1.2) * g * cl((m - i) / 480); mix[c][i] = v; peak = Math.max(peak, Math.abs(v)); } }
  for (let i = 0; i < m; i++) for (let c = 0; c < 2; c++) pcm.writeInt16LE(Math.round(mix[c][i] / peak * .85 * 32767), 44 + i * 4 + c * 2);
  pcm.write('RIFF', 0); pcm.writeUInt32LE(36 + m * 4, 4); pcm.write('WAVEfmt ', 8); pcm.writeUInt32LE(16, 16); pcm.writeUInt16LE(1, 20); pcm.writeUInt16LE(2, 22); pcm.writeUInt32LE(SR, 24); pcm.writeUInt32LE(SR * 4, 28); pcm.writeUInt16LE(4, 32); pcm.writeUInt16LE(16, 34); pcm.write('data', 36); pcm.writeUInt32LE(m * 4, 40);
  writeFileSync(join(obj, 'intro-clean.wav'), pcm);
}

sound();
const raw = ['-f', 'rawvideo', '-pix_fmt', 'rgb24', '-s', `${W}x${H}`];
const fail = () => { console.log('FAILED clean intro'); process.exit(1); };
// the picture is taken before any video compression
scene(6.6); pack(6.6); if (spawnSync('ffmpeg', ['-y', '-loglevel', 'error', ...raw, '-i', '-', '-frames:v', '1', still], { input: byte, stdio: ['pipe', 'inherit', 'inherit'] }).status) fail();
const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', ...raw, '-r', String(FPS), '-i', '-', '-i', join(obj, 'intro-clean.wav'), '-vf', 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-c:v', 'libx264', '-preset', 'slow', '-crf', '15', '-maxrate', '6500k', '-bufsize', '6500k', '-aq-mode', '3', '-threads', '6', '-c:a', 'aac', '-b:a', '192k', '-movflags', '+faststart', out], { stdio: ['pipe', 'inherit', 'inherit'] });
const done = once(ff, 'close');
for (let i = 0; i < Math.round((END - FROM) * FPS); i++) { const t = FROM + i / FPS; scene(t); pack(t); if (!ff.stdin.write(Buffer.from(byte))) await once(ff.stdin, 'drain'); }
ff.stdin.end(); const [code] = await done; if (code) fail();
// frames to look at while working
spawnSync('ffmpeg', ['-y', '-loglevel', 'error', '-i', out, '-vf', "select='not(mod(n,19))',scale=480:-1,tile=5x5", '-frames:v', '1', join(obj, 'intro-clean-frames.png')], { stdio: 'inherit' });
spawnSync('ffmpeg', ['-y', '-loglevel', 'error', '-ss', '3.4', '-i', out, '-frames:v', '1', join(obj, 'intro-clean-hit.png')], { stdio: 'inherit' });
writeFileSync(stamp, hash); console.log('wrote clean intro');
