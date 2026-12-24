// Dev panel: try fonts and post processing (fx.js) on the running game. F1 or the Dev button.
// FONT_FILES is filled in by tools/build.ps1 (gzip, base64): the default font, or with
// "build.bat fonts" every font found in uploads/.
const FONT_FILES = /*FONTS*/[];
const DEV_KEY = 'chestnut.dev', DEFAULT_FONT = 'OptimusPrincepsSemiBold.ttf';
const NEEDED = 'ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789.,:!?\'"-+/%()=';
const DEV = { font: DEFAULT_FONT, size: 1, caps: 0, space: 0 };
try { const o = JSON.parse(localStorage.getItem(DEV_KEY)); if (o) { if (typeof o.font === 'string') DEV.font = o.font; for (const k of ['size', 'caps', 'space']) if (Number.isFinite(o[k])) DEV[k] = o[k]; } } catch {}
const saveDev = () => { try { localStorage.setItem(DEV_KEY, JSON.stringify(DEV)); } catch {} };

// Every font gets the same capital height, so switching compares looks and not sizes:
// game text of nominal size N has capitals 0.6 N tall, times the size slider.
const CAP = 0.6;
// In low windows (720p) all of it is 75% as big: resize() in game.js sets lowText.
let fontK = 1, lowText = 1;
const textSize = () => DEV.size * lowText;
const capPx = px => px * CAP * textSize();
const gameFont = px => `${DEV.caps === 2 ? 'small-caps ' : ''}${(px * fontK).toFixed(2)}px Game, Georgia, serif`;
const cased = s => DEV.caps === 1 ? s.toUpperCase() : s;

const fontList = [];      // { id, name, from, buf, fam, cap, missing, bad }
async function unpack(b64) {
  const bytes = Uint8Array.from(atob(b64), c => c.charCodeAt(0));
  return new Response(new Blob([bytes]).stream().pipeThrough(new DecompressionStream('gzip'))).arrayBuffer();
}
// Full name and character coverage, straight from the font's own tables.
function readFont(buf) {
  const v = new DataView(buf), out = { name: '', has: null }, tab = {};
  try {
    for (let i = 0, n = v.getUint16(4); i < n; i++) {
      const p = 12 + i * 16;
      tab[String.fromCharCode(v.getUint8(p), v.getUint8(p + 1), v.getUint8(p + 2), v.getUint8(p + 3))] = v.getUint32(p + 8);
    }
    if (tab.name) {
      const t = tab.name, str = t + v.getUint16(t + 4);
      for (let i = 0; i < v.getUint16(t + 2); i++) {
        const p = t + 6 + i * 12, plat = v.getUint16(p), len = v.getUint16(p + 8), at = str + v.getUint16(p + 10);
        if (v.getUint16(p + 6) !== 4 || (out.name && plat !== 3)) continue;
        let s = '';
        for (let k = 0; k < len; k += plat === 1 ? 1 : 2) s += String.fromCharCode(plat === 1 ? v.getUint8(at + k) : v.getUint16(at + k));
        out.name = s.replace(/[\0-\x1f]/g, '').trim();
      }
    }
    if (tab.kern && v.getUint16(tab.kern) === 0) {     // same story: wrong lookup hints in the kerning table
      for (let i = 0, t = tab.kern + 4; i < v.getUint16(tab.kern + 2); i++, t += v.getUint16(t + 2)) {
        const n = v.getUint16(t + 6), e = Math.floor(Math.log2(n || 1)), r = 6 << e;
        if (v.getUint16(t + 4) >> 8 || !n) continue;
        v.setUint16(t + 8, r); v.setUint16(t + 10, e); v.setUint16(t + 12, n * 6 - r);
      }
    }
    const set = new Set(), c = tab.cmap;
    for (let i = 0; i < v.getUint16(c + 2); i++) {
      const t = c + v.getUint32(c + 4 + i * 8 + 4), f = v.getUint16(t), mac = v.getUint16(c + 4 + i * 8) === 1;
      const add = code => { if (code >= 0xf000 && code <= 0xf0ff) set.add(code - 0xf000); if (!mac || code < 128) set.add(code); };
      // old font tools left junk in the language field and browsers refuse the whole font over it
      if (f === 0 || f === 4 || f === 6) v.setUint16(t + 4, 0);
      if (f === 0) for (let k = 0; k < 256; k++) { if (v.getUint8(t + 6 + k)) add(k); }
      if (f === 6) for (let k = 0, a = v.getUint16(t + 6); k < v.getUint16(t + 8); k++) { if (v.getUint16(t + 10 + k * 2)) add(a + k); }
      if (f === 12) for (let k = 0; k < v.getUint32(t + 12); k++) for (let q = v.getUint32(t + 16 + k * 12), e = Math.min(v.getUint32(t + 20 + k * 12), 0xffff); q <= e; q++) add(q);
      if (f === 4) {
        const n = v.getUint16(t + 6), E = t + 14, B = E + n + 2, D = B + n, R = D + n;
        for (let k = 0; k < n; k += 2) for (let q = v.getUint16(B + k), e = v.getUint16(E + k); q <= e && q < 0xffff; q++) {
          const r = v.getUint16(R + k), g = r ? v.getUint16(R + k + r + (q - v.getUint16(B + k)) * 2) : (q + v.getUint16(D + k)) & 0xffff;
          if (g) add(q);
        }
      }
    }
    if (set.size) out.has = set;
  } catch {}
  return out;
}
async function addFont(id, from, buf) {
  const old = fontList.find(f => f.id === id);
  if (old) return old;
  const info = readFont(buf), f = { id, from, buf, name: info.name || id, fam: 'try' + fontList.length, cap: 0.7, bad: false };
  f.missing = info.has ? [...NEEDED].filter(c => !info.has.has(c.charCodeAt(0))).join('') : '';
  fontList.push(f);
  try {
    document.fonts.add(await new FontFace(f.fam, buf).load());
    const g = document.createElement('canvas').getContext('2d');
    g.font = `200px ${f.fam}`;
    const h = g.measureText('H').actualBoundingBoxAscent / 200;
    if (h > 0.1 && h < 3) f.cap = h;
  } catch { f.bad = true; }
  return f;
}
let gameFace = null;
async function useFont(f) {
  if (!f || f.bad) return false;
  // capitals sit in the middle of the line whatever the font's own spacing says
  const face = new FontFace('Game', f.buf, { ascentOverride: `${((f.cap + 0.25) * 100).toFixed(1)}%`, descentOverride: '25%', lineGapOverride: '0%' });
  try { await face.load(); } catch { return false; }
  if (gameFace) document.fonts.delete(gameFace);
  document.fonts.add(gameFace = face);
  gameFace.pick = f;
  applyDev();
  return true;
}
function applyDev() {
  const f = gameFace && gameFace.pick, r = document.documentElement.style;
  fontK = CAP / (f ? f.cap : 0.7) * textSize();
  r.setProperty('--k', fontK.toFixed(4)); r.setProperty('--z', textSize()); r.setProperty('--ls', DEV.space + 'px');
  document.body.dataset.caps = DEV.caps;
  if (typeof restyle === 'function') restyle();
}

