// The light box: extra lights, placed by hand in a small 3D view around the model. Every tab has its own set.
// A light is { type: point|spot|sun, x, y, z, color, power, cone, on }. Positions are % of the box, which is two
// model sizes wide and centered on the model: x = right, y = up, z = toward the viewer. Lights stay with the box while the model turns.
import * as THREE from 'three';
import { $, S, WS, scene, renderer, flags, clamp, log, D2R } from './state.js';
import { vmPlace } from './viewmodel.js';
import { drawn } from './look.js';

export const MAX_LIGHTS = 12;
const NAMES = { point: 'Point', spot: 'Spot', sun: 'Sun' };
const SPOTS = [[60, 60, 60], [-65, 30, 50], [50, 40, -70], [-50, 70, -50], [0, -60, 60], [0, 85, 0]];
// three.js caps point lights closer than 0.1 units, which is most of the way across a gun modeled in meters
THREE.ShaderChunk.lights_pars_begin = THREE.ShaderChunk.lights_pars_begin.replace('max( pow( lightDistance, decayExponent ), 0.01 )', 'max( pow( lightDistance, decayExponent ), 1e-12 )');

// ---------------------------------------------------------------- the lights in the scene
// Where the box sits in the world: center, model size, and half the box width.
export function frameOf(c) {
  const C = new THREE.Vector3(); let U = 1;
  if (c.inv) U = S.radius * 2;
  else if (c.por) U = (c.cropH || S.height) * 0.6; // around the head, which sits at the origin
  else if (!c.vm) { C.y = S.height / 2; U = S.radius / 1.5; }
  else if (S.vm) {
    const m = c.mirror ? -1 : 1, v = S.vm, k = v.size / 100;
    if (S.isChar) { U = v.charSize * 0.5; C.set(0.06 * m, -0.085, -0.27).multiplyScalar(v.charSize); } // around the hands, not the hidden body
    else { U = v.size * c.scale; C.set(m * (v.ctr.x + c.ox * k), v.ctr.y + c.oy * k, v.ctr.z - c.oz * k); }
  }
  return { C, U, H: U };
}
const pool = [], make = { point: () => new THREE.PointLight(), spot: () => new THREE.SpotLight(), sun: () => new THREE.DirectionalLight() };
function drop(o) { if (o.target) o.target.removeFromParent(); o.removeFromParent(); o.dispose(); }
export function placeLights(c) {
  const { C, U, H } = frameOf(c);
  c.lights.forEach((l, i) => {
    let o = pool[i];
    if (!o || o.userData.type !== l.type) { if (o) drop(o); o = pool[i] = make[l.type](); o.userData.type = l.type; scene.add(o); if (o.target) scene.add(o.target); }
    o.position.set(l.x, l.y, l.z).multiplyScalar(H / 100).add(C); o.color.set(l.color);
    if (o.target) o.target.position.copy(C);
    o.intensity = l.type === 'sun' ? l.power : l.power * U * U; // same brightness whatever units the model uses
    if (l.type === 'spot') { o.angle = l.cone / 2 * D2R; o.penumbra = 0.4; }
  });
  while (pool.length > c.lights.length) drop(pool.pop());
}

// ---------------------------------------------------------------- data
const num = (v, a, b, d) => isFinite(+v) ? clamp(+v, a, b) : d;
export function cleanLights(list) { // whatever settings.json holds -> valid lights
  return (Array.isArray(list) ? list : []).filter(l => l && NAMES[l.type]).slice(0, MAX_LIGHTS).map(l => ({
    type: l.type, x: num(l.x, -100, 100, 0), y: num(l.y, -100, 100, 0), z: num(l.z, -100, 100, 0), color: /^#[0-9a-f]{6}$/i.test(l.color) ? l.color : '#ffffff',
    power: num(l.power, 0, 50, 4), cone: num(l.cone, 5, 170, 50), on: l.on !== false,
  }));
}
let hooks = null; // { changed(), setKey(angle) }
export function addLight(type) {
  if (S.lights.length >= MAX_LIGHTS) { log(`${MAX_LIGHTS} lights is the limit.`, 'warn'); return; }
  const [x, y, z] = SPOTS[S.lights.length % SPOTS.length];
  S.lights.push({ type, x, y, z, color: '#ffffff', power: type === 'sun' ? 2 : 4, cone: 50, on: true });
  S.lightSel = S.lights.length - 1; refreshLights(); hooks.changed();
}

