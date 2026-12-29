// Runs inside gg3d22d (its own page, its own 2D Viewmodels tab and bake), where its self test normally sits: build.bat compiles a private copy of
// ../gg3d22d with this file in that place, gg3d22d itself is not changed. One gun per run: ggbake.exe --selftest=<gun>
// The gun comes from tools/weapons.py as obj/bk/experiments/uploads/<gun>.glb. big<gun> bakes only its first picture, three times as large, to look at.
import { $, S, api } from './state.js';
import { switchTab, loadBase, runBake, settled } from './app.js';
const set = async (id, v) => { const e = $(id); if (e.type === 'checkbox') e.checked = v; else e.value = v; e.dispatchEvent(new Event('input')); await settled(); };
export async function run(part) {
  const errs = []; addEventListener('error', e => errs.push(e.message)); addEventListener('unhandledrejection', e => errs.push(String(e.reason && e.reason.stack || e.reason)));
  const big = part.startsWith('big'), gun = big ? part.slice(3) : part, quiet = gun === 'knife' || gun === 'glocks' || gun === 'mps'; let note = '';
  try {
    await switchTab('vm');
    await set('vmW', big ? '960' : '480'); await set('vmH', big ? '540' : '270'); await set('vmFwd', '-z'); await set('vmFov', '91.49');   // 480x270 with 60 degrees from top to bottom: the game's picture
    const f = await fetch('/test/' + gun + '.glb'); if (!f.ok) throw new Error('no model'); const raw = await f.arrayBuffer();
    await loadBase({ name: gun + '.glb', arrayBuffer: async () => raw }); await settled();
    await set('vmFov', '91.49'); await set('vmFwd', '-z');
    for (const id of ['vmX', 'vmY', 'vmZ', 'vmRX', 'vmRY', 'vmRZ']) await set(id, '0');   // weapons.py already put it where the hands belong
    await set('mzNode', 'muzzle'); await set('mzFlash', quiet ? 'off' : 'full'); await set('mzSize', gun === 'mossberg' || gun === 'sniper' || gun === 'thermal' ? '32' : '22'); await set('mzLight', '2');
    await set('ambient', '1.35'); await set('keyI', '3.4'); await set('keyAngle', '-35'); await set('reflect', '0.5');
    await set('pixel', true); await set('ps', '1'); await set('down', 'smooth'); await set('hardAlpha', true); await set('palette', '192'); await set('vmTrim', 'anim');
    await set('wFrames', false); await set('wGifs', false); await set('wContact', false); await set('charName', part);
    for (const a of S.anims) { const n = a.raw.tracks[0].times.length, one = a.name.startsWith('idle'); a.include = !big || a.name === 'idle' || a.name === 'reload_2' || (gun === 'knife' && a.name === 'fire'); a.loop = one; a.frames = one ? 1 : big ? Math.min(n, 9) : n; a.flash = a.name.startsWith('fire') && !quiet ? 1 : 0; }
    const r = await runBake(false); if (!r) throw new Error('no bake');
    let t = '';
    for (const a of r.meta.animations) { t += `A ${a.name} ${a.sheet} ${a.frames.length}\n`; for (const f of a.frames) t += `${f.x} ${f.y} ${f.w} ${f.h} ${f.screenX} ${f.screenY} ${f.muzzle ? Math.round(f.muzzle.x) + ' ' + Math.round(f.muzzle.y) : '240 135'}\n`; }
    await api('write?path=' + encodeURIComponent(`output/${part}/frames.txt`), t);
    note = r.meta.animations.map(a => `${a.name} ${a.frames.length} frames ${a.frameWidth}x${a.frameHeight}`).join(', ');
  } catch (e) { errs.push('crashed: ' + e.stack); }
  await api('test/done?fails=' + errs.length, `[${part}] ${note}\n${errs.join('\n')}${errs.length ? '\n' + $('log').innerText : ''}\n`);
}
