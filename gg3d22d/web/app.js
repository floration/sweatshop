// UI: tabs, loading, live preview, animation table and wiring.
import * as THREE from 'three';
import { $, S, WS, setWS, flags, cfg, log, slug, guessName, DIR_NAMES, yieldUI, api, scene } from './state.js';
import { parseModelFile, autoMode, getClip, useAnim, poseAt, frameTimes, frameMs, buildSkinCache, gatherPoints, indexNodes } from './rig.js';
import { makePalette } from './encode.js';
import { PALETTES } from './palettes.js';
import { POST, PAL_ONLY } from './post.js';
import { getFraming, layoutFor, applyCamera, setupScene, renderBase, finishFrame, dirAngle } from './render.js';
import { vmPrepare, vmPose, vmApplyCamera, vmAutoPlace, vmAutoPlaceHand, vmScreenSpan, vmGuess, vmHideFlash, vmArmsOnly, PROC, PROC_NAME } from './viewmodel.js';
import { sampleRifle } from './sample.js';
import { bake } from './bake.js';
import { addItem, dropItem, renderItems, bakeItems, sampleItems, fitText } from './items.js';
import { look, drawn, initLook } from './look.js';
import { initLights, refreshLights, drawBox, cleanLights } from './lights.js';

// ---------------------------------------------------------------- settings: one set of controls, one set of values per tab
for (const label of new Set(PALETTES.map(p => p.group))) {
  const g = document.createElement('optgroup'); g.label = label; g.append(...PALETTES.filter(p => p.group === label).map(p => new Option(p.label, p.id))); $('palette').append(g);
}
for (const [id, label, min, max, value, title] of POST) {
  const row = document.createElement('div'), l = document.createElement('label'); row.className = PAL_ONLY.includes(id) ? 'row pal' : 'row'; row.title = title; l.htmlFor = id; l.textContent = label; row.append(l);
  for (const [type, i] of [['range', id + 'R'], ['number', id]]) { const e = document.createElement('input'); e.type = type; e.id = i; e.min = min; e.max = max; e.step = 1; e.value = value; if (type === 'number') e.className = 'short'; row.append(e); }
  $('postRows').append(row);
}
function showSwatches() {
  const p = PALETTES.find(x => x.id === $('palette').value), box = $('swatches');
  $('palHint').textContent = p ? `${p.colors.length} colors${p.by ? ', by ' + p.by : ''}. Every pixel gets the closest one.` : S.id === 'inv' ? 'One palette is shared by every item.' : 'One palette is shared by every frame of every animation.';
  box.hidden = !p; if (!p || box.dataset.id === p.id) return;
  box.dataset.id = p.id; box.style.setProperty('--n', p.colors.length <= 16 ? p.colors.length : p.colors.length <= 64 ? 16 : 32);
  box.replaceChildren(...p.colors.map(c => { const i = document.createElement('i'); i.style.background = `rgb(${c})`; return i; }));
}
const controls = [...document.querySelectorAll('input[id],select[id]')].filter(e => e.type !== 'file' && !e.closest('#look, #gLights') &&!['vmPreset', 'ivPreset', 'boneSel', 'procSel', 'pvFrame', 'pvAnim'].includes(e.id));
const readCtl = e => e.type === 'checkbox' ? e.checked : e.value;
const writeCtl = (e, v) => { if (e.type === 'checkbox') e.checked = !!v; else e.value = v; };
const readAll = () => Object.fromEntries(controls.map(e => [e.id, readCtl(e)]));
const DEFAULTS = readAll();
WS.main.values = { ...DEFAULTS };
WS.vm.values = { ...DEFAULTS, charName: 'weapon', fps: '15', reflect: '1', ambient: '1', keyI: '3', keyAngle: '-50', pvBg: 'scene', ps: '2', vmTrim: 'anim' };
WS.inv.values = { ...DEFAULTS, charName: 'items', reflect: '1', ambient: '1', keyI: '3', keyAngle: '-50', ps: '1' };
const PAIRS = [...POST.map(([id]) => [id, id + 'R']),['ivRX', 'ivRXR'], ['ivRY', 'ivRYR'], ['ivRZ', 'ivRZR'], ['ivZoom', 'ivZoomR'], ['ivFov', 'ivFovR'],['elev', 'elevR'], ['vmFov', 'vmFovR'], ['vmX', 'vmXR'], ['vmY', 'vmYR'], ['vmZ', 'vmZR']];
function syncUI() {
  for (const [n, r] of PAIRS) $(r).value = $(n).value;
  document.body.classList.toggle('pixelart', $('pixel').checked); showSwatches();
  document.body.classList.toggle('haspal', $('palette').value !== '0'); document.body.classList.toggle('nopost', !$('ppOn').checked);
  for (const t of ['vm', 'iv']) { const p = `${$(t + 'W').value}x${$(t + 'H').value}`, sel = $(t + 'Preset'); sel.value = [...sel.options].some(o => o.text === p) ? p : ''; }
}
const writeAll = v => { for (const e of controls) if (v[e.id] !== undefined) writeCtl(e, v[e.id]); syncUI(); };
const setCtl = (id, v) => { writeCtl($(id), v); syncUI(); };
// Every game resolution keeps its own view of the gun. A resolution seen for the first time starts from the current one.
const PLACE = ['vmFov', 'vmX', 'vmY', 'vmZ', 'vmRX', 'vmRY', 'vmRZ', 'vmScale', 'mzX', 'mzY'];
const resKey = () => `${$('vmW').value}x${$('vmH').value} ${$('vmAspect').value}`;
function resChanged() {
  const key = resKey(); if (key === S.resKey) return;
  S.places.set(S.resKey, PLACE.map(id => $(id).value)); S.resKey = key;
  const p = S.places.get(key); if (p) PLACE.forEach((id, i) => { $(id).value = p[i]; });
  onSetting();
}
let saveT = 0;
function saveSoon() {
  clearTimeout(saveT); saveT = setTimeout(() => {
    S.values = readAll(); const strip = v => Object.fromEntries(controls.filter(e => !('nosave' in e.dataset)).map(e => [e.id, v[e.id]]));
    api('settings', JSON.stringify({ look, tab: S.id, main: strip(WS.main.values), vm: strip(WS.vm.values), inv: strip(WS.inv.values), lights: { main: WS.main.lights, vm: WS.vm.lights, inv: WS.inv.lights } })).catch(() => {});
  }, 500);
}