// ---------------------------------------------------------------- the 3D box
const cam = new THREE.PerspectiveCamera(32, 1, 0.1, 100), view = { yaw: -32, pitch: 22 }, snap = document.createElement('canvas');
let box = { C: new THREE.Vector3(), H: 1 };
const _v = new THREE.Vector3();
const project = (x, y, z) => { _v.set(x, y, z).multiplyScalar(box.H).add(box.C).project(cam); return [(_v.x + 1) / 2 * snap.width, (1 - _v.y) / 2 * snap.height, _v.z]; };
const keyPos = () => { const a = +$('keyAngle').value * D2R; return [Math.sin(a) * 0.55, 0.77, Math.cos(a) * 0.55]; };
const handles = () => [...S.lights.map((l, i) => ({ id: i, p: [l.x / 100, l.y / 100, l.z / 100], l })), ...(+$('keyI').value > 0 ? [{ id: 'key', p: keyPos() }] : [])];

function renderModel(c, W, H) { // the model as currently posed and lit, seen by the box camera, drawn in a corner of the shared renderer
  const dom = renderer.domElement;
  if (dom.width < W || dom.height < H) renderer.setSize(Math.max(W, dom.width), Math.max(H, dom.height), false);
  placeLights(c); if (c.vm) vmPlace(); else if (!c.inv) S.pivot.rotation.y = c.facing * D2R;
  scene.updateMatrixWorld(true);
  renderer.setViewport(0, 0, W, H); renderer.setScissor(0, 0, W, H); renderer.setScissorTest(true);
  renderer.render(scene, cam);
  renderer.setScissorTest(false); renderer.setViewport(0, 0, dom.width, dom.height);
  if (c.vm) S.pivot.matrix.identity(); else S.pivot.rotation.y = 0;
  const x = snap.getContext('2d'); x.clearRect(0, 0, W, H); x.drawImage(dom, 0, dom.height - H, W, H, 0, 0, W, H);
}
export function drawBox() {
  const cv = $('lbox'), dpr = window.devicePixelRatio || 1; if (!cv.clientWidth) return;
  const W = Math.round(cv.clientWidth * dpr), H = Math.round(cv.clientHeight * dpr);
  if (cv.width !== W || cv.height !== H) { cv.width = W; cv.height = H; }
  if (snap.width !== W || snap.height !== H) { snap.width = W; snap.height = H; }
  const c = S.P.c, live = !!(S.P.finals && S.model && c);
  if (!flags.baking) box = live ? frameOf(c) : { C: new THREE.Vector3(), H: 1 };
  const a = view.yaw * D2R, p = view.pitch * D2R;
  cam.aspect = W / H; cam.near = box.H * 0.5; cam.far = box.H * 14; cam.updateProjectionMatrix();
  cam.up.set(0, 1, 0); if (Math.abs(view.pitch) > 89) cam.up.set(-Math.sin(a), 0, -Math.cos(a)).multiplyScalar(Math.sign(p));
  cam.position.set(Math.sin(a) * Math.cos(p), Math.sin(p), Math.cos(a) * Math.cos(p)).multiplyScalar(box.H * 6.2 / Math.min(1, cam.aspect)).add(box.C);
  cam.lookAt(box.C); cam.updateMatrixWorld(true);

  const x = cv.getContext('2d'), css = getComputedStyle(document.documentElement), acc = css.getPropertyValue('--acct').trim(), grid = css.getPropertyValue('--line').trim();
  x.fillStyle = drawn.field; x.fillRect(0, 0, W, H); x.lineWidth = Math.max(1, Math.round(dpr)); x.font = `12px ${drawn.font}`;
  const line = (A, B, col) => { const s = project(...A), e = project(...B); x.strokeStyle = col; x.beginPath(); x.moveTo(s[0], s[1]); x.lineTo(e[0], e[1]); x.stroke(); };
  for (let i = -1; i <= 1.001; i += 0.25) { line([i, -1, -1], [i, -1, 1], grid); line([-1, -1, i], [1, -1, i], grid); }
  for (const i of [-1, 1]) for (const j of [-1, 1]) { line([i, j, -1], [i, j, 1], drawn.dim); line([-1, i, j], [1, i, j], drawn.dim); line([i, -1, j], [i, 1, j], drawn.dim); }
  if (live) { if (!flags.baking) renderModel(c, W, H); x.drawImage(snap, 0, 0); }

  // where the sprite is seen from
  const eye = !live || c.inv ? new THREE.Vector3(0, 0, 1) : c.vm ? box.C.clone().negate().divideScalar(box.H) : new THREE.Vector3(0, Math.sin(c.elev * D2R), Math.cos(c.elev * D2R));
  eye.divideScalar(Math.max(1, Math.abs(eye.x), Math.abs(eye.y), Math.abs(eye.z)));
  const tag = (t, px, py, col) => { const w = x.measureText(t).width; px = clamp(px, 2, W - w - 2); py = clamp(py, 11, H - 3); x.fillStyle = drawn.field; x.fillRect(px - 2, py - 10, w + 4, 13); x.fillStyle = col; x.fillText(t, px, py); };
  const [ex, ey] = project(eye.x, eye.y, eye.z); x.strokeStyle = drawn.dim; x.strokeRect(Math.round(ex) - 4.5, Math.round(ey) - 3.5, 9, 7); tag('camera', ex + 9, ey + 4, drawn.dim);

  for (const h of handles().sort((m, n) => project(...n.p)[2] - project(...m.p)[2])) {
    const on = h.id === 'key' || h.l.on, sel = h.id === S.lightSel, col = sel ? acc : drawn.dim, [px, py] = project(...h.p), r = Math.round((sel ? 5 : 4) * dpr);
    x.globalAlpha = on ? 1 : 0.4;
    line(h.p, [h.p[0], -1, h.p[2]], col); // a plumb line shows how deep and how high it is
    const f = 0.06; line([h.p[0] - f, -1, h.p[2]], [h.p[0] + f, -1, h.p[2]], col); line([h.p[0], -1, h.p[2] - f], [h.p[0], -1, h.p[2] + f], col);
    if (h.id === 'key' || h.l.type !== 'point') { x.setLineDash([3, 3]); line(h.p, [0, 0, 0], col); x.setLineDash([]); }
    x.fillStyle = h.l ? h.l.color : '#ffffff'; x.fillRect(Math.round(px) - r, Math.round(py) - r, r * 2 + 1, r * 2 + 1);
    x.strokeStyle = col; x.strokeRect(Math.round(px) - r - 1.5, Math.round(py) - r - 1.5, r * 2 + 4, r * 2 + 4);
    tag(h.id === 'key' ? 'key' : String(h.id + 1), px + r + 6, py + 4, col);
    x.globalAlpha = 1;
  }
}
// client position of a handle; the self test uses it to drag one
export function handleAt(id) { const h = handles().find(k => k.id === id), r = $('lbox').getBoundingClientRect(), [px, py] = project(...h.p); return { x: r.left + px * r.width / snap.width, y: r.top + py * r.height / snap.height }; }

