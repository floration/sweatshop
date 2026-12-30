// Everything only the "2D viewmodels" tab needs: the first-person camera, weapon placement,
// weapon-in-hand attachment, muzzle tracking and flash, and procedural moves.
//
// The camera never moves. It sits at the origin looking down -Z, and the whole model is
// carried into view space by one matrix per frame, so lights stay fixed to the screen.
import * as THREE from 'three';
import { S, WS, scene, D2R, clamp } from './state.js';
import { restorePose, poseAt, gatherPoints } from './rig.js';

export const vmCamera = new THREE.PerspectiveCamera(50, 4 / 3, 0.01, 1000);
const AXES = { '+x': [1, 0, 0], '-x': [-1, 0, 0], '+y': [0, 1, 0], '-y': [0, -1, 0], '+z': [0, 0, 1], '-z': [0, 0, -1] };
const ONE = new THREE.Vector3(1, 1, 1), ZERO = new THREE.Vector3();
const vfov = c => 2 * Math.atan(Math.tan(c.fov * D2R / 2) / c.aspect);

export function vmApplyCamera(c) {
  const size = S.vm ? S.vm.size : S.radius;
  vmCamera.fov = vfov(c) / D2R; vmCamera.aspect = c.aspect;
  vmCamera.near = Math.max(1e-5, size * c.near / 100); vmCamera.far = size * 200;
  vmCamera.updateProjectionMatrix();
}

// ---------------------------------------------------------------- weapon attached to a bone
export function updateWeapon(c) {
  if (!S.weapon) return;
  const node = S.nodeNames.get(c.wNode) || S.model, h = S.hold;
  if (h.parent !== node) {
    node.updateWorldMatrix(true, false);
    const ws = node.getWorldScale(new THREE.Vector3()); h.userData.ws = Math.max(1e-9, (Math.abs(ws.x) + Math.abs(ws.y) + Math.abs(ws.z)) / 3);
    node.add(h);
  }
  const k = 1 / h.userData.ws, u = S.weaponLen * k / 100;
  h.position.set(c.wx * u, c.wy * u, c.wz * u);
  h.rotation.set(c.wrx * D2R, c.wry * D2R, c.wrz * D2R);
  h.scale.setScalar(S.weaponAuto * c.wScale * k);
}

