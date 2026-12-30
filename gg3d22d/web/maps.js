// Everything rendered next to the color picture: normal, depth, glow and material ID maps, ground shadows and single layers.
// render.js hangs the results on the color ImageData:  img.maps = { n, d, e, id, shadow }   img.layers = { name: ImageData with its own maps }
import * as THREE from 'three';
import { S, scene, renderer, D2R } from './state.js';
import { gatherPoints } from './rig.js';
import { vmFlashOff } from './viewmodel.js';
import { grade } from './post.js';

export const MAPS = [['n', 'normal'], ['d', 'depth'], ['e', 'glow'], ['id', 'id']];
export const mapFile = Object.fromEntries([...MAPS, ['shadow', 'shadow']]);
const MODE = { n: 1, d: 2, e: 3, id: 4 };
export const U = { uMode: { value: 0 }, uNear: { value: 0 }, uFar: { value: 1 } }; // shared with the particle shader in fx.js

// ---------------------------------------------------------------- material IDs
export const FX_IDS = [['fire and smoke', [230, 90, 40]], ['streaks', [250, 220, 60]], ['ring', [60, 200, 230]], ['glow', [240, 240, 240]], ['stars', [200, 90, 240]], ['drops', [60, 110, 240]], ['bolts', [120, 250, 160]]];
const owners = () => { const l = new Set(); for (const m of S.origMat.values()) for (const x of Array.isArray(m) ? m : [m]) l.add(x); return [...l]; };
function idColor(i) { // well separated, never black
  const h = i * 0.61803 % 1 * 6, v = [1, 0.72, 0.5][i % 3], f = k => { const x = (k + h) % 6; return Math.round(255 * v * (1 - 0.85 * Math.max(0, Math.min(1, x, 4 - x)))); };
  return [f(5), f(3), f(1)];
}
export function idTable() { return S.id === 'fx' ? FX_IDS.map(([name, color]) => ({ name, color })) : owners().map((m, i) => ({ name: m.name || 'material ' + (i + 1), color: idColor(i) })); }

// One material per original that keeps its textures, skinning and morphs but writes data instead of light.
const cache = new WeakMap();
function dataMat(m, c) {
  let v = cache.get(m);
  if (!v) {
    v = new THREE.MeshPhongMaterial({ map: m.map || null, alphaMap: m.alphaMap || null, normalMap: m.normalMap || null, bumpMap: m.bumpMap || null, bumpScale: m.bumpScale || 1, side: m.side, flatShading: !!m.flatShading, emissiveMap: m.emissiveMap || null, emissiveIntensity: m.emissiveIntensity === undefined ? 1 : m.emissiveIntensity });
    if (m.emissive) v.emissive.copy(m.emissive); if (m.normalScale) v.normalScale.copy(m.normalScale);
    const id = v.userData.id = { value: new THREE.Vector3() };
    v.onBeforeCompile = s => {
      Object.assign(s.uniforms, U, { uId: id });
      s.fragmentShader = 'uniform int uMode; uniform float uNear, uFar; uniform vec3 uId;\n' + s.fragmentShader.replace('#include <dithering_fragment>', `
        vec3 dOut = uId;
        if (uMode == 1) dOut = normalize(normal) * 0.5 + 0.5;
        else if (uMode == 2) dOut = vec3(1.0 - clamp((vViewPosition.z - uNear) / (uFar - uNear), 0.0, 1.0));
        else if (uMode == 3) dOut = pow(clamp(totalEmissiveRadiance, 0.0, 1.0), vec3(1.0 / 2.2));
        gl_FragColor = vec4(dOut, 1.0);`);
    };
    cache.set(m, v);
  }
  const test = m.alphaTest || (!c.opaque && m.transparent && (m.map || m.alphaMap) ? 0.5 : 0); if (v.alphaTest !== test) { v.alphaTest = test; v.needsUpdate = true; }
  return v;
}
const HOLD = new THREE.MeshBasicMaterial({ colorWrite: false, side: THREE.DoubleSide }); // blocks what is behind it and draws nothing

