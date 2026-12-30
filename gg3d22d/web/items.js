// The "Inventory Items" tab: many models, one shared transform, one icon each.
// An item is { name, src, include, holder, obj, pts, ctr, rad, meshes, verts }; pts are all its points relative to its center.
import * as THREE from 'three';
import { $, S, flags, log, slug, D2R, scene, yieldUI, DirOut, api } from './state.js';
import { buildSkinCache, gatherPoints } from './rig.js';
import { setupScene, renderBase, dropPx } from './render.js';
import { vmHideFlash } from './viewmodel.js';
import { makePalette, buildZip, ZipOut, canvasBlob } from './encode.js';
import { setProgress, mkCanvas, extraPics, lookMeta, mapMeta, hexOf } from './bake.js';
import { finishFrame } from './pixels.js';
import { touchKey } from './touch.js';
import { writeEngines } from './engines.js';

const flat = new THREE.OrthographicCamera(), persp = new THREE.PerspectiveCamera();

function show(it) { S.offset.clear(); S.offset.add(it.holder); S.model = it.obj; S.radius = it.rad; }
export function addItem(obj, src) {
  const holder = new THREE.Group(), meshes = []; holder.add(obj);
  obj.traverse(o => { if (o.isLight) o.visible = false; if (o.isMesh && o.geometry.attributes.position) { o.frustumCulled = false; o.castShadow = o.receiveShadow = true; meshes.push(o); } });
  if (!meshes.length) throw new Error('no meshes in this file');
  show({ holder, obj, rad: 1 }); scene.updateMatrixWorld(true); buildSkinCache();
  const n = gatherPoints(), pts = S.pts.slice(0, n), box = new THREE.Box3(), v = new THREE.Vector3(); S.skin = []; S.pts = null;
  for (let i = 0; i < n; i += 3) box.expandByPoint(v.set(pts[i], pts[i + 1], pts[i + 2]));
  if (box.isEmpty() || !isFinite(box.min.x + box.max.x)) { S.offset.clear(); S.model = null; throw new Error('nothing visible in this file'); }
  const ctr = box.getCenter(new THREE.Vector3()); let r2 = 0;
  for (let i = 0; i < n; i += 3) { pts[i] -= ctr.x; pts[i + 1] -= ctr.y; pts[i + 2] -= ctr.z; r2 = Math.max(r2, pts[i] ** 2 + pts[i + 1] ** 2 + pts[i + 2] ** 2); }
  for (const m of meshes) S.origMat.set(m, m.material);
  S.shadeKey = ''; // the new materials still need the chosen shading
  const base = slug(src), used = new Set(S.items.map(i => i.name)); let name = base, k = 2; while (used.has(name)) name = base + '_' + k++;
  const it = { name, src, include: true, holder, obj, pts, ctr, rad: Math.sqrt(r2) || 1e-6, meshes, verts: n / 3, size: Math.max(...box.getSize(v).toArray()) };
  S.items.push(it); return it;
}
export function dropItem(it) {
  S.items = S.items.filter(i => i !== it); it.holder.removeFromParent(); if (S.model === it.obj) S.model = null;
  for (const m of it.meshes) {
    const own = S.origMat.get(m); S.origMat.delete(m); m.geometry.dispose();
    for (const mat of Array.isArray(own) ? own : [own]) { for (const t of Object.values(mat)) if (t && t.isTexture) t.dispose(); S.matCache.delete(mat); mat.dispose(); }
  }
}