// ---------------------------------------------------------------- list and fields
const sel = () => S.lights[S.lightSel];
function syncFields() {
  const l = sel(); $('lightProps').hidden = !l; if (!l) return;
  $('ltType').value = l.type; for (const k of ['x', 'y', 'z']) $('lt' + k.toUpperCase()).value = Math.round(l[k]);
  $('ltPower').value = $('ltPowerR').value = l.power; $('ltCone').value = l.cone; $('ltConeRow').hidden = l.type !== 'spot';
}
function pickLight(i) { S.lightSel = i; $('lightList').querySelectorAll('.pick').forEach((b, k) => b.classList.toggle('on', k === i)); syncFields(); drawBox(); }
export function refreshLights() {
  $('lightList').replaceChildren(...S.lights.map((l, i) => {
    const row = document.createElement('div'), on = document.createElement('input'), col = document.createElement('input'), b = document.createElement('button'), del = document.createElement('button');
    row.className = 'row'; on.type = 'checkbox'; on.checked = l.on; on.title = 'On / off'; on.onchange = () => { l.on = on.checked; hooks.changed(); };
    col.type = 'color'; col.value = l.color; col.title = 'Color'; col.oninput = () => { l.color = col.value; hooks.changed(); };
    b.className = 'pick' + (i === S.lightSel ? ' on' : ''); b.textContent = `${i + 1}  ${NAMES[l.type]}`; b.onclick = () => pickLight(i);
    del.textContent = 'x'; del.title = 'Remove'; del.onclick = () => { S.lights.splice(i, 1); S.lightSel = Math.min(S.lightSel > i ? S.lightSel - 1 : S.lightSel, S.lights.length - 1); refreshLights(); hooks.changed(); };
    row.append(on, col, b, del); return row;
  }));
  syncFields(); drawBox();
}

