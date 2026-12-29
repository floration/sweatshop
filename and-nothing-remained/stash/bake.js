// Runs inside gg3d22d (its own page, its own 2D Viewmodels tab and bake), where its self test normally sits: build.bat compiles a private copy of
// ../gg3d22d with this file in that place, gg3d22d itself is not changed. One gun per run: ggbake.exe --selftest=<gun>
// GLB (the guns, base64) is written in front of this by tools/posedump.cpp.
import { $, S, api } from './state.js';
import { switchTab, loadBase, runBake, settled } from './app.js';
const set = async (id, v) => { const e = $(id); if (e.type === 'checkbox') e.checked = v; else e.value = v; e.dispatchEvent(new Event('input')); await settled(); };
export async function run(gun) {
  const errs = []; addEventListener('error', e => errs.push(e.message)); addEventListener('unhandledrejection', e => errs.push(String(e.reason && e.reason.stack || e.reason)));
  let note = '';
  try {
    await switchTab('vm');
    await set('vmW', '480'); await set('vmH', '270'); await set('vmFwd', '-z'); await set('vmFov', '91.49');   // 480x270 with 60 degrees from top to bottom: murk's picture
    const raw = Uint8Array.from(atob(GLB[gun]), c => c.charCodeAt(0));
    await loadBase({ name: gun + '.glb', arrayBuffer: async () => raw.buffer }); await settled();
    await set('vmFov', '91.49'); await set('vmFwd', '-z');
    for (const id of ['vmX', 'vmY', 'vmZ', 'vmRX', 'vmRY', 'vmRZ']) await set(id, '0');   // posedump already put it where the hands belong
    await set('mzNode', ''); await set('mzFlash', gun === 'knife' ? 'off' : 'full'); await set('mzSize', gun === 'rifle' || gun === 'thermo' || gun === 'rocket' || gun === 'launcher' ? '30' : '22'); await set('mzLight', '2'); if (gun === 'rail') await set('mzColor', '#60a0ff');
    await set('ambient', '1.5'); await set('keyI', '3.2'); await set('keyAngle', '-35'); await set('reflect', '0.25');
    await set('pixel', true); await set('ps', '1'); await set('down', 'smooth'); await set('hardAlpha', true); await set('palette', '128'); await set('vmTrim', 'anim');
    await set('wFrames', false); await set('wGifs', false); await set('wContact', true); await set('charName', gun);
    for (const a of S.anims) { const n = a.raw.tracks[0].times.length; a.include = true; a.loop = a.name === 'idle'; a.frames = a.name === 'idle' ? 1 : n; a.flash = a.name === 'fire' && gun !== 'knife' ? 1 : 0; }
    const r = await runBake(false); if (!r) throw new Error('no bake');
    let t = '';
    for (const a of r.meta.animations) { t += `A ${a.name} ${a.sheet} ${a.frames.length}\n`; for (const f of a.frames) t += `${f.x} ${f.y} ${f.w} ${f.h} ${f.screenX} ${f.screenY} ${f.muzzle ? Math.round(f.muzzle.x) + ' ' + Math.round(f.muzzle.y) : '240 135'}\n`; }
    await api('write?path=' + encodeURIComponent(`output/${gun}/frames.txt`), t);
    note = r.meta.animations.map(a => `${a.name} ${a.frames.length} frames ${a.frameWidth}x${a.frameHeight}`).join(', ') + ' ' + JSON.stringify(r.meta.qc);
  } catch (e) { errs.push('crashed: ' + e.stack); }
  await api('test/done?fails=' + errs.length, `[${gun}] ${note}\n${errs.join('\n')}${errs.length ? '\n' + $('log').innerText : ''}\n`);
}