// ---------------------------------------------------------------- fitting and rendering
const turnOf = c => new THREE.Quaternion().setFromEuler(new THREE.Euler(c.rx * D2R, c.ry * D2R, c.rz * D2R, 'ZXY')); // yaw, then pitch, then roll on screen
const distOf = (it, c) => it.rad / Math.sin(c.fov * D2R / 2);
// Outline of the turned item as the camera sees it, in model units at the item's center, and the scale that fills the slot with it.
function measure(it, c, q) {
  const e = new THREE.Matrix4().makeRotationFromQuaternion(q).elements, P = it.pts, D = c.fov ? distOf(it, c) : 0;
  let x0 = Infinity, x1 = -Infinity, y0 = Infinity, y1 = -Infinity;
  for (let i = 0; i < P.length; i += 3) {
    const a = P[i], b = P[i + 1], d = P[i + 2], k = D ? D / (D - (e[2] * a + e[6] * b + e[10] * d)) : 1;
    const x = (e[0] * a + e[4] * b + e[8] * d) * k, y = (e[1] * a + e[5] * b + e[9] * d) * k;
    if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y;
  }
  const room = n => Math.max(1, n * (1 - 2 * c.pad / 100) - 2 - 2 * Math.max(0, dropPx(c) - n * c.pad / 100)); // one free pixel on every edge, for the outline
  return { cx: (x0 + x1) / 2, cy: (y0 + y1) / 2, upp: Math.max((x1 - x0) / room(c.aw), (y1 - y0) / room(c.ah), 1e-9) };
}
function aim(it, c, q, m, upp) {
  show(it); it.holder.quaternion.copy(q); it.holder.position.copy(it.ctr).negate().applyQuaternion(q);
  upp /= c.zoom;
  const cam = c.fov ? persp : flat, D = c.fov ? distOf(it, c) : it.rad * 3, near = Math.max(D * 1e-3, D - it.rad * 1.02), far = D + it.rad * 1.02, k = c.fov ? near / D : 1;
  const x = m.cx - c.ox / 100 * c.aw * upp, y = m.cy - c.oy / 100 * c.ah * upp, w = c.aw * upp / 2, h = c.ah * upp / 2;
  cam.position.set(0, 0, D);
  cam.projectionMatrix[c.fov ? 'makePerspective' : 'makeOrthographic']((x - w) * k, (x + w) * k, (y + h) * k, (y - h) * k, near, far);
  cam.projectionMatrixInverse.copy(cam.projectionMatrix).invert(); c.cam = cam; c.depth = [D - it.rad, D + it.rad];
}
// Renders the given items with the shared transform; returns one ImageData each.
export async function renderItems(c, items, step) {
  if (!items.length) return [];
  vmHideFlash(); const q = turnOf(c), ms = items.map(it => measure(it, c, q)), top = Math.max(...ms.map(m => m.upp)), out = [];
  for (let i = 0; i < items.length; i++) {
    aim(items[i], c, q, ms[i], c.fit === 'same' ? top : ms[i].upp); setupScene(c); out.push(renderBase(0, c));
    if (i % 8 === 7) { step && step((i + 1) / items.length); await yieldUI(); }
  }
  aim(items[0], c, q, ms[0], c.fit === 'same' ? top : ms[0].upp); // the light box shows the first item
  return out;
}

