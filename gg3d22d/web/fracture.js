// The "Destruction" tab: cuts a model into closed pieces and lets them fly, bounce and come to rest.
// The loaded model stays untouched in S.src; S.model holds the pieces built from it.
import * as THREE from 'three';
import { S, D2R, clamp, log } from './state.js';
import { useAnim, poseAt, restorePose, normName } from './rig.js';

const N = 11; // numbers per corner: position 3, normal 3, uv 2, color 3
const rng = s => () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const INNER = new THREE.MeshStandardMaterial({ name: 'inside', roughness: 0.95, side: THREE.DoubleSide });

// ---------------------------------------------------------------- the posed model as loose triangles { v: 33 numbers, m: material index, g: mesh number, b: bone }
function soupOf(root, mats) {
  const out = [], p = new THREE.Vector3(), q = new THREE.Vector3(), nm = new THREE.Vector3(); let g = 0;
  root.updateMatrixWorld(true);
  root.traverse(o => {
    if (!o.isMesh || !o.visible || !o.geometry.attributes.position) return;
    const G = o.geometry, A = G.attributes, n = A.position.count, data = new Float64Array(n * N), own = Array.isArray(o.material) ? o.material : [o.material], base = own.map(m => { let i = mats.indexOf(m); if (i < 0) i = mats.push(m) - 1; return i; });
    if (!A.normal) G.computeVertexNormals(); if (o.isSkinnedMesh) o.skeleton.update();
    const flip = o.matrixWorld.determinant() < 0, e = 1e-3 * (G.boundingSphere || (G.computeBoundingSphere(), G.boundingSphere)).radius || 1e-3;
    for (let i = 0; i < n; i++) {
      o.getVertexPosition(i, p); q.fromBufferAttribute(A.position, i); nm.fromBufferAttribute(A.normal, i); q.addScaledVector(nm, e); if (o.isSkinnedMesh) { o.applyBoneTransform(i, q); } else q.copy(p).addScaledVector(nm, e);
      p.applyMatrix4(o.matrixWorld); q.applyMatrix4(o.matrixWorld).sub(p).normalize();
      const k = i * N; data[k] = p.x; data[k + 1] = p.y; data[k + 2] = p.z; data[k + 3] = q.x; data[k + 4] = q.y; data[k + 5] = q.z; if (A.uv) { data[k + 6] = A.uv.getX(i); data[k + 7] = A.uv.getY(i); }
      for (let c = 0; c < 3; c++) data[k + 8 + c] = A.color ? A.color.getComponent(i, c) : 1;
    }
    let bone = null; for (let b = o.parent; b && !bone; b = b.parent) if (b.isBone) bone = b;
    const idx = G.index, total = idx ? idx.count : n, at = i => idx ? idx.getX(i) : i, end = Math.min(total, G.drawRange.count === Infinity ? total : G.drawRange.start + G.drawRange.count);
    for (const gr of G.groups.length && own.length > 1 ? G.groups : [{ start: 0, count: end, materialIndex: 0 }]) for (let i = gr.start; i + 2 < Math.min(end, gr.start + gr.count); i += 3) {
      const c = [at(i), at(i + (flip ? 2 : 1)), at(i + (flip ? 1 : 2))], v = new Float64Array(3 * N); c.forEach((x, j) => v.set(data.subarray(x * N, x * N + N), j * N)); let b = bone;
      if (o.isSkinnedMesh) { const w = new Map(); for (const x of c) for (let j = 0; j < 4; j++) { const s = A.skinIndex.getComponent(x, j); w.set(s, (w.get(s) || 0) + A.skinWeight.getComponent(x, j)); } let m = -1; for (const [s, x] of w) if (x > m) { m = x; b = o.skeleton.bones[s]; } }
      out.push({ v, m: base[gr.materialIndex] ?? base[0], g, b });
    }
    g++;
  });
  return out;
}

