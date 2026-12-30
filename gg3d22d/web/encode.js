// Palette reduction, outline, GIF and ZIP writers.
import { bayer } from './post.js';
export { makePalette, palIndex, snapColor, applyPalette, applyOutline, makeGif, buildZip, ZipOut, canvasBlob };

// ---------------------------------------------------------------- palette (median cut)
function collectSamples(imgs, cap = 120000, alphaMin = 128) {
  let total = 0; for (const im of imgs) total += im.width * im.height;
  const stride = Math.max(1, Math.floor(total / (cap * 2))), out = [];
  for (const im of imgs) { const d = im.data, n = d.length >> 2; for (let p = 0; p < n; p += stride) { const i = p * 4; if (d[i + 3] >= alphaMin) out.push((d[i] << 16) | (d[i + 1] << 8) | d[i + 2]); } }
  return out;
}
// Evens out how often each color counts, so a muzzle flash seen for one frame still gets its own palette entries.
function evenOut(samples) {
  const n = new Map(), out = [];
  for (const v of samples) { const k = v & 0xF8F8F8, e = n.get(k); if (e) e[1]++; else n.set(k, [v, 1]); }
  for (const [v, c] of n.values()) for (let i = Math.ceil(Math.pow(c, 0.3)); i > 0; i--) out.push(v);
  return out;
}
function medianCut(samples, k) {
  const mk = arr => {
    let r0 = 255, r1 = 0, g0 = 255, g1 = 0, b0 = 255, b1 = 0;
    for (const v of arr) { const r = v >> 16 & 255, g = v >> 8 & 255, b = v & 255; if (r < r0) r0 = r; if (r > r1) r1 = r; if (g < g0) g0 = g; if (g > g1) g1 = g; if (b < b0) b0 = b; if (b > b1) b1 = b; }
    const rr = r1 - r0, gr = g1 - g0, br = b1 - b0;
    return { arr, range: Math.max(rr, gr, br), ch: rr >= gr && rr >= br ? 16 : (gr >= br ? 8 : 0) };
  };
  if (!samples.length) return { colors: [[0, 0, 0]], cache: new Map() };
  const boxes = [mk(samples)];
  while (boxes.length < k) {
    let bi = -1, best = 0;
    for (let i = 0; i < boxes.length; i++) { const b = boxes[i]; if (b.arr.length < 2 || b.range === 0) continue; const sc = b.range * Math.sqrt(b.arr.length); if (sc > best) { best = sc; bi = i; } }
    if (bi < 0) break;
    const b = boxes[bi], sh = b.ch;
    b.arr.sort((x, y) => ((x >> sh) & 255) - ((y >> sh) & 255));
    const mid = b.arr.length >> 1;
    boxes.splice(bi, 1, mk(b.arr.slice(0, mid)), mk(b.arr.slice(mid)));
  }
  const colors = boxes.map(b => { let r = 0, g = 0, bl = 0; for (const v of b.arr) { r += v >> 16 & 255; g += v >> 8 & 255; bl += v & 255; } const n = b.arr.length; return [Math.round(r / n), Math.round(g / n), Math.round(bl / n)]; });
  return { colors, cache: new Map() };
}
function palIndex(pal, r, g, b) {
  const key = (r << 16) | (g << 8) | b; let idx = pal.cache.get(key);
  if (idx === undefined) { let bd = Infinity; const C = pal.colors; for (let i = 0; i < C.length; i++) { const dr = C[i][0] - r, dg = C[i][1] - g, db = C[i][2] - b, dd = dr * dr * 3 + dg * dg * 4 + db * db * 2; if (dd < bd) { bd = dd; idx = i; } } pal.cache.set(key, idx); }
  return idx;
}
// The palette chosen in the settings: a ready-made one, one built from these images, or null for off.
function makePalette(c, images, cap) {
  if (!c.palette) return null;
  const max = c.post && c.post.Max || Infinity;
  if (c.fixedPalette) {
    let colors = c.fixedPalette.colors;
    if (max < colors.length) { // keep the ones that get used most
      const all = { colors, cache: new Map() }, n = new Float64Array(colors.length);
      for (const v of collectSamples(images, cap, c.hardAlpha ? 128 : 1)) n[palIndex(all, v >> 16, v >> 8 & 255, v & 255)]++;
      const keep = new Set([...n.keys()].sort((a, b) => n[b] - n[a] || a - b).slice(0, max)); colors = colors.filter((_, i) => keep.has(i));
    }
    return { colors, cache: new Map(), fixed: true };
  }
  const px = collectSamples(images, cap, c.hardAlpha ? 128 : 1); return medianCut(c.vm || c.fx ? evenOut(px) : px, Math.min(c.palette, max));
}
// A ready-made palette also covers the outline: use its closest color.
function snapColor(pal, hex) {
  if (!pal || !pal.fixed) return hex;
  const v = parseInt(hex.slice(1), 16); return '#' + pal.colors[palIndex(pal, v >> 16, v >> 8 & 255, v & 255)].map(x => x.toString(16).padStart(2, '0')).join('');
}
function applyPalette(img, pal, post) {
  const d = img.data, mix = post ? post.Mix / 100 : 1, dith = post ? post.Dither / 100 * 150 / Math.cbrt(pal.colors.length) : 0;
  if (mix < 1 || dith) {
    const w = img.width, cl = v => v < 0 ? 0 : v > 255 ? 255 : Math.round(v);
    for (let i = 0, p = 0; i < d.length; i += 4, p++) {
      if (!d[i + 3]) continue;
      const o = dith && bayer(p % w, p / w | 0) * dith, c = pal.colors[palIndex(pal, cl(d[i] + o), cl(d[i + 1] + o), cl(d[i + 2] + o))];
      for (let k = 0; k < 3; k++) d[i + k] += (c[k] - d[i + k]) * mix;
    }
    return;
  }
  for (let i = 0; i < d.length; i += 4) { if (!d[i + 3]) continue; const c = pal.colors[palIndex(pal, d[i], d[i + 1], d[i + 2])]; d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; }
}
// kind: "out" = one color around the sprite, "sel" = around it in a darker shade of whatever it touches,
// "in" = one color on the sprite's own edge pixels, "insel" = those pixels darkened
function applyOutline(img, hex, kind = 'out', pal = null) {
  const w = img.width, h = img.height, d = img.data, m = new Uint8Array(w * h);
  const r = parseInt(hex.slice(1, 3), 16), g = parseInt(hex.slice(3, 5), 16), b = parseInt(hex.slice(5, 7), 16);
  for (let p = 0; p < w * h; p++) m[p] = d[p * 4 + 3] >= 128 ? 1 : 0;
  if (kind !== 'out') {
    const s = new Uint8ClampedArray(d), shade = (i, R, G, B) => { R = R * 0.42 | 0; G = G * 0.38 | 0; B = B * 0.46 | 0; const c = pal ? pal.colors[palIndex(pal, R, G, B)] : [R, G, B]; d[i] = c[0]; d[i + 1] = c[1]; d[i + 2] = c[2]; d[i + 3] = 255; };
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const p = y * w + x, i = p * 4, near = [x > 0 ? p - 1 : -1, x < w - 1 ? p + 1 : -1, y > 0 ? p - w : -1, y < h - 1 ? p + w : -1];
      if (kind === 'sel') { if (m[p]) continue; let n = 0, R = 0, G = 0, B = 0; for (const q of near) if (q >= 0 && m[q]) { n++; R += s[q * 4]; G += s[q * 4 + 1]; B += s[q * 4 + 2]; } if (n) shade(i, R / n, G / n, B / n); }
      else if (m[p] && near.some(q => q < 0 || !m[q])) { if (kind === 'in') { d[i] = r; d[i + 1] = g; d[i + 2] = b; } else shade(i, s[i], s[i + 1], s[i + 2]); }
    }
    return;
  }
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    const p = y * w + x; if (m[p]) continue;
    if ((x > 0 && m[p - 1]) || (x < w - 1 && m[p + 1]) || (y > 0 && m[p - w]) || (y < h - 1 && m[p + w])) { const i = p * 4; d[i] = r; d[i + 1] = g; d[i + 2] = b; d[i + 3] = 255; }
  }
}
// ---------------------------------------------------------------- GIF encoder (GIF89a, LZW)
class ByteBuf {
  constructor(n = 1 << 16) { this.b = new Uint8Array(n); this.n = 0; }
  ensure(k) { if (this.n + k > this.b.length) { const nb = new Uint8Array(Math.max(this.b.length * 2, this.n + k)); nb.set(this.b.subarray(0, this.n)); this.b = nb; } }
  u8(v) { this.ensure(1); this.b[this.n++] = v; }
  u16(v) { this.u8(v & 255); this.u8(v >> 8 & 255); }
  str(s) { for (let i = 0; i < s.length; i++) this.u8(s.charCodeAt(i)); }
  bytes(a) { this.ensure(a.length); this.b.set(a, this.n); this.n += a.length; }
  result() { return this.b.slice(0, this.n); }
}
const LZW_VAL = new Int32Array(4096 * 256), LZW_GEN = new Int32Array(4096 * 256); let lzwGen = 0;
function lzw(idx, minCode) {
  const out = new ByteBuf(idx.length >> 1); let buf = 0, cnt = 0;
  const clear = 1 << minCode, eoi = clear + 1; let size = minCode + 1, next = eoi + 1;
  const emit = code => { buf |= code << cnt; cnt += size; while (cnt >= 8) { out.u8(buf & 255); buf >>>= 8; cnt -= 8; } };
  lzwGen++;
  emit(clear);
  let prefix = idx[0];
  for (let i = 1; i < idx.length; i++) {
    const k = idx[i], key = (prefix << 8) | k;
    if (LZW_GEN[key] === lzwGen) { prefix = LZW_VAL[key]; continue; }
    emit(prefix);
    if (next === 4096) { emit(clear); lzwGen++; size = minCode + 1; next = eoi + 1; }
    else { if (next >= (1 << size)) size++; LZW_GEN[key] = lzwGen; LZW_VAL[key] = next++; }
    prefix = k;
  }
  emit(prefix); emit(eoi); if (cnt > 0) out.u8(buf & 255);
  return out.result();
}
function encodeGif(w, h, frames, pal) {
  const out = new ByteBuf(1 << 20);
  let bits = 1; while ((1 << bits) < pal.length) bits++;
  out.str('GIF89a'); out.u16(w); out.u16(h); out.u8(0x80 | ((bits - 1) << 4) | (bits - 1)); out.u8(0); out.u8(0);
  for (let i = 0; i < (1 << bits); i++) { const c = pal[i] || [0, 0, 0]; out.u8(c[0]); out.u8(c[1]); out.u8(c[2]); }
  out.u8(0x21); out.u8(0xFF); out.u8(11); out.str('NETSCAPE2.0'); out.u8(3); out.u8(1); out.u16(0); out.u8(0);
  const minCode = Math.max(2, bits);
  for (const f of frames) {
    out.u8(0x21); out.u8(0xF9); out.u8(4); out.u8(0); out.u16(f.delay); out.u8(0); out.u8(0);
    out.u8(0x2C); out.u16(0); out.u16(0); out.u16(w); out.u16(h); out.u8(0);
    out.u8(minCode);
    const data = lzw(f.idx, minCode);
    for (let i = 0; i < data.length; i += 255) { const n = Math.min(255, data.length - i); out.u8(n); out.bytes(data.subarray(i, i + n)); }
    out.u8(0);
  }
  out.u8(0x3B);
  return new Blob([out.result()], { type: 'image/gif' });
}
// frames: [{img: ImageData (opaque), delayMs}]
function makeGif(frames) {
  if (!frames.length) return null;
  const w = frames[0].img.width, h = frames[0].img.height;
  const pal = medianCut(collectSamples(frames.map(f => f.img), 150000, 0), 256);
  const enc = frames.map(f => {
    const d = f.img.data, idx = new Uint8Array(w * h);
    for (let p = 0, i = 0; p < idx.length; p++, i += 4) idx[p] = palIndex(pal, d[i], d[i + 1], d[i + 2]);
    return { idx, delay: Math.max(2, Math.round(f.delayMs / 10)) };
  });
  return encodeGif(w, h, enc, pal.colors);
}