// ---------------------------------------------------------------- bake: one PNG per picture, one sheet, metadata. Items and portraits
// job: { type, noun, folder, list: 'items'|'portraits', settings, pics: [{ name, info }], render(step) -> bases }
export function itemJob(c) {
  const items = S.items.filter(i => i.include);
  return { type: 'items', noun: 'item', folder: 'icons', list: 'items', render: step => renderItems(c, items, step), pics: items.map(i => ({ name: i.name, info: { source: i.src } })),
    settings: { pitchDeg: c.rx, yawDeg: c.ry, rollDeg: c.rz, offsetPercent: { x: c.ox, y: c.oy }, zoom: c.zoom, paddingPercent: c.pad, scale: c.fit === 'same' ? 'true relative size' : 'fill the slot', perspectiveDeg: c.fov } };
}
export async function bakeSet(zip, c, job) {
  const items = job.pics, N = items.length, t0 = performance.now(), qc = { warnings: [], passed: [] };
  const setName = $('charName').value, setSlug = slug(setName), root = `${slug(c.outDir)}/${setSlug}/`, out = zip ? new ZipOut() : new DirOut();
  log(`Baking ${N} ${job.noun}(s), ${c.w}x${c.h}${c.pixel ? `, pixel size ${c.ps}` : ''} ...`, 'head');
  try {
    const used = new Set(), slugs = items.map(it => { const b = slug(it.name); let s = b, i = 2; while (used.has(s.toLowerCase())) s = b + '_' + i++; used.add(s.toLowerCase()); return s; });
    const bases = await job.render(p => setProgress(p * 0.5, 'Rendering ...')), wantFiles = Object.values(c.engines).some(Boolean), extra = {}, engineFrames = [];
    if (c.palette) { setProgress(0.5, 'Building palette ...'); await yieldUI(); }
    const pal = makePalette(c, bases, 200000);
    const cols = Math.min(N, c.cols || Math.max(Math.ceil(Math.sqrt(N)), Math.ceil(N * c.h / 16384))), rows = Math.ceil(N / cols);
    const sheet = mkCanvas(cols * c.w, rows * c.h), sx = sheet.getContext('2d');
    // contact sheet: the same icons with their names
    const up = c.w < 96 ? Math.ceil(96 / c.w) : Math.min(1, 160 / c.w), tw = Math.round(c.w * up), th = Math.round(c.h * up);
    const cc = Math.min(N, Math.max(8, Math.ceil(N * (th + 22) / 15000))), cs = c.wContact ? mkCanvas(Math.max(300, cc * (tw + 8) + 8), 40 + Math.ceil(N / cc) * (th + 22)) : null, cx = cs && cs.getContext('2d');
    if (cx) { cx.fillStyle = '#16161b'; cx.fillRect(0, 0, cs.width, cs.height); cx.fillStyle = '#e0a040'; cx.font = '24px Determination, sans-serif'; cx.fillText(`${setName}  ${N} ${job.noun}s`, 8, 26); cx.font = '12px Determination, sans-serif'; cx.imageSmoothingEnabled = up < 1; }
    const meta = {
      set: setName, type: job.type, generator: 'gg3d22d', created: new Date().toISOString(),
      settings: { width: c.w, height: c.h, ...job.settings, ...lookMeta(c, pal) }, palette: pal ? pal.colors.map(hexOf) : null, ...mapMeta(c),
      sheet: `${setSlug}.png`, sheetWidth: sheet.width, sheetHeight: sheet.height, sheetColumns: cols, sheetRows: rows, [job.list]: [],
    };
    const cut = [], empty = [];
    for (let i = 0; i < N; i++) {
      const fin = finishFrame(bases[i], pal, c, { key: touchKey(c, items[i].name, 0, 0, 0) }), more = extraPics(bases[i], fin, pal, c), x = i % cols * c.w, y = Math.floor(i / cols) * c.h, file = `${job.folder}/${slugs[i]}.png`;
      sx.drawImage(fin.canvas, x, y);
      for (const [k, cv] of Object.entries(more)) { if (!extra[k]) extra[k] = mkCanvas(sheet.width, sheet.height); extra[k].getContext('2d').drawImage(cv, x, y); }
      if (wantFiles) engineFrames.push({ name: slugs[i], tag: slugs[i], loop: false, ms: 100, cv: fin.canvas, maps: more, sheet: meta.sheet, normalSheet: more.normal ? `${setSlug}_normal.png` : '', x, y, w: c.w, h: c.h, pivot: { x: c.w / 2, y: c.h / 2 } });
      if (c.wFrames) await out.write(root + file, await canvasBlob(fin.canvas));
      meta[job.list].push({ name: items[i].name, ...items[i].info, x, y, w: c.w, h: c.h, file: c.wFrames ? file : undefined });
      const { width: w, height: h, data: d } = fin.img; let any = false, edge = false;
      for (let p = 0; p < w * h; p++) if (d[p * 4 + 3] > 8) { any = true; const X = p % w, Y = (p - X) / w; if (!X || !Y || X === w - 1 || Y === h - 1) { edge = true; break; } }
      if (!any) empty.push(items[i].name); else if (edge) cut.push(items[i].name);
      if (cx) {
        const X = 8 + i % cc * (tw + 8), Y = 40 + Math.floor(i / cc) * (th + 22);
        cx.fillStyle = '#25252e'; cx.fillRect(X, Y, tw, th); cx.drawImage(fin.canvas, X, Y, tw, th); cx.fillStyle = '#b8b8c4'; cx.fillText(fitText(cx, items[i].name, tw), X, Y + th + 13);
      }
      if (i % 8 === 7) { setProgress(0.55 + 0.4 * i / N, 'Writing icons ...'); await yieldUI(); }
    }
    const list = l => l.slice(0, 8).join(', ') + (l.length > 8 ? ' ...' : '');
    if (empty.length) qc.warnings.push(`${empty.length} empty picture(s): ${list(empty)}`);
    if (c.por) { if (!empty.length) qc.passed.push('Every expression has a picture'); } // a bust is meant to run off the edge
    else if (cut.length) qc.warnings.push(`${cut.length} item(s) touch the slot edge: ${list(cut)}. Lower the zoom or offset, or raise the padding.`); else qc.passed.push('Nothing is cut off at the slot edges');
    meta.qc = qc;
    await out.write(root + meta.sheet, await canvasBlob(sheet));
    if (Object.keys(extra).length) { meta.extraSheets = {}; for (const [k, cv] of Object.entries(extra)) { meta.extraSheets[k] = `${setSlug}_${k}.png`; await out.write(root + meta.extraSheets[k], await canvasBlob(cv)); } }
    if (wantFiles) meta.engineFiles = await writeEngines(out, root, setSlug, c, engineFrames);
    if (cs) await out.write(root + 'contact_sheet.png', await canvasBlob(cs));
    await out.write(root + 'metadata.json', JSON.stringify(meta, null, 2));
    const zipName = `${setSlug}_${job.type}.zip`;
    if (zip) { setProgress(0.97, 'Zipping ...'); await yieldUI(); await api('write?path=' + encodeURIComponent(zipName), buildZip(out.files)); }
    for (const e of qc.warnings) log('WARN   ' + e, 'warn');
    for (const e of qc.passed) log('OK     ' + e, 'ok');
    log(`Done in ${((performance.now() - t0) / 1000).toFixed(1)}s -> ${zip ? zipName : root}`, 'ok'); setProgress(1, `Done: ${N} ${job.noun}(s) in ${zip ? zipName : root}`);
    return { root: zip ? '' : root, meta };
  } catch (e) { log('Bake failed: ' + e.message, 'err'); console.error(e); setProgress(0, 'Failed: ' + e.message); return null; } finally { flags.baking = false; }
}
export function fitText(ctx, t, w) { if (ctx.measureText(t).width <= w) return t; while (t.length > 1 && ctx.measureText(t + '..').width > w) t = t.slice(0, -1); return t + '..'; }

