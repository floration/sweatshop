// UI: tabs, loading, live preview, animation table and wiring.
import * as THREE from 'three';
import { $, S, WS, setWS, flags, cfg, log, slug, guessName, DIR_NAMES, yieldUI, api, scene } from './state.js';
import { parseModelFile, autoMode, getClip, useAnim, poseAt, frameTimes, frameMs, buildSkinCache, gatherPoints, indexNodes } from './rig.js';
import { makePalette } from './encode.js';
import { PALETTES } from './palettes.js';
import { POST, PAL_ONLY } from './post.js';
import { getFraming, layoutFor, applyCamera, setupScene, renderBase, dirAngle } from './render.js';
import { finishFrame, finishMap } from './pixels.js';
import { MAPS, layerNames, layerOf, syncMesh } from './maps.js';
import { touchKey, touchCount, renameTouch,beginStroke, dab, undoStroke, clearTouch, colorOf, loadTouch } from './touch.js';
import { wearGear, hangGear, dropGear, refreshGear, initGear, layerGuess } from './gear.js';
import { FXP, EFFECTS, newFx, cleanFx, setupFx } from './fx.js';
import { sampleCrate, hitPoint } from './fracture.js';
import { FACE, EXPRESSIONS, SETUPS, newExpr, cleanExprs, headGuess, cellsOf, renderPortraits, portraitDone, sampleRobot } from './portrait.js';
import { vmPrepare, vmPose, vmApplyCamera, vmAutoPlace, vmAutoPlaceHand, vmScreenSpan, vmGuess, vmHideFlash, vmArmsOnly, PROC, PROC_NAME } from './viewmodel.js';
import { sampleRifle } from './sample.js';
import { bake } from './bake.js';
import { addItem, dropItem, renderItems, bakeSet, itemJob, sampleItems, fitText } from './items.js';
import { look, drawn, initLook } from './look.js';
import { initLights, refreshLights, drawBox, cleanLights } from './lights.js';

// ---------------------------------------------------------------- settings: one set of controls, one set of values per tab
for (const label of new Set(PALETTES.map(p => p.group))) {
  const g = document.createElement('optgroup'); g.label = label; g.append(...PALETTES.filter(p => p.group === label).map(p => new Option(p.label, p.id))); $('palette').append(g);
}
function sliderRow(box, id, label, min, max, value, title, cls = 'row', own = false) {
  const row = document.createElement('div'), l = document.createElement('label'); row.className = cls; row.title = title; l.htmlFor = id; l.textContent = label; row.append(l);
  for (const [type, i] of [['range', id + 'R'], ['number', id]]) { const e = document.createElement('input'); e.type = type; e.id = i; e.min = min; e.max = max; e.step = 1; e.value = value; if (own) e.dataset.own = ''; if (type === 'number') e.className = 'short'; row.append(e); }
  $(box).append(row);
}
for (const [id, label, min, max, value, title] of POST) sliderRow('postRows', id, label, min, max, value, title, PAL_ONLY.includes(id) ? 'row pal' : 'row');
for (const [id, label, min, max, value, title] of FXP) sliderRow('fxRows', 'fx_' + id, label, min, max, value, title, 'row', true);
for (const [id, label, min, max, title] of FACE) sliderRow('faceRows', 'ex_' + id, label, min, max, 0, title, 'row', true);
$('fxSel').append(...Object.entries(EFFECTS).map(([k, e]) => new Option(e.label, k)));
$('exSel').append(...Object.keys(EXPRESSIONS).map(k => new Option(k, k)));
$('pvMap').append(new Option('color', ''), ...MAPS.map(([k, n]) => new Option(k === 'id' ? 'material ID' : n, k)), new Option('shadow', 'shadow'));
function showSwatches() {
  const p = PALETTES.find(x => x.id === $('palette').value), box = $('swatches');
  $('palHint').textContent = p ? `${p.colors.length} colors${p.by ? ', by ' + p.by : ''}. Every pixel gets the closest one.` : S.id === 'inv' ? 'One palette is shared by every item.' : S.id === 'por' ? 'One palette is shared by every expression.' :'One palette is shared by every frame of every animation.';
  box.hidden = !p; if (!p || box.dataset.id === p.id) return;
  box.dataset.id = p.id; box.style.setProperty('--n', p.colors.length <= 16 ? p.colors.length : p.colors.length <= 64 ? 16 : 32);
  box.replaceChildren(...p.colors.map(c => { const i = document.createElement('i'); i.style.background = `rgb(${c})`; return i; }));
}
const controls = [...document.querySelectorAll('input[id],select[id]')].filter(e => e.type !== 'file' && !e.closest('#look, #gLights, #ai, [data-own]'));
const readCtl = e => e.type === 'checkbox' ? e.checked : e.value;
const writeCtl = (e, v) => { if (e.type === 'checkbox') e.checked = !!v; else e.value = v; };
const readAll = () => Object.fromEntries(controls.map(e => [e.id, readCtl(e)]));
const DEFAULTS = readAll();
WS.main.values = { ...DEFAULTS };
WS.vm.values = { ...DEFAULTS, charName: 'weapon', fps: '15', reflect: '1', ambient: '1', keyI: '3', keyAngle: '-50', pvBg: 'scene', ps: '2', vmTrim: 'anim' };
WS.inv.values = { ...DEFAULTS, charName: 'items', reflect: '1', ambient: '1', keyI: '3', keyAngle: '-50', ps: '1' };
WS.por.values = { ...DEFAULTS, charName: 'portrait', reflect: '0.6', ps: '1', ivW: '128', ivH: '128' };
WS.fx.values = { ...DEFAULTS, charName: 'effects', dirs: '1', elev: '20', fps: '16', opaque: false, framing: 'anim' };
WS.dst.values = { ...DEFAULTS, charName: 'debris', dirs: '1', fps: '12', reflect: '0.6', res: '256' };
const PAIRS = [...POST.map(([id]) => [id, id + 'R']), ...['poseT', 'dsCount', 'dsForce', 'dsUp', 'dsSpin', 'dsGrav', 'dsBounce', 'dsDur', 'faMouthY', 'faMouthW', 'faEyeY', 'faEyeW', 'faBrowY', 'poFacing', 'poElev', 'poZoom', 'poFov', 'shAlpha', 'shSoft', 'shLen', 'inner', 'clean', 'steady'].map(id => [id, id + 'R']), ['ivRX', 'ivRXR'], ['ivRY', 'ivRYR'], ['ivRZ', 'ivRZR'], ['ivZoom', 'ivZoomR'], ['ivFov', 'ivFovR'],['elev', 'elevR'], ['vmFov', 'vmFovR'], ['vmX', 'vmXR'], ['vmY', 'vmYR'], ['vmZ', 'vmZR']];
function syncUI() {
  for (const [n, r] of PAIRS) $(r).value = $(n).value;
  document.body.classList.toggle('pixelart', $('pixel').checked); showSwatches();
  document.body.classList.toggle('haspal', $('palette').value !== '0'); document.body.classList.toggle('nopost', !$('ppOn').checked); document.body.classList.toggle('nosh', $('shType').value === 'off');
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
    const all = Object.values(WS);
    api('settings', JSON.stringify({ look, tab: S.id, ...Object.fromEntries(all.map(w => [w.id, strip(w.values)])), lights: Object.fromEntries(all.map(w => [w.id, w.lights])), exprs: WS.por.exprs,
      effects: WS.fx.model ? WS.fx.anims.map(({ name, include, frames, loop, fx }) => ({ name, include, frames, loop, fx })) : savedFx })).catch(() => {});
  }, 500);
}
let savedFx = null; // effects from the last run, until the tab is opened

