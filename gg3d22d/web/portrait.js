// The "Portraits" tab: a close-up of the head with a set of expressions.
// Smile, brows, mouth and eyes use the model's own blend shapes or jaw bone when it has them. Otherwise the face mesh itself is
// pushed around a few face points, which the Face points sliders put in place.
import * as THREE from 'three';
import { $, S, D2R, clamp, yieldUI, scene } from './state.js';
import { useAnim, poseAt } from './rig.js';
import { setupScene, renderBase } from './render.js';
import { vmHideFlash } from './viewmodel.js';

// [id, label, min, max, tooltip]
export const FACE = [['smile', 'Smile', -100, 100, 'Negative = frown'], ['brow', 'Brows', -100, 100, 'Negative = angry'], ['open', 'Mouth open', 0, 100, ''], ['blink', 'Eyes closed', 0, 100, ''], ['yaw', 'Turn head', -60, 60, ''], ['pitch', 'Nod', -40, 40, 'Positive = down'], ['roll', 'Tilt', -40, 40, '']];
export const EXPRESSIONS = { neutral: {}, happy: { smile: 85, brow: 25, open: 12 }, sad: { smile: -75, brow: 45, pitch: 10, blink: 15 }, angry: { smile: -45, brow: -100, pitch: 5 }, surprised: { brow: 100, open: 75, pitch: -5 }, hurt: { smile: -60, brow: -65, blink: 75, open: 30, yaw: 12, roll: 9 }, smug: { smile: 55, brow: -30, blink: 35, yaw: -10, roll: -6 }, asleep: { blink: 100, pitch: 16, roll: 8 } };
export const VARIANTS = [['', {}], ['talk1', { open: 40 }], ['talk2', { open: 85 }], ['blink', { blink: 100 }]];
export function newExpr(kind) { const used = new Set(S.exprs.map(e => e.name)), b = EXPRESSIONS[kind] ? kind : 'expression'; let n = b, i = 2; while (used.has(n)) n = b + '_' + i++; return { name: n, include: true, ...Object.fromEntries(FACE.map(([id]) => [id, 0])), ...EXPRESSIONS[kind] }; }
export function cleanExprs(l) { return (Array.isArray(l) ? l : []).filter(e => e && typeof e.name === 'string' && e.name).slice(0, 64).map(e => ({ name: e.name.slice(0, 60), include: e.include !== false, ...Object.fromEntries(FACE.map(([id, , a, b]) => [id, isFinite(e[id]) ? clamp(+e[id], a, b) : 0])) })); }

