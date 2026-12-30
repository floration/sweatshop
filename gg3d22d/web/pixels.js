// From rendered picture to finished sprite: palette, cleanup, lines, touch-ups, shadow and backdrop, in that order.
import { applyPalette, applyOutline, snapColor, palIndex } from './encode.js';
import { bayer } from './post.js';
import { applyTouch } from './touch.js';
import { blur, softPx } from './maps.js';

const copy = i => new ImageData(new Uint8ClampedArray(i.data), i.width, i.height);
const near = (pal, r, g, b) => pal ? pal.colors[palIndex(pal, r | 0, g | 0, b | 0)] : [r, g, b];
export function toCanvas(img, c) { // art pixels -> sprite pixels
  const s = document.createElement('canvas'); s.width = img.width; s.height = img.height; s.getContext('2d').putImageData(img, 0, 0); if (c.ps === 1) return s;
  const b = document.createElement('canvas'); b.width = img.width * c.ps; b.height = img.height * c.ps; const x = b.getContext('2d'); x.imageSmoothingEnabled = false; x.drawImage(s, 0, 0, b.width, b.height); return b;
}

// Specks: patches of at most n pixels. Loose ones vanish, ones inside the sprite take the color around them (only when colors are limited).
export function cleanSpecks(img, n, colors) {
  const { width: w, height: h, data: d } = img, N = w * h, px = new Uint32Array(d.buffer, d.byteOffset, N), seen = new Uint8Array(N), stack = [], solid = p => d[p * 4 + 3] > 0;
  const around = (p, f) => { const x = p % w, y = (p - x) / w; for (let j = -1; j <= 1; j++) for (let i = -1; i <= 1; i++) if ((i || j) && x + i >= 0 && x + i < w && y + j >= 0 && y + j < h) f(p + j * w + i); };
  const sweep = (same, fix) => {
    seen.fill(0);
    for (let s = 0; s < N; s++) {
      if (seen[s] || !solid(s)) continue; const patch = [s]; seen[s] = 1; stack.push(s);
      while (stack.length) around(stack.pop(), q => { if (!seen[q] && solid(q) && same(s, q)) { seen[q] = 1; stack.push(q); if (patch.length <= n) patch.push(q); } });
      if (patch.length <= n) fix(patch);
    }
  };
  sweep(() => true, l => l.forEach(p => { px[p] = 0; }));
  if (colors) sweep((a, b) => px[a] === px[b], l => {
    const own = px[l[0]], n = new Map(); for (const p of l) around(p, q => { if (solid(q) && px[q] !== own) n.set(px[q], (n.get(px[q]) || 0) + 1); });
    let best = 0, v = own; for (const [k, c] of n) if (c > best) { best = c; v = k; } for (const p of l) px[p] = v;
  });
}
// Steady colors: a pixel keeps its color from the last frame while the render under it has hardly changed.
function holdColors(img, base, st, amount) {
  const d = img.data, s = base.data, lim = (amount / 100 * 70) ** 2;
  if (!st.out || st.out.length !== d.length) { st.out = new Uint8ClampedArray(d); st.src = new Uint8ClampedArray(s); return; }
  for (let i = 0; i < d.length; i += 4) {
    const e = (s[i] - st.src[i]) ** 2 + (s[i + 1] - st.src[i + 1]) ** 2 + (s[i + 2] - st.src[i + 2]) ** 2;
    if (d[i + 3] && d[i + 3] === st.out[i + 3] && e < lim) { d[i] = st.out[i]; d[i + 1] = st.out[i + 1]; d[i + 2] = st.out[i + 2]; }
    else for (let k = 0; k < 4; k++) { st.out[i + k] = d[i + k]; st.src[i + k] = s[i + k]; }
  }
}
// Inner lines: darkens the pixel behind an edge in depth, and one side of every border between two materials.
function innerLines(img, maps, amount, pal) {
  const { width: w, height: h, data: d } = img, D = maps.d.data, I = maps.id.data, k = 1 - amount / 100 * 0.85, hit = [];
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const p = (y * w + x) * 4; if (!d[p + 3] || !D[p + 3]) continue;
    const test = (q, side) => D[q + 3] && d[q + 3] && (D[q] - D[p] > 7 || side && (I[p] !== I[q] || I[p + 1] !== I[q + 1] || I[p + 2] !== I[q + 2]) && D[p] - D[q] <= 7);
    if (x && test(p - 4) || x < w - 1 && test(p + 4, true) || y && test(p - w * 4) || y < h - 1 && test(p + w * 4, true)) hit.push(p);
  }
  for (const p of hit) { const q = near(pal, d[p] * k, d[p + 1] * k, d[p + 2] * k); d[p] = q[0]; d[p + 1] = q[1]; d[p + 2] = q[2]; }
}

