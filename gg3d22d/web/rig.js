// Model loading, clip retargeting, root motion and CPU skinning. Shared by both tabs.
import * as THREE from 'three';
import { FBXLoader } from 'three/addons/loaders/FBXLoader.js';
import { GLTFLoader } from 'three/addons/loaders/GLTFLoader.js';
import { S, scene, log } from './state.js';
export { parseModelFile, normName, autoMode, getClip, restorePose, useAnim, poseAt, frameTimes, frameMs, buildSkinCache, gatherPoints, indexNodes };

const normName = n => n.toLowerCase().replace(/^.*[:|]/, '').replace(/^mixamorig\d*_?/, '').replace(/[^a-z0-9]/g, '');
function indexNodes() {
  S.nodeNames.clear(); S.nodeNorm.clear();
  S.model.traverse(o => { if (!o.name) return; if (!S.nodeNames.has(o.name)) S.nodeNames.set(o.name, o); const k = normName(o.name); if (!S.nodeNorm.has(k)) S.nodeNorm.set(k, o.name); });
}

// ---------------------------------------------------------------- loading
function makeManager() {
  const m = new THREE.LoadingManager();
  let started = false, resolve; const done = new Promise(r => resolve = r);
  m.onStart = () => { started = true; };
  m.onLoad = () => resolve();
  m.onError = url => log('Could not load resource: ' + url.slice(0, 120), 'warn');
  m.setURLModifier(url => {
    if (url.startsWith('blob:') || url.startsWith('data:')) return url;
    const base = decodeURIComponent(url.split(/[\\/]/).pop().split('?')[0]).toLowerCase();
    return S.extra.get(base) || url;
  });
  m.waitIdle = () => started ? Promise.race([done, new Promise(r => setTimeout(r, 20000))]) : Promise.resolve();
  return m;
}