// ---------------------------------------------------------------- finding the head
export const headGuess = () => { const l = [...S.nodeNames].filter(([, o]) => o.isBone).map(([n]) => n); return l.find(n => /head$/i.test(n)) || l.find(n => /head/i.test(n) && !/end|top|nub/i.test(n)) || ''; };
const MORPH = { smile: [/smile|happy|joy|fun/i, /frown|sad|sorrow/i], brow: [/brow.*(up|raise)|surprise/i, /brow.*(down|lower|frown)|angry/i], open: [/jaw_?open|mouth_?open|viseme_aa|^(fcl_mth_)?a{1,2}$|vrc\.v_aa/i], blink: [/blink|eyes?_?closed?|eye.*close/i] };
// Measured in the rest pose: the head's box and every point of the face that may be moved, with the way back into its mesh.
export function facePrepare(c) {
  const key = S.modelVersion + '|' + c.head; if (S.faceKey === key) return; if (S.face) faceRest(); S.faceKey = key; useAnim(null); S.curClip = undefined; S.offset.position.set(0, 0, 0); S.pivot.rotation.set(0, 0, 0); for (const [o, p, q, s] of S.rest) { o.position.copy(p); o.quaternion.copy(q); o.scale.copy(s); } scene.updateMatrixWorld(true);
  const bone = S.nodeNames.get(c.head) || null, mine = new Set(), box = new THREE.Box3(), v = new THREE.Vector3(), M = new THREE.Matrix4(), B = new THREE.Matrix4(), verts = [], morphs = { smile: [[], []], brow: [[], []], open: [[]], blink: [[]] }; if (bone) bone.traverse(o => mine.add(o));
  S.model.traverse(o => {
    if (!o.isMesh || !o.geometry.attributes.position) return;
    if (o.morphTargetDictionary) for (const [n, i] of Object.entries(o.morphTargetDictionary)) for (const k in MORPH) MORPH[k].forEach((r, j) => { if (r.test(n)) morphs[k][j].push([o, i]); });
    const A = o.geometry.attributes, n = A.position.count, skin = o.isSkinnedMesh && A.skinIndex; if (skin) o.skeleton.update(); const isHead = skin && o.skeleton.bones.map(b => mine.has(b)); if (bone && !skin && ![...mine].some(b => b === o)) return;
    for (let i = 0; i < n; i++) {
      if (skin) { let w = 0; for (let j = 0; j < 4; j++) if (isHead[A.skinIndex.getComponent(i, j)]) w += A.skinWeight.getComponent(i, j); if (bone && w < 0.5) continue; }
      v.fromBufferAttribute(A.position, i); let inv = null;
      if (skin) { const e = M.elements; e.fill(0); for (let j = 0; j < 4; j++) { const w = A.skinWeight.getComponent(i, j); if (!w) continue; const b = o.skeleton.boneMatrices, at = A.skinIndex.getComponent(i, j) * 16; for (let k = 0; k < 16; k++) e[k] += b[at + k] * w; } B.multiplyMatrices(o.matrixWorld, o.bindMatrixInverse).multiply(M).multiply(o.bindMatrix); } else B.copy(o.matrixWorld);
      v.applyMatrix4(B); inv = B.clone().invert(); box.expandByPoint(v); verts.push({ o, i, p: v.clone(), l: new THREE.Vector3().fromBufferAttribute(A.position, i), inv });
    }
  });
  if (box.isEmpty()) box.setFromObject(S.model); const ctr = box.getCenter(new THREE.Vector3()), size = box.getSize(new THREE.Vector3()); let jaw = null; if (bone) bone.traverse(o => { if (!jaw && /jaw/i.test(o.name)) jaw = o; });
  // skinned heads only: a loose prop has no face to push around
  S.face = { bone, jaw, box, ctr, size, morphs, verts: bone ? verts.filter(q => q.p.z > ctr.z) : [], local: bone ? bone.worldToLocal(ctr.clone()) : null, moved: new Set(), arms: [] };
  const f = k => morphs[k].some(l => l.length); S.faceInfo = !S.face.verts.length && !f('smile') && !f('open') ? 'No face found: expressions only turn the head.' : ['smile', 'brow', 'open', 'blink'].some(f) ? 'This model has its own face shapes, so expressions use those.' : 'This model has no face shapes, so expressions push the face mesh. Use the marks to line them up.';
}
const setPos = (o, i, v) => { const a = o.geometry.attributes.position; a.setXYZ(i, v.x, v.y, v.z); if (a.isInterleavedBufferAttribute) a.data.needsUpdate = true; else a.needsUpdate = true; };
function faceRest() { const F = S.face; for (const q of F.moved) setPos(q.o, q.i, q.l); F.moved.clear(); for (const k in F.morphs) for (const l of F.morphs[k]) for (const [o, i] of l) o.morphTargetInfluences[i] = 0; }
// Face points in world units of the rest pose, relative to the head box.
export function facePoints(c) { const { ctr: C, box: b, size: s } = S.face, y = k => b.min.y + s.y * k / 100, x = k => s.x / 2 * k / 100; return { mouth: [x(c.mouthW), y(c.mouthY)], eye: [x(c.eyeW), y(c.eyeY)], brow: [x(c.eyeW), y(c.browY)], x: C.x, z: b.max.z, r: s.y }; }
function pose(e, c) { // returns the function that takes it all back
  const F = S.face, m = F.morphs, undo = [], has = (k, j = 0) => m[k][j] && m[k][j].length, put = (k, j, v) => { for (const [o, i] of m[k][j]) o.morphTargetInfluences[i] = v; };
  faceRest(); if (has('smile')) put('smile', 0, Math.max(0, e.smile / 100)); if (has('smile', 1)) put('smile', 1, Math.max(0, -e.smile / 100)); if (has('brow')) put('brow', 0, Math.max(0, e.brow / 100)); if (has('brow', 1)) put('brow', 1, Math.max(0, -e.brow / 100)); if (has('open')) put('open', 0, e.open / 100); if (has('blink')) put('blink', 0, e.blink / 100);
  const turn = (b, q) => { const old = b.quaternion.clone(), P = b.parent.getWorldQuaternion(new THREE.Quaternion()); undo.push(() => b.quaternion.copy(old)); b.quaternion.premultiply(P.clone().invert().multiply(q).multiply(P)); };
  const jaw = !has('open') && F.jaw; if (jaw && e.open) turn(jaw, new THREE.Quaternion().setFromAxisAngle(new THREE.Vector3(1, 0, 0), e.open / 100 * 0.38));
  if (F.verts.length) {
    const g = facePoints(c), H = g.r, sm = has('smile') || has('smile', 1) ? 0 : e.smile / 100, br = has('brow') || has('brow', 1) ? 0 : e.brow / 100, op = has('open') || jaw ? 0 : e.open / 100, bl = has('blink') ? 0 : e.blink / 100, bell = (dx, dy, rx, ry) => Math.exp(-(dx * dx / rx / rx + dy * dy / ry / ry));
    if (sm || br || op || bl) for (const q of F.verts) {
      const x = q.p.x - g.x, ax = Math.abs(x), y = q.p.y, s = Math.sign(x) || 1; let dx = 0, dy = 0, dz = 0;
      if (sm) { const k = bell(ax - g.mouth[0], y - g.mouth[1], H * 0.085, H * 0.065) * sm; dy += k * H * 0.045; dx += s * Math.max(0, k) * H * 0.02; }
      if (br) { const k = bell(ax - g.brow[0] * (br < 0 ? 0.7 : 1), y - g.brow[1], H * 0.12, H * 0.05) * br; dy += k * H * 0.04; if (br < 0) dx += s * k * H * 0.015; }
      if (op) { const k = bell(ax, 0, g.mouth[0] * 1.5, 1) * (y < g.mouth[1] ? clamp((g.mouth[1] - y) / (H * 0.03), 0, 1) : 0) * op; dy -= k * H * 0.075; dz -= k * H * 0.015; }
      if (bl) { const k = bell(ax - g.eye[0], y - g.eye[1], H * 0.09, H * 0.045) * bl; dy += (g.eye[1] - y) * k * 0.9; }
      if (Math.abs(dx) + Math.abs(dy) + Math.abs(dz) > H * 1e-4) { setPos(q.o, q.i, new THREE.Vector3(q.p.x + dx, q.p.y + dy, q.p.z + dz).applyMatrix4(q.inv)); F.moved.add(q); }
    }
  }
  const h = new THREE.Quaternion().setFromEuler(new THREE.Euler(e.pitch * D2R, e.yaw * D2R, -e.roll * D2R, 'YXZ')); if (F.bone) turn(F.bone, h); else { S.model.updateWorldMatrix(true, false); turn(S.model, h); }
  return () => undo.forEach(f => f());
}
function armsDown() { // T-pose shoulders make a poor bust
  const undo = []; for (const [n, b] of S.nodeNames) {
    if (!b.isBone || !/(^|[^a-z]|left|right)(upper_?)?arm([^a-z]|$)/i.test(n) || /fore|lower|twist/i.test(n)) continue; const kid = b.children.find(k => k.isBone); if (!kid) continue;
    b.updateWorldMatrix(true, true); const d = kid.getWorldPosition(new THREE.Vector3()).sub(b.getWorldPosition(new THREE.Vector3())).normalize(); if (d.y < -0.8) continue;
    const old = b.quaternion.clone(), P = b.parent.getWorldQuaternion(new THREE.Quaternion()), q = new THREE.Quaternion().setFromUnitVectors(d, new THREE.Vector3(Math.sign(d.x) * 0.28, -1, 0.05).normalize()); undo.push(() => b.quaternion.copy(old)); b.quaternion.premultiply(P.clone().invert().multiply(q).multiply(P)); b.updateWorldMatrix(false, true);
  } return () => undo.forEach(f => f());
}