// ---------------------------------------------------------------- ZIP (store) + folder output
const CRC_T = (() => { const t = new Uint32Array(256); for (let n = 0; n < 256; n++) { let c = n; for (let k = 0; k < 8; k++) c = c & 1 ? 0xEDB88320 ^ (c >>> 1) : c >>> 1; t[n] = c >>> 0; } return t; })();
function crc32(b) { let c = 0xFFFFFFFF; for (let i = 0; i < b.length; i++) c = CRC_T[(c ^ b[i]) & 255] ^ (c >>> 8); return (c ^ 0xFFFFFFFF) >>> 0; }
function buildZip(files) {
  const parts = [], central = [], enc = new TextEncoder(), now = new Date();
  const dt = (now.getHours() << 11) | (now.getMinutes() << 5) | (now.getSeconds() >> 1);
  const dd = ((now.getFullYear() - 1980) << 9) | ((now.getMonth() + 1) << 5) | now.getDate();
  let off = 0;
  for (const f of files) {
    const name = enc.encode(f.path), crc = crc32(f.bytes), sz = f.bytes.length;
    const lh = new DataView(new ArrayBuffer(30));
    lh.setUint32(0, 0x04034b50, true); lh.setUint16(4, 20, true); lh.setUint16(6, 0x0800, true); lh.setUint16(8, 0, true);
    lh.setUint16(10, dt, true); lh.setUint16(12, dd, true); lh.setUint32(14, crc, true); lh.setUint32(18, sz, true); lh.setUint32(22, sz, true);
    lh.setUint16(26, name.length, true); lh.setUint16(28, 0, true);
    parts.push(lh, name, f.bytes);
    const ch = new DataView(new ArrayBuffer(46));
    ch.setUint32(0, 0x02014b50, true); ch.setUint16(4, 20, true); ch.setUint16(6, 20, true); ch.setUint16(8, 0x0800, true); ch.setUint16(10, 0, true);
    ch.setUint16(12, dt, true); ch.setUint16(14, dd, true); ch.setUint32(16, crc, true); ch.setUint32(20, sz, true); ch.setUint32(24, sz, true);
    ch.setUint16(28, name.length, true); ch.setUint16(30, 0, true); ch.setUint16(32, 0, true); ch.setUint16(34, 0, true); ch.setUint16(36, 0, true);
    ch.setUint32(38, 0, true); ch.setUint32(42, off, true);
    central.push(ch, name);
    off += 30 + name.length + sz;
  }
  const cdSize = central.reduce((s, p) => s + p.byteLength, 0);
  const end = new DataView(new ArrayBuffer(22));
  end.setUint32(0, 0x06054b50, true); end.setUint16(8, files.length, true); end.setUint16(10, files.length, true);
  end.setUint32(12, cdSize, true); end.setUint32(16, off, true);
  return new Blob([...parts, ...central, end], { type: 'application/zip' });
}
const toBytes = async d => d instanceof Blob ? new Uint8Array(await d.arrayBuffer()) : typeof d === 'string' ? new TextEncoder().encode(d) : d;
class ZipOut { constructor() { this.files = []; } async write(path, data) { this.files.push({ path, bytes: await toBytes(data) }); } }
const canvasBlob = cv => new Promise((r, no) => cv.toBlob(b => b ? r(b) : no(new Error(`a ${cv.width}x${cv.height} image is too large to save. Use fewer frames, a smaller game res, or trim empty space.`)), 'image/png'));