// ---------------------------------------------------------------- tabs
const TAGLINE = { main: 'Rigged 3D model + animations to directional sprite sheets', vm: '3D arms and guns to first-person sprite sheets', inv: 'Many models, one shared angle, to matching item icons' };
export async function switchTab(id) {
  if (id === S.id || flags.baking || flags.loading || flags.switching) return;
  flags.switching = true;
  while (pvBusy) await yieldUI();
  S.values = readAll(); S.P.playing = false;
  setWS(id); flags.switching = false; showTab(); saveSoon();
}
function showTab() {
  document.body.classList.remove('main', 'vm', 'inv'); document.body.classList.add(S.id);
  document.querySelectorAll('.tab').forEach(b => { b.classList.toggle('on', b.dataset.ws === S.id); });
  $('tagline').textContent = TAGLINE[S.id];
  $('modelInfo').textContent = S.info; $('pvLabel').textContent = ''; $('pvFrame').max = $('pvFrame').value = 0; $('play').textContent = 'Play';
  fillNodes(); writeAll(S.values); S.resKey = resKey(); refreshParts(); refreshAnimUI(); refreshItems(); refreshLights(); showEmpty(); paintView(); requestPreview();
}
const showEmpty = () => { $('viewMsg').textContent = S.id === 'inv' ? (S.items.some(i => i.include) ? '' : S.items.length ? 'No item is ticked for export.' : 'Add your item models, all at once if you like, or drop them here.\nOr press "Load sample items" to look around.') : S.model ? '' : S.id === 'vm' ? 'Load first-person arms, a gun, or a whole character.\nOr press "Load sample rifle" to look around.' : 'Load a base model to begin.\nYou can also drop files anywhere in this window.'; };
document.querySelectorAll('.tab').forEach(b => { b.onclick = () => switchTab(b.dataset.ws); });

// ---------------------------------------------------------------- loading
async function idle() { while (pvBusy) await yieldUI(); }
function busy(d) { flags.loading += d; setButtons(); }
function setButtons() {
  const b = flags.baking || flags.loading > 0;
  for (const id of ['bakeDir', 'bakeZip', 'inBase', 'inAnims', 'inWeapon', 'inExtra', 'sample', 'procAdd', 'inItems', 'sampleItems', 'itClear']) $(id).disabled = b;
  document.querySelectorAll('.tab').forEach(t => { t.disabled = b; });
}
function registerMeshes(root) {
  const n = { meshes: 0, skinned: 0, verts: 0, bones: 0, maps: 0 };
  root.traverse(o => {
    if (o.isLight && S.id === 'vm') o.visible = false; // lights stored in the file would fight the baker's own
    if (o.isMesh) {
      o.frustumCulled = false; n.meshes++; if (o.isSkinnedMesh) n.skinned++;
      n.verts += o.geometry.attributes.position ? o.geometry.attributes.position.count : 0;
      S.origMat.set(o, o.material);
      (Array.isArray(o.material) ? o.material : [o.material]).forEach(m => { if (m.map) n.maps++; });
    }
    if (o.isBone) n.bones++;
  });
  return n;
}
const stash = root => root.traverse(o => S.rest.push([o, o.position.clone(), o.quaternion.clone(), o.scale.clone()]));
const measure = () => { const n = gatherPoints(), b = new THREE.Box3(), v = new THREE.Vector3(); for (let i = 0; i < n; i += 3) b.expandByPoint(v.set(S.pts[i], S.pts[i + 1], S.pts[i + 2])); return b.isEmpty() ? new THREE.Box3(new THREE.Vector3(-1, -1, -1), new THREE.Vector3(1, 1, 1)) : b; };