// ---------------------------------------------------------------- tabs
const TAGLINE = { main: 'Rigged 3D model + animations to directional sprite sheets', vm: '3D arms and guns to first-person sprite sheets', inv: 'Many models, one shared angle, to matching item icons',
  por: 'A close-up of the head with a set of expressions', fx: 'Explosions, smoke, flashes and magic as animated sheets', dst: 'Breaks a model into flying pieces' };
export async function switchTab(id) {
  if (id === S.id || flags.baking || flags.loading || flags.switching) return;
  flags.switching = true;
  while (pvBusy) await yieldUI();
  S.values = readAll(); S.P.playing = false;
  setWS(id); flags.switching = false; showTab(); saveSoon();
}
function openFx() { // the effects tab needs no model, only a starting set
  setupFx(); const ok = (Array.isArray(savedFx) ? savedFx : []).map(o => [o, cleanFx(o && o.fx)]).filter(([, f]) => f);
  if (!ok.length) for (const k of ['explosion', 'fire', 'smoke', 'muzzle', 'magic']) addFx(k, true);
  for (const [o, f] of ok) { const a = addFx(f.kind, true, f); a.name = String(o.name || a.name).slice(0, 60); a.include = o.include !== false; a.frames = Math.max(1, Math.min(256, o.frames | 0 || a.frames)); a.loop = !!o.loop; }
}
function showTab() {
  document.body.classList.remove(...Object.keys(WS)); document.body.classList.add(S.id); if (S.id === 'fx' && !S.model) openFx();
  if (S.id === 'por' && !S.exprs.length) S.exprs = ['neutral', 'happy', 'sad', 'angry', 'surprised', 'hurt'].map(newExpr);
  $('touchOn').classList.toggle('on', false); touch.on = false; $('touchBar').hidden = true; document.body.classList.remove('touching'); $('pvMap').value = '';
  document.querySelectorAll('.tab').forEach(b => { b.classList.toggle('on', b.dataset.ws === S.id); });
  $('modelInfo').textContent = S.info; $('pvLabel').textContent = ''; $('pvFrame').max = $('pvFrame').value = 0; $('play').textContent = 'Play';
  fillNodes(); fillPoses(); writeAll(S.values); S.resKey = resKey(); refreshParts(); refreshAnimUI(); refreshItems(); refreshExprs(); refreshLights(); showEmpty(); paintView(); requestPreview();
}
const showEmpty = () => { $('viewMsg').textContent = S.id === 'inv' ? (S.items.some(i => i.include) ? '' : S.items.length ? 'No item is ticked for export.' : 'Add your item models, all at once if you like, or drop them here.\nOr press "Load sample items" to look around.') : S.model ? '' : S.id === 'por' ? 'Load a character or a head.\nOr press "Load sample robot" to look around.' : S.id === 'dst' ? 'Load something to break.\nOr press "Load sample crate" to look around.' : S.id === 'vm' ? 'Load first-person arms, a gun, or a whole character.\nOr press "Load sample rifle" to look around.' : 'Load a base model to begin.\nYou can also drop files anywhere in this window.'; };
document.querySelectorAll('.tab').forEach(b => { b.title = TAGLINE[b.dataset.ws]; b.onclick = () => switchTab(b.dataset.ws); });