// ---------------------------------------------------------------- cutting
const keyAt = (v, k, inv) => Math.round(v[k] * inv) + ',' + Math.round(v[k + 1] * inv) + ',' + Math.round(v[k + 2] * inv);
function loopsOf(segs, inv) { // [[a, b], ...] of points -> closed rings; open chains are dropped
  const pts = new Map(), adj = new Map();
  for (const [a, b] of segs) { const A = keyAt(a, 0, inv), B = keyAt(b, 0, inv); if (A === B) continue; pts.set(A, a); pts.set(B, b); for (const [x, y] of [[A, B], [B, A]]) { if (!adj.has(x)) adj.set(x, []); adj.get(x).push(y); } }
  const out = [], take = (a, b) => { const l = adj.get(a), i = l.indexOf(b); if (i >= 0) l.splice(i, 1); };
  for (const s of adj.keys()) while (adj.get(s).length) { const ring = [s]; let at = s; for (;;) { const l = adj.get(at); if (!l.length) break; const nx = l[0]; take(at, nx); take(nx, at); at = nx; if (at === s) break; ring.push(at); } if (at === s && ring.length > 2) out.push(ring.map(k => pts.get(k))); }
  return out;
}
function fill(rings, n, m, tris, s) { // flat rings -> triangles facing along n, holes respected
  const u = new THREE.Vector3(...(Math.abs(n[0]) < 0.8 ? [1, 0, 0] : [0, 1, 0])).cross(new THREE.Vector3(...n)).normalize(), w = new THREE.Vector3(...n).cross(u);
  const R = rings.map(r => { const p = r.map(q => { const v = new THREE.Vector2(q[0] * u.x + q[1] * u.y + q[2] * u.z, q[0] * w.x + q[1] * w.y + q[2] * w.z); v.q = q; return v; }); return { p, a: Math.abs(THREE.ShapeUtils.area(p)), holes: [] }; }).filter(r => r.a > 1e-14).sort((a, b) => b.a - a.a);
  const inside = (t, P) => { let c = false; for (let i = 0, j = P.length - 1; i < P.length; j = i++) if (P[i].y > t.y !== P[j].y > t.y && t.x < (P[j].x - P[i].x) * (t.y - P[i].y) / (P[j].y - P[i].y) + P[i].x) c = !c; return c; };
  R.forEach((r, i) => { let host = null, depth = 0; for (let j = 0; j < i; j++) if (inside(r.p[0], R[j].p)) { depth++; host = R[j]; } r.hole = depth % 2 === 1; if (r.hole) host.holes.push(r.p); });
  for (const r of R) {
    if (r.hole) continue; const all = [r.p, ...r.holes].flat();
    for (const f of THREE.ShapeUtils.triangulateShape(r.p, r.holes)) {
      const P = f.map(i => all[i]), side = (P[1].x - P[0].x) * (P[2].y - P[0].y) - (P[1].y - P[0].y) * (P[2].x - P[0].x); if (!side) continue; if (side < 0) P.reverse();
      const v = new Float64Array(3 * N); P.forEach((q, j) => { v.set(q.q.slice(0, 3), j * N); v.set(n, j * N + 3); v[j * N + 6] = q.x; v[j * N + 7] = q.y; v.fill(1, j * N + 8, j * N + 11); }); tris.push({ v, m, s });
    }
  }
}
// Models are often many closed shells pushed into each other. Each gets its own number (t.s) and its own lids, or their cuts
// would mix. A shell facing inward is the inside wall of a hollow thing and belongs to the shell around it.
function markShells(soup, big) {
  const find = connect(soup, big), S = new Map();
  soup.forEach((t, i) => {
    const s = t.s = find(i), v = t.v; let e = S.get(s); if (!e) S.set(s, e = { s, vol: 0, lo: [Infinity, Infinity, Infinity], hi: [-Infinity, -Infinity, -Infinity], o: v.slice(0, 3) });
    for (let k = 0; k < 3; k++) for (let a = 0; a < 3; a++) { e.lo[a] = Math.min(e.lo[a], v[k * N + a]); e.hi[a] = Math.max(e.hi[a], v[k * N + a]); }
    const [A, B, C] = [0, N, 2 * N].map(k => [v[k] - e.o[0], v[k + 1] - e.o[1], v[k + 2] - e.o[2]]); e.vol += A[0] * (B[1] * C[2] - B[2] * C[1]) + A[1] * (B[2] * C[0] - B[0] * C[2]) + A[2] * (B[0] * C[1] - B[1] * C[0]);
  });
  const to = new Map(), solid = [...S.values()].filter(e => e.vol > 0).sort((a, b) => a.vol - b.vol);
  for (const e of S.values()) if (e.vol < 0) { const h = solid.find(o => o.vol > -e.vol && [0, 1, 2].every(a => o.lo[a] <= e.lo[a] && o.hi[a] >= e.hi[a])); if (h) to.set(e.s, h.s); }
  if (to.size) for (const t of soup) if (to.has(t.s)) t.s = to.get(t.s);
}
function slice(tris, n, d, eps, inv, inner) { // keeps what lies on the side n·p <= d and closes the cut
  const out = [], segs = new Map(), seg = (s, a, b) => { const l = segs.get(s); if (l) l.push([a, b]); else segs.set(s, [[a, b]]); };
  for (const t of tris) {
    const s = [0, N, 2 * N].map(k => n[0] * t.v[k] + n[1] * t.v[k + 1] + n[2] * t.v[k + 2] - d);
    if (s[0] <= eps && s[1] <= eps && s[2] <= eps) { out.push(t); for (let i = 0; i < 3; i++) { const j = (i + 1) % 3; if (Math.abs(s[i]) <= eps && Math.abs(s[j]) <= eps && s[3 - i - j] < -eps) seg(t.s, t.v.slice(i * N, i * N + 3), t.v.slice(j * N, j * N + 3)); } continue; }
    if (s[0] >= -eps && s[1] >= -eps && s[2] >= -eps) continue;
    const poly = [], cut = [];
    for (let i = 0; i < 3; i++) {
      const j = (i + 1) % 3, A = t.v.subarray(i * N, i * N + N), B = t.v.subarray(j * N, j * N + N); if (s[i] <= eps) poly.push(A); if (Math.abs(s[i]) <= eps) cut.push(A);
      if (s[i] < -eps && s[j] > eps || s[i] > eps && s[j] < -eps) { const [I, O, si, so] = s[i] < 0 ? [A, B, s[i], s[j]] : [B, A, s[j], s[i]], k = si / (si - so), v = new Float64Array(N); for (let x = 0; x < N; x++) v[x] = I[x] + (O[x] - I[x]) * k; poly.push(v); cut.push(v); } // always from the inside out, so neighbors get the very same point
    }
    for (let i = 1; i + 1 < poly.length; i++) { const v = new Float64Array(3 * N); v.set(poly[0]); v.set(poly[i], N); v.set(poly[i + 1], 2 * N); out.push({ v, m: t.m, s: t.s }); }
    if (cut.length === 2) seg(t.s, cut[0], cut[1]);
  }
  for (const [s, l] of segs) fill(loopsOf(l, inv), n, inner, out, s);
  return out;
}
function voronoi(soup, box, c, R, inner) {
  const size = box.getSize(new THREE.Vector3()), big = Math.max(size.x, size.y, size.z), ctr = box.getCenter(new THREE.Vector3()), axis = size.x === big ? 0 : size.y === big ? 1 : 2, K = [1, 1, 1], hit = hitPoint(c, box);
  if (c.mode === 'splinters') K[axis] = 0.05; const seeds = [];
  for (let i = 0; i < c.count; i++) { // near the surface but inside, so no seed is wasted on air
    const t = soup[Math.floor(R() * soup.length)].v, k = 0.1 + 0.6 * R(), p = [0, 1, 2].map(a => { const w = (t[a] + t[a + N] + t[a + 2 * N]) / 3; return w + (ctr.getComponent(a) - w) * k + (R() - 0.5) * big * 0.05; });
    if (c.mode === 'hit') { const f = Math.pow(R(), 0.6) * 0.85; for (let a = 0; a < 3; a++) p[a] += (hit.getComponent(a) - p[a]) * f; } seeds.push(p);
  }
  const eps = big * 1e-7, inv = 1 / (big * 1e-5); markShells(soup, big);
  return seeds.map((a, i) => {
    let t = soup; const order = seeds.map((b, j) => [j, K.reduce((s, k, x) => s + (k * (b[x] - a[x])) ** 2, 0)]).filter(o => o[0] !== i).sort((x, y) => x[1] - y[1]);
    for (const [j] of order) { const b = seeds[j], n = [0, 1, 2].map(x => K[x] ** 2 * (b[x] - a[x])), l = Math.hypot(...n); if (l < 1e-12) continue; const d = [0, 1, 2].reduce((s, x) => s + K[x] ** 2 * (b[x] ** 2 - a[x] ** 2), 0) / 2 / l; t = slice(t, n.map(x => x / l), d, eps, inv, inner); if (!t.length) break; }
    return t;
  }).filter(t => t.length > 1);
}
// Groups of whole triangles (body parts, loose parts): holes left by taking them apart get a lid.
function lids(groups, big, inner) {
  const inv = 1 / (big * 1e-5), uses = new Map(), edges = g => { const m = new Map(); for (const t of g) for (let i = 0; i < 3; i++) { const a = i * N, b = (i + 1) % 3 * N, A = keyAt(t.v, a, inv), B = keyAt(t.v, b, inv), k = A < B ? A + '|' + B : B + '|' + A, e = m.get(k); if (e) e.n++; else m.set(k, { n: 1, s: [t.v.slice(a, a + 3), t.v.slice(b, b + 3)] }); } return m; }, E = groups.map(edges);
  for (const m of E) for (const [k, e] of m) uses.set(k, (uses.get(k) || 0) + e.n);
  groups.forEach((g, i) => {
    const open = [...E[i]].filter(([k, e]) => e.n === 1 && uses.get(k) > 1).map(([, e]) => e.s), mid = [0, 0, 0]; for (const t of g) for (let a = 0; a < 3; a++) mid[a] += t.v[a] / g.length;
    for (const r of loopsOf(open, inv)) {
      const c = [0, 1, 2].map(a => r.reduce((s, p) => s + p[a], 0) / r.length), n = [0, 0, 0]; r.forEach((p, j) => { const q = r[(j + 1) % r.length]; for (let a = 0; a < 3; a++) { const b = (a + 1) % 3, d = (a + 2) % 3; n[a] += (p[b] - q[b]) * (p[d] + q[d]); } });
      const l = Math.hypot(...n) || 1, s = n[0] * (c[0] - mid[0]) + n[1] * (c[1] - mid[1]) + n[2] * (c[2] - mid[2]) < 0 ? -1 : 1, nn = n.map(x => x / l * s);
      r.forEach((p, j) => { const q = r[(j + 1) % r.length], v = new Float64Array(3 * N); (s > 0 ? [c, p, q] : [c, q, p]).forEach((x, k) => { v.set(x.slice(0, 3), k * N); v.set(nn, k * N + 3); v.fill(1, k * N + 8, k * N + 11); }); g.push({ v, m: inner }); });
    }
  });
  return groups;
}
const LIMB = [[/head|neck|jaw|eye|hair/, 'head'], [/forearm|lowerarm|elbow|hand|wrist|finger|thumb|index|middle|ring|pinky/, 'forearm', 1], [/shoulder|clavicle|spine|chest|hips|pelvis|torso/, 'torso'], [/arm/, 'arm', 1], [/upleg|thigh|upperleg/, 'thigh', 1], [/leg|calf|shin|knee|foot|toe|ankle/, 'shin', 1]];
function limbOf(b) {
  for (; b && b.isBone; b = b.parent) { const n = normName(b.name), h = LIMB.find(([r]) => r.test(n)); if (h) return h[1] + (h[2] ? /left|(^|[^a-z])l([^a-z]|$)/i.test(b.name) ? ' L' : ' R' : ''); }
  return 'torso';
}
function byKey(soup, f) { const m = new Map(); for (const t of soup) { const k = f(t); if (!m.has(k)) m.set(k, []); m.get(k).push(t); } return [...m.values()]; }
function connect(soup, big) { // triangles that share a corner end up with the same number
  const inv = 1 / (big * 1e-5), at = new Map(), up = soup.map((_, i) => i), find = i => { while (up[i] !== i) i = up[i] = up[up[i]]; return i; };
  soup.forEach((t, i) => { for (let k = 0; k < 3; k++) { const s = keyAt(t.v, k * N, inv); if (at.has(s)) up[find(i)] = find(at.get(s)); else at.set(s, i); } }); return find;
}
function looseParts(soup, big, max) { // connected shells, the smallest joined to their nearest neighbor until there are few enough
  const find = connect(soup, big); let i = 0; const l = byKey(soup, () => find(i++)).map(t => { const b = new THREE.Box3(), p = new THREE.Vector3(); for (const x of t) for (let k = 0; k < 3; k++) b.expandByPoint(p.fromArray(x.v, k * N)); return { t, c: b.getCenter(new THREE.Vector3()), s: b.getSize(p).length() }; }).sort((a, b) => a.s - b.s);
  while (l.length > max) { const a = l.shift(); let b = l[0]; for (const x of l) if (x.c.distanceToSquared(a.c) < b.c.distanceToSquared(a.c)) b = x; b.t.push(...a.t); }
  return l.map(x => x.t);
}
export const hitPoint = (c, box) => { const s = box.getSize(new THREE.Vector3()), m = box.getCenter(new THREE.Vector3()); return new THREE.Vector3(m.x + c.hx / 100 * s.x / 2, box.min.y + c.hy / 100 * s.y, m.z + c.hz / 100 * s.z / 2); };