function installBase(obj, clips, fileName) {
  if (S.weapon) dropWeapon();
  if (S.model) { S.offset.remove(S.model); if (S.mixer) S.mixer.stopAllAction(); }
  S.model = obj; S.modelVersion++;
  S.offset.position.set(0, 0, 0); S.pivot.rotation.set(0, 0, 0); S.pivot.matrix.identity();
  S.offset.add(obj);
  S.origMat.clear(); S.matCache.clear(); S.shadeKey = ''; S.vmKey = ''; S.vm = null; S.hideBones.clear(); S.collapse = new Set();
  const n = registerMeshes(obj);
  S.rest = []; stash(obj);
  S.mixer = new THREE.AnimationMixer(obj); S.curClip = null; S.curAction = null;
  indexNodes();
  S.rootBone = null; S.rootParentMat = null;
  obj.traverse(o => { if (!S.rootBone && o.isBone && !(o.parent && o.parent.isBone)) S.rootBone = o; });
  buildSkinCache();
  scene.updateMatrixWorld(true);
  const b = measure(), size = b.getSize(new THREE.Vector3());
  if (S.id === 'main') { // feet on y=0, hips (or bbox center) above the pivot
    let cx = (b.min.x + b.max.x) / 2, cz = (b.min.z + b.max.z) / 2;
    if (S.rootBone) { const v = S.rootBone.getWorldPosition(new THREE.Vector3()); cx = v.x; cz = v.z; }
    S.offset.position.set(-cx, -b.min.y, -cz); S.height = Math.max(1e-6, size.y);
  } else S.height = Math.max(1e-6, size.x, size.y, size.z); // viewmodels stay where the artist put them
  scene.updateMatrixWorld(true);
  S.radius = Math.max(size.x, size.y, size.z) * 1.5;
  if (S.rootBone) {
    const par = S.rootBone.parent;
    S.rootParentInv = par.matrixWorld.clone().invert();
    S.rootParentMat = par.matrixWorld.clone();
    S.rootUp = new THREE.Vector3(0, 1, 0).transformDirection(S.rootParentInv);
    S.rootRest = S.rootBone.position.clone();
  }
  const base = fileName.replace(/\.[^.]+$/, '');
  setCtl('charName', slug(base));
  const used = new Set(S.anims.map(a => a.name));
  for (const c of clips) addClip(c, guessName(c.name || base, used), fileName + ' (embedded)', S.id === 'vm' && c.duration > 0.05); // a one-frame clip is just the T-pose
  for (const a of S.anims) if (a.mode === 'auto') a.mode = autoMode(a);
  S.framingKey = '';
  S.info = `${fileName}\n${n.meshes} meshes (${n.skinned} skinned), ${n.verts.toLocaleString('en-US')} verts, ${n.bones} bones, ${n.maps} textured materials\nroot bone: ${S.rootBone ? S.rootBone.name : 'none'}, ${S.id === 'vm' ? 'size' : 'height'} ${S.height.toFixed(2)} units`;
  $('modelInfo').textContent = S.info;
  log(`Model loaded: ${n.meshes} meshes, ${n.bones} bones, ${clips.length} embedded clips.`, 'ok');
  if (!n.skinned && S.id === 'main') log('No skinned mesh found: animations will only move rigid parts.', 'warn');
  fillNodes();
  if (S.id === 'vm') {
    S.places.clear(); S.resKey = resKey();
    const g = vmGuess();
    setCtl('vmCam', g.cam); setCtl('vmHideCam', g.isHead); setCtl('vmFollow', g.isHead ? 'pos' : g.cam ? 'full' : 'none');
    setCtl('mzNode', g.muzzle || (g.isHead ? 'none' : '')); setCtl('ejNode', g.eject); setCtl('wpNode', g.hand);
    for (const id of ['vmX', 'vmY', 'vmZ', 'vmRX', 'vmRY', 'vmRZ']) setCtl(id, 0);
    setCtl('vmScale', 1); if (g.isHead) setCtl('vmY', -5); // eyes sit a little above the head joint
    setCtl('vmArms', g.isHead && vmArmsOnly(true)); if ($('vmArms').checked) log('Whole character found: showing its arms only (see "Hide parts").');
    S.isChar = g.isHead; S.placeNext = g.isHead; // placed once the first real animation shows where the hands are
    if (g.cam) log(`Eye placed at "${g.cam}".`);
    const c = cfg(); setupScene(c); vmPrepare(c);
    if (!g.cam && S.vm.inView < 0.15) { place(); log('The gun was out of view from the model origin, so it was auto placed. Drag it in the preview to adjust.'); }
  }
  showEmpty(); refreshParts(); refreshAnimUI(); S.P.frame = 0; saveSoon(); requestPreview();
}
function place() { // the rig must be idle: this poses it
  const c = Object.assign(cfg(), { ox: 0, oy: 0, oz: 0, rx: 0, ry: 0, rz: 0, scale: 1, mirror: false }), hand = vmGuess().hand;
  setupScene(c); vmPrepare(c); vmApplyCamera(c);
  let p;
  if (S.isChar && hand) { const a = previewAnim(); useAnim(a); poseAt(0); p = vmAutoPlaceHand(c, a, hand); } else p = vmAutoPlace();
  setCtl('vmX', p.x); setCtl('vmY', p.y); setCtl('vmZ', p.z);
}