const devEl = document.createElement('div');
devEl.id = 'dev'; devEl.hidden = true;
devEl.innerHTML = `<div class="bar"><b>Dev</b><span></span><button data-x>Close</button></div>
  <nav class="rail" aria-label="Dev tabs"><button data-go="fonts">Fonts</button><button data-go="post">Post</button><button data-go="items">Items</button><button data-go="chests">Chests</button><button data-go="mobs">Monsters</button><button data-go="maps">Maps</button><button data-go="ui">UI</button><button data-go="head">Head</button><button data-go="slots">Slots</button><button data-go="hover">Hover</button><button data-go="world">World</button><button data-go="loot">Loot</button></nav>
  <div class="page" data-page="fonts"><div class="list" tabindex="0" aria-label="Fonts"></div>
  <label>Size <input type="range" min="0.7" max="1.6" step="0.05" data-k="size"><output></output></label>
  <label>Spacing <input type="range" min="-1" max="4" step="0.25" data-k="space"><output></output></label>
  <div class="caps"><button data-c="0">As typed</button><button data-c="2">Small caps</button><button data-c="1">All caps</button></div>
  <div class="caps"><button data-copy>Copy my pick</button><button data-reset>Reset</button></div>
  <p>Right click a setting to put it back to the default. Up and down arrows flip through. Drop .ttf, .otf or .zip files on the page to try more; those last until you reload.</p></div>
  <div class="page" data-page="post" hidden></div><div class="page" data-page="items" hidden></div><div class="page" data-page="chests" hidden></div><div class="page" data-page="mobs" hidden></div><div class="page" data-page="maps" hidden></div><div class="page" data-page="ui" hidden></div><div class="page" data-page="head" hidden></div><div class="page" data-page="slots" hidden></div><div class="page" data-page="hover" hidden></div><div class="page" data-page="world" hidden></div><div class="page" data-page="loot" hidden></div>`;       // filled in by fx.js, picks.js, racks.js, maps.js, notes.js, heads.js and slots.js
