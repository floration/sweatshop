// The bake: render every frame, then write sheets, frames, GIFs, contact sheet, metadata and the QC report.
// Main, viewmodels, effects and destruction go through here; `c.vm`, `c.fx` and `c.dst` switch the few steps that differ.
// Items and portraits, which have no frames, are baked by items.js.
import * as THREE from 'three';
import { $, S, flags, cfg, log, slug, pad3, D2R, DIR_NAMES, EXPECTED, yieldUI, DirOut, api } from './state.js';
import { useAnim, poseAt, frameTimes, frameMs, getClip, autoMode } from './rig.js';
import { makePalette, snapColor, makeGif, buildZip, ZipOut, canvasBlob } from './encode.js';
import { computeFraming, layoutFor, applyCamera, setupScene, renderBase, dirAngle, dropPx } from './render.js';
import { vmPrepare, vmPose } from './viewmodel.js';
import { finishFrame, finishMap } from './pixels.js';
import { mapFile, layerNames, idTable, depthRange, softPx } from './maps.js';
import { touchKey, touchBox } from './touch.js';
import { writeEngines } from './engines.js';

export function setProgress(v, text) { $('prog').value = v; if (text !== undefined) $('progText').textContent = text; }
export const mkCanvas =(w, h) => { const cv = document.createElement('canvas'); cv.width = w; cv.height = h; return cv; };

// A rendered frame waiting to be written: { img, x, y, w, h } = an image at (x, y) of a w x h frame.
const whole = img => ({ img, x: 0, y: 0, w: img.width, h: img.height });
// Viewmodels are mostly empty screen. Keeping only the used part makes long bakes at 1080p and up fit in memory.
function pack(img) {
  const b = pixelBounds([whole(img)], 1, 0) || { x: 0, y: 0, w: 1, h: 1 }, out = new ImageData(b.w, b.h), W = img.width;
  for (let y = 0; y < b.h; y++) { const s = ((b.y + y) * W + b.x) * 4; out.data.set(img.data.subarray(s, s + b.w * 4), y * b.w * 4); }
  return { img: out, x: b.x, y: b.y, w: W, h: img.height };
}
function unpack(p) {
  if (p.img.width === p.w && p.img.height === p.h) return p.img;
  const out = new ImageData(p.w, p.h), n = p.img.width * 4;
  for (let y = 0; y < p.img.height; y++) out.data.set(p.img.data.subarray(y * n, (y + 1) * n), ((p.y + y) * p.w + p.x) * 4);
  return out;
}
// the same for a picture with its maps and layers hanging on it
const each = (o, f) => Object.fromEntries(Object.entries(o).map(([k, v]) => [k, f(v)]));
function packAll(img) { const p = pack(img); if (img.maps) p.maps = each(img.maps, pack); if (img.layers) p.layers = each(img.layers, packAll); return p; }
function unpackAll(p) { const img = unpack(p); if (p.maps) img.maps = each(p.maps, unpack); if (p.layers) img.layers = each(p.layers, unpackAll); return img; }
const withLayers = p => [p, ...(p.layers ? Object.values(p.layers) : Object.values(p.img.layers || {}).map(whole))];
const joinBox = (a, b) => { const x = Math.min(a.x, b.x), y = Math.min(a.y, b.y); return { x, y, w: Math.max(a.x + a.w, b.x + b.w) - x, h: Math.max(a.y + a.h, b.y + b.h) - y }; };