// ---------------------------------------------------------------- rendering
const cam = new THREE.PerspectiveCamera();
const CROP = { face: [1.45, 0.02], bust: [2.5, -0.42], waist: [4.2, -1.2] }; // picture height and center, in head heights
export function cellsOf(c, list) { return list.flatMap(e => (c.talk ? VARIANTS : VARIANTS.slice(0, 1)).map(([v, add]) => ({ e, name: v ? e.name + '_' + v : e.name, face: { ...e, open: Math.max(e.open, add.open || 0), blink: Math.max(e.blink, add.blink || 0) } }))); }
export async function renderPortraits(c, cells, a, t, step) {
  portraitDone(); vmHideFlash(); setupScene(c); facePrepare(c); const F = S.face, out = [], H = F.bone ? F.size.y : Math.max(F.size.y, F.size.x), [k, up] = F.bone ? CROP[c.crop] : [1.2, 0], tall = c.h <= c.w ? 1 : c.h / c.w * 0.8;
  c.cropH = H * k / c.zoom * Math.max(1, tall); const D = c.cropH / 2 / Math.tan(c.fov * D2R / 2), P = c.elev * D2R, Y = H * up - c.oy / 100 * c.cropH, X = -c.ox / 100 * c.cropH;
  cam.fov = c.fov; cam.aspect = c.w / c.h; cam.near = Math.max(D * 0.05, D - S.height * 1.5); cam.far = D + S.height * 3; cam.updateProjectionMatrix(); cam.position.set(X, Y + Math.sin(P) * D, Math.cos(P) * D); cam.up.set(0, 1, 0); cam.lookAt(X, Y, 0); c.cam = cam; c.depth = [D - H * 0.9, D + H * 1.1];
  useAnim(a); S.offset.position.set(0, 0, 0); poseAt(t); const back = !a && c.arms ? armsDown() : () => {}; scene.updateMatrixWorld(true);
  const at = F.bone ? F.bone.localToWorld(F.local.clone()) : F.ctr; S.offset.position.copy(at).negate(); scene.updateMatrixWorld(true); c.marks = null;
  for (let i = 0; i < cells.length; i++) { const undo = pose(cells[i].face, c); out.push(renderBase(c.facing * D2R, c)); if (i < cells.length - 1) undo(); else S.faceUndo = () => { undo(); back(); }; if (i % 8 === 7) { step && step((i + 1) / cells.length); await yieldUI(); } }
  if (F.bone) { // where the face points are in the first picture
    const g = facePoints(c), v = new THREE.Vector3(); S.pivot.rotation.y = c.facing * D2R; S.pivot.updateMatrixWorld(true); const one = (x, y) => { v.set(g.x + x, y, g.z).sub(F.ctr).applyAxisAngle(new THREE.Vector3(0, 1, 0), c.facing * D2R).project(cam); return [(v.x + 1) / 2 * c.w, (1 - v.y) / 2 * c.h]; };
    c.marks = ['mouth', 'eye', 'brow'].flatMap(n => [-1, 1].map(s => ({ n, p: one(s * g[n][0], g[n][1]) }))); S.pivot.rotation.y = 0;
  }
  return out;
}
export function portraitDone() { if (S.faceUndo) { S.faceUndo(); S.faceUndo = null; } } // before the rig is posed again