// ---------------------------------------------------------------- rest-pose measurements
// Measured once per model/camera choice: where the eye is, how big the gun is, which vertices are the muzzle.
export function vmPrepare(c) {
  S.collapse = new Set(S.hideBones); if (c.hideCam && S.nodeNames.has(c.camNode)) S.collapse.add(c.camNode);
  const hidden = []; S.model.traverse(o => { if (o.userData.partHidden) hidden.push(o.id); });
  const key = JSON.stringify([S.modelVersion, c.camNode, c.fwd, c.up, [...S.collapse], hidden, c.wNode, c.wx, c.wy, c.wz, c.wrx, c.wry, c.wrz, c.wScale]);
  if (S.vmKey === key && S.vm) return;
  S.vmKey = key;
  S.mixer.stopAllAction(); restorePose(); S.curClip = undefined; S.curAction = null;
  poseAt(0);
  const node = S.nodeNames.get(c.camNode), p0 = new THREE.Vector3(), q0 = new THREE.Quaternion();
  if (node) { node.getWorldPosition(p0); node.getWorldQuaternion(q0); }
  const fwd = new THREE.Vector3(...AXES[c.fwd]), up = new THREE.Vector3(...AXES[c.up]);
  if (Math.abs(fwd.dot(up)) > 0.9) up.set(...(Math.abs(fwd.y) > 0.9 ? AXES['+z'] : AXES['+y']));
  const basis = new THREE.Quaternion().setFromRotationMatrix(new THREE.Matrix4().lookAt(ZERO, fwd, up));
  const camInv = new THREE.Matrix4().compose(p0, basis, ONE).invert();

  const n = gatherPoints() / 3, P = S.pts, v = new THREE.Vector3(), Q = new Float32Array(n * 3);
  for (let i = 0; i < n; i++) { v.set(P[i * 3], P[i * 3 + 1], P[i * 3 + 2]).applyMatrix4(camInv); Q[i * 3] = v.x; Q[i * 3 + 1] = v.y; Q[i * 3 + 2] = v.z; }
  // measure the attached weapon if there is one, otherwise the whole model
  const use = []; let k = 0;
  for (const s of S.skin) { if (!s.mesh.visible || s.mesh.userData.partHidden) continue; if (!S.weapon || s.mesh.userData.weapon) for (let i = 0; i < s.n; i++) use.push(k + i); k += s.n; }
  const box = new THREE.Box3(); for (const i of use) box.expandByPoint(v.set(Q[i * 3], Q[i * 3 + 1], Q[i * 3 + 2]));
  if (box.isEmpty()) box.set(new THREE.Vector3(-1, -1, -1), new THREE.Vector3(1, 1, 1));
  const ctr = box.getCenter(new THREE.Vector3()), ext = box.getSize(new THREE.Vector3()), size = Math.max(ext.x, ext.y, ext.z, 1e-6);
  const muzzle = use.filter(i => Q[i * 3 + 2] < box.min.z + size * 0.012);
  // is anything in front of the eye?
  const ty = Math.tan(vfov(c) / 2), tx = ty * c.aspect; let seen = 0;
  for (const i of use) { const z = -Q[i * 3 + 2]; if (z > size * 0.01 && Math.abs(Q[i * 3]) < z * tx && Math.abs(Q[i * 3 + 1]) < z * ty) seen++; }
  S.vm = { charSize: S.height, p0, q0inv: q0.invert(), basis, ctr, ext, size, muzzle, inView: use.length ? seen / use.length : 0, V: new THREE.Matrix4() };
}
// Offsets (in % of model size) that put a gun in the classic lower-right spot
export function vmAutoPlace() {
  const { ctr, ext, size } = S.vm, f = v => +(v / size * 100).toFixed(1);
  const tall = Math.max(0, ext.y - ext.z * 0.35); // upright things need more distance than long ones
  return { x: f(size * 0.15 - ctr.x), y: f(-ext.z * 0.15 - ext.y * 0.32 - ctr.y), z: f(ext.z / 2 + size * 0.22 + tall * 0.45 + ctr.z) };
}
// Keep only the triangles that are skinned to the arms (and whatever the hands hold). Returns false if there are no arm bones.
export function vmArmsOnly(on) {
  const arms = new Set();
  if (on) S.model.traverse(o => { if (o.isBone && /(^|[^a-z]|left|right|upper)[lr]?_?(upper_?)?arm([^a-z]|$)/i.test(o.name) && !/fore|lower|twist/i.test(o.name)) o.traverse(b => arms.add(b)); });
  if (on && !arms.size) return false;
  for (const s of S.skin) {
    if (!s.sw) continue;
    const g = s.mesh.geometry, u = g.userData;
    if (!u.full) u.full = { index: g.index, groups: g.groups.map(x => ({ ...x })) };
    g.clearGroups();
    if (!on) { g.setIndex(u.full.index); for (const x of u.full.groups) g.addGroup(x.start, x.count, x.materialIndex); continue; }
    const isArm = s.mesh.skeleton.bones.map(b => arms.has(b)), keep = new Uint8Array(s.n), out = [];
    for (let i = 0; i < s.n; i++) { let w = 0; for (let j = 0; j < 4; j++) if (isArm[s.si[i * 4 + j]]) w += s.sw[i * 4 + j]; keep[i] = w > 0.5 ? 1 : 0; }
    const src = u.full.index, total = src ? src.count : s.n, at = src ? i => src.getX(i) : i => i;
    for (const x of u.full.groups.length ? u.full.groups : [{ start: 0, count: total, materialIndex: 0 }]) {
      const from = out.length, end = Math.min(total, x.start + x.count);
      for (let i = x.start; i + 2 < end; i += 3) { const a = at(i), b = at(i + 1), c = at(i + 2); if (keep[a] && keep[b] && keep[c]) out.push(a, b, c); }
      if (u.full.groups.length) g.addGroup(from, out.length - from, x.materialIndex);
    }
    g.setIndex(new THREE.BufferAttribute(new Uint32Array(out), 1));
  }
  return true;
}
// Whole characters: bring the right hand into frame instead. Call after posing the rig; c must have no offsets set.
export function vmAutoPlaceHand(c, a, hand) {
  vmPose(c, a, 0);
  const p = S.nodeNames.get(hand).getWorldPosition(new THREE.Vector3()).applyMatrix4(S.vm.V), f = v => +(v / S.vm.charSize * 100).toFixed(1), k = S.vm.charSize / S.vm.size;
  return { x: +(k * f(S.vm.charSize * 0.06 - p.x)).toFixed(1), y: +(k * f(-S.vm.charSize * 0.085 - p.y)).toFixed(1), z: +(k * f(S.vm.charSize * 0.27 + p.z)).toFixed(1) };
}
const depthOf = c => Math.max(S.vm.size * 0.05, -(S.vm.ctr.z - c.oz * S.vm.size / 100));
// how many % of model size one full screen height covers at the gun's distance (used for mouse dragging)
export const vmScreenSpan = c => 2 * depthOf(c) * Math.tan(vfov(c) / 2) / S.vm.size * 100;