// ---------------------------------------------------------------- layers
export const layerOf = m => m.userData.layer || 'body';
export function layerNames() { const l = new Set(['body']); for (const m of S.origMat.keys()) if (!m.userData.partHidden) l.add(layerOf(m)); return [...l]; }
// Hidden parts and gear that is not worn stay out of the combined picture: the cameras only see layer 0.
export const syncMesh = m => m.layers.set(m.userData.partHidden || m.userData.notWorn ? 1 : 0);
// Draw one layer alone. Everything but the body itself is cut out where the body is in front of it.
function onlyLayer(name) {
  const undo = [];
  for (const m of S.origMat.keys()) {
    if (m.userData.partHidden) continue; const l = layerOf(m); if (l === name) { m.layers.set(0); continue; }
    if (l === 'body') { const mat = m.material; undo.push(() => { m.material = mat; m.renderOrder = 0; }); m.material = Array.isArray(mat) ? mat.map(() => HOLD) : HOLD; m.renderOrder = -1; }
    else m.layers.set(1);
  }
  const back = vmFlashOff();
  return () => { undo.forEach(f => f()); back(); for (const m of S.origMat.keys()) syncMesh(m); };
}

// ---------------------------------------------------------------- data passes
export function depthRange(c) { // distance from the camera shown as white and as black
  if (c.depth) return c.depth;
  if (c.vm) { const v = S.vm, d = -(v.ctr.z - c.oz * v.size / 100), k = v.size * c.scale; return S.isChar ? [0, v.charSize * 0.7] : [Math.max(0, d - k * 0.7), d + k * 0.7]; }
  const d = S.radius * 4 - S.height / 2 * Math.sin(c.elev * D2R), half = S.radius * (c.fx || c.dst ? 1 : 0.62); return [d - half, d + half];
}
function dataOn(c, k) {
  const undo = [], ids = owners(); U.uMode.value = MODE[k]; [U.uNear.value, U.uFar.value] = depthRange(c);
  for (const [m, orig] of S.origMat) {
    const now = m.material; if (now === HOLD || Array.isArray(now) && now[0] === HOLD) continue;
    const f = x => { const v = dataMat(x, c), q = idColor(ids.indexOf(x)); v.userData.id.value.set(q[0] / 255, q[1] / 255, q[2] / 255); return v; };
    m.material = Array.isArray(orig) ? orig.map(f) : f(orig); undo.push(() => { m.material = now; });
  }
  const back = k === 'e' ? () => {} : vmFlashOff();
  return () => { undo.forEach(f => f()); back(); U.uMode.value = 0; };
}
function tidy(img, k, table) {
  const d = img.data;
  if (k === 'n') for (let i = 0; i < d.length; i += 4) { if (!d[i + 3]) continue; const x = d[i] / 127.5 - 1, y = d[i + 1] / 127.5 - 1, z = d[i + 2] / 127.5 - 1, l = Math.hypot(x, y, z) || 1; d[i] = (x / l + 1) * 127.5; d[i + 1] = (y / l + 1) * 127.5; d[i + 2] = (z / l + 1) * 127.5; }
  if (k === 'id') for (let i = 0; i < d.length; i += 4) {
    if (!d[i + 3]) continue; let b = table[0], bd = Infinity;
    for (const t of table) { const e = (t.color[0] - d[i]) ** 2 + (t.color[1] - d[i + 1]) ** 2 + (t.color[2] - d[i + 2]) ** 2; if (e < bd) { bd = e; b = t; } }
    if (b) { d[i] = b.color[0]; d[i + 1] = b.color[1]; d[i + 2] = b.color[2]; }
  }
  return img;
}
// pic() renders the scene as it stands and returns its pixels; down(img, kind) brings them to art resolution
export function renderExtras(img, c, pic, down, cam) {
  const need = new Set(c.maps.filter(k => MODE[k])), table = need.has('id') || c.inner ? idTable() : null; if (c.inner) { need.add('d'); need.add('id'); }
  const maps = () => { const o = {}; for (const k of need) { const undo = dataOn(c, k); try { o[k] = tidy(down(pic(), k), k, table); } finally { undo(); } } return o; };
  img.maps = maps();
  if (c.shadow && c.shadow.type !== 'drop') img.maps.shadow = groundShadow(c, pic, down, cam);
  if (c.layers.length) {
    img.layers = {};
    for (const l of c.layers) { const undo = onlyLayer(l); try { const o = grade(down(pic()), c.post, !!c.palette); o.maps = maps(); img.layers[l] = o; } finally { undo(); } }
  }
}