// ---------------------------------------------------------------- light setups: [ambient, key, key angle, lights]
const L = (type, x, y, z, color, power) => ({ type, x, y, z, color, power, cone: 60, on: true });
export const SETUPS = { soft: [1.1, 2.2, -35, [L('sun', 70, 30, 60, '#ffe8d0', 0.8)]], dramatic: [0.25, 3.6, -75, [L('sun', 60, 60, -80, '#9fc4ff', 1.6)]], rim: [0.35, 0.8, -20, [L('sun', -80, 40, -60, '#ffb070', 4), L('sun', 80, 40, -60, '#70b0ff', 4)]], under: [0.25, 0.3, 0, [L('point', 0, -75, 60, '#ff9040', 9)]], night: [0.5, 1.1, -60, [L('sun', 60, 60, 30, '#6f8cff', 2.2)]] };

// ---------------------------------------------------------------- a robot to try the tab with
export function sampleRobot() {
  const root = new THREE.Group(), M = (name, color, o) => new THREE.MeshStandardMaterial({ name, color, roughness: 0.5, ...o }), paint = M('paint', 0xc8762e), steel = M('steel', 0x8b929a, { metalness: 0.5, roughness: 0.4 }), dark = M('visor', 0x14181d, { roughness: 0.25 }), led = M('leds', 0x103038, { emissive: 0x5fe8ff, emissiveIntensity: 1 });
  const head = new THREE.Bone(), chest = new THREE.Bone(); chest.name = 'Chest'; head.name = 'Head'; chest.add(head); head.position.y = 0.62; root.add(chest);
  const add = (to, g, m, x = 0, y = 0, z = 0, rx = 0, rz = 0) => { const o = new THREE.Mesh(g, m); o.position.set(x, y, z); o.rotation.set(rx, 0, rz); to.add(o); return o; };
  const slab = (w, h, d, r) => { const s = new THREE.Shape(), x = w / 2 - r, y = h / 2 - r; s.absarc(x, y, r, 0, Math.PI / 2); s.absarc(-x, y, r, Math.PI / 2, Math.PI); s.absarc(-x, -y, r, Math.PI, Math.PI * 1.5); s.absarc(x, -y, r, Math.PI * 1.5, Math.PI * 2); const b = Math.min(0.05, d * 0.2), g = new THREE.ExtrudeGeometry(s, { depth: d - 2 * b, bevelEnabled: true, bevelSize: b * 0.8, bevelThickness: b, bevelSegments: 4, curveSegments: 10 }); g.translate(0, 0, -d / 2 + b); return g; }, tube = (a, b, h, n = 32) => new THREE.CylinderGeometry(a, b, h, n);
  add(chest, slab(1.25, 0.95, 0.62, 0.2), paint, 0, -0.18); add(chest, slab(0.6, 0.34, 0.1, 0.06), dark, 0, -0.1, 0.3); add(chest, tube(0.3, 0.38, 0.12), steel, 0, 0.36); for (const s of [-1, 1]) { add(chest, new THREE.SphereGeometry(0.27, 28, 20), steel, s * 0.78, 0.06); add(chest, tube(0.14, 0.13, 0.62), paint, s * 0.84, -0.36); }
  for (let i = 0; i < 4; i++) add(chest, new THREE.TorusGeometry(0.17, 0.035, 10, 32), dark, 0, 0.44 + i * 0.055, 0, Math.PI / 2);
  add(head, slab(0.98, 0.84, 0.74, 0.2), paint, 0, 0.5); add(head, slab(0.8, 0.6, 0.08, 0.13), dark, 0, 0.5, 0.375); for (const s of [-1, 1]) { add(head, tube(0.15, 0.15, 0.12), steel, s * 0.53, 0.5, 0, 0, Math.PI / 2); add(head, tube(0.08, 0.08, 0.17), dark, s * 0.53, 0.5, 0, 0, Math.PI / 2); } add(head, tube(0.018, 0.026, 0.3), steel, 0.33, 1.05); add(head, new THREE.SphereGeometry(0.05, 20, 14), led, 0.33, 1.22);
  const shape = (geo, shapes, x, y, z) => { const p = geo.attributes.position; geo.morphAttributes.position = Object.entries(shapes).map(([name, f]) => { const a = new Float32Array(p.count * 3); for (let i = 0; i < p.count; i++) { const v = f(p.getX(i), p.getY(i), p.getZ(i)); a.set(v, i * 3); } const b = new THREE.BufferAttribute(a, 3); b.name = name; return b; }); geo.morphTargetsRelative = false; add(head, geo, led, x, y, z); };
  for (const s of [-1, 1]) { shape(new THREE.CapsuleGeometry(0.062, 0.07, 8, 20), { blink: (x, y, z) => [x * 1.35, y * 0.13 - 0.02, z] }, s * 0.2, 0.55, 0.42); shape(new THREE.BoxGeometry(0.2, 0.032, 0.03, 8, 1, 1), { browUp: (x, y, z) => [x, y + 0.045 - x * s * 0.12, z], browDown: (x, y, z) => [x, y - 0.045 + x * s * 0.45, z] }, s * 0.2, 0.71, 0.42); }
  const bend = k => (x, y, z) => [x, y + k * (x * x * 3.4 - 0.05), z]; shape(new THREE.BoxGeometry(0.34, 0.034, 0.03, 20, 2, 1), { smile: bend(1.1), frown: bend(-1.1), mouthOpen: (x, y, z) => [x * 0.72, y * (1 + 5.5 * Math.sqrt(Math.max(0, 1 - (x / 0.172) ** 2))) - 0.015, z] }, 0, 0.32, 0.42);
  return root;
}
