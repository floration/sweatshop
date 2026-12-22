// Framing, materials, lights and rendering of one sprite.
import * as THREE from 'three';
import { S, scene, renderer, D2R, yieldUI } from './state.js';
import { useAnim, poseAt, frameTimes, gatherPoints } from './rig.js';
import { applyPalette, applyOutline, snapColor } from './encode.js';
import { vmCamera, vmApplyCamera, vmPlace, updateWeapon } from './viewmodel.js';
import { placeLights } from './lights.js';
import { grade } from './post.js';

const camera = new THREE.OrthographicCamera(-1, 1, 1, -1, 0.01, 100);
const hemi = new THREE.HemisphereLight(0xffffff, 0x4a4a55, 1);
const keyL = new THREE.DirectionalLight(0xffffff, 2.5);
const rimL = new THREE.DirectionalLight(0xffffff, 0.6);
scene.add(hemi, keyL, rimL, keyL.target, rimL.target);
const grab = document.createElement('canvas');
const grabCtx = grab.getContext('2d', { willReadFrequently: true });
const toonGrad = new THREE.DataTexture(new Uint8Array([90, 170, 255]), 3, 1, THREE.RedFormat);
toonGrad.minFilter = toonGrad.magFilter = THREE.NearestFilter; toonGrad.needsUpdate = true;

// ---------------------------------------------------------------- framing (same scale + pivot for every frame/direction)
export const dirAngle = (i, c) => i * 2 * Math.PI / c.dirs + c.facing * D2R;
const newExt = () => ({ maxAbsSx: 0, maxSy: -Infinity, minSy: Infinity });
function mergeExt(a, b) { a.maxAbsSx = Math.max(a.maxAbsSx, b.maxAbsSx); a.maxSy = Math.max(a.maxSy, b.maxSy); a.minSy = Math.min(a.minSy, b.minSy); }
function extendExt(e, P, n, c) {
  const cp = Math.cos(c.elev * D2R), sp = Math.sin(c.elev * D2R);
  let mx = e.maxAbsSx, hy = e.maxSy, ly = e.minSy;
  for (let d = 0; d < c.dirs; d++) {
    const th = dirAngle(d, c), ct = Math.cos(th), st = Math.sin(th);
    for (let i = 0; i < n; i += 3) {
      const x = P[i], y = P[i + 1], z = P[i + 2];
      const sx = x * ct + z * st, zr = -x * st + z * ct, sy = y * cp - zr * sp;
      const ax = sx < 0 ? -sx : sx;
      if (ax > mx) mx = ax; if (sy > hy) hy = sy; if (sy < ly) ly = sy;
    }
  }
  e.maxAbsSx = mx; e.maxSy = hy; e.minSy = ly;
}
export async function computeFraming(c, anims, onProgress) {
  const per = new Map(), glob = newExt();
  if (c.vm) return { per, glob }; // a viewmodel is framed by its first-person camera
  const list = anims.length ? anims : [null];
  let total = list.reduce((s, a) => s + frameTimes(a).length, 0), k = 0;
  for (const a of list) {
    useAnim(a); const ext = newExt();
    for (const t of frameTimes(a)) {
      poseAt(t); extendExt(ext, S.pts, gatherPoints(), c);
      if (++k % 3 === 0) { onProgress && onProgress(k / total); await yieldUI(); useAnim(a); }
    }
    per.set(a ? a.id : 0, ext); mergeExt(glob, ext);
  }
  return { per, glob };
}
export async function getFraming(c, anims, onProgress) {
  const key = JSON.stringify([S.modelVersion, c.vm, c.dirs, c.elev, c.facing, anims.map(a => [a.id, a.frames, a.loop, a.mode])]);
  if (S.framingKey === key && S.framing) return S.framing;
  const f = await computeFraming(c, anims, onProgress);
  S.framing = f; S.framingKey = key; return f;
}
export function layoutFor(c, ext) {
  if (c.vm) return { pivotX: c.w / 2, pivotY: c.h, px: c.aw / 2, py: c.ah, wpp: 0 };
  const artRes = c.aw;
  if (!ext || !isFinite(ext.maxSy)) ext = { maxAbsSx: S.height / 2, maxSy: S.height, minSy: 0 };
  const w = 2 * Math.max(ext.maxAbsSx, 1e-6), h = Math.max(ext.maxSy - ext.minSy, 1e-6);
  let span = Math.max(w, h) * (1 + 2 * c.padding / 100) / c.zoom;
  span *= artRes / Math.max(1, artRes - 2); // keep at least one free pixel on every edge
  const wpp = span / artRes;
  const px = Math.floor(artRes / 2);
  const py = Math.round(((ext.maxSy + ext.minSy) / 2 + span / 2) / wpp);
  return { artRes, wpp, px, py, pivotX: px * c.ps, pivotY: py * c.ps, ext };
}
export function applyCamera(L, c) {
  if (c.vm) { vmApplyCamera(c); return; }
  camera.left = -L.px * L.wpp; camera.right = (L.artRes - L.px) * L.wpp;
  camera.top = L.py * L.wpp; camera.bottom = (L.py - L.artRes) * L.wpp;
  camera.updateProjectionMatrix();
}