async function guarded(what, fn) {
  if (flags.baking || flags.loading) return;
  busy(1);
  try { await fn(); } catch (e) { log(`Failed to load ${what}: ${e.message}`, 'err'); console.error(e); } finally { busy(-1); }
}
export const loadBase = file => guarded(file.name, async () => {
  log(`Loading ${file.name} ...`);
  const { scene: obj, clips } = await parseModelFile(file); await idle();
  installBase(obj, clips, file.name);
});
export const loadSample = () => guarded('sample', async () => { await idle(); const s = sampleRifle(); S.anims = []; installBase(s.scene, s.clips, 'sample_rifle'); });
export const loadAnims = files => guarded('animations', async () => {
  const used = new Set(S.anims.map(a => a.name));
  for (const f of files) {
    try {
      const { clips } = await parseModelFile(f); await idle();
      if (!clips.length) { log(`${f.name}: no animation clips found.`, 'warn'); continue; }
      const base = f.name.replace(/\.[^.]+$/, '');
      clips.forEach((c, i) => {
        const a = addClip(c, guessName(clips.length > 1 ? base + '_' + (c.name || i) : base, used), f.name);
        log(`Animation "${a.name}" from ${f.name}: ${c.duration.toFixed(2)}s, ${c.tracks.length} tracks.`);
      });
    } catch (e) { log(`Failed to load ${f.name}: ${e.message}`, 'err'); console.error(e); }
  }
  S.framingKey = ''; refreshAnimUI();
  const a = previewAnim();
  if (S.id === 'vm' && S.model && S.placeNext && a && a.include && a.bound) { S.placeNext = false; place(); log('Moved the character so its right hand is in view. Drag in the preview to adjust.'); }
  requestPreview();
});
export const loadWeapon = file => guarded(file.name, async () => {
  log(`Loading weapon ${file.name} ...`);
  const { scene: obj, clips } = await parseModelFile(file); await idle();
  if (!S.model) { installBase(obj, clips, file.name); return; }
  if (S.weapon) dropWeapon();
  resetPose();
  obj.updateMatrixWorld(true); const len = Math.max(...new THREE.Box3().setFromObject(obj).getSize(new THREE.Vector3()).toArray(), 1e-9);
  // arms in centimeters and guns in meters are common: pick the power of ten that gives a believable gun
  S.weaponAuto = [0.001, 0.01, 0.1, 1, 10, 100, 1000].reduce((b, s) => Math.abs(Math.log10(len * s / (0.4 * S.height))) < Math.abs(Math.log10(len * b / (0.4 * S.height))) ? s : b, 1);
  S.weaponLen = len * S.weaponAuto; S.weapon = obj;
  S.hold = new THREE.Group(); S.hold.name = 'WeaponHold'; S.hold.userData.ws = 1; S.hold.add(obj);
  obj.traverse(o => { o.userData.weapon = true; });
  const n = registerMeshes(obj); stash(obj); S.shadeKey = '';
  setupScene(cfg()); // attaches it to the chosen bone
  weaponChanged();
  if (!$('mzNode').value || $('mzNode').value === 'none') setCtl('mzNode', vmGuess().muzzle);
  log(`Weapon attached to ${$('wpNode').value || 'the model root'}: ${n.meshes} meshes, scaled x${S.weaponAuto}. Its own animations are not used.`, 'ok');
  requestPreview();
});
// ---------------------------------------------------------------- inventory items
export const loadItems = files => guarded('items', async () => {
  let n = 0; log(`Loading ${files.length} model(s) ...`);
  for (const f of files) {
    $('viewMsg').textContent = `Loading ${f.name} ...`;
    try { const { scene: obj } = await parseModelFile(f); await idle(); addItem(obj, f.name); n++; } catch (e) { log(`Skipped ${f.name}: ${e.message}`, 'err'); }
    refreshItems(); await yieldUI();
  }
  log(`${n} of ${files.length} model(s) added.`, n === files.length ? 'ok' : 'warn'); itemsChanged();
});
export const loadSampleItems = () => guarded('sample items', async () => { await idle(); for (const [n, o] of sampleItems()) addItem(o, n); itemsChanged(); });
function itemsChanged() { refreshItems(); showEmpty(); requestPreview(); }
function refreshItems() {
  if (S.id !== 'inv') return;
  const body = $('itemBody'); body.replaceChildren(); $('itemEmpty').hidden = S.items.length > 0;
  $('modelInfo').textContent = S.info = S.items.length ? `${S.items.length} items, ${S.items.reduce((s, i) => s + i.verts, 0).toLocaleString('en-US')} verts` : '';
  for (const it of S.items) {
    const tr = document.createElement('tr'), td = x => { const t = document.createElement('td'); t.append(x); tr.append(t); };
    const on = document.createElement('input'), name = document.createElement('input'), src = document.createElement('span'), del = document.createElement('button');
    on.type = 'checkbox'; on.checked = it.include; on.onchange = () => { it.include = on.checked; showEmpty(); requestPreview(); };
    name.type = 'text'; name.value = it.name; name.onchange = () => { it.name = name.value = name.value.trim() || it.name; requestPreview(); };
    src.className = 'src hint'; src.textContent = src.title = it.src;
    del.textContent = 'x'; del.title = 'Remove'; del.onclick = async () => { if (flags.baking || flags.loading) return; await idle(); dropItem(it); itemsChanged(); };
    for (const x of [on, name, src, it.size.toPrecision(3), it.verts.toLocaleString('en-US'), del]) td(x); body.append(tr);
  }
}
async function drawItems() {
  const P = S.P, c = cfg(), items = S.items.filter(i => i.include);
  if (!items.length) { P.finals = null; $('pvLabel').textContent = ''; paintView(); return; }
  if ((drag || flags.fast) && items.length * c.w * c.h > 2e5) c.ss = 1; // stay responsive; full quality on release
  const bases = await renderItems(c, items); if (flags.baking) return;
  const pal = makePalette(c, bases, 60000);
  P.finals = bases.map(b => finishFrame(b, pal, c).canvas); P.names = items.map(i => i.name); P.L = null; P.c = c;
  $('pvLabel').textContent = `${items.length} of ${S.items.length} items, ${c.w}x${c.h}`; paintView();
}
function resetPose() { S.curClip = undefined; useAnim(null); S.curClip = undefined; poseAt(0); }
function weaponChanged() { S.modelVersion++; indexNodes(); buildSkinCache(); S.vmKey = ''; fillNodes(); refreshParts(); refreshAnimUI(); }
function dropWeapon() {
  const mine = new Set(); S.weapon.traverse(o => mine.add(o));
  S.hold.removeFromParent(); S.rest = S.rest.filter(r => !mine.has(r[0])); for (const o of mine) S.origMat.delete(o);
  S.weapon = S.hold = null;
}

function addClip(raw, name, src, include = true, proc = null) {
  const fps = Math.max(1, +$('fps').value || 10);
  const a = {
    id: ++S.animId, name, src, raw, include, proc,
    frames: proc && PROC[proc].frames || Math.min(64, Math.max(1, Math.round(raw.duration * fps))),
    loop: proc ? PROC[proc].loop : /idle|walk|run|crouch|strafe|loop|breath|stand|sprint/i.test(name + ' ' + src) && !(S.id === 'vm' && /fire|reload|draw|holster/i.test(name)),
    mode: proc || S.id === 'vm' ? 'off' : 'auto', clip: null, clipKey: '', bound: 0, total: raw.tracks.length,
    flash: S.id === 'vm' && (proc ? PROC[proc].flash : /^(fire|shoot|attack)/i.test(name)) ? 1 : 0,
  };
  if (S.model && a.mode === 'auto') a.mode = autoMode(a);
  S.anims.push(a); return a;
}

