// Run by build.bat in off-screen windows, one per part, all at the same time: gg3d22d.exe --selftest=<part>
// Exercises both tabs end to end, saves screenshots of the UI, and reports pass/fail back to the exe.
import { $, S, api } from './state.js';
import { switchTab, loadBase, loadAnims, loadSample, loadWeapon, loadItems, loadSampleItems, addProc, runBake, settled } from './app.js';
import { THEMES, look, palette, contrast, setTheme, setFont, setSize, loadFontFile, capOffset, initLook } from './look.js';
import { PALETTES } from './palettes.js';
import { POST } from './post.js';
import { addItem, sampleItems } from './items.js';
import { handleAt, refreshLights, cleanLights } from './lights.js';

const lines = []; let fails = 0;
const ok = (cond, what) => { lines.push((cond ? 'ok    ' : 'FAIL  ') + what); if (!cond) fails++; };
const wait = ms => new Promise(r => setTimeout(r, ms));
const shot = async name => { await settled(); await wait(200); await api('test/shot?name=' + name); };
const set = async (id, v) => { const e = $(id); if (e.type === 'checkbox') e.checked = v; else e.value = v; e.dispatchEvent(new Event('input')); await settled(); };
const show = async name => { $('pvAnim').value = S.anims.find(a => a.name === name).id; $('pvAnim').dispatchEvent(new Event('change')); await settled(); };
const sample = async n => { const r = await fetch('/test/' + n); if (!r.ok) return null; const b = await r.blob(); return { name: n, arrayBuffer: () => b.arrayBuffer() }; };
const pixels = () => { const cv = S.P.finals[0]; return cv.getContext('2d').getImageData(0, 0, cv.width, cv.height).data; };
const opaque = () => { const d = pixels(); let n = 0, lum = 0; for (let i = 0; i < d.length; i += 4) if (d[i + 3] > 128) { n++; lum += d[i] + d[i + 1] + d[i + 2]; } return { cover: n / (d.length / 4), lum: n ? lum / n / 3 : 0 }; };
const hash = () => { const d = pixels(); let h = 7; for (let i = 0; i < d.length; i++) h = (h * 31 + d[i]) | 0; return h; };
const inBounds = m => m.animations.every(a => a.frames.length === a.frameCount * a.directionCount && a.frames.every(f => f.x + f.w <= a.sheetWidth && f.y + f.h <= a.sheetHeight));
const refused = async p => { try { await api('write?path=' + encodeURIComponent(p), 'x'); return false; } catch { return true; } };
const uiFits = () => { for (const id of ['left', 'right']) ok($(id).scrollWidth <= $(id).clientWidth, `ui: ${S.id} tab, ${id} panel has no sideways overflow`); };