document.body.append(devEl);
const fontPage = devEl.querySelector('[data-page=fonts]'), devList = fontPage.querySelector('.list');
function devGo(page) {
  for (const p of devEl.querySelectorAll('.page')) p.hidden = p.dataset.page !== page;
  setTimeout(followDev); devEl.classList.toggle('slim', page === 'world');
  devEl.classList.toggle('broad', ['items', 'chests', 'mobs', 'maps', 'ui', 'loot', 'hover'].includes(page)); if (page === 'ui') loadUI(); if (page === 'maps') drawMaps(); if (page === 'mobs') drawMobs(); devEl.classList.toggle('mid', page === 'head'); if (page === 'items') loadPicks(); if (page === 'head') setTimeout(openHead); if (page === 'slots') drawSlots(); if (page === 'hover') drawHover();
  for (const b of devEl.querySelectorAll('[data-go]')) b.setAttribute('aria-pressed', b.dataset.go === page);
  devEl.querySelector('.bar span').style.visibility = page === 'fonts' ? '' : 'hidden';     // still pushes Close to the edge
}
devGo('fonts');
// Demo fonts draw the same stand-in picture for everything they leave out.
function findStandIns(f) {
  f.looked = true;
  if (f.bad) return;
  const c = document.createElement('canvas'), g = c.getContext('2d', { willReadFrequently: true }), same = {};
  c.width = 72; c.height = 36; g.font = `20px ${f.fam}`;
  for (const ch of '0123456789+%():') {
    g.clearRect(0, 0, 72, 36); g.fillText(ch, 4, 26);
    (same[g.getImageData(0, 0, 72, 36).data.join()] ||= []).push(ch);
  }
  for (const s of Object.values(same)) if (s.length > 2) f.missing = [...new Set([...f.missing, ...s])].join('');
}
function drawDev() {
  for (const f of fontList) if (!f.looked) findStandIns(f);
  devList.textContent = '';
  for (const f of fontList) {
    const b = document.createElement('button'), s = document.createElement('span'), i = document.createElement('small');
    b.className = 'f'; b.disabled = f.bad; b.setAttribute('aria-pressed', f.id === DEV.font);
    s.textContent = 'Doom Wiggle +12 (539)'; s.style.font = `${(13 / f.cap).toFixed(1)}px ${f.fam}, Georgia, serif`;
    i.textContent = f.name + (f.bad ? ', browser can\'t load it' : f.missing ? `, no ${f.missing.length > 14 ? f.missing.length + ' characters' : [...f.missing].join(' ')}` : '');
    i.title = f.from;
    b.append(s, i); b.onclick = () => choose(f); devList.append(b);
  }
  devEl.querySelector('.bar span').textContent = `${fontList.length} to try`;
  for (const l of fontPage.querySelectorAll('input')) { l.value = DEV[l.dataset.k]; l.nextElementSibling.textContent = l.dataset.k === 'size' ? Math.round(DEV.size * 100) + '%' : DEV.space + 'px'; }
  for (const b of devEl.querySelectorAll('[data-c]')) b.setAttribute('aria-pressed', +b.dataset.c === DEV.caps);
}
async function choose(f) {
  if (!await useFont(f)) return;
  DEV.font = f.id; saveDev(); drawDev();
  devList.querySelector('[aria-pressed=true]')?.scrollIntoView({ block: 'nearest' });
}
function toggleDev(on = devEl.hidden) { devEl.hidden = !on; setTimeout(showHero); setTimeout(followDev); if (on) { drawDev(); devList.focus(); devList.querySelector('[aria-pressed=true]')?.scrollIntoView({ block: 'nearest' }); } }
fontPage.addEventListener('input', e => { DEV[e.target.dataset.k] = +e.target.value; applyDev(); saveDev(); drawDev(); });
const DEV_START = { size: 1, space: 0, caps: 0 };
fontPage.addEventListener('contextmenu', e => {        // right click puts a setting back, on the list of fonts the font
  if (e.target.closest('.list')) { choose(fontList.find(f => f.id === DEFAULT_FONT)); return; }
  const k = e.target.closest('label')?.querySelector('input').dataset.k || (e.target.closest('[data-c]') && 'caps');
  if (k) { DEV[k] = DEV_START[k]; applyDev(); saveDev(); drawDev(); }
});
addEventListener('contextmenu', e => { if (e.target.tagName !== 'TEXTAREA') e.preventDefault(); });      // the browser's own menu only shows where you type, the right button belongs to the game
devEl.addEventListener('click', e => {
  const d = e.target.dataset;
  if ('x' in d) toggleDev(false);
  if (d.go) devGo(d.go);
  if (d.c) { DEV.caps = +d.c; applyDev(); saveDev(); drawDev(); }
  if ('reset' in d) { Object.assign(DEV, DEV_START); applyDev(); saveDev(); drawDev(); }
  if ('copy' in d) {
    const f = gameFace.pick, t = `Chest Nut font: ${f.name} (${f.from}), size ${Math.round(DEV.size * 100)}%, spacing ${DEV.space}px, ${['as typed', 'all caps', 'small caps'][DEV.caps]}`;
    navigator.clipboard.writeText(t).then(() => { e.target.textContent = 'Copied'; setTimeout(() => { e.target.textContent = 'Copy my pick'; }, 1500); }, () => prompt('Copy this:', t));
  }
});
{ // drag the panel by its title bar
  const bar = devEl.querySelector('.bar'); let from = null;
  bar.addEventListener('pointerdown', e => { if (e.target.closest('button')) return; const r = devEl.getBoundingClientRect(); from = [e.clientX - r.left, e.clientY - r.top]; bar.setPointerCapture(e.pointerId); });
  bar.addEventListener('pointermove', e => { if (from) { devEl.style.left = Math.max(0, Math.min(innerWidth - 80, e.clientX - from[0])) + 'px'; devEl.style.top = Math.max(0, Math.min(innerHeight - 40, e.clientY - from[1])) + 'px'; } });
  bar.addEventListener('pointerup', () => { from = null; });
}
addEventListener('keydown', e => {
  if (e.key === 'F1') { e.preventDefault(); toggleDev(); return; }
  if (devEl.hidden || fontPage.hidden || e.target.tagName === 'INPUT' || (e.key !== 'ArrowDown' && e.key !== 'ArrowUp')) return;
  e.preventDefault();
  const ok = fontList.filter(f => !f.bad), i = ok.findIndex(f => f.id === DEV.font);
  choose(ok[(i + (e.key === 'ArrowDown' ? 1 : ok.length - 1)) % ok.length]);
});
document.getElementById('devBtn').onclick = () => toggleDev();