export function initLights(h) {
  hooks = h; const cv = $('lbox'); let drag = null;
  document.querySelectorAll('[data-light]').forEach(b => { b.onclick = () => addLight(b.dataset.light); });
  document.querySelectorAll('[data-view]').forEach(b => { b.onclick = () => { [view.yaw, view.pitch] = b.dataset.view.split(',').map(Number); drawBox(); }; });
  $('ltType').oninput = () => { sel().type = $('ltType').value; refreshLights(); hooks.changed(); };
  const field = (id, key, a, b) => $(id).addEventListener('input', () => { const l = sel(), v = parseFloat($(id).value); if (!l || !isFinite(v)) return; l[key] = clamp(v, a, b); hooks.changed(); });
  for (const k of ['x', 'y', 'z']) field('lt' + k.toUpperCase(), k, -100, 100);
  field('ltPower', 'power', 0, 50); field('ltPowerR', 'power', 0, 50); field('ltCone', 'cone', 5, 170);
  $('ltPowerR').addEventListener('input', () => { $('ltPower').value = $('ltPowerR').value; }); $('ltPower').addEventListener('input', () => { $('ltPowerR').value = $('ltPower').value; });
  for (const id of ['ltX', 'ltY', 'ltZ', 'ltPower', 'ltCone']) $(id).addEventListener('change', syncFields); // show the limited value once typing is done
  $('ltShare').onclick = () => { for (const w of Object.values(WS)) if (w !== S) { w.lights = S.lights.map(l => ({ ...l })); w.lightSel = S.lightSel; } hooks.changed(); log(`The other tabs now use these ${S.lights.length} light(s) instead of their own.`); };

  cv.addEventListener('pointerdown', e => {
    let hit = null, best = 14;
    for (const k of handles()) { const q = handleAt(k.id), d = Math.hypot(q.x - e.clientX, q.y - e.clientY); if (d < best) { best = d; hit = k; } }
    drag = { x: e.clientX, y: e.clientY, id: hit ? hit.id : null, p: hit && new THREE.Vector3(...hit.p) };
    if (hit) pickLight(hit.id); cv.setPointerCapture(e.pointerId);
  });
  cv.addEventListener('pointermove', e => {
    if (!drag) return;
    const dx = e.clientX - drag.x, dy = e.clientY - drag.y, r = cv.getBoundingClientRect(); drag.x = e.clientX; drag.y = e.clientY;
    if (!drag.p) { view.yaw = (view.yaw - dx * 0.6) % 360; view.pitch = clamp(view.pitch + dy * 0.6, -90, 90); drawBox(); return; }
    // move in the plane of the screen (exactly under the pointer); with Shift, toward or away from the viewer
    const fwd = cam.getWorldDirection(new THREE.Vector3()), P = drag.p;
    const depth = P.clone().multiplyScalar(box.H).add(box.C).sub(cam.position).dot(fwd) / box.H, k = 2 * depth * Math.tan(cam.fov * D2R / 2) / r.height;
    if (e.shiftKey) P.addScaledVector(fwd, -dy * k);
    else P.addScaledVector(_v.setFromMatrixColumn(cam.matrixWorld, 0), dx * k).addScaledVector(_v.setFromMatrixColumn(cam.matrixWorld, 1), -dy * k);
    flags.fast = true;
    if (drag.id === 'key') { if (Math.hypot(P.x, P.z) > 0.02) hooks.setKey(Math.round(Math.atan2(P.x, P.z) / D2R)); }
    else { const l = S.lights[drag.id]; if (!l) { drag = null; flags.fast = false; return; } for (const q of ['x', 'y', 'z']) l[q] = +(clamp(P[q], -1, 1) * 100).toFixed(1); syncFields(); }
    drawBox(); hooks.changed();
  });
  for (const t of ['pointerup', 'pointercancel']) cv.addEventListener(t, () => { if (!drag) return; const moved = flags.fast; drag = null; flags.fast = false; if (moved) hooks.changed(); });
}