// ---------------------------------------------------------------- node pickers and part list
function fillNodes() {
  const names = [...S.nodeNames.keys()], bones = names.filter(n => S.nodeNames.get(n).isBone), rest = names.filter(n => !S.nodeNames.get(n).isBone);
  const fill = (id, first) => {
    const sel = $(id), cur = sel.value; sel.replaceChildren(...first.map(([v, t]) => new Option(t, v)));
    for (const [label, list] of [['Bones', bones], ['Objects', rest]]) if (list.length) { const g = document.createElement('optgroup'); g.label = label; g.append(...list.map(n => new Option(n, n))); sel.append(g); }
    if ([...sel.options].some(o => o.value === cur)) sel.value = cur; else sel.selectedIndex = 0;
  };
  fill('vmCam', [['', 'Model origin']]); fill('wpNode', [['', 'Model root']]); fill('boneSel', []);
  fill('mzNode', [['', 'Auto (barrel tip)'], ['none', 'None']]); fill('ejNode', [['none', 'None']]);
}
function refreshParts() {
  const list = $('meshList'); list.replaceChildren();
  if (S.model) for (const m of S.origMat.keys()) {
    const l = document.createElement('label'), i = document.createElement('input'), s = document.createElement('span');
    i.type = 'checkbox'; i.checked = !m.userData.partHidden; s.textContent = m.name || '(unnamed mesh)';
    i.onchange = () => { m.userData.partHidden = !i.checked; m.layers.set(i.checked ? 0 : 1); S.framingKey = ''; requestPreview(); };
    l.append(i, s); list.append(l);
  }
  $('boneChips').replaceChildren(...[...S.hideBones].map(n => { const b = document.createElement('button'); b.textContent = n + '  x'; b.title = 'Show again'; b.onclick = () => { S.hideBones.delete(n); refreshParts(); requestPreview(); }; return b; }));
}

// ---------------------------------------------------------------- preview
let pvBusy = false, pvDirty = false;
function previewAnim() { const id = +$('pvAnim').value; return S.anims.find(a => a.id === id) || null; }
export async function requestPreview() {
  if (pvBusy) { pvDirty = true; return; }
  if (flags.switching) return; // showTab() asks again
  pvBusy = true;
  try { do { pvDirty = false; await drawPreview(); } while (pvDirty && !flags.switching); }
  catch (e) { log('Preview error: ' + e.message, 'err'); console.error(e); }
  pvBusy = false;
}
export async function settled() { await requestPreview(); while (pvBusy || pvDirty && !flags.switching) await yieldUI(); }
async function drawPreview() {
  if (S.id === 'inv') { if (!flags.baking) await drawItems(); return; }
  if (!S.model || flags.baking) { if (!S.model) { S.P.finals = null; paintView(); } return; }
  const P = S.P, c = cfg(); setupScene(c);
  if (c.vm && (drag || flags.fast || P.playing) && c.w * c.h > 8e5) c.ss = 1; // stay responsive at big resolutions; full quality once it stops
  if (c.vm) vmPrepare(c); else vmHideFlash();
  const a = previewAnim();
  const fan = S.anims.filter(x => x.include); if (a && !fan.includes(a)) fan.push(a);
  const fr = await getFraming(c, fan, p => { $('viewMsg').textContent = `Measuring bounds ${(p * 100) | 0}% ...`; });
  $('viewMsg').textContent = '';
  if (flags.baking) return;
  const L = layoutFor(c, c.framing === 'anim' && a ? fr.per.get(a.id) : fr.glob); applyCamera(L, c);
  useAnim(a);
  const ts = frameTimes(a);
  if (P.frame >= ts.length) P.frame = 0;
  poseAt(ts[P.frame]);
  P.mark = c.vm ? vmPose(c, a, P.frame) : null;
  $('pvFrame').max = ts.length - 1; $('pvFrame').value = P.frame;
  const mz = P.mark && P.mark.muzzle;
  $('pvLabel').textContent = `frame ${P.frame + 1}/${ts.length}, ${frameMs(a).toFixed(0)} ms, ` + (c.vm ? (mz ? `muzzle ${mz.x.toFixed(0)}, ${mz.y.toFixed(0)}` : 'no muzzle') : `pivot ${L.pivotX}, ${L.pivotY}, ${(L.wpp / c.ps).toPrecision(3)} units/px`);
  const bases = []; for (let d = 0; d < c.dirs; d++) bases.push(renderBase(dirAngle(d, c), c));
  const pal = makePalette(c, bases, 60000);
  P.finals = bases.map(b => finishFrame(b, pal, c).canvas); P.L = L; P.c = c;
  paintView();
}
let checker = null, viewRect = null;
function paintView() { paintSprites(); drawBox(); }
function paintSprites() {
  const P = S.P, cv = $('view'), dpr = window.devicePixelRatio || 1;
  const W = Math.max(1, Math.round(cv.clientWidth * dpr)), H = Math.max(1, Math.round(cv.clientHeight * dpr));
  if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; }
  const ctx = cv.getContext('2d'); ctx.fillStyle = drawn.field; ctx.fillRect(0, 0, W, H);
  if (!P.finals) return;
  const c = P.c, n = P.finals.length, lab = c.vm ? 0 : Math.round((look.size + 4) * dpr);
  let best = 0, bc = 1;
  for (let cols = 1; cols <= n; cols++) { const rows = Math.ceil(n / cols); const s = Math.min((W - 8) / cols, ((H - 8) / rows - lab) * c.aspect); if (s > best) { best = s; bc = cols; } }
  let cell = Math.floor(best); if (cell >= c.w) cell = c.w * Math.floor(cell / c.w);
  const ch = Math.round(cell / c.aspect);
  const rows = Math.ceil(n / bc), ox = Math.floor((W - bc * cell) / 2), oy = Math.floor((H - rows * (ch + lab)) / 2);
  if (!checker) { const t = document.createElement('canvas'); t.width = t.height = 16; const x = t.getContext('2d'); x.fillStyle = '#2b2b33'; x.fillRect(0, 0, 16, 16); x.fillStyle = '#34343e'; x.fillRect(0, 0, 8, 8); x.fillRect(8, 8, 8, 8); checker = ctx.createPattern(t, 'repeat'); }
  const bg = $('pvBg').value, guides = $('pvGuides').checked;
  viewRect = { x: ox / dpr, y: oy / dpr, w: cell / dpr, h: ch / dpr };
  for (let i = 0; i < n; i++) {
    const x = ox + (i % bc) * cell, y = oy + Math.floor(i / bc) * (ch + lab) + lab;
    if (bg === 'scene') { // stand-in for a game: hazy sky over dry ground, enough to judge contrast against
      let g = ctx.createLinearGradient(0, y, 0, y + ch / 2); g.addColorStop(0, '#6f8fae'); g.addColorStop(1, '#c3c8bf'); ctx.fillStyle = g; ctx.fillRect(x, y, cell, ch / 2);
      g = ctx.createLinearGradient(0, y + ch / 2, 0, y + ch); g.addColorStop(0, '#a49c7c'); g.addColorStop(1, '#6b6245'); ctx.fillStyle = g; ctx.fillRect(x, y + ch / 2, cell, ch / 2);
    } else { ctx.fillStyle = bg === 'checker' ? checker : bg === 'dark' ? '#202024' : bg === 'light' ? '#d8d8dc' : '#ff00ff'; ctx.fillRect(x, y, cell, ch); }
    ctx.imageSmoothingEnabled = cell < c.w;
    ctx.drawImage(P.finals[i], x, y, cell, ch);
    if (!c.vm) { ctx.fillStyle = drawn.dim; ctx.font = `${look.size * dpr}px ${drawn.font}`; ctx.fillText(c.inv ? fitText(ctx, P.names[i], cell - 4) : `${DIR_NAMES[c.dirs][i]} ${(i * 360 / c.dirs).toFixed(c.dirs > 8 ? 1 : 0)}`, x + 2, y - 4 * dpr); }
    if (!guides) continue;
    ctx.lineWidth = 1;
    const kx = cell / c.w, ky = ch / c.h, cross = (px, py, r, col) => { if (px < 0 || py < 0 || px > c.w || py > c.h) return; px = Math.round(x + px * kx) + 0.5; py = Math.round(y + py * ky) + 0.5; ctx.strokeStyle = col; ctx.beginPath(); ctx.moveTo(px - r, py); ctx.lineTo(px + r, py); ctx.moveTo(px, py - r); ctx.lineTo(px, py + r); ctx.stroke(); };
    if (c.vm) {
      cross(c.w / 2, c.h / 2, 6 * dpr, 'rgba(255,255,255,.75)');
      if (P.mark.muzzle) cross(P.mark.muzzle.x, P.mark.muzzle.y, 9 * dpr, '#3fe0ff');
      if (P.mark.eject) cross(P.mark.eject.x, P.mark.eject.y, 6 * dpr, '#ffe04a');
    } else if (c.inv) { // the padding
      const mx = cell * c.pad / 100, my = ch * c.pad / 100; ctx.strokeStyle = 'rgba(63,200,224,.4)'; if (c.pad) ctx.strokeRect(Math.round(x + mx) + 0.5, Math.round(y + my) + 0.5, Math.round(cell - 2 * mx) - 1, Math.round(ch - 2 * my) - 1);
    } else {
      cross(P.L.pivotX, P.L.pivotY, 6 * dpr, 'rgba(63,200,224,.85)');
      const py = Math.round(y + P.L.pivotY * ky) + 0.5; ctx.beginPath(); ctx.moveTo(x, py); ctx.lineTo(x + cell, py); ctx.stroke();
    }
    ctx.strokeStyle = 'rgba(255,255,255,.18)'; ctx.strokeRect(x + 0.5, y + 0.5, cell - 1, ch - 1);
  }
}
new ResizeObserver(() => paintView()).observe($('viewWrap'));
function tick(now) {
  const P = S.P;
  if (P.playing && !pvBusy && !flags.baking && !flags.loading) {
    const a = previewAnim();
    if (now - P.last >= frameMs(a)) { P.last = now; P.frame = (P.frame + 1) % frameTimes(a).length; requestPreview(); }
  }
  requestAnimationFrame(tick);
}
requestAnimationFrame(tick);