// ---------------------------------------------------------------- materials / lights / camera placement
function variantOf(m, kind) {
  let v = S.matCache.get(m);
  if (!v) { v = { t: m.transparent, o: m.opacity, dw: m.depthWrite }; S.matCache.set(m, v); }
  if (kind === 'lit') return m;
  if (!v[kind]) {
    const o = { map: m.map || null, color: (m.color || new THREE.Color(1, 1, 1)).clone(), side: m.side, alphaTest: m.alphaTest, transparent: m.transparent, opacity: m.opacity };
    v[kind] = kind === 'toon' ? new THREE.MeshToonMaterial({ ...o, gradientMap: toonGrad }) : new THREE.MeshBasicMaterial(o);
    S.matCache.set(v[kind], { t: m.transparent, o: m.opacity, dw: m.depthWrite });
  }
  return v[kind];
}
// a small studio (soft sky, dark floor, two light strips) so bare metal has something to reflect
let envTex = null;
function studioEnv() {
  if (envTex) return envTex;
  const sc = new THREE.Scene(), box = (w, h, d, x, y, z, col, side = THREE.FrontSide) => {
    const m = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), new THREE.MeshBasicMaterial({ color: col, side })); m.position.set(x, y, z); sc.add(m);
  };
  box(20, 20, 20, 0, 0, 0, new THREE.Color(0.35, 0.37, 0.42), THREE.BackSide);
  box(18, 0.2, 18, 0, -8, 0, new THREE.Color(0.08, 0.075, 0.07));
  box(12, 0.2, 5, 0, 9, 0, new THREE.Color(5, 4.8, 4.4));
  box(0.2, 7, 4, -9, 3, 2, new THREE.Color(2.4, 2.6, 3));
  const g = new THREE.PMREMGenerator(renderer); envTex = g.fromScene(sc, 0.03).texture; g.dispose();
  return envTex;
}
export function setupScene(c) {
  if (!S.model) return;
  if (c.vm) updateWeapon(c);
  const key = c.shading + '|' + c.opaque;
  if (S.shadeKey !== key) {
    S.shadeKey = key;
    for (const [mesh, orig] of S.origMat) {
      const arr = (Array.isArray(orig) ? orig : [orig]).map(m => variantOf(m, c.shading));
      for (const mm of arr) {
        const st = S.matCache.get(mm);
        if (c.opaque) { mm.transparent = false; mm.opacity = 1; mm.depthWrite = true; }
        else if (st) { mm.transparent = st.t; mm.opacity = st.o; mm.depthWrite = st.dw; }
        mm.needsUpdate = true;
      }
      mesh.material = Array.isArray(orig) ? arr : arr[0];
    }
  }
  scene.environment = c.reflect > 0 ? studioEnv() : null;
  for (const m of S.matCache.keys()) if (m.isMeshStandardMaterial) m.envMapIntensity = c.reflect;
  const R = S.radius, phi = c.elev * D2R;
  if (!c.vm) {
    camera.position.set(0, Math.sin(phi), Math.cos(phi)).multiplyScalar(R * 4);
    camera.up.set(0, 1, 0); camera.lookAt(0, 0, 0);
    camera.near = R * 0.01; camera.far = R * 12;
  }
  hemi.intensity = c.ambient; keyL.intensity = c.key; rimL.intensity = c.key * 0.3;
  const ka = c.keyAngle * D2R;
  keyL.position.set(Math.sin(ka), 1.4, Math.cos(ka)).multiplyScalar(R * 3);
  rimL.position.set(-Math.sin(ka) * 0.6, 0.9, -1).multiplyScalar(R * 3);
}