const hex = v => [1, 3, 5].map(i => parseInt(v.slice(i, i + 2), 16));
function shadowPic(base, img, c, pal) {
  const s = c.shadow, w = img.width, h = img.height, out = new ImageData(w, h), o = out.data, [r, g, b] = hex(snapColor(pal, s.color)); let a = base.maps && base.maps.shadow;
  if (s.type === 'drop' || !a) { // the sprite's own outline, moved down and to the right
    const m = new ImageData(w, h), k = Math.round(s.len / 100 * 0.05 * Math.min(w, h)), d = img.data;
    for (let y = k; y < h; y++) for (let x = k; x < w; x++) m.data[(y * w + x) * 4 + 3] = d[((y - k) * w + x - k) * 4 + 3];
    a = blur(m, softPx(c));
  }
  for (let y = 0, i = 0; y < h; y++) for (let x = 0; x < w; x++, i += 4) {
    let v = a.data[i + 3] * s.alpha / 100; if (c.hardAlpha) v = v / 255 > bayer(x, y) + 0.5 ? 255 : 0; // hard alpha: a checkered shadow instead of a see-through one
    if (v >= 1) { o[i] = r; o[i + 1] = g; o[i + 2] = b; o[i + 3] = v; }
  }
  return out;
}
function backdropPic(w, h, c, pal) {
  const out = new ImageData(w, h), d = out.data, A = hex(c.backdrop.c1), B = c.backdrop.type === 'solid' ? A : hex(c.backdrop.c2), step = pal ? 150 / Math.cbrt(pal.colors.length) : 0, cl = v => Math.min(255, Math.max(0, v));
  for (let y = 0, i = 0; y < h; y++) for (let x = 0; x < w; x++, i += 4) { const k = h > 1 ? y / (h - 1) : 0, o = B === A ? 0 : bayer(x, y) * step, q = near(pal, ...[0, 1, 2].map(j => cl(A[j] + (B[j] - A[j]) * k + o))); d[i] = q[0]; d[i + 1] = q[1]; d[i + 2] = q[2]; d[i + 3] = 255; }
  return out;
}
function under(top, low) { // top over low
  const out = copy(low), o = out.data, t = top.data;
  for (let i = 0; i < o.length; i += 4) { const a = t[i + 3]; if (!a) continue; if (a === 255 || !o[i + 3]) { for (let k = 0; k < 4; k++) o[i + k] = t[i + k]; continue; } const b = o[i + 3] * (255 - a) / 255, n = a + b; for (let k = 0; k < 3; k++) o[i + k] = (t[i + k] * a + o[i + k] * b) / n; o[i + 3] = n; }
  return out;
}

// base: what renderBase returned. o: { key: touch-up key, steady: state object kept from frame to frame, layer: true for a single layer }
// Returns { canvas: the sprite as saved, img: sprite pixels alone at art size, shadow: ImageData or null }
export function finishFrame(base, pal, c, o = {}) {
  const img = copy(base), d = img.data;
  if (c.hardAlpha) for (let i = 3; i < d.length; i += 4) d[i] = d[i] >= 128 ? 255 : 0;
  if (pal) applyPalette(img, pal, c.post);
  if (c.clean) cleanSpecks(img, c.clean, !!pal);
  if (c.steady && o.steady) holdColors(img, base, o.steady, c.steady);
  if (c.inner && base.maps && base.maps.d) innerLines(img, base.maps, c.inner, pal);
  if (c.outline) applyOutline(img, snapColor(pal, c.outlineColor), c.outlineKind, pal);
  if (o.key) applyTouch(img, o.key);
  const shadow = c.shadow && !o.layer ? shadowPic(base, img, c, pal) : null; let pic = img;
  if (shadow && c.shadow.out !== 'own') pic = under(pic, shadow);
  if (c.backdrop && !o.layer) pic = under(pic, backdropPic(img.width, img.height, c, pal));
  return { canvas: toCanvas(pic, c), img, shadow };
}
// A map cut to exactly the pixels of the finished sprite. Outline and painted pixels borrow from their neighbor.
export function finishMap(base, k, fin, c) {
  if (k === 'shadow') return toCanvas(fin.shadow || new ImageData(fin.img.width, fin.img.height), c);
  const src = base.maps[k], out = copy(src), o = out.data, s = src.data, a = fin.img.data, w = src.width, h = src.height, flat = k === 'n' ? [128, 128, 255] : [0, 0, 0];
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const p = (y * w + x) * 4; if (!a[p + 3]) { o[p] = o[p + 1] = o[p + 2] = o[p + 3] = 0; continue; }
    if (!s[p + 3]) { let q = flat, at = 0; for (const [i, j] of [[-1, 0], [1, 0], [0, -1], [0, 1], [-1, -1], [1, 1], [1, -1], [-1, 1]]) if (x + i >= 0 && x + i < w && y + j >= 0 && y + j < h) { const n = p + (j * w + i) * 4; if (s[n + 3]) { q = s; at = n; break; } } for (let i = 0; i < 3; i++) o[p + i] = q[at + i]; }
    if (k === 'n' && c.flipG) o[p + 1] = 255 - o[p + 1];
    o[p + 3] = a[p + 3];
  }
  return toCanvas(out, c);
}
