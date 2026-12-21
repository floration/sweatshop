// "Conker": the game's own typeface. Bottom-heavy like the nut: every stem is one
// pixel wide up top and two pixels wide below the waist, sitting on double-thick feet.
// Glyphs are drawn here as rows ('/' separated) and turned into a real TrueType font
// at startup, so ordinary page text can use it. One font pixel = 100 units, em = 12
// pixels: font sizes that are multiples of 12px land exactly on the pixel grid.
const GLYPHS = {
  'A': '.###./#...#/#...#/#...#/#####/##.##/##.##/##.##',
  'B': '####./#...#/#...#/####./##.##/##.##/#####/####.',
  'C': '.####/#..../#..../#..../##.../##.../#####/.####',
  'D': '####./#...#/#...#/#...#/##.##/##.##/#####/####.',
  'E': '#####/#..../#..../####./##.../##.../#####/#####',
  'F': '#####/#..../#..../####./##.../##.../##.../##...',
  'G': '.####/#..../#..../#.###/##.##/##.##/#####/.####',
  'H': '#...#/#...#/#...#/#####/##.##/##.##/##.##/##.##',
  'I': '###/.#./.#./.#./.#./.#./###/###',
  'J': '...##/....#/....#/....#/...##/##.##/#####/.###.',
  'K': '#...#/#..#./#.#../##.../###../##.#./##.##/##.##',
  'L': '#..../#..../#..../#..../##.../##.../#####/#####',
  'M': '#.....#/##...##/#.#.#.#/#..#..#/##...##/##...##/##...##/##...##',
  'N': '#...#/##..#/#.#.#/#..##/##.##/##.##/##.##/##.##',
  'O': '.###./#...#/#...#/#...#/##.##/##.##/#####/.###.',
  'P': '####./#...#/#...#/#...#/####./##.../##.../##...',
  'Q': '.###./#...#/#...#/#...#/##.##/##.##/#####/.###./...##',
  'R': '####./#...#/#...#/#...#/####./##.#./##.##/##.##',
  'S': '.####/#..../#..../.###./...##/...##/#####/####.',
  'T': '#####/..#../..#../..#../..##./..##./..##./..##.',
  'U': '#...#/#...#/#...#/#...#/##.##/##.##/#####/.###.',
  'V': '#...#/#...#/#...#/#...#/##.##/##.##/.###./..#..',
  'W': '#.....#/#.....#/#.....#/#..#..#/##.#.##/##.#.##/#######/.##.##.',
  'X': '#...#/#...#/.#.#./..#../.###./##.##/##.##/##.##',
  'Y': '#...#/#...#/#...#/.###./..#../..##./..##./..##.',
  'Z': '#####/....#/...#./..#../.##../##.../#####/#####',
  '0': '.###./#...#/#..##/#.#.#/##.##/##.##/#####/.###.',
  '1': '.#./##./.#./.#./.#./.#./###/###',
  '2': '.###./#...#/....#/...#./.##../##.../#####/#####',
  '3': '####./....#/....#/.###./...##/...##/#####/####.',
  '4': '#..#./#..#./#..#./#..#./#####/#####/...##/...##',
  '5': '#####/#..../#..../####./...##/...##/#####/####.',
  '6': '.###./#..../#..../####./##.##/##.##/#####/.###.',
  '7': '#####/....#/....#/...#./..##./..##./..##./..##.',
  '8': '.###./#...#/#...#/.###./##.##/##.##/#####/.###.',
  '9': '.###./#...#/#...#/.####/...##/...##/#####/.###.',
  '.': '../../../../../../##/##',
  ',': '../../../../../../##/##/#.',
  ':': '../../##/##/../../##/##',
  '!': '#./#./#./##/##/../##/##',
  '?': '.###./#...#/....#/..##./..##./...../..##./..##.',
  "'": '#/#',
  '"': '#.#/#.#',
  '-': '..../..../..../..../####',
  '+': '...../...../..#../..#../#####/..#../..#..',
  '/': '....#/....#/...#./...#./..#../.##../##.../##...',
  '(': '..#/.#./#../#../##./##./.##/..#',
  ')': '#../.#./..#/..#/.##/.##/##./#..',
  '%': '##..#/##..#/...#./..#../..#../.#.../#..##/#..##',
  '&': '.##../#..#./#..#./.##../##.##/##.#./###../.##.#',
  '#': '.#.#./.#.#./#####/.#.#./.#.#./#####/.#.#./.#.#.',
  '=': '..../..../..../####/..../####',
  '<': '...#/..#./.#../#.../##../.##./..##/...#',
  '>': '#.../.#../..#./...#/..##/.##./##../#...',
  '*': '...../#.#.#/.###./#####/.###./#.#.#',
  '_': '...../...../...../...../...../...../...../#####',
  '\u00d7': '...../...../...../#...#/.#.#./..#../.###./##.##',
  '\u2605': '...#.../...#.../#######/.#####./..###../.##.##./.#...#.',
  '\u2713': '....../.....#/.....#/....#./#...#./##.##./.###../..#...',
};