// place the gun by hand: drag = move, Shift+drag = rotate, wheel = distance
let drag = null;
const nudge = (id, d) => setCtl(id, +((+$(id).value || 0) + d).toFixed(2));
$('view').addEventListener('pointerdown', e => { if ((S.id === 'vm' && S.vm || S.id === 'inv' && S.P.finals) && viewRect) { drag = { x: e.clientX, y: e.clientY }; $('view').setPointerCapture(e.pointerId); } });
$('view').addEventListener('pointermove', e => {
  if (!drag) return;
  const dx = (e.clientX - drag.x) / viewRect.h, dy = (e.clientY - drag.y) / viewRect.h; drag = { x: e.clientX, y: e.clientY };
  if (S.id === 'inv') {
    if (e.shiftKey) { nudge('ivX', dx * viewRect.h / viewRect.w * 100); nudge('ivY', -dy * 100); }
    else { const wrap = (id, d) => { nudge(id, d); const v = +$(id).value; if (Math.abs(v) > 180) nudge(id, v > 0 ? -360 : 360); }, k = 180 / Math.max(160, viewRect.h); wrap('ivRY', dx * viewRect.h * k); wrap('ivRX', dy * viewRect.h * k); }
  } else if (e.shiftKey) { nudge('vmRY', dx * 90 * ($('vmMirror').checked ? -1 : 1)); nudge('vmRX', dy * 90); }
  else { const k = vmScreenSpan(cfg()); nudge('vmX', dx * k * ($('vmMirror').checked ? -1 : 1)); nudge('vmY', -dy * k); }
  requestPreview(); saveSoon();
});
for (const t of ['pointerup', 'pointercancel']) $('view').addEventListener(t, () => { if (drag) { drag = null; requestPreview(); } });
$('view').addEventListener('wheel', e => {
  if (S.id === 'inv' && S.P.finals) { e.preventDefault(); $('ivZoom').value = Math.min(2000, Math.max(5, Math.round(+$('ivZoom').value * (e.deltaY < 0 ? 1.05 : 1 / 1.05)) || 100)); syncUI(); requestPreview(); saveSoon(); return; }
  if (S.id !== 'vm' || !S.vm) return; e.preventDefault(); nudge('vmZ', e.deltaY < 0 ? 2 : -2); requestPreview(); saveSoon(); }, { passive: false });