// Fonts dropped on the page
async function fontsInZip(buf) {
  const v = new DataView(buf), out = [];
  let e = buf.byteLength - 22;
  while (e >= 0 && v.getUint32(e, true) !== 0x06054b50) e--;
  if (e < 0) return out;
  for (let i = 0, p = v.getUint32(e + 16, true); i < v.getUint16(e + 10, true); i++) {
    const how = v.getUint16(p + 10, true), len = v.getUint32(p + 20, true), nl = v.getUint16(p + 28, true), at = v.getUint32(p + 42, true);
    const name = new TextDecoder().decode(new Uint8Array(buf, p + 46, nl));
    p += 46 + nl + v.getUint16(p + 30, true) + v.getUint16(p + 32, true);
    if (!/\.(ttf|otf)$/i.test(name) || /__MACOSX/.test(name)) continue;
    const raw = new Blob([new Uint8Array(buf, at + 30 + v.getUint16(at + 26, true) + v.getUint16(at + 28, true), len)]);
    out.push([name.split('/').pop(), how ? await new Response(raw.stream().pipeThrough(new DecompressionStream('deflate-raw'))).arrayBuffer() : await raw.arrayBuffer()]);
  }
  return out;
}
addEventListener('dragover', e => e.preventDefault());
addEventListener('drop', async e => {
  e.preventDefault();
  let last = null;
  for (const file of [...e.dataTransfer.files]) {
    try {
      const buf = await file.arrayBuffer();
      const all = /\.zip$/i.test(file.name) ? await fontsInZip(buf) : /\.(ttf|otf|woff2?)$/i.test(file.name) ? [[file.name, buf]] : [];
      for (const [name, b] of all) { const f = await addFont(name, file.name, b); if (!f.bad) last = f; }
    } catch {}
  }
  if (last) { devGo('fonts'); toggleDev(true); choose(last); }
});

const devReady = (async () => {
  for (const [id, from, z] of FONT_FILES) try { await addFont(id, from, await unpack(z)); } catch (e) { console.error('font', id, e); }
  await useFont(fontList.find(f => f.id === DEV.font)) || await useFont(fontList.find(f => f.id === DEFAULT_FONT)) || await useFont(fontList.find(f => !f.bad));
  return !!gameFace;
})();
