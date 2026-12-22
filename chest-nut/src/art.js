// Every picture comes from Kibyra's "Free Medieval Fantasy UI Pack". An icon is named
// 'sheet/number', counted left to right, top to bottom ("build.bat look" draws numbered sheets).
// The build moves the pixels onto tools/palette.txt and embeds just the icons named in src/.
const PALETTE = /*PALETTE*/[];
const SHEET = /*SHEET*/{};   // icon -> 32 x 32 palette numbers, 255 is see-through
const RGB = PALETTE.map(c => [1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)));

function blank(w, h) { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; }
const icons = {};
function icon(id) {
  if (icons[id]) return icons[id];
  const c = blank(32, 32), g = c.getContext('2d'), im = g.createImageData(32, 32), raw = atob(SHEET[id]);
  for (let i = 0; i < 1024; i++) { const p = RGB[raw.charCodeAt(i)]; if (p) im.data.set([...p, 255], i * 4); }
  g.putImageData(im, 0, 0);
  return icons[id] = c;
}

const near = new Map();
function nearest(r, g, b) {
  const key = (r << 16) | (g << 8) | b;
  if (!near.has(key)) {
    let best = 0, low = 1e9;
    RGB.forEach((p, i) => { const d = 2 * (p[0] - r) ** 2 + 4 * (p[1] - g) ** 2 + 3 * (p[2] - b) ** 2; if (d < low) { low = d; best = i; } });
    near.set(key, best);
  }
  return RGB[near.get(key)];
}
// f gets r, g, b and brightness (0 to 1) and returns a new color, which lands on the palette
function recolor(src, f) {
  const c = blank(src.width, src.height), g = c.getContext('2d');
  g.drawImage(src, 0, 0);
  const im = g.getImageData(0, 0, c.width, c.height), d = im.data;
  for (let i = 0; i < d.length; i += 4) if (d[i + 3]) {
    const out = f(d[i], d[i + 1], d[i + 2], (d[i] * 0.3 + d[i + 1] * 0.59 + d[i + 2] * 0.11) / 255);
    d.set(nearest(...out.map(v => Math.max(0, Math.min(255, Math.round(v))))), i);
  }
  g.putImageData(im, 0, 0);
  return c;
}
const shade = (src, k) => recolor(src, (r, g, b) => [r * k, g * k, b * k]);
function crop(src, x, y, w, h) { const c = blank(w, h); c.getContext('2d').drawImage(src, -x, -y); return c; }
function grow(src, k) {
  const c = blank(src.width * k, src.height * k), g = c.getContext('2d');
  g.imageSmoothingEnabled = false; g.drawImage(src, 0, 0, c.width, c.height);
  return c;
}
function trim(src) {
  const d = src.getContext('2d').getImageData(0, 0, src.width, src.height).data;
  let a = 99, b = 99, c = 0, e = 0;
  for (let y = 0; y < src.height; y++) for (let x = 0; x < src.width; x++) if (d[(y * src.width + x) * 4 + 3]) { a = Math.min(a, x); b = Math.min(b, y); c = Math.max(c, x); e = Math.max(e, y); }
  return crop(src, a, b, c - a + 1, e - b + 1);
}
// Takes the picture off its square tile: drops the frame, then clears the backing in from the edges.
function cut(src, inset) {
  const n = 32 - inset * 2, c = crop(src, inset, inset, n, n), g = c.getContext('2d'), im = g.getImageData(0, 0, n, n), px = new Uint32Array(im.data.buffer);
  const count = new Map(), todo = [];
  for (let y = 0; y < n; y++) for (let x = 0; x < n; x++) if (!x || !y || x === n - 1 || y === n - 1) { const p = px[y * n + x]; count.set(p, (count.get(p) || 0) + 1); todo.push([x, y]); }
  const back = new Set([...count].filter(([, k]) => k > 6).map(([p]) => p));
  while (todo.length) {
    const [x, y] = todo.pop(), i = y * n + x;
    if (x < 0 || y < 0 || x >= n || y >= n || !px[i] || !back.has(px[i])) continue;
    px[i] = 0; todo.push([x + 1, y], [x - 1, y], [x, y + 1], [x, y - 1]);
  }
  g.putImageData(im, 0, 0);
  for (const x of [0, n - 3]) for (const y of [0, n - 3]) g.clearRect(x, y, 3, 3);   // rounded frame corners
  const out = blank(32, 32), t = trim(c);
  out.getContext('2d').drawImage(t, (32 - t.width) >> 1, (32 - t.height) >> 1);
  return out;
}
// Stretches a framed square to any size by repeating its middle. s is the frame's thickness.
function plate(g, src, x, y, w, h, s) {
  const mw = src.width - s * 2, mh = src.height - s * 2;
  const run = (size, mid) => { const a = [[0, 0, s]]; for (let p = s; p < size - s; p += mid) a.push([s, p, Math.min(mid, size - s - p)]); a.push([s + mid, size - s, s]); return a; };
  for (const [sy, dy, dh] of run(h, mh)) for (const [sx, dx, dw] of run(w, mw)) g.drawImage(src, sx, sy, dw, dh, x + dx, y + dy, dw, dh);
}

// chests: the same one with its wood and its metal in other colors
const dye = (src, wood, metal) => recolor(src, (r, g, b, l) => {
  const isWood = r > b + 14, to = isWood ? wood : metal;
  if (!to || l < 0.1) return [r, g, b];
  const k = l * (isWood ? 2.3 : 1.5);
  return parts(to).map(v => v * k);
});
const parts = c => RGB[PALETTE.indexOf(c)];
const CHEST = trim(icon('3/51')), OPEN = trim(icon('3/52'));
const CHEST_COLORS = [null, ['#765d5f', null], ['#69804a', null], ['#4f8098', null], ['#dcd483', '#bc4042']];   // the last one is the golden chest
const CHESTS = CHEST_COLORS.map(c => c ? { shut: dye(CHEST, ...c), open: dye(OPEN, ...c) } : { shut: CHEST, open: OPEN });
const CHEST_BITS = [['#986131', '#6f4b2b', '#ced4da'], ['#765d5f', '#4b3b40', '#ced4da'], ['#69804a', '#445d3e', '#ced4da'], ['#4f8098', '#2a576a', '#ced4da'], ['#d3b56a', '#dcd483', '#bc4042']];

// frames and buttons, handed to the style sheet at twice their size
const WOOD = trim(icon('2/59')), DARK = trim(icon('2/61'));
const PALE = crop(WOOD, 0, 0, WOOD.width, WOOD.height);   // faint grain, so dark text reads on it
PALE.getContext('2d').drawImage(recolor(crop(WOOD, 1, 1, WOOD.width - 2, WOOD.height - 2), (r, g, b, l) => [190 + l * 90, 150 + l * 90, 75 + l * 90]), 1, 1);
for (const [name, c] of Object.entries({
  wood: WOOD, woodhi: shade(WOOD, 1.25), pale: PALE, palehi: shade(PALE, 1.15), dark: shade(WOOD, 0.5),
  corner: trim(icon('2/14')), stone: trim(icon('2/13')), plank: trim(icon('2/12')),
})) document.documentElement.style.setProperty('--i-' + name, `url(${grow(c, 2).toDataURL()})`);