// ---------------------------------------------------------------- ground shadows (the ground is y = 0)
export const keyDir = c => { const a = c.keyAngle * D2R; return [Math.sin(a), 1.4, Math.cos(a)]; };
export function shadowShift(c) { const [x, y, z] = keyDir(c), k = c.shadow.len / 100 / y; return [x * k, z * k]; } // how far one unit of height throws its shadow
const BLACK = new THREE.MeshBasicMaterial({ color: 0, side: THREE.DoubleSide, depthTest: false });
const cv = document.createElement('canvas'), cv2 = document.createElement('canvas');
export function blur(img, px) {
  if (px < 0.3) return img; const w = img.width, h = img.height;
  for (const k of [cv, cv2]) { k.width = w; k.height = h; } cv.getContext('2d').putImageData(img, 0, 0);
  const x = cv2.getContext('2d', { willReadFrequently: true }); x.filter = `blur(${px}px)`; x.drawImage(cv, 0, 0); x.filter = 'none'; return x.getImageData(0, 0, w, h);
}
export const softPx = c => c.shadow.soft / 100 * 0.07 * Math.min(c.aw, c.ah);
// where a soft round shadow goes: center and radii on the ground
export function footprint(P, n) {
  let top = 0; for (let i = 1; i < n; i += 3) top = Math.max(top, P[i]);
  let x0 = Infinity, x1 = -Infinity, z0 = Infinity, z1 = -Infinity; for (let i = 0; i < n; i += 3) if (P[i + 1] <= top * 0.35) { x0 = Math.min(x0, P[i]); x1 = Math.max(x1, P[i]); z0 = Math.min(z0, P[i + 2]); z1 = Math.max(z1, P[i + 2]); }
  return x1 < x0 ? null : { x: (x0 + x1) / 2, z: (z0 + z1) / 2, r: Math.max(x1 - x0, z1 - z0) / 2 * 1.15 };
}
function groundShadow(c, pic, down, cam) {
  if (c.shadow.type === 'blob') {
    const f = footprint(S.pts, gatherPoints()), out = document.createElement('canvas'); out.width = c.aw; out.height = c.ah; const x = out.getContext('2d', { willReadFrequently: true });
    if (f) {
      const s = Math.sin(c.elev * D2R), k = c.aw / (cam.right - cam.left), r = Math.max(1, f.r * k * c.shadow.len / 100);
      x.translate((f.x - cam.left) * k, (cam.top + f.z * s) * k); x.scale(1, Math.max(0.22, s));
      const g = x.createRadialGradient(0, 0, 0, 0, 0, r); g.addColorStop(0, '#000'); g.addColorStop(Math.max(0, 0.95 - c.shadow.soft / 100), '#000'); g.addColorStop(1, '#0000'); x.fillStyle = g; x.beginPath(); x.arc(0, 0, r, 0, 7); x.fill();
    }
    return x.getImageData(0, 0, c.aw, c.ah);
  }
  // Cast: press the whole scene flat along the light by folding that into the projection, then draw it black.
  const [sx, sz] = shadowShift(c), keep = cam.projectionMatrix.clone(), flat = new THREE.Matrix4().set(1, -sx, 0, 0, 0, 0, 0, 0, 0, -sz, 1, 0, 0, 0, 0, 1);
  cam.updateMatrixWorld(true);
  cam.projectionMatrix.multiply(cam.matrixWorldInverse).multiply(flat).multiply(cam.matrixWorld);
  if (c.fx) U.uMode.value = 5; else scene.overrideMaterial = BLACK;
  try { return blur(down(pic()), softPx(c)); } finally { scene.overrideMaterial = null; U.uMode.value = 0; cam.projectionMatrix.copy(keep); }
}
renderer.shadowMap.enabled = true; renderer.shadowMap.type = THREE.PCFSoftShadowMap; // only used while "Self-shadow" is on