// ---------------------------------------------------------------- building S.model
let warned = '';
export function dstPrepare(c0) {
  const c = c0.dst, key = JSON.stringify([S.srcVersion, c.mode, c.count, c.seed, c.pose, c.poseT, c.mode === 'hit' ? [c.hx, c.hy, c.hz] : 0]); INNER.color.set(c.inner); if (S.dstKey === key) return;
  S.dstKey = key; const src = S.src, mats = [];
  // pose the source, then take its triangles
  S.offset.clear(); S.offset.position.copy(S.srcAt); S.offset.add(src); const model = S.model, hook = S.onPose; S.model = src; S.onPose = null; S.curClip = undefined;
  const a = S.poses[c.pose]; useAnim(a || null); if (!a) restorePose(); poseAt(a ? a.raw.duration * Math.min(0.999, c.poseT / 100) : 0);
  const soup = soupOf(src, mats), inner = mats.push(INNER) - 1; S.curClip = undefined; S.offset.clear(); S.offset.position.set(0, 0, 0); S.onPose = hook; S.model = model;
  if (model && model !== src) model.traverse(o => { if (o.isMesh) { o.geometry.dispose(); S.origMat.delete(o); } });
  const box = new THREE.Box3(), p = new THREE.Vector3(); for (const t of soup) for (let k = 0; k < 3; k++) box.expandByPoint(p.fromArray(t.v, k * N));
  for (const t of soup) for (let k = 0; k < 3; k++) t.v[k * N + 1] -= box.min.y; box.max.y -= box.min.y; box.min.y = 0; // stands on the ground in any pose
  const size = box.getSize(new THREE.Vector3()), big = Math.max(size.x, size.y, size.z) || 1, R = rng(c.seed * 7717 + 5); let groups = null;
  if (c.mode === 'limbs') { if (soup.some(t => t.b)) groups = lids(byKey(soup, t => limbOf(t.b)), big, inner); else if (warned !== key) { warned = key; log('This model has no skeleton, so it breaks into its loose parts instead.', 'warn'); } }
  if (!groups && (c.mode === 'parts' || c.mode === 'limbs')) groups = looseParts(soup, big, c.count);
  if (!groups) groups = voronoi(soup, box, c, R, inner);
  const root = new THREE.Group(), pieces = [];
  for (const g of groups) {
    const b = new THREE.Box3(); for (const t of g) for (let k = 0; k < 3; k++) b.expandByPoint(p.fromArray(t.v, k * N)); const m = b.getCenter(new THREE.Vector3()), n = g.length * 3, P = new Float32Array(n * 3), Nn = new Float32Array(n * 3), UV = new Float32Array(n * 2), C = new Float32Array(n * 3), geo = new THREE.BufferGeometry(); let k = 0, r2 = 0;
    g.sort((x, y) => x.m - y.m); let from = 0, own = [];
    g.forEach((t, i) => { for (let j = 0; j < 3; j++, k++) { const v = t.v, o = j * N; for (let a = 0; a < 3; a++) { P[k * 3 + a] = v[o + a] - m.getComponent(a); Nn[k * 3 + a] = v[o + 3 + a]; C[k * 3 + a] = v[o + 8 + a]; } UV[k * 2] = v[o + 6]; UV[k * 2 + 1] = v[o + 7]; r2 = Math.max(r2, P[k * 3] ** 2 + P[k * 3 + 1] ** 2 + P[k * 3 + 2] ** 2); } if (i === g.length - 1 || g[i + 1].m !== t.m) { geo.addGroup(from, k - from, own.length); own.push(mats[t.m]); from = k; } });
    geo.setAttribute('position', new THREE.BufferAttribute(P, 3)); geo.setAttribute('normal', new THREE.BufferAttribute(Nn, 3)); geo.setAttribute('uv', new THREE.BufferAttribute(UV, 2)); if (own.some(x => x.vertexColors)) geo.setAttribute('color', new THREE.BufferAttribute(C, 3));
    const mesh = new THREE.Mesh(geo, own); mesh.frustumCulled = false; mesh.castShadow = mesh.receiveShadow = true; mesh.position.copy(m); root.add(mesh); S.origMat.set(mesh, own);
    const pts = []; for (let i = 0; i < 40; i++) { const y = 1 - 2 * (i + 0.5) / 40, q = Math.sqrt(1 - y * y), f = i * 2.39996, d = [Math.cos(f) * q, y, Math.sin(f) * q]; let b0 = -Infinity, at = 0; for (let j = 0; j < n; j++) { const e = P[j * 3] * d[0] + P[j * 3 + 1] * d[1] + P[j * 3 + 2] * d[2]; if (e > b0) { b0 = e; at = j; } } pts.push(new THREE.Vector3(P[at * 3], P[at * 3 + 1], P[at * 3 + 2])); }
    pieces.push({ mesh, c: m, r: Math.sqrt(r2) || 1e-6, pts, tris: g.length });
  }
  pieces.sort((a, b) => b.r - a.r); S.model = root; S.offset.add(root); S.pieces = pieces; S.box = box; S.height = big; S.radius = big * 1.5; S.pts = new Float32Array(Math.max(1, pieces.length) * 120); S.shadeKey = ''; S.modelVersion++;
  S.onPose = t => place(t); S.gather = gather;
}
function gather() { let k = 0; const v = new THREE.Vector3(), P = S.pts; for (const p of S.pieces) { if (!p.mesh.visible) continue; for (const q of p.pts) { v.copy(q).applyMatrix4(p.mesh.matrixWorld); P[k++] = v.x; P[k++] = v.y; P[k++] = v.z; } } return k; }

