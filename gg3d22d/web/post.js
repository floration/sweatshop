// Post process: color grading on the rendered sprite, before palette and outline. The last three sliders steer the palette step (encode.js).
// [id, label, min, max, neutral value, tooltip]
export const POST = [
  ['ppBright', 'Brightness', -100, 100, 0, 'Like camera exposure: black stays black'],
  ['ppContrast', 'Contrast', -100, 100, 0, ''],
  ['ppMid', 'Midtones', -100, 100, 0, 'Lightens or darkens the middle, keeps black and white (gamma)'],
  ['ppShadow', 'Shadows', -100, 100, 0, 'Lifts or deepens the dark parts only'],
  ['ppHigh', 'Highlights', -100, 100, 0, 'Raises or tames the bright parts only'],
  ['ppSat', 'Saturation', -100, 100, 0, '-100 = black and white'],
  ['ppHue', 'Hue shift', -180, 180, 0, 'Degrees around the color wheel'],
  ['ppWarm', 'Warmth', -100, 100, 0, 'Left = colder, right = warmer'],
  ['ppSharp', 'Sharpen', 0, 100, 0, ''],
  ['ppPoster', 'Posterize', 0, 32, 0, 'Shades per color channel; 0 = off'],
  ['ppMix', 'Palette strength', 0, 100, 100, 'How far colors move to the palette. Below 100 in-between colors appear'],
  ['ppDither', 'Dither', 0, 100, 0, 'Checkered blending between palette colors, or between posterize steps'],
  ['ppMax', 'Max colors', 0, 64, 0, 'Uses only this many colors of the palette, the most used ones; 0 = all'],
];
export const PAL_ONLY = ['ppMix', 'ppMax'];
const BAYER = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5].map(v => (v + 0.5) / 16 - 0.5);
export const bayer = (x, y) => BAYER[(y & 3) * 4 + (x & 3)]; // fixed to the pixel grid, so it does not crawl between frames

// Changes img in place. p holds the values by id, without the "pp"; null = post process is off.
export function grade(img, p, hasPalette) {
  if (!p) return img;
  const w = img.width, h = img.height, d = img.data;
  if (p.Sharp) {
    const s = new Uint8ClampedArray(d), k = p.Sharp / 100 * 1.5;
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
      const i = (y * w + x) * 4; if (!s[i + 3]) continue;
      let r = 0, g = 0, b = 0, n = 0;
      const add = j => { if (s[j + 3] > 127) { r += s[j]; g += s[j + 1]; b += s[j + 2]; n++; } }; // empty pixels have no color to compare with
      if (x) add(i - 4); if (x < w - 1) add(i + 4); if (y) add(i - w * 4); if (y < h - 1) add(i + w * 4);
      if (n) { d[i] = s[i] + (s[i] - r / n) * k; d[i + 1] = s[i + 1] + (s[i + 1] - g / n) * k; d[i + 2] = s[i + 2] + (s[i + 2] - b / n) * k; }
    }
  }
  const steps = p.Poster ? Math.max(1, p.Poster - 1) : 0, dither = steps && !hasPalette ? p.Dither / 100 : 0;
  if (!(p.Bright || p.Contrast || p.Mid || p.Shadow || p.High || p.Sat || p.Hue || p.Warm || steps)) return img;
  const gain = Math.pow(2, p.Bright / 50), con = Math.pow(2, p.Contrast / 60), gam = Math.pow(2, -p.Mid / 60);
  const sh = p.Shadow / 100 * 0.4, hi = p.High / 100 * 0.4, sat = p.Sat > 0 ? 1 + p.Sat / 50 : 1 + p.Sat / 100, wr = gain * (1 + p.Warm / 400), wb = gain * (1 - p.Warm / 400);
  // hue rotation that keeps brightness
  const a = p.Hue * Math.PI / 180, C = Math.cos(a), S = Math.sin(a), R = 0.213, G = 0.715, B = 0.072;
  const M = [R + C * (1 - R) - S * R, G - C * G - S * G, B - C * B + S * (1 - B), R - C * R + S * 0.143, G + C * (1 - G) + S * 0.14, B - C * B - S * 0.283, R - C * R - S * (1 - R), G - C * G + S * G, B + C * (1 - B) + S * B];
  const cl = v => v < 0 ? 0 : v > 1 ? 1 : v;
  // S-curve around a third of full brightness, where most sprites sit. It bends instead of clipping, so dark models keep their detail.
  const P = 0.33, curve = v => (v = cl(v)) < P ? P * Math.pow(v / P, con) : 1 - (1 - P) * Math.pow((1 - v) / (1 - P), con);
  for (let y = 0, i = 0; y < h; y++) for (let x = 0; x < w; x++, i += 4) {
    if (!d[i + 3]) continue;
    let r = d[i] / 255 * wr, g = d[i + 1] / 255 * gain, b = d[i + 2] / 255 * wb;
    if (con !== 1) { r = curve(r); g = curve(g); b = curve(b); }
    if (gam !== 1) { r = Math.pow(cl(r), gam); g = Math.pow(cl(g), gam); b = Math.pow(cl(b), gam); }
    if (sh || hi) { const L = cl(r * R + g * G + b * B), k = sh * (1 - L) * (1 - L) + hi * L * L; r += k; g += k; b += k; }
    if (p.Hue) { const q = r * M[0] + g * M[1] + b * M[2], s = r * M[3] + g * M[4] + b * M[5]; b = r * M[6] + g * M[7] + b * M[8]; r = q; g = s; }
    if (sat !== 1) { const L = r * R + g * G + b * B; r = L + (r - L) * sat; g = L + (g - L) * sat; b = L + (b - L) * sat; }
    if (steps) { const o = dither ? bayer(x, y) * dither : 0; r = Math.round(cl(r) * steps + o) / steps; g = Math.round(cl(g) * steps + o) / steps; b = Math.round(cl(b) * steps + o) / steps; }
    d[i] = r * 255; d[i + 1] = g * 255; d[i + 2] = b * 255; // the array clamps and rounds
  }
  return img;
}
