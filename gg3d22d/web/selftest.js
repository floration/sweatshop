// Run by build.bat in off-screen windows, one per part, all at the same time: gg3d22d.exe --selftest=<part>
// Exercises both tabs end to end, saves screenshots of the UI, and reports pass/fail back to the exe.
import { $, S, api } from './state.js';
import { switchTab, loadBase, loadAnims, loadSample, loadWeapon, addProc, runBake, settled } from './app.js';
import { THEMES, look, palette, contrast, setTheme, setFont, setSize, loadFontFile, capOffset, initLook } from './look.js';
import { PALETTES } from './palettes.js';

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

const PARTS = {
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