// ---------------------------------------------------------------- physics: pieces against the ground
const HZ = 240;
export function simulate(pieces, c, seed, box) {
  const H = Math.max(...box.getSize(new THREE.Vector3()).toArray()) || 1, R = rng(seed * 3571 + c.seed), hit = hitPoint(c, box), g = -7 * H * c.grav / 100, T = Math.max(0.02, (c.dur - c.hold) / 1000), steps = Math.ceil(T * HZ) + 1, avg = pieces.reduce((s, p) => s + p.r, 0) / pieces.length;
  const v = new THREE.Vector3(), w = new THREE.Vector3(), r = new THREE.Vector3(), t = new THREE.Vector3(), f = new THREE.Vector3(), dq = new THREE.Quaternion();
  return pieces.map(p => {
    const out = new Float32Array(steps * 7), x = p.c.clone(), q = new THREE.Quaternion(), away = x.clone().sub(hit), dist = away.length() / H; away.normalize().add(t.set(R() - 0.5, R() - 0.4, R() - 0.5).multiplyScalar(0.7)).normalize();
    const light = clamp(Math.pow(avg / p.r, 0.35), 0.6, 1.8), push = c.force / 100 * H * 2.6 / (1 + 1.8 * dist) * (0.65 + 0.7 * R()) * light; v.copy(away).multiplyScalar(push); v.y += c.up / 100 * H * 1.5 * (0.6 + 0.8 * R()) * light;
    w.set(R() - 0.5, R() - 0.5, R() - 0.5).normalize().multiplyScalar(c.spin / 100 * 11 * (0.4 + R()) * light); const I = 0.4 * p.r * p.r, dt = 1 / HZ;
    for (let s = 0; s < steps; s++) {
      out.set([x.x, x.y, x.z, q.x, q.y, q.z, q.w], s * 7); v.y += g * dt; x.addScaledVector(v, dt); const l = w.length(); if (l > 1e-6) q.premultiply(dq.setFromAxisAngle(t.copy(w).divideScalar(l), l * dt)).normalize();
      if (x.y > p.r) continue; let low = Infinity; for (const k of p.pts) { t.copy(k).applyQuaternion(q); if (x.y + t.y < low) { low = x.y + t.y; r.copy(t); } } if (low >= 0) continue;
      let n = 0; f.set(0, 0, 0); for (const k of p.pts) { t.copy(k).applyQuaternion(q); if (x.y + t.y < low + p.r * 0.06) { f.add(t); n++; } } r.copy(f).divideScalar(n); x.y -= low; // the whole touching face pushes back, so flat pieces lie flat
      t.copy(w).cross(r).add(v); if (t.y < 0) { const e = t.y < -0.35 * H ? c.bounce / 100 : 0, j = -(1 + e) * t.y / (1 + (r.x * r.x + r.z * r.z) / I); v.y += j; w.x += -r.z * j / I; w.z += r.x * j / I; f.set(t.x, 0, t.z); const fl = f.length(); if (fl > 1e-9) { const jf = Math.min(0.6 * j, fl / (1 + r.y * r.y / I)); f.multiplyScalar(-jf / fl); v.add(f); w.addScaledVector(t.copy(r).cross(f), 1 / I); } }
      w.multiplyScalar(0.97); v.x *= 0.985; v.z *= 0.985;
    }
    return out;
  });
}
function place(t) {
  const a = S.animNow, c = S.dstCfg; if (!S.pieces || !c) return; const home = !a || !a.sim, ms = t * 1000 - c.hold;
  let sim = null; if (!home) { const key = JSON.stringify([S.dstKey, a.sim, c.force, c.up, c.spin, c.grav, c.bounce, c.dur, c.hold, c.hx, c.hy, c.hz]); if (a.simKey !== key) { a.simKey = key; a.path = simulate(S.pieces, c, a.sim, S.box); } sim = a.path; }
  const k = home ? 0 : clamp((t * 1000 - c.dur * 0.68) / (c.dur * 0.32), 0, 1);
  S.pieces.forEach((p, i) => {
    const m = p.mesh; m.visible = true; m.scale.setScalar(1); if (!sim || ms <= 0) { m.position.copy(p.c); m.quaternion.identity(); return; }
    const s = sim[i], o = Math.min(s.length / 7 - 1, Math.round(ms / 1000 * HZ)) * 7; m.position.set(s[o], s[o + 1], s[o + 2]); m.quaternion.set(s[o + 3], s[o + 4], s[o + 5], s[o + 6]);
    if (c.end === 'shrink') { m.scale.setScalar(Math.max(1e-3, 1 - k)); m.position.y *= 1 - k; m.visible = k < 0.98; } else if (c.end === 'sink') { m.position.y -= k * p.r * 2.2; } else if (c.end === 'blink' && k > 0) m.visible = Math.floor(k * 7.99) % 2 === 0 && k < 0.99;
  });
}