// Every extra picture that belongs to one finished sprite: { normal: canvas, shadow: canvas, layer_armor: canvas, layer_armor_normal: canvas ... }
export function extraPics(base, fin, pal, c, steady = null) {
  const o = {}; for (const k of c.maps) o[mapFile[k]] = finishMap(base, k, fin, c);
  if (c.shadow && c.shadow.out !== 'under') o.shadow = finishMap(base, 'shadow', fin, c);
  for (const l of c.layers) { const f = finishFrame(base.layers[l], pal, c, { layer: true, steady: steady && (steady[l] = steady[l] || {}) }); o['layer_' + slug(l)] = f.canvas; for (const k of c.maps) o[`layer_${slug(l)}_${mapFile[k]}`] = finishMap(base.layers[l], k, f, c); }
  return o;
}
export const hexOf = p => '#' + p.map(v => v.toString(16).padStart(2, '0')).join('');
// The part of the settings every tab shares, for metadata.json
export const lookMeta = (c, pal) => ({
  lights: c.lights, postProcess: c.post, supersampling: c.ss, shading: c.shading, selfShadow: c.selfShadow, pixelArt: c.pixel, pixelSize: c.ps, downscale: c.pixel ? c.down : 'area', paletteColors: c.palette || null, paletteName: c.fixedPalette ? c.fixedPalette.label : null,
  outline: c.outline ? snapColor(pal, c.outlineColor) : null, outlineKind: c.outline ? c.outlineKind : null, innerLines: c.inner, removeSpecks: c.clean, stopFlicker: c.steady, shadow: c.shadow,
});
export function mapMeta(c) {
  const o = {}; if (c.maps.includes('n')) o.normalMap = { space: 'camera', green: c.flipG ? 'down' : 'up' };
  if (c.maps.includes('d')) { const [a, b] = depthRange(c); o.depthMap = { white: +a.toPrecision(6), black: +b.toPrecision(6), unit: 'model units from the camera' }; }
  if (c.maps.includes('id')) o.materialIds = idTable().map(t => ({ name: t.name, color: hexOf(t.color) })); return o;
}

// Destruction: every piece alone, turning once around, at the size it has in the main sheets.
const alone = new THREE.OrthographicCamera();
async function renderDebris(c, wpp) {
  const list = S.pieces.slice(0, 200).filter(p => p.r * 2 / wpp >= 1.5); if (!list.length) return null;
  const n = Math.min(1024, Math.ceil(2 * list[0].r / wpp) + 4), h = n * wpp / 2, R = S.radius, e = c.elev * D2R, r = list[0].r; useAnim(null); poseAt(0);
  Object.assign(alone, { left: -h, right: h, top: h, bottom: -h, near: R, far: R * 8 }); alone.position.set(0, Math.sin(e), Math.cos(e)).multiplyScalar(R * 4); alone.lookAt(0, 0, 0); alone.updateProjectionMatrix();
  const d = { ...c, aw: n, ah: n, w: n * c.ps, h: n * c.ps, shadow: null, layers: [], cam: alone, depth: [R * 4 - r, R * 4 + r] }, rows = [], ax = new THREE.Vector3();
  for (const p of S.pieces) p.mesh.visible = false;
  try {
    for (const [i, p] of list.entries()) {
      p.mesh.visible = true; p.mesh.position.set(0, 0, 0); ax.set(Math.sin(i * 2.4) * 0.5, 1, Math.cos(i * 1.7) * 0.5).normalize(); const row = [];
      for (let k = 0; k < c.debris; k++) { p.mesh.quaternion.setFromAxisAngle(ax, 2 * Math.PI * k / c.debris); row.push(renderBase(dirAngle(0, c), d)); }
      p.mesh.visible = false; rows.push(row); if (i % 6 === 5) await yieldUI();
    }
  } finally { poseAt(0); }
  return { d, rows, list };
}

// smallest box (in art pixels) holding every visible pixel of the given frames
function pixelBounds(packs, alphaMin, grow) {
  let x0 = Infinity, y0 = Infinity, x1 = -1, y1 = -1, W = 0, H = 0;
  for (const p of packs) {
    const w = p.img.width, h = p.img.height, d = p.img.data; W = p.w; H = p.h;
    for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (d[(y * w + x) * 4 + 3] >= alphaMin) { const X = x + p.x, Y = y + p.y; if (X < x0) x0 = X; if (X > x1) x1 = X; if (Y < y0) y0 = Y; if (Y > y1) y1 = Y; }
  }
  if (x1 < 0) return null;
  x0 = Math.max(0, x0 - grow); y0 = Math.max(0, y0 - grow); x1 = Math.min(W - 1, x1 + grow); y1 = Math.min(H - 1, y1 + grow);
  return { x: x0, y: y0, w: x1 - x0 + 1, h: y1 - y0 + 1 };
}