async function parseModelFile(file) {
  const ext = file.name.split('.').pop().toLowerCase();
  const buf = await file.arrayBuffer();
  const man = makeManager();
  let res;
  if (ext === 'fbx') {
    const obj = new FBXLoader(man).parse(buf, '');
    res = { scene: obj, clips: obj.animations || [] };
  } else if (ext === 'glb' || ext === 'gltf') {
    res = await new Promise((ok, bad) => new GLTFLoader(man).parse(buf, '', g => ok({ scene: g.scene, clips: g.animations || [] }), bad));
  } else throw new Error('Unsupported file type: ' + file.name);
  await man.waitIdle();
  return res;
}
// ---------------------------------------------------------------- clips, retarget, root motion
function rootTrack(tracks) {
  if (!S.rootBone) return null;
  return tracks.find(t => t.name === S.rootBone.name + '.position') || null;
}
function remapTracks(raw) {
  const tracks = []; let bound = 0;
  for (const t of raw.tracks) {
    const p = THREE.PropertyBinding.parseTrackName(t.name);
    let node = p.nodeName;
    if (node && !S.nodeNames.has(node)) { const m = S.nodeNorm.get(normName(node)); if (!m) continue; node = m; }
    const nt = t.clone();
    nt.times = nt.times.slice(); nt.values = nt.values.slice();
    nt.name = (node ? node : '') + (p.objectName ? '.' + p.objectName + (p.objectIndex !== undefined ? '[' + p.objectIndex + ']' : '') : '') + '.' + p.propertyName + (p.propertyIndex !== undefined ? '[' + p.propertyIndex + ']' : '');
    tracks.push(nt); bound++;
  }
  return { tracks, bound };
}
function horizDispWorld(tr) {
  const v = tr.values, n = v.length / 3; if (n < 2 || !S.rootParentMat) return 0;
  const a = new THREE.Vector3(v[0], v[1], v[2]).applyMatrix4(S.rootParentMat);
  const b = new THREE.Vector3(v[(n - 1) * 3], v[(n - 1) * 3 + 1], v[(n - 1) * 3 + 2]).applyMatrix4(S.rootParentMat);
  return Math.hypot(b.x - a.x, b.z - a.z);
}
function autoMode(a) {
  const tr = rootTrack(remapTracks(a.raw).tracks);
  if (!tr) return 'off';
  return horizDispWorld(tr) > 0.08 * S.height ? 'drift' : 'off';
}
function removeRootMotion(tr, mode) {
  const v = tr.values, times = tr.times, n = times.length; if (n < 1) return;
  const up = S.rootUp, rest = S.rootRest, d = new THREE.Vector3(), net = new THREE.Vector3();
  const horiz = vec => vec.sub(up.clone().multiplyScalar(vec.dot(up)));
  if (mode === 'lock') {
    for (let i = 0; i < n; i++) { d.set(v[i * 3] - rest.x, v[i * 3 + 1] - rest.y, v[i * 3 + 2] - rest.z); horiz(d); v[i * 3] -= d.x; v[i * 3 + 1] -= d.y; v[i * 3 + 2] -= d.z; }
  } else { // drift: remove the net travel (linear trend), keep sway and bob
    net.set(v[(n - 1) * 3] - v[0], v[(n - 1) * 3 + 1] - v[1], v[(n - 1) * 3 + 2] - v[2]); horiz(net);
    const t0 = times[0], span = Math.max(1e-6, times[n - 1] - t0);
    const start = new THREE.Vector3(v[0] - rest.x, v[1] - rest.y, v[2] - rest.z); horiz(start);
    for (let i = 0; i < n; i++) { const k = (times[i] - t0) / span; v[i * 3] -= net.x * k + start.x; v[i * 3 + 1] -= net.y * k + start.y; v[i * 3 + 2] -= net.z * k + start.z; }
  }
}
function getClip(a) {
  const mode = a.mode === 'auto' ? autoMode(a) : a.mode;
  const key = mode + '|' + S.modelVersion;
  if (a.clip && a.clipKey === key) return a.clip;
  if (a.clip && S.mixer) S.mixer.uncacheClip(a.clip);
  const { tracks, bound } = remapTracks(a.raw);
  if (mode !== 'off') { const tr = rootTrack(tracks); if (tr) removeRootMotion(tr, mode); }
  a.clip = new THREE.AnimationClip(a.name, a.raw.duration, tracks);
  a.clipKey = key; a.bound = bound; a.total = a.raw.tracks.length;
  return a.clip;
}
function restorePose() { for (const [o, p, q, s] of S.rest) { o.position.copy(p); o.quaternion.copy(q); o.scale.copy(s); } }
function useAnim(a) {
  S.animNow = a || null;
  const clip = a ? getClip(a) : null;
  if (clip === S.curClip && (clip || !S.curAction)) return;
  S.mixer.stopAllAction(); restorePose();
  S.curClip = clip; S.curAction = null;
  if (clip && !clip.tracks.length) return; // procedural clips move the view, not the rig
  if (clip) { S.curAction = S.mixer.clipAction(clip); S.curAction.setLoop(THREE.LoopRepeat, Infinity); S.curAction.play(); }
}
function poseAt(t) {
  S.poseTime = t;
  if (S.pivot.matrixAutoUpdate) S.pivot.rotation.y = 0; else S.pivot.matrix.identity();
  if (S.curAction) { S.curAction.time = t; S.mixer.update(0); }
  for (const n of S.collapse) { const b = S.nodeNames.get(n); if (b) b.scale.setScalar(1e-4); } // hidden bones shrink their skin to a point
  if (S.onPose) S.onPose(t);
  scene.updateMatrixWorld(true);
}
function frameTimes(a) {
  if (!a) return [0];
  const T = a.raw.duration, N = Math.max(1, a.frames | 0), ts = [];
  for (let i = 0; i < N; i++) ts.push(a.loop ? T * i / N : (N === 1 ? 0 : Math.min(T * i / (N - 1), Math.max(0, T - 1e-4))));
  return ts;
}
function frameMs(a) {
  if (!a) return 100;
  const T = a.raw.duration * 1000, N = Math.max(1, a.frames | 0);
  return a.loop ? T / N : (N > 1 ? T / (N - 1) : Math.max(T, 100));
}