// ---------------------------------------------------------------- something to break when no model is at hand
export function sampleCrate() {
  const g = new THREE.Group(), wood = new THREE.MeshStandardMaterial({ name: 'planks', color: 0x9a6a3a, roughness: 0.85 }), dark = new THREE.MeshStandardMaterial({ name: 'frame', color: 0x5e3c1e, roughness: 0.9 }), iron = new THREE.MeshStandardMaterial({ name: 'iron', color: 0x70757c, roughness: 0.45, metalness: 0.3 });
  const box = (w, h, d, x, y, z, m) => { const o = new THREE.Mesh(new THREE.BoxGeometry(w, h, d), m); o.position.set(x, y, z); g.add(o); }; box(1, 1, 1, 0, 0.5, 0, wood);
  for (const a of [-1, 1]) for (const b of [-1, 1]) { box(0.13, 1.06, 0.13, a * 0.48, 0.52, b * 0.48, dark); box(0.84, 0.13, 0.13, 0, 0.5 + a * 0.465, b * 0.48, dark); box(0.13, 0.13, 0.84, b * 0.48, 0.5 + a * 0.465, 0, dark); }
  for (const s of [-1, 1]) for (let i = -1; i <= 1; i++) { box(0.02, 0.86, 0.02, i * 0.21, 0.5, s * 0.5, dark); box(0.02, 0.86, 0.02, s * 0.5, 0.5, i * 0.21, dark); }
  for (const a of [-1, 1]) for (const b of [-1, 1]) for (const y of [0.06, 0.98]) box(0.16, 0.05, 0.16, a * 0.48, y, b * 0.48, iron); return g;
}
export { INNER };