function buildConker() {
  const U = 100, EM = 1200, ASC = 900, DESC = 300;
  const W = () => {
    const b = [];
    return {
      b,
      u8(v) { b.push(v & 255); return this; },
      u16(v) { b.push((v >> 8) & 255, v & 255); return this; },
      u32(v) { b.push((v >>> 24) & 255, (v >>> 16) & 255, (v >>> 8) & 255, v & 255); return this; },
      str(s) { for (const c of s) b.push(c.charCodeAt(0)); return this; },
      pad() { while (b.length & 3) b.push(0); return this; },
    };
  };

  // Rows -> rectangles, merging identical runs in consecutive rows.
  function rects(rows) {
    const done = [], open = new Map();
    for (let y = 0; y <= rows.length; y++) {
      const runs = new Set(), row = rows[y] || '';
      for (let x = 0; x < row.length; x++) {
        if (row[x] !== '#') continue;
        const x0 = x;
        while (row[x] === '#') x++;
        runs.add(x0 + ',' + x);
      }
      for (const [k, y0] of [...open]) if (!runs.has(k)) {
        const [a, b] = k.split(',').map(Number);
        done.push([a, y0, b, y]);
        open.delete(k);
      }
      for (const k of runs) if (!open.has(k)) open.set(k, y);
    }
    return done;
  }

  const glyphs = [{ adv: 6, r: rects(['#####', '#...#', '#...#', '#...#', '#...#', '#...#', '#...#', '#####']) }, { adv: 4, r: [] }];
  const map = [[32, 1], [160, 1]];
  for (const ch in GLYPHS) {
    const rows = GLYPHS[ch].split('/');
    const g = glyphs.length, code = ch.charCodeAt(0);
    glyphs.push({ adv: Math.max(...rows.map(r => r.length)) + 1, r: rects(rows) });
    map.push([code, g]);
    if (code >= 65 && code <= 90) map.push([code + 32, g]);
  }
  map.sort((a, b) => a[0] - b[0]);

  const glyf = W(), loca = W(), hmtx = W();
  let maxPts = 0, maxCon = 0, xMaxAll = 0;
  for (const g of glyphs) {
    loca.u32(glyf.b.length);
    let xMin = 0, xMax = 0;
    if (g.r.length) {
      const px = [], py = [];
      for (const [x0, y0, x1, y1] of g.r) {
        const t = (8 - y0) * U, b = (8 - y1) * U;
        px.push(x0 * U, x0 * U, x1 * U, x1 * U);
        py.push(b, t, t, b);
      }
      xMin = Math.min(...px); xMax = Math.max(...px);
      glyf.u16(g.r.length).u16(xMin).u16(Math.min(...py)).u16(xMax).u16(Math.max(...py));
      g.r.forEach((_, i) => glyf.u16(i * 4 + 3));
      glyf.u16(0);
      px.forEach(() => glyf.u8(1));
      let p = 0;
      for (const x of px) { glyf.u16(x - p); p = x; }
      p = 0;
      for (const y of py) { glyf.u16(y - p); p = y; }
      glyf.pad();
      maxPts = Math.max(maxPts, px.length);
      maxCon = Math.max(maxCon, g.r.length);
      xMaxAll = Math.max(xMaxAll, xMax);
    }
    hmtx.u16(g.adv * U).u16(xMin);
  }
  loca.u32(glyf.b.length);

  const n = map.length + 1, lg = Math.floor(Math.log2(n)), sr = 2 << lg;
  const cmap = W().u16(0).u16(1).u16(3).u16(1).u32(12);
  cmap.u16(4).u16(16 + n * 8).u16(0).u16(n * 2).u16(sr).u16(lg).u16(n * 2 - sr);
  for (const m of map) cmap.u16(m[0]);
  cmap.u16(0xffff).u16(0);
  for (const m of map) cmap.u16(m[0]);
  cmap.u16(0xffff);
  for (const m of map) cmap.u16(m[1] - m[0]);
  cmap.u16(1);
  for (let i = 0; i < n; i++) cmap.u16(0);

  const head = W().u32(0x10000).u32(0x10000).u32(0).u32(0x5f0f3cf5).u16(3).u16(EM)
    .u32(0).u32(0).u32(0).u32(0).u16(0).u16(-DESC).u16(xMaxAll).u16(ASC).u16(0).u16(12).u16(2).u16(1).u16(0);
  const hhea = W().u32(0x10000).u16(ASC).u16(-DESC).u16(0).u16(800).u16(0).u16(0).u16(xMaxAll)
    .u16(1).u16(0).u16(0).u16(0).u16(0).u16(0).u16(0).u16(0).u16(glyphs.length);
  const maxp = W().u32(0x10000).u16(glyphs.length).u16(maxPts).u16(maxCon).u16(0).u16(0).u16(2)
    .u16(0).u16(0).u16(0).u16(0).u16(0).u16(0).u16(0).u16(0);
  const os2 = W().u16(4).u16(600).u16(400).u16(5).u16(0);
  for (let i = 0; i < 10; i++) os2.u16(i === 8 ? 50 : 200);
  os2.u16(0);
  for (let i = 0; i < 10; i++) os2.u8(0);
  os2.u32(1).u32(0).u32(0).u32(0).str('NUT ').u16(0x40).u16(32).u16(0x2713)
    .u16(ASC).u16(-DESC).u16(0).u16(ASC).u16(DESC).u32(1).u32(0).u16(800).u16(800).u16(0).u16(32).u16(1);
  const post = W().u32(0x30000).u32(0).u16(-100).u16(100).u32(0).u32(0).u32(0).u32(0).u32(0);
  const names = [[1, 'Conker'], [2, 'Regular'], [4, 'Conker'], [6, 'Conker']];
  const name = W().u16(0).u16(names.length).u16(6 + names.length * 12);
  let off = 0;
  for (const [id, s] of names) { name.u16(3).u16(1).u16(0x409).u16(id).u16(s.length * 2).u16(off); off += s.length * 2; }
  for (const [, s] of names) for (const c of s) name.u16(c.charCodeAt(0));

  const tables = [['OS/2', os2], ['cmap', cmap], ['glyf', glyf], ['head', head], ['hhea', hhea],
    ['hmtx', hmtx], ['loca', loca], ['maxp', maxp], ['name', name], ['post', post]];
  const out = W().u32(0x10000).u16(tables.length).u16(128).u16(3).u16(tables.length * 16 - 128);
  let pos = 12 + tables.length * 16;
  for (const [tag, t] of tables) {
    const len = t.b.length;
    t.pad();
    let sum = 0;
    for (let i = 0; i < t.b.length; i += 4) sum = (sum + ((t.b[i] << 24) | (t.b[i + 1] << 16) | (t.b[i + 2] << 8) | t.b[i + 3])) >>> 0;
    out.str(tag).u32(sum).u32(pos).u32(len);
    pos += t.b.length;
  }
  const all = new Uint8Array(pos);
  all.set(out.b);
  let at = out.b.length;
  for (const [, t] of tables) { all.set(t.b, at); at += t.b.length; }
  return all.buffer;
}

const fontReady = (async () => {
  const f = new FontFace('Conker', buildConker());
  await f.load();
  document.fonts.add(f);
  return true;
})().catch(e => { console.error('font', e); return false; });
