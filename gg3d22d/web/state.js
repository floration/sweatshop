// Shared state: one workspace per tab (see WS below), each with its own model,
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
  let n = (NAME_KEYS[S.id] || NAME_KEYS.main).find(k => l.includes(k));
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
    id, pivot, offset, values: {}, touchName: '',
    model: null, modelVersion: 0, mixer: null, rest: [], nodeNames: new Map(), nodeNorm: new Map(), rootBone: null,
    rootParentInv: null, rootUp: new THREE.Vector3(0, 1, 0), rootRest: new THREE.Vector3(), skin: [], pts: null,
    height: 1, radius: 1, origMat: new Map(), matCache: new Map(), shadeKey: '', info: '',
    anims: [], animId: 0, curClip: null, curAction: null, extra: new Map(), framing: null, framingKey: '', poseTime: 0,
    collapse: new Set(), hideBones: new Set(), weapon: null, hold: null, weaponAuto: 1, weaponLen: 1, vm: null, vmKey: '',
    lights: [], lightSel: -1, // the light box, see lights.js
    items: [], // inventory items, see items.js
    places: new Map(), resKey: '', // viewmodels: gun placement per game resolution
    gear: [], // main: worn extra models, see gear.js
    animNow: null, onPose: null, gather: null, // effects and destruction move their things through these hooks (rig.js calls them)
    poses: [], // portraits and destruction: clips to take one pose from
    exprs: [], exprSel: 0, face: null, faceKey: '', faceInfo: '', faceUndo: null, // see portrait.js
    src: null, srcAt: new THREE.Vector3(), srcVersion: 0, dstKey: '', dstCfg: null, pieces: null, box: null, // see fracture.js
    P: { playing: false, frame: 0, last: 0, finals: null, L: null, c: null },
  };
}
// main: characters, vm: viewmodels, inv: items, por: portraits, fx: effects, dst: destruction
export const WS = Object.fromEntries(['main', 'vm', 'inv', 'por', 'fx', 'dst'].map(id => [id, makeWS(id)]));
export let S = WS.main;
scene.add(S.pivot);
export function setWS(id) { scene.remove(S.pivot); S = WS[id]; scene.add(S.pivot); }
export const flags = { baking: false, loading: 0, switching: false, batch: false };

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
    selfShadow: $('selfSh').checked, outlineKind: $('outlineKind').value, inner: pixel ? clamp(num('inner'), 0, 100) : 0, clean: pixel ? clamp(num('clean') | 0, 0, 16) : 0, steady: pixel ? clamp(num('steady'), 0, 100) : 0,
    maps: [['n', 'mapN'], ['d', 'mapD'], ['e', 'mapE'], ['id', 'mapI']].filter(([, id]) => $(id).checked).map(([k]) => k), flipG: $('flipG').checked,
    layers: [], wLayers: $('wLayers').checked && (S.id === 'main' || vm), // the bake fills in the names
    engines: { atlas: $('enAtlas').checked, godot: $('enGodot').checked, unity: $('enUnity').checked, ase: $('enAse').checked }, shadow: null, backdrop: null,
  };
  const grounded = ['main', 'fx', 'dst'].includes(S.id); // only these stand on something a shadow can fall on
  if ($('shType').value !== 'off') c.shadow = { type: grounded ? $('shType').value : 'drop', out: $('shOut').value, len: clamp(num('shLen', 100), 0, 300), soft: clamp(num('shSoft', 30), 0, 100), alpha: clamp(num('shAlpha', 50), 0, 100), color: $('shColor').value };
  if (S.id === 'fx') c.fx = true;
  if (S.id === 'dst') { c.dst = {
    mode: $('dsMode').value, count: clamp(num('dsCount', 24) | 0, 2, 150), seed: num('dsSeed', 1) | 0, inner: $('dsInner').value, pose: +$('poseSel').value, poseT: clamp(num('poseT'), 0, 100),
    hx: num('dsHX'), hy: num('dsHY', 40), hz: num('dsHZ'), force: num('dsForce', 100), up: num('dsUp', 100), spin: num('dsSpin', 100), grav: num('dsGrav', 100), bounce: clamp(num('dsBounce', 35), 0, 95),
    dur: clamp(num('dsDur', 1400), 100, 10000), hold: clamp(num('dsHold', 80), 0, 5000), end: $('dsEnd').value,
  }; c.dst.hold = Math.min(c.dst.hold, c.dst.dur - 50); c.debris = $('dsDebris').checked ? clamp(num('dsTurns', 8) | 0, 1, 64) : 0; }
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
  const por = S.id === 'por';
  if (por) Object.assign(c, {
    por, dirs: 1, elev: clamp(num('poElev'), -60, 60), facing: num('poFacing'), screenW: clamp(num('ivW', 128) | 0, 8, 2048), screenH: clamp(num('ivH', 128) | 0, 8, 2048),
    fov: clamp(num('poFov', 25), 3, 90), zoom: clamp(num('poZoom', 100), 5, 1000) / 100, ox: num('poX'), oy: num('poY'), crop: $('poCrop').value, head: $('poHead').value, arms: $('poArms').checked, talk: $('poTalk').checked,
    mouthY: num('faMouthY', 22), mouthW: num('faMouthW', 28), eyeY: num('faEyeY', 48), eyeW: num('faEyeW', 38), browY: num('faBrowY', 58), pose: +$('poseSel').value, poseT: clamp(num('poseT'), 0, 100), cols: Math.max(0, num('ivCols') | 0),
    backdrop: $('bdType').value === 'none' ? null : { type: $('bdType').value, c1: $('bdC1').value, c2: $('bdC2').value },
  });
  const wide = vm || inv || por;
  c.aw = Math.max(4, Math.round((wide ? c.screenW : c.res) / c.ps)); c.ah = Math.max(4, Math.round((wide ? c.screenH : c.res) / c.ps));
  c.w = c.aw * c.ps; c.h = c.ah * c.ps;                      // final frame size, always a whole number of art pixels
  c.aspect = vm && c.stretch ? 4 / 3 : c.w / c.h;            // shape on the player's monitor
  return c;
}

// ---------------------------------------------------------------- native side (the exe serves this page and does the file work)
const token = new URLSearchParams(location.search).get('k') || '';
export async function api(path, body, method = 'POST', signal) {
  const r = await fetch('/api/' + path, { method, signal, body: method === 'GET' ? undefined : (body === undefined ? '' : body), headers: { 'X-Token': token } });
  if (!r.ok) throw new Error((await r.text()) || 'request failed: ' + path);
  return r;
}
export class DirOut { async write(path, data) { await api('write?path=' + encodeURIComponent(path), data); } }