// ---------------------------------------------------------------- CPU skinning for exact bounds
function buildSkinCache() {
  S.skin = []; let total = 0; const v = new THREE.Vector3();
  S.model.updateMatrixWorld(true);
  S.model.traverse(o => {
    if (!o.isMesh || !o.geometry.attributes.position) return;
    const g = o.geometry, pos = g.attributes.position;
    if (o.isSkinnedMesh && g.attributes.skinIndex && g.attributes.skinWeight) {
      const n = pos.count, bp = new Float32Array(n * 3), si = new Uint16Array(n * 4), sw = new Float32Array(n * 4);
      const SI = g.attributes.skinIndex, SW = g.attributes.skinWeight;
      for (let i = 0; i < n; i++) {
        v.fromBufferAttribute(pos, i).applyMatrix4(o.bindMatrix); bp[i * 3] = v.x; bp[i * 3 + 1] = v.y; bp[i * 3 + 2] = v.z;
        si[i * 4] = SI.getX(i); si[i * 4 + 1] = SI.getY(i); si[i * 4 + 2] = SI.getZ(i); si[i * 4 + 3] = SI.getW(i);
        sw[i * 4] = SW.getX(i); sw[i * 4 + 1] = SW.getY(i); sw[i * 4 + 2] = SW.getZ(i); sw[i * 4 + 3] = SW.getW(i);
      }
      S.skin.push({ mesh: o, n, bp, si, sw }); total += n;
    } else {
      if (!g.boundingBox) g.computeBoundingBox();
      const b = g.boundingBox, corners = [];
      if (S.id !== 'main') for (let i = 0; i < pos.count; i++) corners.push([pos.getX(i), pos.getY(i), pos.getZ(i)]); // exact, so the muzzle tip can be found
      else for (let k = 0; k < 8; k++) corners.push([k & 1 ? b.max.x : b.min.x, k & 2 ? b.max.y : b.min.y, k & 4 ? b.max.z : b.min.z]);
      S.skin.push({ mesh: o, rigid: true, corners, n: corners.length }); total += corners.length;
    }
  });
  S.pts = new Float32Array(Math.max(3, total * 3));
}
const _M = new THREE.Matrix4();
function gatherPoints() {
  if (S.gather) return S.gather();
  const P = S.pts; let k = 0;
  for (const c of S.skin) {
    const m = c.mesh;
    if (!m.visible || m.userData.partHidden) continue;
    if (c.rigid) {
      const e = m.matrixWorld.elements;
      for (const [x, y, z] of c.corners) { P[k++] = e[0] * x + e[4] * y + e[8] * z + e[12]; P[k++] = e[1] * x + e[5] * y + e[9] * z + e[13]; P[k++] = e[2] * x + e[6] * y + e[10] * z + e[14]; }
      continue;
    }
    m.skeleton.update();
    const bm = m.skeleton.boneMatrices;
    _M.multiplyMatrices(m.matrixWorld, m.bindMatrixInverse); const e = _M.elements;
    const bp = c.bp, si = c.si, sw = c.sw, n = c.n;
    for (let i = 0; i < n; i++) {
      const x = bp[i * 3], y = bp[i * 3 + 1], z = bp[i * 3 + 2];
      let rx = 0, ry = 0, rz = 0;
      for (let j = 0; j < 4; j++) {
        const w = sw[i * 4 + j]; if (w === 0) continue; const o = si[i * 4 + j] * 16;
        rx += w * (bm[o] * x + bm[o + 4] * y + bm[o + 8] * z + bm[o + 12]);
        ry += w * (bm[o + 1] * x + bm[o + 5] * y + bm[o + 9] * z + bm[o + 13]);
        rz += w * (bm[o + 2] * x + bm[o + 6] * y + bm[o + 10] * z + bm[o + 14]);
      }
      P[k++] = e[0] * rx + e[4] * ry + e[8] * rz + e[12];
      P[k++] = e[1] * rx + e[5] * ry + e[9] * rz + e[13];
      P[k++] = e[2] * rx + e[6] * ry + e[10] * rz + e[14];
    }
  }
  return k;
}