// visible box of preview picture i, as [left, top, right, bottom] margins in pixels
const margins = i => {
  const cv = S.P.finals[i], w = cv.width, h = cv.height, d = cv.getContext('2d').getImageData(0, 0, w, h).data; let x0 = w, y0 = h, x1 = -1, y1 = -1;
  for (let p = 0; p < w * h; p++) if (d[p * 4 + 3] > 8) { const x = p % w, y = (p - x) / w; x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
  return [x0, y0, w - 1 - x1, h - 1 - y1];
};
// average brightness of the left and right half of the visible part of preview picture i
const halves = i => {
  const cv = S.P.finals[i], w = cv.width, d = cv.getContext('2d').getImageData(0, 0, w, cv.height).data, m = margins(i), mid = (m[0] + w - 1 - m[2]) / 2, s = [0, 0], n = [0, 0];
  for (let p = 0; p < d.length / 4; p++) if (d[p * 4 + 3] > 200) { const k = p % w < mid ? 0 : 1; s[k] += d[p * 4] + d[p * 4 + 1] + d[p * 4 + 2]; n[k] += 3; }
  return [s[0] / n[0], s[1] / n[1]];
};
// numbers about the solid pixels of the first preview picture (a canvas rounds the colors of see-through ones)
const stats = () => {
  const d = pixels(), cols = new Set(); let n = 0, s = 0, s2 = 0, chroma = 0, warm = 0;
  for (let i = 0; i < d.length; i += 4) if (d[i + 3] === 255) { const [r, g, b] = [d[i], d[i + 1], d[i + 2]], l = r * 0.213 + g * 0.715 + b * 0.072; n++; s += l; s2 += l * l; chroma += Math.max(r, g, b) - Math.min(r, g, b); warm += r - b; cols.add(r << 16 | g << 8 | b); }
  return { mean: s / n, dev: Math.sqrt(s2 / n - s * s / n / n) / (s / n), chroma: chroma / n, warm: warm / n, cols };
};
const PARTS = {
  async post() { // the post process sliders, in every tab
    const load = { main: async () => { const f = await sample('weapon.glb'); if (f) await loadBase(f); }, vm: loadSample, inv: loadSampleItems };
    const slide = async (id, v) => { const e = $(id + 'R'); e.value = v; e.dispatchEvent(new Event('input')); await settled(); }; // move the slider itself, not the number
    const reset = async () => { $('ppReset').onclick(); await settled(); };
    for (const tab of ['main', 'vm', 'inv']) {
      await switchTab(tab); await load[tab](); await settled(); if (!S.P.finals) { lines.push('skip  no sample model for ' + tab); continue; }
      const h0 = hash(), a = stats(), dead = [], stuck = [];
      for (const [id, , min, max, def] of POST.slice(0, 10)) for (const v of [min, max]) { if (v === def) continue; await slide(id, id === 'ppHue' ? v / 2 : id === 'ppPoster' ? 4 : v); if (hash() === h0) dead.push(id + v); await reset(); if (hash() !== h0) stuck.push(id + v); }
      ok(!dead.length, `post: ${tab}, every slider changes the picture both ways ${dead}`); ok(!stuck.length, `post: ${tab}, reset gives the untouched picture ${stuck}`);
      const at = async (id, v) => { await slide(id, v); const r = stats(); await reset(); return r; };
      ok((await at('ppContrast', -50)).dev < a.dev && (await at('ppContrast', 30)).dev > a.dev, `post: ${tab}, contrast`);
      ok((await at('ppBright', 40)).mean > a.mean && (await at('ppBright', -40)).mean < a.mean && (await at('ppMid', 50)).mean > a.mean, `post: ${tab}, brightness and midtones`);
      ok((await at('ppSat', -100)).chroma < 1 && (await at('ppSat', 60)).chroma > a.chroma, `post: ${tab}, saturation`); ok((await at('ppWarm', 80)).warm > a.warm && (await at('ppWarm', -80)).warm < a.warm, `post: ${tab}, warmth`);
      ok(Math.abs((await at('ppHue', 120)).mean - a.mean) < 12, `post: ${tab}, hue shift keeps the brightness`);
      await slide('ppPoster', 3); await slide('ppDither', 100); const po = [...stats().cols]; ok(po.length <= 27 && po.every(v => [v >> 16, v >> 8 & 255, v & 255].every(k => k === 0 || k === 255 || Math.abs(k - 127.5) < 1)), `post: ${tab}, posterize leaves 3 shades per channel`); await reset();
      // palette sliders
      await set('palette', 'db32'); const own = new Set(PALETTES.find(p => p.id === 'db32').colors.map(([r, g, b]) => r << 16 | g << 8 | b)), h1 = hash(), only = () => [...stats().cols].every(v => own.has(v));
      await slide('ppMix', 0); ok(hash() === h0, `post: ${tab}, palette strength 0 = no palette`); await slide('ppMix', 50); ok(hash() !== h0 && hash() !== h1, `post: ${tab}, palette strength 50 is in between`); await reset(); ok(hash() === h1 && only(), `post: ${tab}, full strength uses only palette colors`);
      await slide('ppDither', 60); ok(hash() !== h1 && only(), `post: ${tab}, dither stays inside the palette`); await reset();
      await slide('ppMax', 5); let c = stats().cols; ok(c.size > 1 && c.size <= 5 && only(), `post: ${tab}, max colors limits a ready-made palette`); await set('palette', '32'); c = stats().cols; ok(c.size > 1 && c.size <= 5, `post: ${tab}, max colors limits an automatic palette`); await reset(); await set('palette', '0');
      await slide('ppContrast', 35); await slide('ppSat', 40); await slide('ppWarm', 30); const h2 = hash(); await set('ppOn', false); ok(hash() === h0, `post: ${tab}, unticking Enabled shows the original`); await set('ppOn', true); ok(hash() === h2, `post: ${tab}, ticking it brings the settings back`);
      if (tab !== 'main') { await set('palette', 'db32'); await slide('ppDither', 50); }
      $('gPost').scrollIntoView(); uiFits(); await shot('ui_post_' + tab);
      if (tab === 'vm') for (const x of S.anims) x.include = x.name === 'fire'; if (tab === 'main') { addProc('still'); S.anims.forEach(x => { x.include = !!x.proc; }); await settled(); }
      const r = await runBake(false); ok(r && r.meta.settings.postProcess.Contrast === 35 && r.meta.settings.postProcess.Sat === 40, `post: ${tab}, bake uses and records it`);
      if (tab === 'inv' && r) { // the saved icon is exactly the preview
        await settled(); ok(r.meta.palette.length === 32 && only(), 'post: baked icons keep to the palette');
      }
    }
    await wait(700); const s = await (await api('settings', null, 'GET')).json(); ok(s.inv.ppDither === '50' && s.main.ppDither === '0' && s.main.ppContrast === '35', 'post: saved separately for each tab');
  },
  async lights() { // the light box, in every tab
    const box = $('lbox'); box.setPointerCapture = () => {};
    const ev = (t, x, y, o) => box.dispatchEvent(new PointerEvent(t, { clientX: x, clientY: y, pointerId: 1, ...o }));
    const dragBy = async (id, dx, dy, o) => { const p = handleAt(id); ev('pointerdown', p.x, p.y, o); ev('pointermove', p.x + dx / 2, p.y + dy / 2, o); ev('pointermove', p.x + dx, p.y + dy, o); ev('pointerup', p.x + dx, p.y + dy, o); await settled(); return p; };
    const load = { main: async () => { const f = await sample('Paladin_J_Nordstrom.fbx') || await sample('weapon.glb'); if (f) await loadBase(f); }, vm: loadSample, inv: loadSampleItems };
    for (const tab of ['main', 'vm', 'inv']) {
      await switchTab(tab); ok(!S.lights.length, `lights: ${tab} starts with its own empty set`); await load[tab](); await settled(); if (!S.P.finals) { lines.push('skip  no sample model for ' + tab); continue; }
      const h0 = hash(); for (const t of ['point', 'spot', 'sun']) {
        document.querySelector(`[data-light=${t}]`).click(); await settled(); const h1 = hash(); ok(h1 !== h0, `lights: ${tab}, a ${t} light shows`);
        S.lights[0].on = false; await settled(); ok(hash() === h0, `lights: ${tab}, switching the ${t} light off restores the picture`);
        document.querySelector('#lightList .row button:last-child').click(); await settled(); ok(!S.lights.length && $('lightProps').hidden, `lights: ${tab}, the ${t} light can be removed`);
      }
      // only one light, dragged from the right side to the left in the front view
      await set('ambient', '0'); await set('keyI', '0'); await set('reflect', '0'); document.querySelector('[data-view="0,0"]').click(); document.querySelector('[data-light=point]').click(); await set('ltZ', '30'); await set('ltY', '0'); await set('ltX', '80');
      const R = halves(0), p = handleAt(0), before = { ...S.lights[0] }; await dragBy(0, -120, 0); const L = halves(0), q = handleAt(0), l = S.lights[0];
      // a first-person gun only shows its left side, so there the left light must simply reach more of it
      ok(tab === 'vm' ? L[0] + L[1] > (R[0] + R[1]) * 1.1 : R[1] > R[0] && L[0] > L[1], `lights: ${tab}, dragging moves the light side (right ${R.map(v => v.toFixed(0))}, left ${L.map(v => v.toFixed(0))})`);
      ok(Math.abs(q.x - p.x + 120) < 2 && Math.abs(q.y - p.y) < 2 && Math.abs(l.z - before.z) < 0.2, `lights: ${tab}, the handle stays under the pointer`);
      await dragBy(0, 0, 40, { shiftKey: true }); ok(S.lights[0].z > before.z + 5, `lights: ${tab}, Shift+drag changes depth`);
      for (const [k, v] of [['ambient', '1'], ['keyI', '3'], ['reflect', '1']]) await set(k, v);
      S.lights[0].color = '#ff3010'; document.querySelector('[data-light=spot]').click(); S.lights[1].color = '#3080ff'; document.querySelector('[data-view="-32,22"]').click(); refreshLights(); await settled();
      $('gLights').scrollIntoView(); uiFits(); await shot('ui_lights_' + tab);
    }
    // same light, same picture, whatever units the model was made in
    await switchTab('inv'); $('itClear').onclick(); await wait(80); for (const k of [1, 0.01, 100]) { const o = sampleItems()[0][1]; o.scale.setScalar(k); addItem(o, 'x' + k); } await set('ivFit', 'fill'); await settled();
    const h = [0, 1, 2].map(i => halves(i)[0]); ok(Math.max(...h) - Math.min(...h) < 1.5, `lights: brightness does not depend on model units (${h.map(v => v.toFixed(1))})`);
    const a0 = $('keyAngle').value; document.querySelector('[data-view="0,90"]').click(); await dragBy('key', 60, 0); ok($('keyAngle').value !== a0, 'lights: the key light can be dragged too');
    const y0 = handleAt(0).x; ev('pointerdown', box.getBoundingClientRect().left + 4, box.getBoundingClientRect().top + 4); ev('pointermove', box.getBoundingClientRect().left + 60, box.getBoundingClientRect().top - 40); ev('pointerup', 0, 0); ok(Math.abs(handleAt(0).x - y0) > 2, 'lights: dragging empty space turns the box');
    const keep = { ...S.lights[0] }, br = box.getBoundingClientRect(); let out = 0; // every corner of the box can be reached from every fixed view
    for (const v of ['-32,22', '0,0', '90,0', '0,90']) { document.querySelector(`[data-view="${v}"]`).click(); for (let i = 0; i < 8; i++) { Object.assign(S.lights[0], { x: i & 1 ? 100 : -100, y: i & 2 ? 100 : -100, z: i & 4 ? 100 : -100 }); const q = handleAt(0); if (q.x < br.left || q.x > br.right || q.y < br.top || q.y > br.bottom) out++; } }
    Object.assign(S.lights[0], keep); await settled(); ok(!out, 'lights: no corner of the box is out of view ' + (out || ''));
    const r = await runBake(false); ok(r && r.meta.settings.lights.length === 2 && r.meta.settings.lights[0].color === '#ff3010', 'lights: bake uses and records them');
    await wait(700); const sv = await (await api('settings', null, 'GET')).json(); ok(sv.lights.inv.length === 2 && sv.lights.vm.length === 2 && JSON.stringify(cleanLights(sv.lights.inv)) === JSON.stringify(S.lights), 'lights: saved for every tab');
    ok(cleanLights([{ type: 'nope' }, null, { type: 'spot', x: 'a', power: 1e9 }]).length === 1 && !cleanLights('x').length, 'lights: damaged settings are ignored');
    S.lights.pop(); $('ltShare').onclick(); await settled(); await switchTab('vm'); await settled(); ok(S.lights.length === 1, 'lights: can be shared with the other tabs'); S.lights[0].x = 1; await switchTab('inv'); ok(S.lights[0].x !== 1, 'lights: shared ones stay independent');
    while (S.lights.length < 12) document.querySelector('[data-light=point]').click(); document.querySelector('[data-light=point]').click(); await settled(); ok(S.lights.length === 12 && opaque().cover > 0.02, 'lights: 12 at once work, more are refused');
  },
  async items() { // the inventory tab
    ok([...document.querySelectorAll('body *')].every(e => getComputedStyle(e).borderRadius === '0px'), 'ui: no rounded corners');
    ok([...document.querySelectorAll('details')].every(e => { const s = getComputedStyle(e); return s.borderWidth === '0px' && s.boxShadow === 'rgb(0, 0, 0) 1px 1px 0px 0px' && (!e.offsetWidth || e.getBoundingClientRect().right + 1 <= e.parentElement.getBoundingClientRect().left + e.parentElement.clientLeft + e.parentElement.clientWidth); }), 'ui: groups have a hard 1px shadow, not cut off, and no border');
    await switchTab('inv'); await shot('ui_items_empty'); await loadSampleItems(); await settled(); const n = S.items.length;
    ok(n === 6 && S.P.finals.length === n, 'items: every sample item gets a picture'); uiFits();
    const real = (await Promise.all(['weapon.glb', 'Paladin_J_Nordstrom.fbx', 'weapon.glb'].map(sample))).filter(Boolean);
    await loadItems([...real, { name: 'broken.glb', arrayBuffer: async () => new ArrayBuffer(8) }]); await settled();
    ok(S.items.length === n + real.length && new Set(S.items.map(i => i.name)).size === S.items.length, `items: ${real.length} model files added in one go, a broken one is skipped`);
    const fits = () => S.P.finals.every((_, i) => { const m = margins(i), px = 128 * 0.06; return Math.min(...m) >= px - 1 && Math.min(...m) <= px + 3 && Math.abs(m[0] - m[2]) <= 2 && Math.abs(m[1] - m[3]) <= 2; });
    ok(fits(), 'items: each fills its slot, centered, inside the padding'); await shot('ui_items');
    // selftest.ps1 looks these rows up in the screenshot: one accent-colored pixel each
    for (const e of document.querySelectorAll('input[type=range]')) { const r = e.getBoundingClientRect(), k = devicePixelRatio; if (r.width && r.bottom < innerHeight) lines.push(`slider ui_items ${e.id} ${Math.ceil(r.left * k + 2 * k)} ${Math.floor(r.right * k - 2 * k)} ${Math.round((r.top + r.height / 2) * k)}`); }
    for (const r of ['0,90,45', '90,0,0']) for (const f of ['0', '60']) { document.querySelector(`[data-r="${r}"]`).click(); await set('ivFov', f); await wait(80); await settled(); ok(fits(), `items: still fits when turned to ${r}, perspective ${f}`); }
    const all = () => S.P.finals.map((_, i) => margins(i).join()); document.querySelector('[data-r="0,0,0"]').click(); await set('ivFov', '0'); await wait(80); await settled(); const a = all();
    await set('ivX', '10'); const b = all(); ok(a.every((s, i) => { const [l, , r] = s.split(',').map(Number), [L, , R] = b[i].split(',').map(Number); return Math.abs(L - l - 13) <= 1 && (r < 13 || Math.abs(r - R - 13) <= 1); }), 'items: moving moves every item by the same amount'); await set('ivX', '0');
    const h0 = hash(), cv = $('view'), ev = (t, x, y, o) => cv.dispatchEvent(new PointerEvent(t, { clientX: x, clientY: y, pointerId: 1, ...o })); cv.setPointerCapture = () => {};
    ev('pointerdown', 700, 300); ev('pointermove', 740, 300); ev('pointerup', 740, 300); await settled(); ok(+$('ivRY').value > 5 && hash() !== h0, 'items: dragging turns them');
    cv.dispatchEvent(new WheelEvent('wheel', { deltaY: 100, cancelable: true })); await settled(); ok($('ivZoom').value === '95', 'items: the wheel zooms');
    $('ivReset').onclick(); await wait(80); await settled(); ok($('ivRX').value === '20' && $('ivZoom').value === '100', 'items: reset');
    await set('ivFit', 'same'); const small = S.items.reduce((m, it, i) => it.size < S.items[m].size ? i : m, 0), mm = margins(small); ok(Math.min(...mm) > 12, 'items: true relative size keeps small things small'); await set('ivFit', 'fill');
    await set('ivPreset', '256x128'); ok(S.P.finals.every(f => f.width === 256 && f.height === 128), 'items: wide icons'); await set('ivPreset', '64x64');
    S.items[1].include = false; for (const [k, v] of [['pixel', true], ['outline', true], ['palette', 'db32']]) await set(k, v); await shot('ui_items_pixel');
    const r = await runBake(false), m = r && r.meta; ok(m && m.items.length === S.items.length - 1 && !m.items.some(i => i.name === S.items[1].name) && new Set(m.items.map(i => i.x + ',' + i.y)).size === m.items.length && m.items.every(i => i.x + 64 <= m.sheetWidth && i.y + 64 <= m.sheetHeight), 'items: bake writes every ticked item into the sheet');
    ok(m && !m.qc.warnings.length, 'items: nothing cut off ' + (m ? m.qc.warnings : '')); ok(await runBake(true), 'items: ZIP bake');
    await wait(700); const sv = await (await api('settings', null, 'GET')).json(); ok(sv.inv.ivW === '64' && sv.main.pixel === false && sv.tab === 'inv', 'items: settings are saved for this tab only');
    await switchTab('vm'); await loadSample(); await settled(); ok(S.anims.length === 5 && opaque().cover > 0.03, 'items: the viewmodels tab still works next to it'); await switchTab('inv'); await settled(); ok(S.P.finals.length === S.items.length - 1, 'items: items survive switching tabs');
    let k = 0; await set('pixel', false); await set('ivPreset', '128x128'); while (S.items.length < 60) { await loadSampleItems(); k++; } await settled(); const t = performance.now(); await settled(); lines.push(`info  preview of ${S.items.length} items: ${(performance.now() - t).toFixed(0)} ms`); uiFits(); await shot('ui_items_many');
    $('itClear').onclick(); await wait(80); await settled(); ok(!S.items.length && !S.P.finals && !S.origMat.size && !$('itemEmpty').hidden, 'items: remove all');
  },
  async res() { // the game resolution picker
    await switchTab('vm'); await loadSample(); await settled();
    const pick = async v => { await set('vmPreset', v); await wait(100); await settled(); };
    ok($('vmPreset').value === '640x480', 'res: picker shows the current resolution'); await shot('ui_res_640x480');
    await set('vmX', '10'); await pick('1920x1080');
    const cv = S.P.finals[0]; ok(cv.width === 1920 && cv.height === 1080 && $('vmW').value === '1920', 'res: preview renders at the picked resolution');
    ok($('vmX').value === '10', 'res: a new resolution starts from the current placement');
    await set('vmX', '-12'); await set('vmY', '14'); await set('vmFov', '80'); uiFits(); await shot('ui_res_1920x1080'); const h = hash();
    await pick('640x480'); ok($('vmX').value === '10' && $('vmXR').value === '10' && $('vmY').value === '0' && $('vmFov').value === '65', 'res: going back restores that placement');
    await pick('1920x1080'); ok($('vmX').value === '-12' && $('vmY').value === '14' && $('vmFov').value === '80' && hash() === h, 'res: each resolution keeps its own placement');
    $('vmW').value = '1000'; $('vmW').dispatchEvent(new Event('input')); $('vmW').dispatchEvent(new Event('change')); await wait(100); await settled();
    ok($('vmPreset').value === '' && S.P.finals[0].width === 1000 && $('vmX').value === '-12', 'res: a typed size works');
    await switchTab('main'); await switchTab('vm'); await pick('640x480'); ok($('vmX').value === '10', 'res: placements survive switching tabs');
    const bad = []; for (const o of [...$('vmPreset').options]) if (o.value) { await pick(o.value); const f = S.P.finals[0]; if (`${f.width}x${f.height}` !== o.value || opaque().cover < 0.02 || $('vmPreset').value !== o.value) bad.push(o.value); }
    ok(!bad.length, 'res: every listed resolution renders ' + bad.join(', '));
    await loadSample(); await pick('640x480'); ok($('vmX').value === '0', 'res: a new model starts fresh');
    await switchTab('main'); ok(!$('resBar').offsetParent && $('viewWrap').clientHeight > 200, 'res: the picker is only in the viewmodels tab');
  },
  async hd() { // speed and a full bake at 1080p
    await switchTab('vm'); await loadSample(); await set('vmPreset', '1920x1080'); await wait(100); await settled();
    let t = performance.now(); await settled(); const full = performance.now() - t;
    S.P.playing = true; t = performance.now(); await settled(); const quick = performance.now() - t; S.P.playing = false; lines.push(`info  1080p preview: ${full.toFixed(0)} ms, ${quick.toFixed(0)} ms while moving`);
    await set('charName', 'rifle_1080'); await set('wFrames', false); t = performance.now(); const r = await runBake(false);
    ok(r && r.meta.settings.screenWidth === 1920 && r.meta.animations.length === 5 && inBounds(r.meta) && !r.meta.qc.errors.length, `res: 1080p bake (${((performance.now() - t) / 1000).toFixed(1)}s)`);
    ok(r && r.meta.animations.every(a => a.frames.every(f => f.screenX >= 0 && f.screenX + f.w <= 1920 && f.screenY + f.h <= 1080)), 'res: 1080p cells stay on the screen');
  },
  async look() { // the Settings window
    const css = n => getComputedStyle(document.documentElement).getPropertyValue(n).trim();
    for (const [id, t] of Object.entries(THEMES)) {
      const p = palette(t), low = Math.min(contrast(p.fg, p.panel), contrast(p.fg, p.box), contrast(p.fg, p.field), contrast(p.fg, p.btn), contrast(p.dim, p.box), contrast(p.dim, p.panel), contrast(p.dim, p.bg), contrast(p.acct, p.panel), contrast(p.onacc, p.acc), contrast(p.err, p.field), contrast(p.ok, p.field), contrast(p.warn, p.field));
      ok(low >= 4.5, `look: ${id} text is readable (lowest contrast ${low.toFixed(1)})`);
    }
    await switchTab('vm'); await loadSample();
    $('openLook').onclick(); ok($('look').open, 'look: Settings opens'); await shot('ui_look');
    ok($('lkFont').options.length > 10 && [...$('lkFont').options].some(o => o.value === 'Arial'), `look: lists installed fonts (${$('lkFont').options.length})`);
    document.querySelector('#themes [data-t=light]').click(); ok(css('--panel') === THEMES.light.panel && css('color-scheme') === 'light', 'look: light theme applies'); await shot('ui_look_light');
    $('lk_acc').value = '#c03080'; $('lk_acc').oninput(); ok(look.theme === 'custom' && css('--acc') === '#c03080', 'look: changing a color makes a custom theme');
    await wait(700); const s = (await (await api('settings', null, 'GET')).json()).look; ok(s.theme === 'custom' && s.colors.acc === '#c03080', 'look: choices are saved');
    ok(!await loadFontFile(new File(['nope'], 'bad.ttf')) && look.font === 'Determination', 'look: a broken font file is refused');
    ok(await loadFontFile(new File([await (await fetch('/minecraftia.ttf')).arrayBuffer()], 'My Font.ttf')) && look.font === 'user' && $('lkFont').selectedOptions[0].text === 'My Font' && (await (await api('font', null, 'GET')).arrayBuffer()).byteLength > 1000, 'look: a font file loads and is kept');
    ok(Math.abs(capOffset('UserFont').off) < 0.13, 'look: a loaded font file is centered too');
    $('look').close();
    for (const [f, n, t] of [['W95font', 12, 'win95'], ['MS Sans Serif Pixel', 13, 'jungle'], ['Minecraftia', 8, 'midnight'], ['Arial', 18, 'black']]) {
      setTheme(t); setFont(f); setSize(n); await wait(100); await settled();
      ok(document.fonts.check(`${n}px "${f}"`), `look: ${f} is available`); const co = capOffset(f).off; ok(Math.abs(co) < 0.13, `look: ${f} sits in the middle of its line (off by ${co.toFixed(2)} em)`); uiFits(); ok(document.documentElement.scrollHeight <= innerHeight && $('viewWrap').clientHeight > 200, `look: layout holds at ${n}px`); await shot('ui_look_' + t);
    }
    await switchTab('main'); await settled(); uiFits(); ok(!$('pvLabel').textContent, 'tabs: an empty tab shows no frame info'); await shot('ui_look_main_big');
    // what a restart does: start from the default look, then hand it the saved one
    $('lk_acc').value = '#c03080'; $('lk_acc').oninput(); setFont('user'); setSize(14); await wait(700);
    const kept = (await (await api('settings', null, 'GET')).json()).look; $('lkReset').onclick(); look.userFont = '';
    for (const o of [...document.fonts]) if (o.family.replace(/"/g, '') === 'UserFont') document.fonts.delete(o);
    await initLook(kept, () => {}, () => {});
    ok(look.theme === 'custom' && css('--acc') === '#c03080' && look.size === 14 && look.font === 'user' && look.userFont === 'My Font' && $('lkFont').value === 'user' && [...document.fonts].some(o => o.family.replace(/"/g, '') === 'UserFont'), 'look: colors, size and font file come back after a restart');
    await initLook({ theme: 'nope', font: 'No Such Font', size: 'x', colors: 5 }, () => {}, () => {}); ok(look.font === 'Determination' && look.size === 12, 'look: a missing font or damaged settings fall back safely');
    $('lkReset').onclick(); ok(look.theme === 'charcoal' && look.font === 'Determination' && look.size === 12, 'look: reset goes back to the default');
  },
  async main() { // the original baker, with the paladin from experiments\uploads
    await shot('ui_main_empty');
    ok(await refused('../x.txt') && await refused('a/../../x.txt') && await refused('C:/x.txt') && await refused('a\\b.txt'), 'files: writes outside the output folder are refused');
    ok((await fetch('/api/info')).status === 403, 'files: requests without the token are refused');
    const pal = await sample('Paladin_J_Nordstrom.fbx'); if (!pal) { lines.push('skip  no sample character in ..\\experiments\\uploads'); return; }
    await loadBase(pal); ok(S.model && S.rootBone, 'main: FBX character loads with a skeleton');
    const an = []; for (const n of ['sword_and_shield_idle_2.fbx', 'sword_and_shield_crouch.fbx', 'sword_and_shield_attack.fbx']) { const f = await sample(n); if (f) an.push(f); }
    await loadAnims(an); await settled();
    const good = S.anims.filter(a => a.include); ok(good.length === an.length && good.every(a => a.bound > 0), 'main: animation files bind to the skeleton');
    for (const a of good) a.frames = 6;
    ok(S.P.finals.length === 8 && opaque().cover > 0.02, 'main: preview draws 8 directions');
    await shot('ui_main'); uiFits();
    const r = await runBake(false);
    ok(r && r.meta.animations.length === an.length && inBounds(r.meta), 'main: bake writes every sheet');
    ok(r && r.meta.animations.every(a => a.sheetWidth === 6 * 128 && a.sheetHeight === 8 * 128), 'main: rows are directions, columns are frames');
    ok(r && !r.meta.qc.errors.length, 'main: QC has no errors');
    await switchTab('vm'); ok(S.id === 'vm' && !S.model, 'tabs: viewmodels tab has its own empty workspace'); await shot('ui_vm_empty');
    await loadSample(); await set('pixel', true);
    await switchTab('main'); await settled(); ok(S.model && S.anims.length === 4 && !$('pixel').checked && S.P.finals.length === 8, 'tabs: main tab kept its model and settings');
  },
  async rifle() { // viewmodel tab with the built-in rifle
    await switchTab('vm'); await loadSample(); await settled();
    ok(S.anims.length === 5 && S.anims.every(a => a.bound === a.total), 'vm: sample rifle loads with 5 animations');
    let o = opaque(); ok(o.cover > 0.03 && o.cover < 0.6, `vm: gun covers ${(o.cover * 100).toFixed(1)}% of the screen`);
    ok(o.lum > 25, `vm: gun is lit (average brightness ${o.lum.toFixed(0)})`);
    const mz = S.P.mark.muzzle; ok(mz && mz.x > 320 && mz.x < 520 && mz.y > 240 && mz.y < 420, `vm: muzzle lands right of and below center (${mz && mz.x}, ${mz && mz.y})`);
    await set('mzNode', ''); const au = S.P.mark.muzzle; ok(au && Math.hypot(au.x - mz.x, au.y - mz.y) < 8, `vm: auto muzzle finds the barrel tip (${au && au.x}, ${au && au.y})`);
    await set('mzNode', 'Muzzle'); await shot('ui_vm'); uiFits();
    await set('vmMirror', true); const ml = S.P.mark.muzzle; ok(Math.abs(ml.x + mz.x - 640) < 1 && Math.abs(ml.y - mz.y) < 1, 'vm: left-handed is an exact mirror'); await set('vmMirror', false);
    const h0 = hash(); $('view').dispatchEvent(new WheelEvent('wheel', { deltaY: -100, cancelable: true })); await settled(); ok(+$('vmZ').value === 2 && hash() !== h0, 'vm: mouse wheel pushes the gun away');
    await wait(700); const saved = await (await api('settings', null, 'GET')).json(); ok(saved.vm.vmZ === '2' && saved.main.vmZ === '0', 'settings: saved separately for each tab');
    $('vmReset').onclick(); await wait(100); await settled(); ok(hash() === h0, 'vm: reset puts it back');
    await set('vmCam', ''); await set('vmFollow', 'none'); $('vmAuto').onclick(); await wait(100); await settled(); const ap = S.P.mark.muzzle, ac = opaque().cover;
    ok(ap && ap.x > 320 && ap.x < 560 && ap.y > 240 && ap.y < 440 && ac > 0.03 && ac < 0.6, `vm: auto place puts a rifle bottom right (muzzle ${ap && ap.x}, ${ap && ap.y}, covers ${(ac * 100).toFixed(1)}%)`); await shot('ui_vm_autoplace');
    await set('vmCam', 'Camera'); $('vmReset').onclick(); await wait(100); await settled();
    await show('fire'); await set('mzFlash', 'off'); o = opaque(); await set('mzFlash', 'light'); const lit = opaque(); ok(lit.lum > o.lum + 3, `vm: flash lights the gun (${o.lum.toFixed(0)} to ${lit.lum.toFixed(0)})`);
    await set('mzFlash', 'full'); ok(opaque().cover > lit.cover + 0.002, 'vm: flash is drawn at the muzzle'); await shot('ui_vm_fire');
    const r = await runBake(false);
    ok(r && r.meta.animations.length === 5 && inBounds(r.meta), 'vm: bake writes every sheet');
    ok(r && r.meta.animations.every(a => a.frames.every(f => f.screenX >= 0 && f.screenX + f.w <= 640 && f.screenY + f.h <= 480)), 'vm: trimmed cells stay on the screen');
    ok(r && r.meta.animations.find(a => a.name === 'fire').frames[0].muzzleFlash === true, 'vm: metadata marks flash frames');
    ok(r && !r.meta.qc.errors.length, 'vm: QC has no errors');
  },
  async pixel() { // classic resolution, palette, outline, ZIP, built-in moves
    await switchTab('vm'); await loadSample();
    await set('vmPreset', '320x200'); ok($('vmAspect').value === '43', 'vm: 320x200 preset turns on the 4:3 stretch');
    for (const [k, v] of [['pixel', true], ['ps', '1'], ['palette', '32'], ['outline', true], ['mzFlash', 'full'], ['charName', 'rifle_320'], ['vmTrim', 'shared']]) await set(k, v);
    await show('fire'); await shot('ui_vm_pixel');
    let r = await runBake(false); const cells = r && new Set(r.meta.animations.map(a => a.frameWidth + 'x' + a.frameHeight));
    ok(r && cells.size === 1 && r.meta.palette.length <= 32 && inBounds(r.meta), 'vm: pixel-art bake, one shared cell, 32 colors');
    ok(r && r.meta.palette.some(p => { const v = parseInt(p.slice(1), 16); return (v >> 16) > 220 && (v >> 16) - (v & 255) > 90; }), 'vm: shared palette keeps the flash colors');
    ok(r && new Set(r.meta.palette).size === r.meta.palette.length, 'vm: no wasted palette entries');
    ok(PALETTES.length >= 64 && [...$('palette').options].length === PALETTES.length + 8, `palettes: ${PALETTES.length} ready-made ones are listed`);
    const off = []; await set('outlineColor', '#ff00aa');
    for (const p of PALETTES) {
      await set('palette', p.id); const own = new Set(p.colors.map(([r, g, b]) => r << 16 | g << 8 | b)), d = pixels();
      let bad = own.size !== p.colors.length || $('swatches').children.length !== p.colors.length || $('swatches').hidden; for (let i = 0; i < d.length; i += 4) if (d[i + 3] && !own.has(d[i] << 16 | d[i + 1] << 8 | d[i + 2])) bad = true;
      if (bad) off.push(p.id);
    }
    ok(!off.length, 'palettes: every pixel, outline included, uses only the chosen palette ' + off.join(', '));
    await set('outlineColor', '#140c1c'); $('palette').scrollIntoView({ block: 'center' });
    for (const n of ['pico-8', 'gameboy', 'vga-13h']) { await set('palette', n); uiFits(); await shot('ui_pal_' + n); }
    await set('charName', 'rifle_gameboy'); await set('palette', 'gameboy'); r = await runBake(false);
    ok(r && r.meta.palette.join() === '#9bbc0f,#8bac0f,#306230,#0f380f' && r.meta.settings.paletteName === 'Game Boy' && r.meta.palette.includes(r.meta.settings.outline), 'palettes: bake uses the ready-made palette');
    await set('palette', '32'); ok($('swatches').hidden, 'palettes: automatic ones still work');
    ok(await runBake(true), 'vm: ZIP bake');
    S.anims = []; for (const k of ['still', 'sway', 'bob', 'fire', 'draw', 'holster']) addProc(k);
    await settled(); await set('charName', 'rifle_moves');
    r = await runBake(false); ok(r && r.meta.animations.length === 6 && !r.meta.qc.errors.length, 'vm: built-in moves bake');
  },
  async character() { // a whole character as first-person arms, then holding a separate gun; then a lone prop
    await switchTab('vm'); const pal = await sample('Paladin_J_Nordstrom.fbx'); if (!pal) { lines.push('skip  no sample character in ..\\experiments\\uploads'); return; }
    await loadBase(pal);
    ok(/head/i.test($('vmCam').value) && $('vmHideCam').checked, `vm: eye found at ${$('vmCam').value} and head hidden`);
    ok(/right.?hand$/i.test($('wpNode').value), `vm: right hand found (${$('wpNode').value})`);
    await loadAnims([await sample('sword_and_shield_idle_2.fbx')]); await settled();
    ok($('pvAnim').selectedOptions[0].text === 'idle', 'vm: preview skips the T-pose clip');
    const armed = opaque().cover; ok($('vmArms').checked, 'vm: whole character starts as arms only');
    $('vmArms').checked = false; $('vmArms').onchange(); await wait(150); await settled(); const whole = opaque().cover; ok(whole > armed * 1.2, `vm: unticking arms only brings the body back (${(armed * 100).toFixed(1)}% to ${(whole * 100).toFixed(1)}%)`);
    $('vmArms').checked = true; $('vmArms').onchange(); await wait(150); await settled(); ok(opaque().cover === armed, 'vm: ticking it again removes the body');
    const c0 = opaque().cover; ok(c0 > 0.005, `vm: arms are in view (${(c0 * 100).toFixed(1)}%)`); await shot('ui_vm_character');
    const gun = await sample('weapon.glb'); if (!gun) return;
    await loadWeapon(gun); $('vmAuto').onclick(); await wait(100); await settled(); $('pvGuides').checked = false;
    const c1 = opaque().cover;
    ok(S.weapon && S.hold.parent === S.nodeNames.get($('wpNode').value), 'vm: separate weapon attaches to the hand'); ok(Math.abs(c1 - c0) > 0.001, `vm: weapon shows up in the picture (${(c1 * 100).toFixed(1)}%)`);
    $('gWeapon').open = $('gParts').open = true; $('gWeapon').scrollIntoView(); await shot('ui_vm_weapon'); uiFits();
    $('wpRemove').onclick(); await wait(200); $('vmAuto').onclick(); await wait(100); await settled(); ok(!S.weapon && Math.abs(opaque().cover - c0) < 0.001, 'vm: removing the weapon restores the picture');
    S.anims = []; await loadBase(gun); addProc('still'); await settled(); const o = opaque();
    ok(o.cover > 0.02 && o.cover < 0.8, `vm: a prop with no camera is auto placed in view (${(o.cover * 100).toFixed(1)}%)`); await shot('ui_vm_prop');
  },
};
export async function run(part) {
  const errs = []; addEventListener('error', e => errs.push(e.message)); addEventListener('unhandledrejection', e => errs.push(String(e.reason && e.reason.stack || e.reason)));
  const ce = console.error; console.error = (...a) => { errs.push(a.map(x => x && x.stack || String(x)).join(' ')); ce(...a); };
  const t = performance.now();
  try { await PARTS[part](); } catch (e) { ok(false, 'crashed: ' + e.stack); }
  ok(!errs.length, 'no script errors ' + errs.join('\n'));
  await api('test/done?fails=' + fails, `[${part}] ${((performance.now() - t) / 1000).toFixed(1)}s\n${lines.join('\n')}\n${fails ? fails + ' FAILED\n---- log ----\n' + $('log').innerText : 'passed'}\n`);
}