// ---------------------------------------------------------------- loading
async function idle() { while (pvBusy) await yieldUI(); }
function busy(d) { flags.loading += d; setButtons(); }
function setButtons() {
  const b = flags.baking || flags.loading > 0;
  for (const id of ['bakeDir', 'bakeZip', 'inBase', 'inAnims', 'inWeapon', 'inExtra', 'sample', 'procAdd', 'inItems', 'sampleItems', 'itClear', 'sampleHead', 'sampleCrate', 'inGear', 'simAdd', 'fxAdd', 'exAdd', 'prUse', 'inBatch', 'inBatchDir']) $(id).disabled = b;
  $('batchGo').disabled = b || !batch.length;
  document.querySelectorAll('.tab').forEach(t => { t.disabled = b; });
}
function registerMeshes(root) {
  const n = { meshes: 0, skinned: 0, verts: 0, bones: 0, maps: 0 };
  root.traverse(o => {
    if (o.isLight && S.id === 'vm') o.visible = false; // lights stored in the file would fight the baker's own
    if (o.isMesh) {
      o.frustumCulled = false; o.castShadow = o.receiveShadow = true; if (!o.userData.layer) o.userData.layer = layerGuess(o.name); n.meshes++; if (o.isSkinnedMesh) n.skinned++;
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

const poseTab = () => S.id === 'por' || S.id === 'dst'; // animation files are only there to take one pose from
function installBase(obj, clips, fileName) {
  if (S.weapon) dropWeapon();
  portraitDone(); S.face = null; S.faceKey = ''; for (const g of [...S.gear]) dropGear(g);
  if (S.pieces) for (const p of S.pieces) p.mesh.geometry.dispose(); S.pieces = null; S.onPose = S.gather = null; S.src = null; S.dstKey = ''; S.modelVersion++;
  if (S.model) { S.offset.remove(S.model); if (S.mixer) S.mixer.stopAllAction(); }
  S.model = obj; S.modelVersion++; S.touchName = slug(fileName);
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
  if (S.id === 'main' || S.id === 'dst') { // feet on y=0, hips (or bbox center) above the pivot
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
  const list = clipList(), used = new Set(list.map(a => a.name));
  for (const c of clips) addClip(c, guessName(c.name || base, used), fileName + ' (embedded)', S.id === 'vm' && c.duration > 0.05); // a one-frame clip is just the T-pose
  for (const a of list) if (a.mode === 'auto') a.mode = autoMode(a);
  S.framingKey = '';
  S.info = `${fileName}\n${n.meshes} meshes (${n.skinned} skinned), ${n.verts.toLocaleString('en-US')} verts, ${n.bones} bones, ${n.maps} textured materials\nroot bone: ${S.rootBone ? S.rootBone.name : 'none'}, ${S.id === 'vm' ? 'size' : 'height'} ${S.height.toFixed(2)} units`;
  $('modelInfo').textContent = S.info;
  log(`Model loaded: ${n.meshes} meshes, ${n.bones} bones, ${clips.length} embedded clips.`, 'ok');
  if (!n.skinned && S.id === 'main') log('No skinned mesh found: animations will only move rigid parts.', 'warn');
  fillNodes(); fillPoses(true);
  if (S.id === 'por') setCtl('poHead', headGuess());
  if (S.id === 'dst') { // from here on the pieces are the model; fracture.js cuts them from S.src
    S.src = obj; S.srcAt.copy(S.offset.position); S.srcVersion++; S.origMat.clear(); S.offset.remove(obj); S.offset.position.set(0, 0, 0); setupScene(cfg());
    if (!S.anims.length) for (let i = 0; i < 2; i++) addSim(true);
    log(`${S.pieces.length} pieces.`);
  }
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
export const loadSampleHead = () => guarded('sample', async () => { await idle(); S.poses = []; installBase(sampleRobot(), [], 'robot'); });
export const loadSampleCrate = () => guarded('sample', async () => { await idle(); S.poses = []; installBase(sampleCrate(), [], 'crate'); });
export const loadGear = files => guarded('gear', async () => {
  if (!S.model) { log('Load the character first.', 'warn'); return; }
  for (const f of files) {
    try {
      const { scene: obj } = await parseModelFile(f); await idle(); resetPose();
      const g = wearGear(obj, f.name); registerMeshes(g.holder); if (!g.skinned) stash(obj); S.shadeKey = ''; gearChanged(g);
      log(`${f.name}: layer "${g.name}", ${g.skinned ? 'follows the skeleton' : 'attached to ' + (g.bone || 'the model root')}.`, 'ok');
    } catch (e) { log(`Failed to load ${f.name}: ${e.message}`, 'err'); console.error(e); }
  }
});
function gearChanged(g) { S.modelVersion++; indexNodes(); buildSkinCache(); S.framingKey = ''; fillNodes(); refreshParts(); refreshGear(g); requestPreview(); }
initGear(async (what, g) => {
  if (what === 'worn') { requestPreview(); return; } await idle(); if (what === 'move') { S.curClip = undefined; hangGear(g); S.framingKey = ''; requestPreview(); return; }
  if (flags.baking || flags.loading) return; const mine = new Set(); g.holder.traverse(o => mine.add(o)); resetPose(); dropGear(g); S.rest = S.rest.filter(r => !mine.has(r[0])); gearChanged();
});
export const loadAnims = files => guarded('animations', async () => {
  const used = new Set(clipList().map(a => a.name)), before = clipList().length;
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
  S.framingKey = ''; refreshAnimUI(); if (poseTab()) { fillPoses(); if (S.poses.length > before) { setCtl('poseSel', before); saveSoon(); } }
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
  obj.traverse(o => { o.userData.weapon = true; o.userData.layer = 'weapon'; });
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
  extrasFor(c); const bases = await renderItems(c, items); if (flags.baking) return;
  P.names = items.map(i => i.name); P.L = null; finishAll(c, bases, P.names.map(n => touchKey(c, n, 0, 0, 0)));
  $('pvLabel').textContent = `${items.length} of ${S.items.length} items, ${c.w}x${c.h}`; paintView();
}
// ---------------------------------------------------------------- portraits
const poseOf = c => { const a = S.poses[c.pose] || null; return [a, a ? a.raw.duration * Math.min(0.999, c.poseT / 100) : 0]; };
async function drawPortraits() {
  const P = S.P, c = cfg(), list = S.exprs.filter(e => e.include); if (!S.model || !list.length) { P.finals = null; $('pvLabel').textContent = ''; $('viewMsg').textContent = S.model ? 'No expression is ticked for export.' : $('viewMsg').textContent; paintView(); return; }
  const cells = cellsOf(c, list); if ((drag || flags.fast) && cells.length * c.w * c.h > 2e5) c.ss = 1;
  extrasFor(c); const bases = await renderPortraits(c, cells, ...poseOf(c)); if (flags.baking) return; $('viewMsg').textContent = '';
  P.names = cells.map(k => k.name); P.L = null; finishAll(c, bases, P.names.map(n => touchKey(c, n, 0, 0, 0))); $('faceInfo').textContent = S.faceInfo;
  $('pvLabel').textContent = `${cells.length} pictures, ${c.w}x${c.h}`; paintView();
}
function portraitJob(c) {
  const cells = cellsOf(c, S.exprs.filter(e => e.include)), face = f => Object.fromEntries(FACE.map(([id]) => [id, f[id]]));
  return { type: 'portraits', noun: 'portrait', folder: 'portraits', list: 'portraits', render: step => renderPortraits(c, cells, ...poseOf(c), step), pics: cells.map(k => ({ name: k.name, info: { expression: k.e.name, face: face(k.face) } })),
    settings: { crop: c.crop, turnDeg: c.facing, cameraHeightDeg: c.elev, zoom: c.zoom, offsetPercent: { x: c.ox, y: c.oy }, fovDeg: c.fov, pose: S.poses[c.pose] ? S.poses[c.pose].name : null, backdrop: c.backdrop } };
}
const curExpr = () => S.exprs[S.exprSel] || S.exprs[0];
function syncFace() { const e = curExpr(); for (const [id] of FACE) $('ex_' + id).value = $(`ex_${id}R`).value = e ? e[id] : 0; }
function refreshExprs() {
  if (S.id !== 'por') return; S.exprSel = Math.max(0, Math.min(S.exprSel, S.exprs.length - 1)); $('faceInfo').textContent = S.faceInfo;
  $('exprBody').replaceChildren(...S.exprs.map((e, i) => {
    const tr = document.createElement('tr'), td = x => { const t = document.createElement('td'); t.append(x); tr.append(t); }, on = document.createElement('input'), name = document.createElement('input'), ed = document.createElement('button'), del = document.createElement('button'), info = document.createElement('span'); if (i === S.exprSel) tr.className = 'on';
    on.type = 'checkbox'; on.checked = e.include; on.onchange = () => { e.include = on.checked; exprChanged(); }; name.type = 'text'; name.value = e.name; name.onchange = () => { const n = name.value.trim(); if (n && !S.exprs.some(x => x !== e && x.name === n)) e.name = n; name.value = e.name; exprChanged(); };
    info.className = 'hint'; info.textContent = FACE.filter(([id]) => e[id]).map(([id, l]) => `${l} ${e[id]}`).join(', ') || 'neutral'; ed.className = 'pick' + (i === S.exprSel ? ' on' : ''); ed.textContent = 'Edit'; ed.onclick = () => { S.exprSel = i; refreshExprs(); }; del.textContent = 'x'; del.title = 'Remove'; del.onclick = () => { S.exprs = S.exprs.filter(x => x !== e); refreshExprs(); exprChanged(); };
    for (const x of [on, name, info, ed, del]) td(x); return tr;
  })); syncFace();
}
function exprChanged() { saveSoon(); requestPreview(); }
export function addExpr(k) { S.exprs.push(newExpr(k)); S.exprSel = S.exprs.length - 1; refreshExprs(); exprChanged(); }
// ---------------------------------------------------------------- what the preview shows: color, an extra sheet or a layer
function extrasFor(c) { const v = $('pvMap').value; c.maps = MAPS.some(([k]) => k === v) ? [v] : []; c.layers = v.startsWith('layer:') ? [v.slice(6)] : []; P0 = v; }
let P0 = '';
function finishAll(c, bases, keys, seq = null) { // seq: which frame of a running animation this is, for "Stop flicker"
  const P = S.P, pal = makePalette(c, bases, 60000); if (!seq || !P.steady || seq.start || P.steady.length !== bases.length) P.steady = bases.map(() => ({}));
  P.bases = bases; P.pal = pal; P.keys = keys; P.c = c; P.show = P0; P.fins = bases.map((b, i) => finishFrame(b, pal, c, { key: keys[i], steady: seq ? P.steady[i] : null })); P.finals = P.fins.map((_, i) => shown(i)); fillTouch();
}
function shown(i) {
  const P = S.P, c = P.c, b = P.bases[i], v = P.show; if (!v) return P.fins[i].canvas;
  return v.startsWith('layer:') ? finishFrame(b.layers[v.slice(6)], P.pal, c, { layer: true }).canvas : finishMap(b, v, P.fins[i], c);
}
function refinish(i) { const P = S.P; P.fins[i] = finishFrame(P.bases[i], P.pal, P.c, { key: P.keys[i] }); P.finals[i] = shown(i); paintSprites(); }
function resetPose() { S.curClip = undefined; useAnim(null); S.curClip = undefined; poseAt(0); }
function weaponChanged() { S.modelVersion++; indexNodes(); buildSkinCache(); S.vmKey = ''; fillNodes(); refreshParts(); refreshAnimUI(); }
function dropWeapon() {
  const mine = new Set(); S.weapon.traverse(o => mine.add(o));
  S.hold.removeFromParent(); S.rest = S.rest.filter(r => !mine.has(r[0])); for (const o of mine) S.origMat.delete(o);
  S.weapon = S.hold = null;
}

const clipList = () => poseTab() ? S.poses : S.anims;
function addFx(kind, quiet = false, fx = newFx(kind)) {
  const used = new Set(S.anims.map(a => a.name)), base = kind; let name = base, i = 2; while (used.has(name)) name = base + '_' + i++; const E = EFFECTS[kind];
  const a = { id: ++S.animId, name, src: E.label, raw: new THREE.AnimationClip(kind, fx.dur / 1000, []), include: true, proc: 'fx', fx, frames: E.frames, loop: !!E.loop, mode: 'off', clip: null, clipKey: '', bound: 0, total: 0, flash: 0 };
  S.anims.push(a); if (!quiet) { S.P.anim = a.id; S.P.frame = 0; refreshAnimUI(); $('pvAnim').value = a.id; S.framingKey = ''; syncFx(); saveSoon(); requestPreview(); } return a;
}
export { addFx };
export function addSim(quiet = false) {
  const n = Math.max(0, ...S.anims.map(a => a.sim)) + 1, c = cfg().dst;
  S.anims.push({ id: ++S.animId, name: 'break_' + n, src: 'variation ' + n, raw: new THREE.AnimationClip('break', c.dur / 1000, []), include: true, proc: 'sim', sim: n, frames: Math.max(1, Math.min(256, Math.round(c.dur / 1000 * (+$('fps').value || 12)))), loop: false, mode: 'off', clip: null, clipKey: '', bound: 0, total: 0, flash: 0 });
  if (!quiet) { S.framingKey = ''; refreshAnimUI(); requestPreview(); }
}
const curFx = () => { const a = S.id === 'fx' && previewAnim(); return a && a.fx ? a : null; };
function syncFx() { const a = curFx(); if (!a) return; for (const [id] of FXP) $('fx_' + id).value = $(`fx_${id}R`).value = a.fx[id]; for (const k of ['c1', 'c2', 'c3', 'seed']) $('fx_' + k).value = a.fx[k]; }
function fillPoses(first = false) { // first: a new model came with its own clips, so start with the first real one
  const cur = $('poseSel').value; $('poseSel').replaceChildren(new Option('Rest pose', -1), ...S.poses.map((a, i) => new Option(a.name, i))); const real = S.poses.findIndex(a => a.raw.duration > 0.05);
  $('poseSel').value = first ? real : S.poses[cur] ? cur : -1;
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
  clipList().push(a); return a;
}

// ---------------------------------------------------------------- node pickers and part list
function fillNodes() {
  const names = [...S.nodeNames.keys()], bones = names.filter(n => S.nodeNames.get(n).isBone), rest = names.filter(n => !S.nodeNames.get(n).isBone);
  const fill = (id, first) => {
    const sel = $(id), cur = sel.value; sel.replaceChildren(...first.map(([v, t]) => new Option(t, v)));
    for (const [label, list] of [['Bones', bones], ['Objects', rest]]) if (list.length) { const g = document.createElement('optgroup'); g.label = label; g.append(...list.map(n => new Option(n, n))); sel.append(g); }
    if ([...sel.options].some(o => o.value === cur)) sel.value = cur; else sel.selectedIndex = 0;
  };
  fill('vmCam', [['', 'Model origin']]); fill('wpNode', [['', 'Model root']]); fill('boneSel', []); fill('poHead', [['', 'None: whole model']]);
  fill('mzNode', [['', 'Auto (barrel tip)'], ['none', 'None']]); fill('ejNode', [['none', 'None']]);
}
function refreshParts() {
  const list = $('meshList'), rows = $('layerList'); list.replaceChildren(); rows.replaceChildren(); refreshGear();
  const cur = $('pvMap').value, sel = $('pvMap'); sel.querySelectorAll('optgroup').forEach(g => g.remove());
  if (S.model && (S.id === 'main' || S.id === 'vm')) { const l = layerNames(); if (l.length > 1) { const g = document.createElement('optgroup'); g.label = 'Layers'; g.append(...l.map(n => new Option(n, 'layer:' + n))); sel.append(g); } }
  sel.value = [...sel.options].some(o => o.value === cur) ? cur : '';
  if (S.model && S.id === 'main') for (const m of S.origMat.keys()) {
    const i = document.createElement('input'), s = document.createElement('span'), l = document.createElement('input'); i.type = 'checkbox'; i.checked = !m.userData.partHidden; s.textContent = s.title = m.name || '(unnamed mesh)'; l.type = 'text'; l.value = layerOf(m); l.title = 'Layer'; l.maxLength = 40;
    i.onchange = () => { m.userData.partHidden = !i.checked; syncMesh(m); S.framingKey = ''; refreshParts(); requestPreview(); }; l.onchange = () => { m.userData.layer = l.value = slug(l.value.trim() || 'body'); refreshParts(); requestPreview(); }; rows.append(i, s, l);
  }
  if (S.model && S.id === 'vm') for (const m of S.origMat.keys()) {
    const l = document.createElement('label'), i = document.createElement('input'), s = document.createElement('span');
    i.type = 'checkbox'; i.checked = !m.userData.partHidden; s.textContent = m.name || '(unnamed mesh)';
    i.onchange = () => { m.userData.partHidden = !i.checked; syncMesh(m); S.framingKey = ''; requestPreview(); };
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
  if (S.id === 'inv' || S.id === 'por') { if (!flags.baking) await (S.id === 'inv' ? drawItems : drawPortraits)(); return; }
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
  extrasFor(c); const bases = []; for (let d = 0; d < c.dirs; d++) bases.push(renderBase(dirAngle(d, c), c));
  P.L = L; const seqKey = (a ? a.id : 0) + '|' + ts.length, seq = P.playing && c.steady ? { start: !P.frame || P.seq !== seqKey + (P.frame - 1) } : null; P.seq = seqKey + P.frame;
  finishAll(c, bases, bases.map((_, d) => touchKey(c, a ? a.name : 'rest', ts.length, d, P.frame)), seq); paintView();
}
let checker = null, viewRect = null;
// ---------------------------------------------------------------- touch up: painting on one finished frame
const touch = { on: false, cell: 0, tool: 'paint', zoom: 1, x: 0, y: 0, box: null, stroke: false, last: null };
const cellName = i => { const P = S.P, c = P.c; return P.names && (c.inv || c.por) ? P.names[i] : c.dirs > 1 ? DIR_NAMES[c.dirs][i] : 'frame'; };
function fillTouch() { const P = S.P, sel = $('tuCell'), n = P.finals ? P.finals.length : 0, k = Array.from({ length: n }, (_, i) => cellName(i)); if (sel.dataset.k !== k.join('|')) { sel.dataset.k = k.join('|'); sel.replaceChildren(...k.map((t, i) => new Option(t, i))); } touch.cell = Math.max(0, Math.min(touch.cell, n - 1)); sel.value = touch.cell; sel.hidden = n < 2; }
export function setTouch(on) { touch.on = on; touch.zoom = 1; touch.x = touch.y = 0; $('touchBar').hidden = !on; $('touchOn').classList.toggle('on', on); document.body.classList.toggle('touching', on); if (on) { S.P.playing = false; $('play').textContent = 'Play'; $('pvMap').value = ''; requestPreview(); } paintView(); }
const setTool = t => { touch.tool = t; document.querySelectorAll('[data-tool]').forEach(b => b.classList.toggle('on', b.dataset.tool === t)); };
document.querySelectorAll('[data-tool]').forEach(b => { b.onclick = () => setTool(b.dataset.tool); });
$('touchOn').onclick = () => setTouch(!touch.on);
$('tuCell').onchange = () => { touch.cell = +$('tuCell').value; paintView(); };
$('tuUndo').onclick = () => { if (undoStroke()) requestPreview(); };
$('tuClear').onclick = () => { if (S.P.keys) { clearTouch(S.P.keys[touch.cell]); refinish(touch.cell); } };
export const touching = () => touch.on;
export function touchPos(x, y) { const c = S.P.c, b = touch.box, r = $('view').getBoundingClientRect(); return [r.left + b.x + (x + 0.5) / c.aw * b.w, r.top + b.y + (y + 0.5) / c.ah * b.h]; } // art pixel -> client position of its middle
export function touchAt(e) { const c = S.P.c, b = touch.box, r = $('view').getBoundingClientRect(); return [Math.floor((e.clientX - r.left - b.x) / b.w * c.aw), Math.floor((e.clientY - r.top - b.y) / b.h * c.ah)]; } // client position -> art pixel
function touchDown(e) {
  const P = S.P; if (!P.finals || !touch.box) return; $('view').setPointerCapture(e.pointerId);
  if (e.button === 2 || e.button === 1) { touch.pan = { x: e.clientX, y: e.clientY }; return; } const [x, y] = touchAt(e);
  if (touch.tool === 'grab' || e.altKey) { const im = P.fins[touch.cell].img, i = (y * im.width + x) * 4; if (x >= 0 && y >= 0 && x < im.width && y < im.height && im.data[i + 3]) { $('tuColor').value = '#' + [0, 1, 2].map(k => im.data[i + k].toString(16).padStart(2, '0')).join(''); setTool('paint'); } return; }
  beginStroke(P.keys[touch.cell]); touch.stroke = true; touch.last = [x, y]; touchLine(x, y);
}
function touchLine(x, y) {
  const c = S.P.c, [a, b] = touch.last, n = Math.max(1, Math.abs(x - a), Math.abs(y - b)), v = touch.tool === 'paint' ? colorOf($('tuColor').value) : touch.tool === 'erase' ? 0 : null, size = Math.max(1, Math.min(32, $('tuSize').value | 0));
  for (let i = 0; i <= n; i++) dab(c.aw, c.ah, Math.round(a + (x - a) * i / n), Math.round(b + (y - b) * i / n), size, v); touch.last = [x, y]; refinish(touch.cell);
}
function touchMove(e) {
  if (touch.pan) { touch.x += e.clientX - touch.pan.x; touch.y += e.clientY - touch.pan.y; touch.pan = { x: e.clientX, y: e.clientY }; paintSprites(); return; }
  if (touch.stroke) { const [x, y] = touchAt(e); if (x !== touch.last[0] || y !== touch.last[1]) touchLine(x, y); }
}
$('view').addEventListener('contextmenu', e => { if (touch.on) e.preventDefault(); });
function paintView() { paintSprites(); drawBox(); }
function paintSprites() {
  const P = S.P, cv = $('view'), dpr = window.devicePixelRatio || 1;
  const W = Math.max(1, Math.round(cv.clientWidth * dpr)), H = Math.max(1, Math.round(cv.clientHeight * dpr));
  if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; }
  const ctx = cv.getContext('2d'); ctx.fillStyle = drawn.field; ctx.fillRect(0, 0, W, H);
  if (!P.finals) return;
  const c = P.c, solo = touch.on, n = solo ? 1 : P.finals.length, wide = c.vm || solo, lab = wide ? 0 : Math.round((look.size + 4) * dpr);
  let best = 0, bc = 1;
  for (let cols = 1; cols <= n; cols++) { const rows = Math.ceil(n / cols); const s = Math.min((W - 8) / cols, ((H - 8) / rows - lab) * c.aspect); if (s > best) { best = s; bc = cols; } }
  let cell = Math.floor(best * (solo ? touch.zoom : 1)); if (cell >= c.w) cell = c.w * Math.floor(cell / c.w);
  const ch = Math.round(cell / c.aspect);
  const rows = Math.ceil(n / bc), ox = Math.floor((W - bc * cell) / 2 + (solo ? touch.x * dpr : 0)), oy = Math.floor((H - rows * (ch + lab)) / 2 + (solo ? touch.y * dpr : 0));
  if (solo) touch.box = { x: ox / dpr, y: oy / dpr, w: cell / dpr, h: ch / dpr };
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
    ctx.drawImage(P.finals[solo ? touch.cell : i], x, y, cell, ch);
    if (!wide && (c.inv || c.por || c.dirs > 1)) { ctx.fillStyle = drawn.dim; ctx.font = `${look.size * dpr}px ${drawn.font}`; ctx.fillText(c.inv || c.por ? fitText(ctx, P.names[i], cell - 4) : `${DIR_NAMES[c.dirs][i]} ${(i * 360 / c.dirs).toFixed(c.dirs > 8 ? 1 : 0)}`, x + 2, y - 4 * dpr); }
    if (!guides || solo) { ctx.lineWidth = 1; if (solo) { ctx.strokeStyle = 'rgba(255,255,255,.3)'; ctx.strokeRect(x - 0.5, y - 0.5, cell + 1, ch + 1); } continue; }
    ctx.lineWidth = 1;
    const kx = cell / c.w, ky = ch / c.h, cross = (px, py, r, col) => { if (px < 0 || py < 0 || px > c.w || py > c.h) return; px = Math.round(x + px * kx) + 0.5; py = Math.round(y + py * ky) + 0.5; ctx.strokeStyle = col; ctx.beginPath(); ctx.moveTo(px - r, py); ctx.lineTo(px + r, py); ctx.moveTo(px, py - r); ctx.lineTo(px, py + r); ctx.stroke(); };
    if (c.vm) {
      cross(c.w / 2, c.h / 2, 6 * dpr, 'rgba(255,255,255,.75)');
      if (P.mark.muzzle) cross(P.mark.muzzle.x, P.mark.muzzle.y, 9 * dpr, '#3fe0ff');
      if (P.mark.eject) cross(P.mark.eject.x, P.mark.eject.y, 6 * dpr, '#ffe04a');
    } else if (c.por) { // where the mouth, eyes and brows are taken to be
      if (!i && c.marks && $('gMarks').open) for (const m of c.marks) cross(m.p[0], m.p[1], 4 * dpr, m.n === 'mouth' ? '#ff6a5a' : m.n === 'eye' ? '#3fe0ff' : '#ffe04a');
    } else if (c.inv) { // the padding
      const mx = cell * c.pad / 100, my = ch * c.pad / 100; ctx.strokeStyle = 'rgba(63,200,224,.4)'; if (c.pad) ctx.strokeRect(Math.round(x + mx) + 0.5, Math.round(y + my) + 0.5, Math.round(cell - 2 * mx) - 1, Math.round(ch - 2 * my) - 1);
    } else {
      cross(P.L.pivotX, P.L.pivotY, 6 * dpr, 'rgba(63,200,224,.85)');
      const py = Math.round(y + P.L.pivotY * ky) + 0.5; ctx.beginPath(); ctx.moveTo(x, py); ctx.lineTo(x + cell, py); ctx.stroke();
      if (c.dst && S.box) { const h = hitPoint(c.dst, S.box), th = dirAngle(i, c), ct = Math.cos(th), st = Math.sin(th), e = c.elev * Math.PI / 180; cross(P.L.pivotX + (h.x * ct + h.z * st) / P.L.wpp * c.ps, P.L.pivotY - (h.y * Math.cos(e) - (-h.x * st + h.z * ct) * Math.sin(e)) / P.L.wpp * c.ps, 7 * dpr, '#ff6a5a'); }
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
$('view').addEventListener('pointerdown', e => { if (touch.on) { touchDown(e); return; } if ((S.id === 'vm' && S.vm || ['inv', 'por', 'dst'].includes(S.id) && S.P.finals) && viewRect) { drag = { x: e.clientX, y: e.clientY }; $('view').setPointerCapture(e.pointerId); } });
$('view').addEventListener('pointermove', e => {
  if (touch.on) { touchMove(e); return; } if (!drag) return;
  const dx = (e.clientX - drag.x) / viewRect.h, dy = (e.clientY - drag.y) / viewRect.h; drag = { x: e.clientX, y: e.clientY };
  if (S.id === 'inv') {
    if (e.shiftKey) { nudge('ivX', dx * viewRect.h / viewRect.w * 100); nudge('ivY', -dy * 100); }
    else { const wrap = (id, d) => { nudge(id, d); const v = +$(id).value; if (Math.abs(v) > 180) nudge(id, v > 0 ? -360 : 360); }, k = 180 / Math.max(160, viewRect.h); wrap('ivRY', dx * viewRect.h * k); wrap('ivRX', dy * viewRect.h * k); }
  } else if (S.id === 'por') {
    if (e.shiftKey) { nudge('poX', dx * viewRect.h / viewRect.w * 100); nudge('poY', -dy * 100); }
    else { const k = 180 / Math.max(160, viewRect.h); nudge('poFacing', dx * viewRect.h * k); if (Math.abs(+$('poFacing').value) > 180) nudge('poFacing', +$('poFacing').value > 0 ? -360 : 360); setCtl('poElev', Math.max(-60, Math.min(60, +(+$('poElev').value + dy * viewRect.h * k).toFixed(2)))); }
  } else if (S.id === 'dst') { // the hit point follows the pointer across the side facing the viewer
    const s = S.box.getSize(new THREE.Vector3()), u = S.P.L.wpp * S.P.c.ah * 100; nudge('dsHX', 2 * dx * u / Math.max(1e-6, s.x)); nudge('dsHY', -dy * u / Math.max(1e-6, s.y));
  } else if (e.shiftKey) { nudge('vmRY', dx * 90 * ($('vmMirror').checked ? -1 : 1)); nudge('vmRX', dy * 90); }
  else { const k = vmScreenSpan(cfg()); nudge('vmX', dx * k * ($('vmMirror').checked ? -1 : 1)); nudge('vmY', -dy * k); }
  requestPreview(); saveSoon();
});
for (const t of ['pointerup', 'pointercancel']) $('view').addEventListener(t, () => { touch.stroke = false; touch.pan = null; if (drag) { drag = null; requestPreview(); } });
$('view').addEventListener('wheel', e => {
  if (touch.on && touch.box) { // zoom around the pointer
    e.preventDefault(); const r = $('view').getBoundingClientRect(), b = touch.box, u = (e.clientX - r.left - b.x) / b.w, v = (e.clientY - r.top - b.y) / b.h; touch.zoom = Math.min(40, Math.max(1, touch.zoom * (e.deltaY < 0 ? 1.3 : 1 / 1.3))); if (touch.zoom === 1) touch.x = touch.y = 0;
    paintSprites(); if (touch.zoom > 1) { const q = touch.box; touch.x += e.clientX - r.left - (q.x + u * q.w); touch.y += e.clientY - r.top - (q.y + v * q.h); paintSprites(); } return;
  }
  if (S.id === 'por' && S.P.finals) { e.preventDefault(); setCtl('poZoom', Math.min(1000, Math.max(5, Math.round(+$('poZoom').value * (e.deltaY < 0 ? 1.05 : 1 / 1.05)) || 100))); requestPreview(); saveSoon(); return; }
  if (S.id === 'inv' && S.P.finals) { e.preventDefault(); $('ivZoom').value = Math.min(2000, Math.max(5, Math.round(+$('ivZoom').value * (e.deltaY < 0 ? 1.05 : 1 / 1.05)) || 100)); syncUI(); requestPreview(); saveSoon(); return; }
  if (S.id !== 'vm' || !S.vm) return; e.preventDefault(); nudge('vmZ', e.deltaY < 0 ? 2 : -2); requestPreview(); saveSoon(); }, { passive: false });

// ---------------------------------------------------------------- animation table
function refreshAnimUI() {
  const body = $('animBody'); body.innerHTML = ''; $('animEmpty').hidden = S.anims.length > 0;
  for (const a of S.anims) {
    if (S.model) getClip(a);
    const tr = document.createElement('tr');
    const td = (x, tabs) => { const t = document.createElement('td'); if (tabs) t.dataset.tabs = tabs; if (typeof x === 'string') t.textContent = x; else t.append(x); tr.append(t); };
    const input = (type, value, on) => { const i = document.createElement('input'); i.type = type; if (type === 'checkbox') i.checked = value; else i.value = value; i.onchange = () => on(i); return i; };
    const changed = () => { S.framingKey = ''; if (a.fx) saveSoon(); requestPreview(); };
    const span = (t, cls) => { const s = document.createElement('span'); s.textContent = t; s.className = cls; s.title = t; return s; };
    const ms = span(frameMs(a).toFixed(1), '');
    td(input('checkbox', a.include, i => { a.include = i.checked; changed(); }));
    td(input('text', a.name, i => { const was = a.name; a.name = i.value.trim() || a.name; i.value = a.name; renameTouch(was, a.name); refreshPvSelect(); changed(); }));
    td(span(a.src, 'src hint'));
    td(a.raw.duration.toFixed(2) + 's');
    td(input('number', a.frames, i => { a.frames = Math.max(1, Math.min(256, i.value | 0)); i.value = a.frames; ms.textContent = frameMs(a).toFixed(1); S.P.frame = 0; changed(); }));
    td(ms);
    td(input('checkbox', a.loop, i => { a.loop = i.checked; ms.textContent = frameMs(a).toFixed(1); changed(); }));
    td(input('number', a.flash, i => { a.flash = Math.max(0, i.value | 0); i.value = a.flash; requestPreview(); }), 'vm');
    const rm = document.createElement('select');
    rm.append(new Option('keep', 'off'), new Option('remove drift', 'drift'), new Option('lock in place', 'lock'));
    rm.value = a.mode === 'auto' ? 'off' : a.mode; rm.disabled = !!a.proc;
    rm.onchange = () => { a.mode = rm.value; changed(); }; td(rm, 'main vm');
    td(a.proc ? span('built in', 'hint') : S.model ? span(`${a.bound}/${a.total}`, 'tag ' + (a.bound === 0 ? 'err' : a.bound < a.total ? 'warn' : 'ok')) : span('no model', 'hint'), 'main vm');
    const del = document.createElement('button'); del.textContent = 'x'; del.title = 'Remove';
    del.onclick = async () => { if (flags.baking) return; await idle(); S.anims = S.anims.filter(x => x !== a); if (S.mixer) { S.mixer.stopAllAction(); if (a.clip) S.mixer.uncacheClip(a.clip); } S.curClip = undefined; S.curAction = null; refreshAnimUI(); changed(); }; td(del);
    body.append(tr);
  }
  refreshPvSelect();
}
function refreshPvSelect() {
  const sel = $('pvAnim'); sel.replaceChildren(new Option('(rest pose)', 0), ...S.anims.map(a => new Option(a.name, a.id)));
  const want = S.anims.find(a => a.id === S.P.anim) || S.anims.find(a => a.include) || S.anims[0];
  if (S.id === 'fx') sel.options[0].remove(); else if (S.id === 'dst') sel.options[0].text = '(whole)';
  sel.value = S.P.anim === 0 && S.id !== 'fx' ? 0 : want ? want.id : 0; syncFx();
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
  if (S.id === 'fx') return; if (S.id === 'inv') { if (models.length) loadItems(models); return; }
  if (models.length && !S.model) await loadBase(models.shift());
  if (models.length) loadAnims(models);
});

$('sampleHead').onclick = loadSampleHead; $('sampleCrate').onclick = loadSampleCrate;
$('inGear').onchange = e => { const f = [...e.target.files]; e.target.value = ''; if (f.length) loadGear(f); };
$('pvMap').onchange = requestPreview; $('gMarks').addEventListener('toggle', paintView);
$('exAdd').onclick = () => addExpr($('exSel').value); $('fxAdd').onclick = () => addFx($('fxSel').value); $('simAdd').onclick = () => addSim();
for (const [id, , a, b] of FACE) for (const k of ['ex_' + id, `ex_${id}R`]) $(k).addEventListener('input', () => { const e = curExpr(), v = parseFloat($(k).value); if (!e || !isFinite(v)) return; e[id] = Math.min(b, Math.max(a, v)); $(k.endsWith('R') ? 'ex_' + id : `ex_${id}R`).value = e[id]; exprChanged(); });
for (const [id] of FACE) for (const k of ['ex_' + id, `ex_${id}R`]) $(k).addEventListener('change', refreshExprs);
const fxChanged = () => { saveSoon(); requestPreview(); };
for (const [id, , a, b] of FXP) for (const k of ['fx_' + id, `fx_${id}R`]) $(k).addEventListener('input', () => { const n = curFx(), v = parseFloat($(k).value); if (!n || !isFinite(v)) return; n.fx[id] = Math.min(b, Math.max(a, v)); if (id === 'dur') n.raw.duration = n.fx.dur / 1000; $(k.endsWith('R') ? 'fx_' + id : `fx_${id}R`).value = n.fx[id]; fxChanged(); });
for (const k of ['fx_dur', 'fx_durR', 'dsDur', 'dsDurR']) $(k).addEventListener('change', refreshAnimUI); // the table shows the length
for (const k of ['c1', 'c2', 'c3', 'seed']) $('fx_' + k).addEventListener('input', () => { const n = curFx(); if (!n) return; n.fx[k] = k === 'seed' ? Math.max(1, $('fx_seed').value | 0) : $('fx_' + k).value; fxChanged(); });
$('fxRoll').onclick = () => { const n = curFx(); if (!n) return; n.fx.seed = 1 + Math.floor(Math.random() * 9999); syncFx(); fxChanged(); };
$('fxReset').onclick = () => { const n = curFx(); if (!n) return; n.fx = newFx(n.fx.kind); n.raw.duration = n.fx.dur / 1000; refreshAnimUI(); fxChanged(); };
$('setups').append(...Object.entries(SETUPS).map(([k, [amb, key, ang, lights]]) => { const b = document.createElement('button'); b.textContent = k; b.title = 'Replaces the lights in this tab'; b.onclick = () => { $('ambient').value = amb; $('keyI').value = key; $('keyAngle').value = ang; S.lights = lights.map(l => ({ ...l })); S.lightSel = -1; refreshLights(); onSetting(); }; return b; }));

// ---------------------------------------------------------------- look presets: everything under "Look", lights included
const lookIds = controls.filter(e => { const h = $('outHead'); return $('right').contains(e) && e.compareDocumentPosition(h) & Node.DOCUMENT_POSITION_FOLLOWING; }).map(e => e.id);
let presets = [];
const keepPresets = () => api('store?name=presets', JSON.stringify(presets)).catch(e => log('Presets could not be saved: ' + e.message, 'err'));
function fillPresets(pick) { $('prSel').replaceChildren(...presets.map(p => new Option(p.name, p.name))); if (pick) $('prSel').value = pick; }
export function savePreset(name) {
  name = name.trim(); if (!name) { log('Give the preset a name first.', 'warn'); return; }
  const v = readAll(), p = { name, look: Object.fromEntries(lookIds.map(id => [id, v[id]])), lights: S.lights.map(l => ({ ...l })) }; presets = [...presets.filter(x => x.name !== name), p].sort((a, b) => a.name.localeCompare(b.name)); fillPresets(name); log(`Look "${name}" saved.`, 'ok'); return keepPresets();
}
export function usePreset(name) { const p = presets.find(x => x.name === name); if (!p) return; const v = {}; for (const id of lookIds) if (p.look && p.look[id] !== undefined) v[id] = p.look[id]; writeAll(v); S.lights = cleanLights(p.lights); S.lightSel = -1; refreshLights(); onSetting(); }
$('prSave').onclick = () => { savePreset($('prName').value || $('prSel').value); $('prName').value = ''; };
$('prUse').onclick = () => usePreset($('prSel').value);
$('prDel').onclick = () => { presets = presets.filter(p => p.name !== $('prSel').value); fillPresets(); keepPresets(); };

// ---------------------------------------------------------------- batch: every picked model with the settings on screen
let batch = [];
const pickBatch = e => { batch = [...e.target.files].filter(f => /\.(fbx|glb|gltf)$/i.test(f.name)); $('batchInfo').textContent = batch.length ? `${batch.length} model(s)` : 'no models in there'; setButtons(); };
$('inBatch').onchange = pickBatch; $('inBatchDir').onchange = pickBatch;
export async function runBatch(files) {
  if (!files.length || flags.baking || flags.loading) return []; if (!haveRoot && !await pick()) return [];
  flags.batch = true; try { return await batchAll(files); } finally { flags.batch = false; }
}
async function batchAll(files) {
  const id = S.id, done = [], used = new Set(); log(`Batch: ${files.length} model(s) ...`, 'head');
  for (const [i, f] of files.entries()) {
    if (S.id !== id) break; $('batchInfo').textContent = `${i + 1} of ${files.length}: ${f.name}`;
    const own = a => !/\(embedded\)$/.test(a.src); S.anims = S.anims.filter(own); S.poses = S.poses.filter(own); // clips that came inside the last model
    const v = S.modelVersion; await loadBase(f); if (S.modelVersion === v) { done.push({ file: f.name, ok: false }); continue; }
    if (id === 'main' && !S.anims.some(a => a.include)) for (const a of S.anims) a.include = a.raw.duration > 0.05; // models that bring their own animations
    let still = null; if (id === 'main' && !S.anims.some(a => a.include)) { still = addClip(new THREE.AnimationClip('still', 1, []), 'still', 'rest pose', true, 'still'); refreshAnimUI(); }
    let n = $('charName').value, k = 2; const b = n; while (used.has(n.toLowerCase())) n = b + '_' + k++; used.add(n.toLowerCase()); setCtl('charName', n); await settled();
    const r = await runBake(false); done.push({ file: f.name, ok: !!r, root: r && r.root }); if (still) S.anims = S.anims.filter(a => a !== still);
  }
  const ok = done.filter(d => d.ok).length; log(`Batch done: ${ok} of ${files.length} baked.${ok < files.length ? ' Failed: ' + done.filter(d => !d.ok).map(d => d.file).join(', ') : ''}`, ok === files.length ? 'ok' : 'warn'); $('batchInfo').textContent = `${ok} of ${files.length} baked`; refreshAnimUI(); return done;
}
$('batchGo').onclick = () => runBatch(batch);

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
$('pvAnim').addEventListener('change', () => { S.P.anim = +$('pvAnim').value; S.P.frame = 0; syncFx(); requestPreview(); });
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
let lastRoot = '', haveRoot = false, lastBake = null;
export const output = () => ({ folder: haveRoot ? $('outRoot').textContent : '', last: lastBake });
export const showRoot = p => { haveRoot = !!p; $('outRoot').textContent = p || 'No folder chosen yet.'; };
async function pick() { const p = (await (await api('pick')).json()).path; if (p) showRoot(p); return !!p; }
$('pickDir').onclick = () => pick().catch(e => log(e.message, 'err'));
export async function runBake(zip) {
  if (flags.baking || flags.loading) return null; lastBake = null;
  const inv = S.id === 'inv', por = S.id === 'por';
  if (inv ? !S.items.length : !S.model) { log('Load a model first.', 'err'); return null; }
  if (inv && !S.items.some(i => i.include)) { log('No items are ticked for export.', 'err'); return null; }
  if (por && !S.exprs.some(e => e.include)) { log('No expressions are ticked for export.', 'err'); return null; }
  if (!inv && !por && !S.anims.some(a => a.include)) { log(S.id === 'vm' ? 'No animations selected for export. Add a "Still" move to bake a single pose.' : 'No animations selected for export.', 'err'); return null; }
  if (!haveRoot && !await pick()) { log('No output folder chosen.', 'warn'); return null; }
  if (flags.baking || flags.loading) return null; // the folder dialog may have been open a while
  flags.baking = true; setButtons(); S.P.playing = false; $('play').textContent = 'Play';
  await idle(); // let an in-flight preview finish posing the rig
  const c = inv || por ? cfg() : null, r = c ? await bakeSet(zip, c, (inv ? itemJob : portraitJob)(c)) : await bake(zip); if (touchCount(true)) log(`${touchCount(true)} touched up picture(s) are kept for this model and were put back on where they fit.`);
  flags.baking = false; setButtons(); S.curClip = undefined; requestPreview();
  lastBake = r; if (r) { lastRoot = r.root; $('openOut').hidden = false; }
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
    if (!info.test) { saved = s.look; for (const k in WS) { Object.assign(WS[k].values, s[k]); WS[k].lights = cleanLights(s.lights && s.lights[k]); } savedFx = s.effects || null; WS.por.exprs = cleanExprs(s.exprs); if (WS[s.tab]) setWS(s.tab); }
  } catch (e) { log('Saved settings could not be read; using defaults.', 'warn'); }
  if (!info.test) {
    await loadTouch();
    try { const l = JSON.parse(await (await api('store?name=presets', null, 'GET')).text() || '[]'); if (Array.isArray(l)) presets = l.filter(p => p && typeof p.name === 'string' && p.look && typeof p.look === 'object'); fillPresets(); } catch (e) { log('Look presets could not be read.', 'warn'); }
  }
  await document.fonts.load('12px Determination'); // the contact sheet always uses it
  await initLook(saved, paintView, saveSoon);
  showTab();
  await (await import('./ai.js')).initAi(info.test);
  log('Ready. 1) load a model, 2) add animations, 3) check the preview, 4) bake.');
  if (info.test) (await import('./selftest.js')).run(info.test);
})();