// ---------------------------------------------------------------- procedural moves, for guns that come without animations
export const PROC = {
  still: { label: 'Still', T: 1, loop: true, frames: 1 }, sway: { label: 'Idle sway', T: 2.4, loop: true }, bob: { label: 'Walk bob', T: 0.8, loop: true },
  fire: { label: 'Fire kick', T: 0.3, loop: false, flash: 1 }, draw: { label: 'Draw', T: 0.4, loop: false }, holster: { label: 'Holster', T: 0.4, loop: false },
};
export const PROC_NAME = { still: 'still', sway: 'idle', bob: 'walk', fire: 'fire', draw: 'draw', holster: 'holster' };
function procPose(kind, k, span) { // span: visible height at the gun, in model sizes
  const s = Math.sin, W = 2 * Math.PI, o = { x: 0, y: 0, z: 0, rx: 0, rz: 0 };
  if (kind === 'sway') { o.x = 0.006 * s(W * k); o.y = 0.008 * s(W * k + 1); o.rx = 0.4 * s(W * k + 0.5); }
  else if (kind === 'bob') { o.x = 0.03 * s(W * k); o.y = -0.018 * (1 - Math.cos(2 * W * k)) / 2; o.rz = -1.2 * s(W * k); }
  else if (kind === 'fire') { const e = Math.pow(1 - k, 2.2) * Math.min(1, 0.55 + k * 5); o.z = 0.09 * e; o.y = 0.012 * e; o.rx = 5 * e; }
  else if (kind === 'draw' || kind === 'holster') { const e = kind === 'draw' ? (1 - k) * (1 - k) : k * k; o.y = -span * 0.95 * e; o.rx = -28 * e; }
  return o;
}

// ---------------------------------------------------------------- muzzle flash
const flashCv = document.createElement('canvas'); flashCv.width = flashCv.height = 256;
const flashTex = new THREE.CanvasTexture(flashCv); flashTex.colorSpace = THREE.SRGBColorSpace;
const flash = new THREE.Sprite(new THREE.SpriteMaterial({ map: flashTex, transparent: true, depthWrite: false }));
const flashL = new THREE.PointLight(0xffffff, 0, 0, 0);
flash.visible = flashL.visible = false; scene.add(flash, flashL);
let flashCol = '';
function paintFlash(hex) {
  if (flashCol === hex) return; flashCol = hex;
  const x = flashCv.getContext('2d'); x.clearRect(0, 0, 256, 256); x.save(); x.translate(128, 128);
  const star = (n, r0, r1, col) => { // uneven spikes read as a flash, even ones read as a gear
    x.fillStyle = col; x.beginPath();
    for (let i = 0; i < n * 2; i++) { const a = i * Math.PI / n, r = i & 1 ? r0 : r1 * (0.62 + 0.38 * Math.abs(Math.sin(i * 2.7 + 1))); x.lineTo(Math.cos(a) * r, Math.sin(a) * r); }
    x.closePath(); x.fill();
  };
  const g = x.createRadialGradient(0, 0, 10, 0, 0, 110); g.addColorStop(0, hex); g.addColorStop(1, hex + '00');
  x.globalAlpha = 0.55; x.fillStyle = g; x.fillRect(-128, -128, 256, 256); x.globalAlpha = 1;
  star(7, 34, 124, hex); star(7, 24, 84, '#ffe9a8'); star(6, 16, 48, '#ffffff');
  x.restore(); flashTex.needsUpdate = true;
}
export function vmHideFlash() { flash.visible = flashL.visible = false; }
export function vmFlashOff() { const on = flash.visible; flash.visible = false; return () => { flash.visible = on; }; } // for map and layer passes