// ---------------------------------------------------------------- animation table
function refreshAnimUI() {
  const body = $('animBody'); body.innerHTML = ''; $('animEmpty').hidden = S.anims.length > 0;
  for (const a of S.anims) {
    if (S.model) getClip(a);
    const tr = document.createElement('tr');
    const td = (x, cls) => { const t = document.createElement('td'); if (cls) t.className = cls; if (typeof x === 'string') t.textContent = x; else t.append(x); tr.append(t); };
    const input = (type, value, on) => { const i = document.createElement('input'); i.type = type; if (type === 'checkbox') i.checked = value; else i.value = value; i.onchange = () => on(i); return i; };
    const changed = () => { S.framingKey = ''; requestPreview(); };
    const span = (t, cls) => { const s = document.createElement('span'); s.textContent = t; s.className = cls; s.title = t; return s; };
    const ms = span(frameMs(a).toFixed(1), '');
    td(input('checkbox', a.include, i => { a.include = i.checked; changed(); }));
    td(input('text', a.name, i => { a.name = i.value.trim() || a.name; i.value = a.name; refreshPvSelect(); }));
    td(span(a.src, 'src hint'));
    td(a.raw.duration.toFixed(2) + 's');
    td(input('number', a.frames, i => { a.frames = Math.max(1, Math.min(256, i.value | 0)); i.value = a.frames; ms.textContent = frameMs(a).toFixed(1); S.P.frame = 0; changed(); }));
    td(ms);
    td(input('checkbox', a.loop, i => { a.loop = i.checked; ms.textContent = frameMs(a).toFixed(1); changed(); }));
    td(input('number', a.flash, i => { a.flash = Math.max(0, i.value | 0); i.value = a.flash; requestPreview(); }), 'only-vm');
    const rm = document.createElement('select');
    rm.append(new Option('keep', 'off'), new Option('remove drift', 'drift'), new Option('lock in place', 'lock'));
    rm.value = a.mode === 'auto' ? 'off' : a.mode; rm.disabled = !!a.proc;
    rm.onchange = () => { a.mode = rm.value; changed(); }; td(rm);
    td(a.proc ? span('built in', 'hint') : S.model ? span(`${a.bound}/${a.total}`, 'tag ' + (a.bound === 0 ? 'err' : a.bound < a.total ? 'warn' : 'ok')) : span('no model', 'hint'));
    const del = document.createElement('button'); del.textContent = 'x'; del.title = 'Remove';
    del.onclick = async () => { if (flags.baking) return; await idle(); S.anims = S.anims.filter(x => x !== a); if (S.mixer) { S.mixer.stopAllAction(); if (a.clip) S.mixer.uncacheClip(a.clip); } S.curClip = undefined; S.curAction = null; refreshAnimUI(); changed(); }; td(del);
    body.append(tr);
  }
  refreshPvSelect();
}
function refreshPvSelect() {
  const sel = $('pvAnim'); sel.replaceChildren(new Option('(rest pose)', 0), ...S.anims.map(a => new Option(a.name, a.id)));
  const want = S.anims.find(a => a.id === S.P.anim) || S.anims.find(a => a.include) || S.anims[0];
  sel.value = S.P.anim === 0 ? 0 : want ? want.id : 0;
}

// ---------------------------------------------------------------- wiring
const onFile = (id, fn) => { $(id).onchange = e => { const f = [...e.target.files]; if (f.length) fn(f); }; };
onFile('inBase', f => loadBase(f[0]));
onFile('inWeapon', f => loadWeapon(f[0]));
$('inAnims').onchange = e => { const f = [...e.target.files]; e.target.value = ''; if (f.length) loadAnims(f); };
const addExtra = files => { for (const f of files) S.extra.set(f.name.toLowerCase(), URL.createObjectURL(f)); log(`${files.length} extra file(s) registered; load the model again to use them.`); };
onFile('inExtra', addExtra);
$('sample').onclick = loadSample;
$('inItems').onchange = e => { const f = [...e.target.files]; e.target.value = ''; if (f.length) loadItems(f); };
$('sampleItems').onclick = loadSampleItems;
for (const [id, v] of [['itAll', true], ['itNone', false]]) $(id).onclick = () => { for (const i of S.items) i.include = v; itemsChanged(); };
$('itClear').onclick = async () => { if (flags.baking || flags.loading) return; await idle(); for (const i of [...S.items]) dropItem(i); itemsChanged(); };
addEventListener('dragover', e => { if (e.target.type !== 'file') e.preventDefault(); });
addEventListener('drop', async e => {
  if (e.target.type === 'file') return; e.preventDefault();
  const all = [...e.dataTransfer.files], models = all.filter(f => /\.(fbx|glb|gltf)$/i.test(f.name)), other = all.filter(f => !models.includes(f));
  if (other.length) addExtra(other);
  if (S.id === 'inv') { if (models.length) loadItems(models); return; }
  if (models.length && !S.model) await loadBase(models.shift());
  if (models.length) loadAnims(models);
});

