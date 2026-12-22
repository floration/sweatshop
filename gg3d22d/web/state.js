// Shared state: one workspace per tab ("main", "vm" and "inv"), each with its own model,
// animations, settings and preview. `S` always points at the active one.
import * as THREE from 'three';
import { PALETTES } from './palettes.js';
import { POST } from './post.js';

export const $ = id => document.getElementById(id);
export const D2R = Math.PI / 180;
export const slug = s => (s || 'x').trim().replace(/\.[^.]+$/, '').replace(/[^\w\-]+/g, '_').replace(/^_+|_+$/g, '') || 'x';
export const pad3 = n => String(n).padStart(3, '0');
export const clamp = (v, a, b) => Math.min(b, Math.max(a, v));
export function log(msg, cls = '') { const d = document.createElement('div'); d.className = cls; d.textContent = msg; $('log').appendChild(d); $('log').scrollTop = 1e9; }
// a message round trip instead of setTimeout, so bakes keep full speed while the window is minimized
const chan = new MessageChannel(), waiting = [];
chan.port1.onmessage = () => waiting.shift()();
export const yieldUI = () => new Promise(r => { waiting.push(r); chan.port2.postMessage(0); });

export const DIR_NAMES = {
  1: ['view'],
  4: ['S', 'E', 'N', 'W'],
  8: ['S', 'SE', 'E', 'NE', 'N', 'NW', 'W', 'SW'],
  16: ['S', 'SSE', 'SE', 'ESE', 'E', 'ENE', 'NE', 'NNE', 'N', 'NNW', 'NW', 'WNW', 'W', 'WSW', 'SW', 'SSW'],
  32: ['S', 'SbE', 'SSE', 'SEbS', 'SE', 'SEbE', 'ESE', 'EbS', 'E', 'EbN', 'ENE', 'NEbE', 'NE', 'NEbN', 'NNE', 'NbE',
       'N', 'NbW', 'NNW', 'NWbN', 'NW', 'NWbW', 'WNW', 'WbN', 'W', 'WbS', 'WSW', 'SWbW', 'SW', 'SWbS', 'SSW', 'SbW'],
};
export const EXPECTED = { main: ['idle', 'walk', 'run', 'attack', 'cast', 'hit', 'death'], vm: ['idle', 'fire', 'reload', 'draw', 'holster'] };
const NAME_KEYS = {
  main: ['idle', 'walk', 'run', 'attack', 'cast', 'hit', 'death', 'die', 'crouch', 'jump', 'block', 'fall', 'dodge', 'roll', 'kick', 'slash', 'spell', 'taunt', 'victory', 'strafe'],
  vm: ['idle', 'reload', 'fire', 'shoot', 'holster', 'unequip', 'draw', 'equip', 'inspect', 'melee', 'stab', 'slash', 'throw', 'aim', 'sprint', 'walk', 'run', 'attack'],
};
const RENAME = { die: 'death', shoot: 'fire', unequip: 'holster', equip: 'draw' };
export function guessName(base, used) {
  const l = base.toLowerCase();
  let n = NAME_KEYS[S.id].find(k => l.includes(k));
  if (S.id === 'vm' || n === 'die') n = RENAME[n] || n;
  if (!n) n = slug(base).toLowerCase();
  let c = n, i = 2; while (used.has(c)) c = n + '_' + i++;
  used.add(c); return c;
}

// ---------------------------------------------------------------- three.js scene
export const renderer = new THREE.WebGLRenderer({ antialias: true, alpha: true, preserveDrawingBuffer: true });
renderer.setPixelRatio(1);
renderer.setClearColor(0x000000, 0);
export const scene = new THREE.Scene();

function makeWS(id) {
  const pivot = new THREE.Group(), offset = new THREE.Group(); // pivot: spins per direction (main) or holds the view matrix (vm)
  pivot.add(offset); if (id === 'vm') pivot.matrixAutoUpdate = false;
  return {
    id, pivot, offset, values: {},
    model: null, modelVersion: 0, mixer: null, rest: [], nodeNames: new Map(), nodeNorm: new Map(), rootBone: null,
    rootParentInv: null, rootUp: new THREE.Vector3(0, 1, 0), rootRest: new THREE.Vector3(), skin: [], pts: null,
    height: 1, radius: 1, origMat: new Map(), matCache: new Map(), shadeKey: '', info: '',
    anims: [], animId: 0, curClip: null, curAction: null, extra: new Map(), framing: null, framingKey: '', poseTime: 0,
    collapse: new Set(), hideBones: new Set(), weapon: null, hold: null, weaponAuto: 1, weaponLen: 1, vm: null, vmKey: '',
    lights: [], lightSel: -1, // the light box, see lights.js
    items: [], // inventory items, see items.js
    places: new Map(), resKey: '', // viewmodels: gun placement per game resolution
    P: { playing: false, frame: 0, last: 0, finals: null, L: null, c: null },
  };
}
export const WS = { main: makeWS('main'), vm: makeWS('vm'), inv: makeWS('inv') };
export let S = WS.main;
scene.add(S.pivot);
export function setWS(id) { scene.remove(S.pivot); S = WS[id]; scene.add(S.pivot); }
export const flags = { baking: false, loading: 0, switching: false };