// ---------------------------------------------------------------- a few built-in items to try the tab with (they face +Z, like normal models)
export function sampleItems() {
  const mat = (color, metalness = 0, roughness = 0.7) => new THREE.MeshStandardMaterial({ color, metalness, roughness });
  const make = (...parts) => { const g = new THREE.Group(); for (const [geo, m, x = 0, y = 0, z = 0, rx = 0, rz = 0] of parts) { const o = new THREE.Mesh(geo, m); o.position.set(x, y, z); o.rotation.set(rx, 0, rz); g.add(o); } return g; };
  const box = (...a) => new THREE.BoxGeometry(...a), cyl = (...a) => new THREE.CylinderGeometry(...a, 24), ring = (...a) => new THREE.TorusGeometry(...a, 10, 32);
  const steel = mat(0x9aa2ac, 0.9, 0.35), gold = mat(0xd9a02e, 0.9, 0.3), wood = mat(0x6b4020), red = mat(0xc02838, 0, 0.25), cork = mat(0xb08850), cloth = mat(0x3f6a4a);
  return [
    ['potion', make([new THREE.SphereGeometry(0.5, 28, 18), red], [cyl(0.17, 0.2, 0.4), red, 0, 0.55], [cyl(0.23, 0.23, 0.08), gold, 0, 0.72], [cyl(0.15, 0.13, 0.2), cork, 0, 0.84])],
    ['sword', make([box(0.16, 2.2, 0.05), steel, 0, 1.3], [new THREE.ConeGeometry(0.113, 0.3, 4), steel, 0, 2.55], [box(0.7, 0.1, 0.14), gold, 0, 0.17], [cyl(0.05, 0.05, 0.5), wood, 0, -0.1], [new THREE.SphereGeometry(0.1, 16, 12), gold, 0, -0.38])],
    ['key', make([ring(0.25, 0.07), gold, 0, 0.75], [cyl(0.06, 0.06, 1), gold], [box(0.26, 0.09, 0.08), gold, 0.15, -0.42], [box(0.2, 0.09, 0.08), gold, 0.12, -0.25])],
    ['shield', make([cyl(0.9, 0.9, 0.1), wood, 0, 0, 0, Math.PI / 2], [ring(0.88, 0.07), steel], [new THREE.SphereGeometry(0.24, 24, 16), steel, 0, 0, 0.05])],
    ['chest', make([box(1.2, 0.6, 0.8), wood], [cyl(0.4, 0.4, 1.2), wood, 0, 0.3, 0, 0, Math.PI / 2], [box(0.1, 0.64, 0.84), gold, -0.42], [box(0.1, 0.64, 0.84), gold, 0.42], [box(0.2, 0.24, 0.08), steel, 0, 0.2, 0.42])],
    ['book', make([box(0.8, 1.1, 0.22), cloth], [box(0.76, 1.04, 0.16), mat(0xe8dfc4), 0.04], [box(0.3, 0.3, 0.24), gold])],
  ];
}