// ---------------------------------------------------------------- per-frame view matrix and tracked points
const _p = new THREE.Vector3(), _q = new THREE.Quaternion(), _m = new THREE.Matrix4(), _t = new THREE.Matrix4();
function project(v, c) { // view space -> pixels on the final frame
  if (!(v.z < 0)) return null;
  _p.copy(v).applyMatrix4(vmCamera.projectionMatrix);
  return { x: +((_p.x + 1) / 2 * c.w).toFixed(2), y: +((1 - _p.y) / 2 * c.h).toFixed(2) };
}
// Call after poseAt(). Returns where the muzzle and ejection port are on screen this frame.
export function vmPose(c, a, f) {
  const R = S.vm, V = R.V, sz = R.size;
  const node = c.follow !== 'none' && S.nodeNames.get(c.camNode);
  const eye = R.p0.clone(), q = R.basis.clone();
  if (node) { node.getWorldPosition(eye); if (c.follow === 'full') { node.getWorldQuaternion(_q); q.premultiply(_q.multiply(R.q0inv)); } }
  const o = a && a.proc ? procPose(a.proc, S.poseTime / Math.max(1e-6, a.raw.duration), vmScreenSpan(c) / 100) : { x: 0, y: 0, z: 0, rx: 0, rz: 0 };
  V.makeScale(c.mirror ? -1 : 1, 1, 1);
  V.multiply(_t.makeTranslation(R.ctr.x + (c.ox / 100 + o.x) * sz, R.ctr.y + (c.oy / 100 + o.y) * sz, R.ctr.z - (c.oz / 100 - o.z) * sz));
  V.multiply(_t.makeRotationFromEuler(new THREE.Euler((c.rx + o.rx) * D2R, c.ry * D2R, (c.rz + o.rz) * D2R, 'YXZ')));
  V.multiply(_t.makeScale(c.scale, c.scale, c.scale));
  V.multiply(_t.makeTranslation(-R.ctr.x, -R.ctr.y, -R.ctr.z));
  V.multiply(_m.compose(eye, q, ONE).invert());

  let mz = null; const out = { muzzle: null, eject: null, flash: false };
  if (c.muzzle !== 'none') {
    const mn = S.nodeNames.get(c.muzzle);
    if (mn) mz = mn.getWorldPosition(new THREE.Vector3());
    else if (R.muzzle.length) { gatherPoints(); const P = S.pts; mz = new THREE.Vector3(); for (const i of R.muzzle) { mz.x += P[i * 3]; mz.y += P[i * 3 + 1]; mz.z += P[i * 3 + 2]; } mz.multiplyScalar(1 / R.muzzle.length); }
    if (mz) {
      mz.applyMatrix4(V);
      const px = 2 * -mz.z * Math.tan(vfov(c) / 2) / c.h; // nudge is given in output pixels
      mz.x += c.mx * px * c.aspect * c.h / c.w; mz.y -= c.my * px;
      out.muzzle = project(mz, c);
    }
  }
  const en = c.eject !== 'none' && S.nodeNames.get(c.eject);
  if (en) out.eject = project(en.getWorldPosition(new THREE.Vector3()).applyMatrix4(V), c);

  out.flash = !!(c.flash !== 'off' && a && f < (a.flash | 0) && out.muzzle);
  flashL.visible = c.flash !== 'off'; flashL.intensity = 0; flash.visible = false;
  if (out.flash) {
    const fade = 1 - 0.3 * f / Math.max(1, a.flash);
    flashL.color.set(c.flashColor); flashL.intensity = c.flashLight * fade;
    flashL.position.set(mz.x * 0.7, mz.y * 0.7 + sz * 0.16, mz.z * 0.55);
    if (c.flash === 'full') {
      paintFlash(c.flashColor);
      const w = 2 * -mz.z * Math.tan(vfov(c) / 2) * clamp(c.flashSize, 1, 200) / 100 * fade;
      flash.visible = true; flash.position.copy(mz); flash.scale.set(w, w, 1); flash.material.rotation = 0.4 + f * 2.4;
    }
  }
  return out;
}
export function vmPlace() { WS.vm.pivot.matrix.copy(S.vm.V); }

// ---------------------------------------------------------------- guessing sensible nodes when a model loads
export function vmGuess() {
  const names = [...S.nodeNames.keys()], find = re => names.find(n => re.test(n));
  let cam = null; S.model.traverse(o => { if (!cam && o.isCamera && o.name) cam = o.name; });
  cam = cam || find(/camera|viewpoint|(^|[^a-z])(cam|eye|eyes|view)([^a-z]|$)/i);
  const head = !cam && names.find(n => S.nodeNames.get(n).isBone && /head$/i.test(n));
  return { cam: cam || head || '', isHead: !!head,
    muzzle: find(/muzzle|flash|barrel_?(end|tip)/i) || '', eject: find(/eject|shell|casing/i) || 'none',
    hand: names.find(n => S.nodeNames.get(n).isBone && /right_?hand$|hand[_.]?r$|r[_.]?hand$/i.test(n)) || '' };
}