export function cfg() {
  const pixel = $('pixel').checked, vm = S.id === 'vm', num = (id, d = 0) => { const v = parseFloat($(id).value); return isFinite(v) ? v : d; };
  const fixedPalette = PALETTES.find(p => p.id === $('palette').value) || null;
  const c = {
    mode: S.id, vm,
    dirs: vm ? 1 : +$('dirs').value, elev: clamp(num('elev'), 0, 89), facing: num('facing'),
    framing: $('framing').value, padding: Math.max(0, num('padding')), zoom: Math.max(0.1, num('zoom', 1)),
    res: +$('res').value, ss: +$('ss').value, shading: $('shading').value,
    ambient: num('ambient'), key: num('keyI'), keyAngle: num('keyAngle'), reflect: num('reflect'), opaque: $('opaque').checked,
    post: $('ppOn').checked ? Object.fromEntries(POST.map(([id, , a, b, d]) => [id.slice(2), clamp(num(id, d), a, b)])) : null,
    lights: S.lights.filter(l => l.on).map(({ on, ...l }) => l),
    pixel, ps: pixel ? +$('ps').value : 1, down: $('down').value, hardAlpha: pixel && $('hardAlpha').checked,
    outline: pixel && $('outline').checked, outlineColor: $('outlineColor').value, fixedPalette, palette: fixedPalette ? fixedPalette.colors.length : +$('palette').value || 0,
    outDir: $('outDir').value.trim() || 'output', wFrames: $('wFrames').checked, wGifs: $('wGifs').checked, wContact: $('wContact').checked,
  };
  if (vm) Object.assign(c, {
    screenW: clamp(num('vmW', 640) | 0, 16, 3840), screenH: clamp(num('vmH', 480) | 0, 16, 3840), stretch: $('vmAspect').value === '43',
    fov: clamp(num('vmFov', 65), 10, 140), near: clamp(num('vmNear', 1), 0.01, 50), camNode: $('vmCam').value, follow: $('vmFollow').value,
    fwd: $('vmFwd').value, up: $('vmUp').value, hideCam: $('vmHideCam').checked,
    ox: num('vmX'), oy: num('vmY'), oz: num('vmZ'), rx: num('vmRX'), ry: num('vmRY'), rz: num('vmRZ'), scale: Math.max(0.01, num('vmScale', 1)), mirror: $('vmMirror').checked,
    wNode: $('wpNode').value, wx: num('wpX'), wy: num('wpY'), wz: num('wpZ'), wrx: num('wpRX'), wry: num('wpRY'), wrz: num('wpRZ'), wScale: Math.max(0.001, num('wpScale', 1)),
    muzzle: $('mzNode').value, mx: num('mzX'), my: num('mzY'), eject: $('ejNode').value,
    flash: $('mzFlash').value, flashSize: num('mzSize', 30), flashLight: num('mzLight', 3), flashColor: $('mzColor').value,
    trim: $('vmTrim').value, cols: Math.max(0, num('vmCols') | 0),
  });
  const inv = S.id === 'inv';
  if (inv) Object.assign(c, {
    inv, dirs: 1, elev: 0, screenW: clamp(num('ivW', 128) | 0, 8, 2048), screenH: clamp(num('ivH', 128) | 0, 8, 2048),
    rx: num('ivRX'), ry: num('ivRY'), rz: num('ivRZ'), ox: num('ivX'), oy: num('ivY'), zoom: clamp(num('ivZoom', 100), 5, 2000) / 100,
    pad: clamp(num('ivPad'), 0, 45), fit: $('ivFit').value, fov: clamp(num('ivFov'), 0, 120), cols: Math.max(0, num('ivCols') | 0),
  });
  const wide = vm || inv;
  c.aw = Math.max(4, Math.round((wide ? c.screenW : c.res) / c.ps)); c.ah = Math.max(4, Math.round((wide ? c.screenH : c.res) / c.ps));
  c.w = c.aw * c.ps; c.h = c.ah * c.ps;                      // final frame size, always a whole number of art pixels
  c.aspect = vm && c.stretch ? 4 / 3 : c.w / c.h;            // shape on the player's monitor
  return c;
}

// ---------------------------------------------------------------- native side (the exe serves this page and does the file work)
const token = new URLSearchParams(location.search).get('k') || '';
export async function api(path, body, method = 'POST') {
  const r = await fetch('/api/' + path, { method, body: method === 'GET' ? undefined : (body === undefined ? '' : body), headers: { 'X-Token': token } });
  if (!r.ok) throw new Error((await r.text()) || 'request failed: ' + path);
  return r;
}
export class DirOut { async write(path, data) { await api('write?path=' + encodeURIComponent(path), data); } }