// Returns { root, meta } on success, null on failure. The caller owns flags.baking.
export async function bake(zip) {
  const c = cfg(), vm = c.vm;
  const anims = S.anims.filter(a => a.include);
  const t0 = performance.now();
  const qc = { errors: [], warnings: [], info: [], passed: [] };
  const charName = $('charName').value, charSlug = slug(charName);
  const root = `${slug(c.outDir)}/${charSlug}/`;
  const out = zip ? new ZipOut() : new DirOut();
  log(`Baking ${anims.length} animation(s), ${vm ? 'first-person view' : c.dirs + ' directions'}, ${c.w}x${c.h}${c.pixel ? `, pixel size ${c.ps}` : ''} ...`, 'head');
  try {
    setupScene(c); if (vm) vmPrepare(c);
    if (c.wLayers) { c.layers = layerNames(); if (c.layers.length < 2) { c.layers = []; qc.warnings.push('Layers: everything is in one layer, so there are no layer sheets. Give meshes different layer names, or add gear.'); } }
    const hipBone = S.id === 'main' ? S.rootBone : null, puffs = c.fx || c.dst;
    // unique file names
    const usedSlugs = new Set();
    for (const a of anims) { let s = slug(a.name), b = s, i = 2; while (usedSlugs.has(s.toLowerCase())) s = b + '_' + i++; usedSlugs.add(s.toLowerCase()); a.slug = s; }
    // missing / broken animations
    const names = anims.map(a => a.name.toLowerCase());
    const missing = (EXPECTED[S.id] || []).filter(n => !names.includes(n));
    if (missing.length) qc.info.push(`Standard actions not present: ${missing.join(', ')}`);
    const usable = [];
    for (const a of anims) {
      getClip(a);
      if (!a.proc) {
        if (a.bound === 0) { qc.errors.push(`${a.name}: none of its ${a.total} tracks match a bone of the base model; skipped.`); continue; }
        if (a.bound < a.total) qc.warnings.push(`${a.name}: ${a.total - a.bound} of ${a.total} tracks had no matching bone (ignored).`);
        if (a.raw.duration <= 0) qc.warnings.push(`${a.name}: clip has zero length; baking a single pose.`);
      }
      usable.push(a);
    }
    if (!usable.length) throw new Error('No usable animations.');

    // ---- framing pass: exact skinned bounds for every frame in every direction
    setProgress(0, 'Measuring bounds ...');
    const fr = await computeFraming(c, usable, p => setProgress(p * 0.15, 'Measuring bounds ...'));
    const shared = layoutFor(c, fr.glob);

    // ---- render pass
    const totalRenders = usable.reduce((s, a) => s + frameTimes(a).length * c.dirs, 0);
    let done = 0;
    const R = [];
    const hip = new THREE.Vector3(), sp = Math.sin(c.elev * D2R);
    for (const a of usable) {
      const L = c.framing === 'anim' && !vm ? layoutFor(c, fr.per.get(a.id)) : shared;
      applyCamera(L, c);
      const ts = frameTimes(a);
      const bases = Array.from({ length: c.dirs }, () => []), hips = Array.from({ length: c.dirs }, () => []), marks = [];
      try {
        for (let f = 0; f < ts.length; f++) {
          useAnim(a); poseAt(ts[f]);
          if (vm) marks[f] = vmPose(c, a, f);
          if (hipBone) hipBone.getWorldPosition(hip);
          for (let d = 0; d < c.dirs; d++) {
            const th = dirAngle(d, c);
            bases[d][f] = (vm ? packAll : whole)(renderBase(th, c));
            if (hipBone) {
              const ct = Math.cos(th), st = Math.sin(th), sx = hip.x * ct + hip.z * st, zr = -hip.x * st + hip.z * ct;
              hips[d][f] = { x: (L.px + sx / L.wpp) * c.ps, y: (L.py - (-zr * sp) / L.wpp) * c.ps };
            }
            done++;
          }
          setProgress(0.15 + 0.45 * done / totalRenders, `Rendering ${a.name} frame ${f + 1}/${ts.length}`); await yieldUI();
        }
        R.push({ a, L, ts, bases, hips, marks, ms: frameMs(a) });
      } catch (e) { qc.errors.push(`${a.name}: rendering failed: ${e.message}`); console.error(e); }
    }
    if (!R.length) throw new Error('Every animation failed to render.');

    // ---- shared palette
    if (c.palette) { setProgress(0.6, 'Building palette ...'); await yieldUI(); }
    const debris = c.dst && c.debris ? await renderDebris(c, shared.wpp) : null;
    const pal = makePalette(c, [...R.flatMap(r => r.bases.flat().flatMap(withLayers).map(p => p.img)), ...(debris ? debris.rows.flat() : [])], 200000);

    // ---- cell: the part of the frame that lands in the sheet (all of it, unless a viewmodel is trimmed)
    const full = { x: 0, y: 0, w: c.w, h: c.h };
    const toCell = b => b ? { x: b.x * c.ps, y: b.y * c.ps, w: b.w * c.ps, h: b.h * c.ps } : full;
    const aMin = c.hardAlpha ? 128 : 1, grow = c.outline ? 1 : 0, keyOf = (r, d, f) => touchKey(c, r.a.name, r.ts.length, d, f);
    const usedBox = list => { // everything that can end up visible: sprite, layers, drop shadow, painted pixels
      let b = pixelBounds(list.flatMap(r => r.bases[0].flatMap(withLayers)), aMin, grow);
      if (b && c.shadow) { const s = Math.ceil(softPx(c) * 2), k = dropPx(c), x = Math.max(0, b.x + Math.min(0, k - s)), y = Math.max(0, b.y + Math.min(0, k - s)); b = { x, y, w: Math.min(c.aw, b.x + b.w + k + s) - x, h: Math.min(c.ah, b.y + b.h + k + s) - y }; }
      for (const r of list) for (let f = 0; f < r.ts.length; f++) { const t = touchBox(keyOf(r, 0, f), c.aw); if (t) { const q = { x: t[0], y: t[1], w: t[2] - t[0] + 1, h: t[3] - t[1] + 1 }; b = b ? joinBox(b, q) : q; } }
      return toCell(b);
    };
    if (vm && c.trim === 'anim') for (const r of R) r.cell = usedBox([r]);
    else { const all = vm && c.trim === 'shared' ? usedBox(R) : full; for (const r of R) r.cell = all; }

    // ---- contact sheet layout (directions as rows; viewmodels wrap their single row)
    const maxFrames = Math.max(...R.map(r => r.ts.length));
    const labelW = 52, headH = 26, perRow = vm ? Math.min(maxFrames, 8) : maxFrames;
    const rowsOf = r => vm ? Math.ceil(r.ts.length / perRow) : c.dirs;
    const rowsTotal = R.reduce((s, r) => s + rowsOf(r), 0), headsTotal = R.length * (headH + 10) + 40;
    let tw = Math.min(c.w, vm ? 200 : 96);
    tw = Math.max(16, Math.min(tw, Math.floor((15000 - headsTotal) / rowsTotal * c.aspect), Math.floor((15000 - labelW) / perRow)));
    const thH = Math.max(1, Math.round(tw / c.aspect));
    let cs = null, csx = null, csY = 40;
    if (c.wContact) {
      cs = mkCanvas(Math.max(labelW + perRow * tw + 10, 420), headsTotal + rowsTotal * thH);
      csx = cs.getContext('2d'); csx.fillStyle = '#16161b'; csx.fillRect(0, 0, cs.width, cs.height);
      csx.fillStyle = '#e0a040'; csx.font = '24px Determination, sans-serif'; csx.fillText(vm ? `${charName} · ${c.w}x${c.h} · fov ${c.fov}` : `${charName} · ${c.dirs} dirs · ${c.res}px · elev ${c.elev}`, 8, 26);
      csx.imageSmoothingEnabled = !c.pixel;
    }

    // ---- write sheets, frames, gifs, QC
    const gw = vm ? Math.min(c.w, 480) : c.dirs > 8 ? Math.min(c.res, 96) : Math.min(c.res, 128), gh = Math.round(gw / c.aspect);
    const gcols = Math.min(c.dirs, 8), grows = Math.ceil(c.dirs / gcols);
    const gcv = mkCanvas(gcols * gw, grows * gh + 16);
    const gx = gcv.getContext('2d', { willReadFrequently: true });
    const allGif = [];
    const look = lookMeta(c, pal), wantFiles = Object.values(c.engines).some(Boolean), engineFrames = [];
    const meta = vm ? {
      viewmodel: charName, type: 'viewmodel', generator: 'gg3d22d', created: new Date().toISOString(),
      settings: { screenWidth: c.w, screenHeight: c.h, displayAspect: +c.aspect.toFixed(4), projection: 'perspective', horizontalFovDeg: c.fov, camera: c.camNode || 'model origin', cameraFollow: c.follow, handedness: c.mirror ? 'left' : 'right', trim: c.trim, muzzleFlash: c.flash, ...look },
    } : {
      character: charName, type: c.fx ? 'effects' : c.dst ? 'destruction' : 'directional', generator: 'gg3d22d', created: new Date().toISOString(),
      settings: { directions: c.dirs, resolution: c.res, cameraElevationDeg: c.elev, projection: 'orthographic', facingOffsetDeg: c.facing, framing: c.framing, paddingPercent: c.padding, zoom: c.zoom, ...look },
      frameWidth: c.res, frameHeight: c.res,
      pivot: { x: shared.pivotX, y: shared.pivotY },
      directions: Array.from({ length: c.dirs }, (_, d) => ({ index: d, name: DIR_NAMES[c.dirs][d], angleDeg: +(d * 360 / c.dirs).toFixed(4), row: d })),
    };
    if (c.dst) meta.settings.destruction = { ...c.dst, pose: S.poses[c.dst.pose] ? S.poses[c.dst.pose].name : null, pieces: S.pieces.length };
    if (c.wLayers) meta.layers = c.layers;
    Object.assign(meta, mapMeta(c));
    meta.palette = pal ? pal.colors.map(hexOf) : null;
    meta.animations = [];
    const qcPivots = new Set();
    const DIRN = DIR_NAMES[c.dirs];
    let doneB = 0;
    for (const r of R) {
      const { a, L, ts, cell } = r, N = ts.length;
      const cols = vm ? Math.min(N, c.cols || Math.max(1, Math.floor(4096 / cell.w), Math.ceil(N * cell.h / 16384))) : N, rows = vm ? Math.ceil(N / cols) : c.dirs;
      const sheet = mkCanvas(cols * cell.w, rows * cell.h), sx = sheet.getContext('2d');
      const pivot = { x: L.pivotX - cell.x, y: L.pivotY - cell.y };
      const am = { name: a.name, sheet: `${a.slug}.png`, loop: a.loop, rootMotion: a.mode === 'auto' ? autoMode(a) : a.mode, frameCount: N, directionCount: c.dirs,
        durationMs: +(a.raw.duration * 1000).toFixed(2), frameDurationMs: +r.ms.toFixed(3), fps: +(1000 / r.ms).toFixed(3),
        frameWidth: cell.w, frameHeight: cell.h, pivot, sheetWidth: sheet.width, sheetHeight: sheet.height };
      if (vm) Object.assign(am, { sheetColumns: cols, sheetRows: rows, order: 'left to right, then down', screenOffset: { x: cell.x, y: cell.y } });
      else Object.assign(am, { worldUnitsPerPixel: +(L.wpp / c.ps).toPrecision(6), rows: 'directions', columns: 'frames' });
      if (c.fx) am.effect = a.fx; if (c.dst) am.variation = a.sim;
      am.frames = [];
      const extra = {}, steady = Array.from({ length: c.dirs }, () => ({ main: {}, layers: {} })), mine = [];
      qcPivots.add(L.pivotX + ',' + L.pivotY);
      let clipped = [], empty = [], topped = [], grounded = false, maxJump = 0, maxDrift = 0, lowMin = Infinity, lowMax = -Infinity, floatPx = Infinity;
      const gifFrames = [];
      if (csx) {
        csx.fillStyle = '#e4e4ea'; csx.font = '12px Determination, sans-serif';
        csx.fillText(`${a.name}  -  ${N} frames${vm ? '' : ` x ${c.dirs} dirs`}, ${r.ms.toFixed(0)} ms/frame${a.loop ? ', loop' : ''}`, 8, csY + 18);
        csY += headH;
      }
      for (let f = 0; f < N; f++) {
        gx.fillStyle = '#2a2a33'; gx.fillRect(0, 0, gcv.width, gcv.height);
        gx.imageSmoothingEnabled = !c.pixel;
        for (let d = 0; d < c.dirs; d++) {
          const base = unpackAll(r.bases[d][f]), fin = finishFrame(base, pal, c, { key: keyOf(r, d, f), steady: steady[d].main }), more = extraPics(base, fin, pal, c, steady[d].layers);
          const X = (vm ? f % cols : f) * cell.w, Y = (vm ? Math.floor(f / cols) : d) * cell.h;
          sx.drawImage(fin.canvas, cell.x, cell.y, cell.w, cell.h, X, Y, cell.w, cell.h);
          const file = `frames/${a.slug}/${vm ? a.slug : DIRN[d]}_${pad3(f)}.png`;
          for (const [k, cv] of Object.entries(more)) { if (!extra[k]) extra[k] = mkCanvas(sheet.width, sheet.height); extra[k].getContext('2d').drawImage(cv, cell.x, cell.y, cell.w, cell.h, X, Y, cell.w, cell.h); }
          const cut = s => { if (cell === full) return s; const cv = mkCanvas(cell.w, cell.h); cv.getContext('2d').drawImage(s, -cell.x, -cell.y); return cv; };
          if (c.wFrames) await out.write(root + file, await canvasBlob(cut(fin.canvas)));
          if (wantFiles) { const tag = c.dirs > 1 ? `${a.slug}_${DIRN[d]}` : a.slug; mine.push({ d, name: `${tag}_${pad3(f)}`, tag, loop: a.loop, ms: r.ms, cv: cut(fin.canvas), maps: each(more, cut), sheet: am.sheet, normalSheet: more.normal ? `${a.slug}_normal.png` : '', x: X, y: Y, w: cell.w, h: cell.h, pivot }); }
          const fm = { frame: f, timeMs: +(ts[f] * 1000).toFixed(3), durationMs: +r.ms.toFixed(3), x: X, y: Y, w: cell.w, h: cell.h, pivot, file: c.wFrames ? file : undefined };
          if (vm) {
            const mk = r.marks[f]; fm.screenX = cell.x; fm.screenY = cell.y;
            if (mk.muzzle) fm.muzzle = mk.muzzle; // in screen pixels, like screenX/screenY
            if (mk.eject) fm.eject = mk.eject;
            if (mk.flash) fm.muzzleFlash = true;
            am.frames.push(fm);
          } else am.frames.push({ direction: DIRN[d], directionIndex: d, ...fm });
          // QC: clipping / empty / ground contact
          const im = fin.img, w = im.width, h = im.height, dd = im.data;
          let any = false, edge = false, low = -1, top = false;
          for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (dd[(y * w + x) * 4 + 3] > 8) { any = true; low = y; if (y === 0) top = true; if (x === 0 || y === 0 || x === w - 1 || y === h - 1) edge = true; }
          const id = vm ? `#${f}` : `${DIRN[d]}#${f}`;
          if (!any) empty.push(id);
          if (vm ? top && !r.marks[f].flash : edge) clipped.push(id);
          if (low === h - 1) grounded = true;
          if (any) { const lowPx = (low + 1) * c.ps; lowMin = Math.min(lowMin, lowPx); lowMax = Math.max(lowMax, lowPx); floatPx = Math.min(floatPx, L.pivotY - lowPx); }
          // QC: positioning
          const hp = r.hips[d][f];
          if (hp) {
            maxDrift = Math.max(maxDrift, Math.hypot(hp.x - L.pivotX, 0));
            const pf = f > 0 ? r.hips[d][f - 1] : (a.loop && N > 2 ? r.hips[d][N - 1] : null);
            if (pf) maxJump = Math.max(maxJump, Math.hypot(hp.x - pf.x, hp.y - pf.y));
          }
          // contact sheet
          if (csx) {
            const cx = vm ? f % perRow : f, cy = vm ? Math.floor(f / perRow) : d;
            const tx = labelW + cx * tw, ty = csY + cy * thH;
            csx.fillStyle = (cy + cx) % 2 ? '#202028' : '#25252e'; csx.fillRect(tx, ty, tw, thH);
            csx.drawImage(fin.canvas, tx, ty, tw, thH);
            const kx = tw / c.w, ky = thH / c.h, mark = vm ? r.marks[f].muzzle : { x: L.pivotX, y: L.pivotY };
            if (mark && mark.x >= 0 && mark.x <= c.w && mark.y >= 0 && mark.y <= c.h) {
              csx.strokeStyle = '#3fc8e0'; csx.beginPath();
              csx.moveTo(tx + mark.x * kx - 3, ty + mark.y * ky + 0.5); csx.lineTo(tx + mark.x * kx + 4, ty + mark.y * ky + 0.5);
              csx.moveTo(tx + mark.x * kx + 0.5, ty + mark.y * ky - 3); csx.lineTo(tx + mark.x * kx + 0.5, ty + mark.y * ky + 4); csx.stroke();
            }
            if (vm ? !any : edge || !any) { csx.strokeStyle = '#ff4040'; csx.lineWidth = 2; csx.strokeRect(tx + 1, ty + 1, tw - 2, thH - 2); csx.lineWidth = 1; }
            if (cx === 0) { csx.fillStyle = '#8a8a99'; csx.font = '12px Determination, sans-serif'; csx.fillText(vm ? '#' + f : DIRN[d], 8, ty + thH / 2 + 4); }
          }
          // gif cell
          gx.drawImage(fin.canvas, (d % gcols) * gw, Math.floor(d / gcols) * gh, gw, gh);
          if (++doneB % 8 === 0) { setProgress(0.6 + 0.3 * doneB / totalRenders, `Writing ${a.name} ...`); await yieldUI(); }
        }
        gx.fillStyle = '#8a8a99'; gx.font = '12px Determination, sans-serif'; gx.fillText(`${a.name} ${f + 1}/${N}`, 3, gcv.height - 4);
        gifFrames.push({ img: gx.getImageData(0, 0, gcv.width, gcv.height), delayMs: r.ms });
      }
      if (csx) csY += rowsOf(r) * thH + 10;
      await out.write(root + am.sheet, await canvasBlob(sheet));
      if (Object.keys(extra).length) { am.extraSheets = {}; for (const [k, cv] of Object.entries(extra)) { am.extraSheets[k] = `${a.slug}_${k}.png`; await out.write(root + am.extraSheets[k], await canvasBlob(cv)); } }
      engineFrames.push(...mine.sort((x, y) => x.d - y.d)); // sort keeps the frame order inside a direction
      meta.animations.push(am);
      // per-animation QC summary
      const list = l => `${l.slice(0, 8).join(', ')}${l.length > 8 ? ' ...' : ''}`;
      if (empty.length) {
        const leaving = empty.length < N * c.dirs && (puffs || vm && (a.proc || /draw|holster/i.test(a.name))); // a gun may start or end off screen here, smoke may be gone
        (leaving ? qc.info : qc.errors).push(`${a.name}: ${empty.length} empty frame(s): ${list(empty)}`);
      }
      if (vm) {
        if (clipped.length) qc.warnings.push(`${a.name}: ${clipped.length} frame(s) run off the top of the screen: ${list(clipped)}. Lower the gun or raise the FOV.`);
        else qc.passed.push(`${a.name}: nothing cut off at the top of the screen`);
        if (!grounded && empty.length < N) qc.warnings.push(`${a.name}: never reaches the bottom of the screen, so the cut end of the arms or stock may show.`);
        const mz = r.marks.map(m => m.muzzle).filter(Boolean);
        if (mz.length) { const xs = mz.map(p => p.x), ys = mz.map(p => p.y); qc.info.push(`${a.name}: muzzle moves x=${Math.min(...xs).toFixed(0)}..${Math.max(...xs).toFixed(0)}, y=${Math.min(...ys).toFixed(0)}..${Math.max(...ys).toFixed(0)}`); }
        if (cell !== full) qc.info.push(`${a.name}: trimmed to ${cell.w}x${cell.h} at screen (${cell.x}, ${cell.y})`);
      } else {
        const jumpLimit = Math.max(2, c.res * 0.04);
        if (clipped.length) qc.errors.push(`${a.name}: ${clipped.length} frame(s) touch the sprite edge (clipped): ${list(clipped)}. Lower the zoom or raise the padding.`);
        else qc.passed.push(`${a.name}: no clipped frames`);
        if (hipBone) {
          if (maxJump > jumpLimit) qc.warnings.push(`${a.name}: root bone jumps up to ${maxJump.toFixed(1)}px between consecutive frames${am.rootMotion === 'off' ? ' (root motion is on; set Root motion to "remove drift" or "lock")' : ''}.`);
          else qc.passed.push(`${a.name}: positioning stable (max root step ${maxJump.toFixed(1)}px, max offset from pivot ${maxDrift.toFixed(1)}px)`);
        }
        if (isFinite(lowMin) && !puffs) {
          qc.info.push(`${a.name}: lowest opaque pixel y=${lowMin}..${lowMax} (pivot y=${L.pivotY})`);
          if (floatPx > c.res * 0.06) qc.warnings.push(`${a.name}: character never reaches the ground line, floats ${floatPx}px above the pivot in every frame.`);
        }
      }
      if (c.wGifs) { const g = makeGif(gifFrames); if (g) await out.write(root + `previews/${a.slug}.gif`, g); }
      const reps = a.loop ? Math.max(1, Math.ceil(1500 / (r.ms * N))) : 1;
      for (let k = 0; k < Math.min(reps, 3); k++) allGif.push(...gifFrames);
      if (!a.loop && gifFrames.length) allGif.push({ img: gifFrames[gifFrames.length - 1].img, delayMs: 500 });
    }
    if (debris) { // one row per piece, biggest first
      const { d, rows, list } = debris, max = Math.floor(16384 / d.h), per = Math.ceil(rows.length / max), sheets = {}, W = d.w * c.debris; if (per * W > 16384) throw new Error('the debris sheet would be too large. Use fewer pieces, fewer frames per turn or a smaller sprite size.');
      const put = (k, cv, x, y) => { if (!sheets[k]) sheets[k] = mkCanvas(W * per, Math.min(rows.length, max) * d.h); sheets[k].getContext('2d').drawImage(cv, x, y); }, pieces = [];
      rows.forEach((row, i) => { const x0 = Math.floor(i / max) * W, y = i % max * d.h, st = {}; pieces.push({ index: i, x: x0, y, radiusPx: +(list[i].r / shared.wpp * c.ps).toFixed(1) });
        row.forEach((base, k) => { const fin = finishFrame(base, pal, d, { steady: st }), more = extraPics(base, fin, pal, d); put('', fin.canvas, x0 + k * d.w, y); for (const [q, cv] of Object.entries(more)) put('_' + q, cv, x0 + k * d.w, y);
          if (wantFiles) engineFrames.push({ name: `piece_${pad3(i)}_${pad3(k)}`, tag: 'piece_' + pad3(i), loop: true, ms: 60, cv: fin.canvas, maps: more, sheet: 'debris.png', normalSheet: more.normal ? 'debris_normal.png' : '', x: x0 + k * d.w, y, w: d.w, h: d.h, pivot: { x: d.w / 2, y: d.h / 2 } }); }); });
      for (const [k, cv] of Object.entries(sheets)) await out.write(root + `debris${k}.png`, await canvasBlob(cv));
      meta.debris = { sheet: 'debris.png', frameWidth: d.w, frameHeight: d.h, framesPerTurn: c.debris, rows: 'pieces, biggest first', columns: 'one full turn', pieces };
      const tiny = Math.min(200, S.pieces.length) - list.length; if (tiny > 0) qc.info.push(`${tiny} piece(s) are smaller than 2 pixels and are not in the debris sheet`);
    }
    if (wantFiles) { setProgress(0.9, 'Writing engine files ...'); await yieldUI(); meta.engineFiles = await writeEngines(out, root, charSlug, c, engineFrames); }
    // global QC
    const pv = [...qcPivots], count = meta.animations.reduce((s, m) => s + m.frames.length, 0);
    if (vm) qc.passed.push(`All ${count} frames share one ${c.w}x${c.h} screen, so animations can be swapped without the gun jumping`);
    else if (pv.length === 1) qc.passed.push(`All ${count} frames are ${c.res}x${c.res} with pivot (${pv[0]})`);
    else qc.warnings.push(`Pivots differ between animations (per-animation framing): ${pv.join(' | ')}`);
    setProgress(0.92, 'Writing previews ...'); await yieldUI();
    if (allGif.length) { const g = makeGif(allGif); if (g) await out.write(root + 'preview.gif', g); }
    if (cs) await out.write(root + 'contact_sheet.png', await canvasBlob(cs));
    meta.qc = qc;
    await out.write(root + 'metadata.json', JSON.stringify(meta, null, 2));
    const rep = [`gg3d22d QC report - ${charName} - ${meta.created}`, ''];
    for (const [k, tag] of [['errors', '[ERROR] '], ['warnings', '[WARN]  '], ['passed', '[OK]    '], ['info', '[INFO]  ']]) for (const e of qc[k]) rep.push(tag + e);
    await out.write(root + 'qc_report.txt', rep.join('\n') + '\n');
    const zipName = `${charSlug}_${vm ? 'viewmodel' : 'sprites'}.zip`;
    if (zip) { setProgress(0.97, 'Zipping ...'); await yieldUI(); await api('write?path=' + encodeURIComponent(zipName), buildZip(out.files)); }
    log(`QC for ${charName}:`, 'head');
    for (const e of qc.errors) log('ERROR  ' + e, 'err');
    for (const e of qc.warnings) log('WARN   ' + e, 'warn');
    for (const e of qc.passed) log('OK     ' + e, 'ok');
    for (const e of qc.info) log('info   ' + e);
    log(`Done in ${((performance.now() - t0) / 1000).toFixed(1)}s -> ${zip ? zipName : root}`, 'ok');
    setProgress(1, `Done: ${R.length} sheet(s) in ${zip ? zipName : root}`);
    return { root: zip ? '' : root, meta };
  } catch (e) {
    log('Bake failed: ' + e.message, 'err'); console.error(e); setProgress(0, 'Failed: ' + e.message);
    return null;
  } finally { flags.baking = false; }
}