let deb = 0;
const onSetting = () => { syncUI(); saveSoon(); clearTimeout(deb); deb = setTimeout(requestPreview, 60); };
for (const [n, r] of PAIRS) $(r).addEventListener('input', () => { $(n).value = $(r).value; });
$('vmPreset').addEventListener('input', () => { const [w, h] = $('vmPreset').value.split('x'); if (!h) return; $('vmW').value = w; $('vmH').value = h; $('vmAspect').value = h === '200' || h === '400' ? '43' : 'sq'; resChanged(); });
for (const id of ['vmW', 'vmH', 'vmAspect']) $(id).addEventListener('change', resChanged); // once a typed number is done, not on every digit
for (const e of controls) e.addEventListener('input', $('right').contains(e) ? () => { syncUI(); saveSoon(); requestPreview(); } : onSetting); // looks update while dragging
$('ppReset').onclick = () => { for (const [id, , , , v] of POST) $(id).value = v; $('ppOn').checked = true; onSetting(); };
initLights({ changed: () => { requestPreview(); saveSoon(); }, setKey: a => setCtl('keyAngle', a) });
$('gLights').addEventListener('toggle', drawBox);
document.querySelectorAll('[data-e]').forEach(b => { b.onclick = () => { $('elev').value = b.dataset.e; onSetting(); }; });
document.querySelectorAll('[data-r]').forEach(b => { b.onclick = () => { b.dataset.r.split(',').forEach((v, i) => { $(['ivRX', 'ivRY', 'ivRZ'][i]).value = v; }); onSetting(); }; });
$('ivPreset').addEventListener('input', () => { const [w, h] = $('ivPreset').value.split('x'); if (!h) return; $('ivW').value = w; $('ivH').value = h; onSetting(); });
$('ivReset').onclick = () => { for (const id of ['ivRX', 'ivRY', 'ivRZ', 'ivZoom', 'ivX', 'ivY']) $(id).value = DEFAULTS[id]; onSetting(); };
$('pvAnim').addEventListener('change', () => { S.P.anim = +$('pvAnim').value; S.P.frame = 0; requestPreview(); });
$('pvFrame').addEventListener('input', () => { S.P.frame = +$('pvFrame').value; requestPreview(); });
$('pvBg').addEventListener('input', paintView); $('pvGuides').addEventListener('input', paintView);
$('play').onclick = () => { S.P.playing = !S.P.playing; $('play').textContent = S.P.playing ? 'Pause' : 'Play'; if (!S.P.playing) requestPreview(); };
$('applyFps').onclick = () => { const fps = Math.max(1, +$('fps').value || 10); for (const a of S.anims) if (a.proc !== 'still') a.frames = Math.min(256, Math.max(1, Math.round(a.raw.duration * fps))); S.framingKey = ''; refreshAnimUI(); requestPreview(); };

$('vmAuto').onclick = async () => { if (!S.model) return; await idle(); for (const id of ['vmRX', 'vmRY', 'vmRZ']) $(id).value = 0; $('vmScale').value = 1; place(); onSetting(); };
$('vmReset').onclick = () => { for (const id of ['vmX', 'vmY', 'vmZ', 'vmRX', 'vmRY', 'vmRZ']) $(id).value = 0; $('vmScale').value = 1; onSetting(); };
$('wpRemove').onclick = async () => { if (!S.weapon || flags.baking) return; await idle(); resetPose(); dropWeapon(); weaponChanged(); $('inWeapon').value = ''; requestPreview(); };
$('boneHide').onclick = () => { if ($('boneSel').value) { S.hideBones.add($('boneSel').value); refreshParts(); requestPreview(); } };
$('vmArms').onchange = async () => { if (!S.model) return; await idle(); if (!vmArmsOnly($('vmArms').checked)) { setCtl('vmArms', false); log('No arm bones found in this model.', 'warn'); } requestPreview(); };
$('procSel').append(...Object.entries(PROC).map(([k, p]) => new Option(p.label, k)));
export function addProc(k) { const used = new Set(S.anims.map(a => a.name)); addClip(new THREE.AnimationClip(k, PROC[k].T, []), guessName(PROC_NAME[k], used), 'built-in move', true, k); refreshAnimUI(); requestPreview(); }
$('procAdd').onclick = () => addProc($('procSel').value);

// ---------------------------------------------------------------- output
let lastRoot = '', haveRoot = false;
const showRoot = p => { haveRoot = !!p; $('outRoot').textContent = p || 'No folder chosen yet.'; };
async function pick() { const p = (await (await api('pick')).json()).path; if (p) showRoot(p); return !!p; }
$('pickDir').onclick = () => pick().catch(e => log(e.message, 'err'));
export async function runBake(zip) {
  if (flags.baking || flags.loading) return null;
  const inv = S.id === 'inv';
  if (inv ? !S.items.length : !S.model) { log('Load a model first.', 'err'); return null; }
  if (inv && !S.items.some(i => i.include)) { log('No items are ticked for export.', 'err'); return null; }
  if (!inv &&!S.anims.some(a => a.include)) { log(S.id === 'vm' ? 'No animations selected for export. Add a "Still" move to bake a single pose.' : 'No animations selected for export.', 'err'); return null; }
  if (!haveRoot && !await pick()) { log('No output folder chosen.', 'warn'); return null; }
  if (flags.baking || flags.loading) return null; // the folder dialog may have been open a while
  flags.baking = true; setButtons(); S.P.playing = false; $('play').textContent = 'Play';
  await idle(); // let an in-flight preview finish posing the rig
  const r = await (inv ? bakeItems : bake)(zip);
  flags.baking = false; setButtons(); S.curClip = undefined; requestPreview();
  if (r) { lastRoot = r.root; $('openOut').hidden = false; }
  return r;
}
$('bakeZip').onclick = () => runBake(true);
$('bakeDir').onclick = () => runBake(false);
$('openOut').onclick = () => api('open?path=' + encodeURIComponent(lastRoot)).catch(e => log(e.message, 'err'));

// ---------------------------------------------------------------- start
(async () => {
  const info = await (await api('info', null, 'GET')).json();
  showRoot(info.outRoot);
  let saved = null;
  try {
    const s = JSON.parse(await (await api('settings', null, 'GET')).text() || '{}');
    if (!info.test) { saved = s.look; Object.assign(WS.main.values, s.main); Object.assign(WS.vm.values, s.vm); Object.assign(WS.inv.values, s.inv); for (const k in WS) WS[k].lights = cleanLights(s.lights && s.lights[k]); if (WS[s.tab]) setWS(s.tab); }
  } catch (e) { log('Saved settings could not be read; using defaults.', 'warn'); }
  await document.fonts.load('12px Determination'); // the contact sheet always uses it
  await initLook(saved, paintView, saveSoon);
  showTab();
  log('Ready. 1) load a model, 2) add animations, 3) check the preview, 4) bake.');
  if (info.test) (await import('./selftest.js')).run(info.test);
})();