// ---------------------------------------------------------------- rendering one sprite
export function renderBase(theta, c) {
  const maxW = Math.min(4096, renderer.capabilities.maxRenderbufferSize || 4096, renderer.capabilities.maxTextureSize || 4096);
  let ss = c.ss; while (Math.max(c.w, c.h) * ss > maxW && ss > 1) ss /= 2;
  const W = c.w * ss, H = c.h * ss, dom = renderer.domElement;
  if (dom.width !== W || dom.height !== H) renderer.setSize(W, H, false);
  if (grab.width !== W || grab.height !== H) { grab.width = W; grab.height = H; }
  placeLights(c); if (c.vm) vmPlace(); else S.pivot.rotation.y = theta;
  scene.updateMatrixWorld(true);
  renderer.render(scene, c.cam || (c.vm ? vmCamera : camera));
  if (c.vm) S.pivot.matrix.identity(); else S.pivot.rotation.y = 0;
  grabCtx.clearRect(0, 0, W, H); grabCtx.drawImage(dom, 0, 0);
  let img = grabCtx.getImageData(0, 0, W, H);
  const f = Math.round(W / c.aw);
  if (f > 1) img = (c.pixel && c.down === 'nearest') ? nearestDown(img, f) : boxDown(img, f);
  return grade(img, c.post, !!c.palette);
}
function boxDown(img, f) {
  const W = img.width, w = Math.floor(W / f), h = Math.floor(img.height / f), s = img.data, out = new ImageData(w, h), d = out.data, nn = f * f;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) {
    let r = 0, g = 0, b = 0, a = 0;
    for (let yy = 0; yy < f; yy++) { let i = ((y * f + yy) * W + x * f) * 4; for (let xx = 0; xx < f; xx++, i += 4) { const A = s[i + 3]; r += s[i] * A; g += s[i + 1] * A; b += s[i + 2] * A; a += A; } }
    const o = (y * w + x) * 4; if (a > 0) { d[o] = r / a; d[o + 1] = g / a; d[o + 2] = b / a; } d[o + 3] = a / nn;
  }
  return out;
}
function nearestDown(img, f) {
  const W = img.width, w = Math.floor(W / f), h = Math.floor(img.height / f), s = img.data, out = new ImageData(w, h), d = out.data, m = f >> 1;
  for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) { const i = ((y * f + m) * W + x * f + m) * 4, o = (y * w + x) * 4; d[o] = s[i]; d[o + 1] = s[i + 1]; d[o + 2] = s[i + 2]; d[o + 3] = s[i + 3]; }
  return out;
}
// base ImageData (art resolution) -> final sprite canvas (sprite resolution)
export function finishFrame(base, pal, c) {
  const w = base.width, h = base.height, img = new ImageData(new Uint8ClampedArray(base.data), w, h), d = img.data;
  if (c.hardAlpha) for (let i = 3; i < d.length; i += 4) d[i] = d[i] >= 128 ? 255 : 0;
  if (pal) applyPalette(img, pal, c.post);
  if (c.outline) applyOutline(img, snapColor(pal, c.outlineColor));
  const small = document.createElement('canvas'); small.width = w; small.height = h; small.getContext('2d').putImageData(img, 0, 0);
  if (c.ps === 1) return { canvas: small, img };
  const big = document.createElement('canvas'); big.width = c.w; big.height = c.h;
  const bx = big.getContext('2d'); bx.imageSmoothingEnabled = false; bx.drawImage(small, 0, 0, c.w, c.h);
  return { canvas: big, img };
}
