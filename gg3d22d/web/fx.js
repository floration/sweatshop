// The "Effects" tab: explosions, fire, smoke, magic and so on, made of shaded particles. No model needed.
// Every particle's place is worked out from the time alone, so frames can be drawn in any order and loops close exactly.
import * as THREE from 'three';
import { S, D2R, clamp } from './state.js';
import { U, FX_IDS, keyDir } from './maps.js';

// [id, label, min, max, neutral, tooltip]
export const FXP = [
  ['dur', 'Length ms', 60, 6000, 900, 'How long the whole effect takes'],
  ['size', 'Puff size %', 20, 300, 100, 'Size of the single particles'], ['amount', 'Density %', 10, 300, 100, 'How many particles'],
  ['speed', 'Speed %', 0, 300, 100, 'How far things fly'], ['spread', 'Width %', 0, 300, 100, 'Sideways compared to up'], ['grav', 'Gravity %', -200, 300, 100, 'Pull on sparks and drops; negative = up'], ['swirl', 'Swirl', -360, 360, 0, 'Degrees everything turns around the middle'],
  ['fire', 'Fire %', 0, 200, 100, ''], ['smoke', 'Smoke %', 0, 200, 100, ''], ['sparks', 'Sparks %', 0, 300, 100, 'Sparks, stars and drops'], ['ring', 'Shock ring %', 0, 200, 100, ''], ['glow', 'Flash %', 0, 200, 100, ''],
];
const KIND = { puff: 0, streak: 1, ring: 2, glow: 3, star: 4, drop: 5, bolt: 6 };
// An emitter: k kind, by which slider its number follows, n particles, t birth window, life, v speed, up how much of the direction points up (0 flat, 1 straight up),
// drag, g gravity, rise, r spawn radius, s size from-to, h heat from-to (1 white hot, below 0 plain smoke), a opacity, lick how far a puff is drawn out into a flame tongue
const E = (k, by, n, o) => ({ k, by, n, t: [0, 0], life: [1, 1], v: [0, 0], up: 0.4, drag: 3, g: 0, rise: 0, r: 0, y: 0, s: [0.2, 0.2], h: [-1, -1], a: 1, lick: 0, ...o });
const HOT = ['#fff3b0', '#ff7a18', '#4a4038'];
export const EFFECTS = {
  explosion: { label: 'Explosion', dur: 900, frames: 16, col: HOT, em: [
    E('glow', 'glow', 1, { life: [0.22, 0.22], s: [1.3, 1.7], y: 0.35 }), E('ring', 'ring', 1, { life: [0.45, 0.45], s: [0.3, 2], a: 0.8 }),
    E('puff', 'smoke', 15, { t: [0.04, 0.2], life: [0.65, 0.8], v: [0.9, 2.6], drag: 3, rise: 0.5, s: [0.2, 0.52], h: [0.3, -0.5], r: 0.15, y: 0.1 }),
    E('puff', 'fire', 26, { t: [0, 0.08], life: [0.45, 0.85], v: [1.6, 5], drag: 4.5, rise: 0.35, s: [0.2, 0.46], h: [1.15, -0.25], r: 0.08, y: 0.15 }),
    E('streak', 'sparks', 26, { life: [0.3, 0.75], v: [2.5, 5], drag: 1.6, g: 3.4, s: [0.022, 0.012] })] },
  fire: { label: 'Fire (loop)', dur: 1000, frames: 16, loop: true, col: HOT, em: [
    E('puff', 'smoke', 7, { life: [0.9, 1], v: [1.2, 1.6], up: 0.97, drag: 0.6, r: 0.12, y: 0.5, s: [0.12, 0.34], h: [-0.2, -1], a: 0.45 }),
    E('puff', 'fire', 38, { life: [0.45, 0.85], v: [0.9, 2], up: 0.985, drag: 0.7, r: 0.26, s: [0.16, 0.05], h: [0.8, 0.12], lick: 1.5 }),
    E('puff', 'fire', 14, { life: [0.4, 0.6], v: [0.5, 1], up: 0.985, drag: 0.7, r: 0.13, s: [0.14, 0.05], h: [1.25, 0.7], lick: 1.3 }),
    E('streak', 'sparks', 9, { life: [0.4, 0.8], v: [1.6, 2.4], up: 0.93, drag: 0.8, r: 0.2, s: [0.012, 0.008] })] },
  smoke: { label: 'Smoke (loop)', dur: 1600, frames: 20, loop: true, col: ['#fff3b0', '#ff7a18', '#8d8d92'], em: [E('puff', 'smoke', 24, { life: [0.8, 1], v: [2, 3.1], up: 0.965, drag: 0.7, r: 0.07, s: [0.07, 0.36], a: 0.72 })] },
  puff: { label: 'Dust puff', dur: 600, frames: 12, col: ['#fff3b0', '#ffb060', '#a8977c'], em: [E('puff', 'smoke', 20, { t: [0, 0.06], life: [0.6, 0.94], v: [1.6, 3.6], up: 0.12, drag: 4, rise: 0.12, r: 0.1, y: 0.08, s: [0.1, 0.26] })] },
  muzzle: { label: 'Muzzle flash', dur: 160, frames: 4, col: ['#fffbe0', '#ffa52a', '#5b5048'], side: true, em: [
    E('puff', 'smoke', 6, { t: [0.4, 0.5], life: [0.45, 0.5], v: [2, 5], up: 0.94, drag: 3, s: [0.12, 0.26], a: 0.5 }), E('puff', 'fire', 10, { life: [0.55, 0.75], v: [3, 15], up: 0.995, drag: 24, s: [0.22, 0.12], h: [1.5, 0.5], lick: 1.3 }),
    E('puff', 'fire', 22, { life: [0.45, 0.8], v: [2, 26], up: 0.985, drag: 24, s: [0.13, 0.05], h: [1.15, 0.15], r: 0.03, lick: 1.8 }), E('puff', 'fire', 6, { life: [0.4, 0.6], v: [4, 12], up: 0.55, drag: 26, s: [0.07, 0.03], h: [1, 0.3], lick: 2.2 }), E('glow', 'glow', 1, { life: [0.5, 0.5], s: [0.75, 0.6], y: 0.2 }),
    E('streak', 'sparks', 8, { life: [0.4, 0.9], v: [3, 6], up: 0.92, drag: 3, s: [0.016, 0.008] })] },
  sparks: { label: 'Impact sparks', dur: 420, frames: 10, col: ['#ffffff', '#ffb030', '#6a625a'], em: [E('glow', 'glow', 1, { life: [0.25, 0.25], s: [0.45, 0.6], y: 0.05 }),
    E('puff', 'smoke', 6, { t: [0.02, 0.1], life: [0.6, 0.85], v: [0.5, 1.4], s: [0.08, 0.2], rise: 0.25, a: 0.7 }), E('streak', 'sparks', 38, { life: [0.3, 0.95], v: [2, 6], up: 0.45, drag: 2.4, g: 4, s: [0.02, 0.008] })] },
  magic: { label: 'Magic burst', dur: 800, frames: 16, col: ['#f4ecff', '#8a5cff', '#2b1c5e'], swirl: 90, em: [E('glow', 'glow', 1, { life: [0.4, 0.4], s: [0.5, 1.5], y: 0.5 }), E('ring', 'ring', 2, { t: [0, 0.25], life: [0.5, 0.6], s: [0.15, 1.5] }),
    E('puff', 'fire', 14, { t: [0, 0.1], life: [0.45, 0.7], v: [1.2, 3], drag: 4, up: 0.35, y: 0.45, s: [0.16, 0.34], h: [1, 0.2], a: 0.75 }), E('star', 'sparks', 34, { t: [0, 0.2], life: [0.45, 0.8], v: [1.5, 4.5], up: 0.3, y: 0.45, drag: 3, rise: 0.4, s: [0.13, 0.03] })] },
  aura: { label: 'Magic circle (loop)', dur: 1400, frames: 20, loop: true, col: ['#eaffff', '#28c8ff', '#0c3a66'], swirl: 180, em: [E('ring', 'ring', 3, { life: [1, 1], s: [0.55, 1.15], a: 0.9 }), E('star', 'sparks', 30, { life: [0.7, 1], v: [1, 1.8], up: 1, drag: 0.6, r: 0.95, edge: true, s: [0.11, 0.05] }), E('streak', 'fire', 14, { life: [0.6, 0.9], v: [1.2, 2.2], up: 1, drag: 0.5, r: 0.95, edge: true, s: [0.02, 0.012] })] },
  heal: { label: 'Heal (loop)', dur: 1200, frames: 16, loop: true, col: ['#f2ffe0', '#5fe05a', '#1d5a2a'], em: [E('glow', 'glow', 1, { life: [1, 1], s: [0.75, 0.75], y: 0.35, a: 0.4 }), E('star', 'sparks', 26, { life: [0.6, 1], v: [0.9, 1.7], up: 1, drag: 0.5, r: 0.5, s: [0.13, 0.04] })] },
  lightning: { label: 'Lightning strike', dur: 500, frames: 10, col: ['#ffffff', '#6ab8ff', '#4a5060'], em: [E('glow', 'glow', 2, { t: [0, 0.45], life: [0.3, 0.4], s: [0.8, 1.1], y: 0.1 }), E('bolt', 'fire', 1, {}), E('ring', 'ring', 1, { life: [0.5, 0.5], s: [0.15, 1.1] }), E('puff', 'smoke', 8, { t: [0.1, 0.3], life: [0.6, 0.7], v: [0.6, 1.6], up: 0.3, rise: 0.4, s: [0.08, 0.22], a: 0.7 }), E('streak', 'sparks', 20, { life: [0.3, 0.8], v: [1.6, 4], g: 4, drag: 2, s: [0.016, 0.008] })] },
  splash: { label: 'Water splash', dur: 700, frames: 14, col: ['#e8fbff', '#4aa8e0', '#9fc6d8'], em: [E('ring', 'ring', 2, { t: [0, 0.2], life: [0.6, 0.75], s: [0.12, 1.1], a: 0.7 }), E('drop', 'sparks', 70, { t: [0, 0.12], life: [0.8, 0.88], v: [2, 5], up: 0.8, drag: 0.9, g: 9, s: [0.07, 0.03] }), E('puff', 'smoke', 7, { life: [0.4, 0.6], v: [0.8, 1.8], up: 0.7, s: [0.1, 0.24], a: 0.45 })] },
  blood: { label: 'Blood hit', dur: 520, frames: 10, col: ['#e02828', '#8c0c10', '#5a0a0c'], em: [E('drop', 'sparks', 60, { t: [0, 0.1], life: [0.75, 0.9], v: [1.4, 4.6], up: 0.5, y: 0.5, drag: 1.5, g: 7, s: [0.075, 0.025] }), E('puff', 'smoke', 6, { life: [0.35, 0.55], v: [0.6, 1.5], y: 0.5, s: [0.1, 0.26], a: 0.6 })] },
};
export function newFx(kind) { const e = EFFECTS[kind], o = { kind, seed: 1, c1: e.col[0], c2: e.col[1], c3: e.col[2] }; for (const [id, , , , d] of FXP) o[id] = d; o.dur = e.dur; o.swirl = e.swirl || 0; return o; }
export function cleanFx(o) { // saved settings -> valid effect or null
  if (!o || !EFFECTS[o.kind]) return null; const n = newFx(o.kind); n.seed = o.seed | 0 || 1; for (const [id, , a, b] of FXP) if (isFinite(o[id])) n[id] = clamp(+o[id], a, b); for (const k of ['c1', 'c2', 'c3']) if (/^#[0-9a-f]{6}$/i.test(o[k])) n[k] = o[k]; return n;
}

// ---------------------------------------------------------------- particles at one moment
const rng = s => () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
const mix = (a, b, k) => a + (b - a) * k, step = (a, b, x) => { const t = clamp((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); };
const MAX = 900; let parts = [];
export function particles(p, u) { // u: 0..1 through the effect
  const out = [], P = EFFECTS[p.kind], size = p.size / 100, wide = p.spread / 100, sp = p.speed / 100;
  P.em.forEach((e, ei) => {
    const share = p[e.by] / 100, one = e.k === 'glow' || e.k === 'ring' || e.k === 'bolt'; if (!share) return;
    if (e.k === 'bolt') { bolt(out, p, u, share); return; }
    const N = one ? e.n : Math.min(300, Math.max(1, Math.round(e.n * share * p.amount / 100)));
    for (let i = 0; i < N; i++) {
      const R = rng(p.seed * 7919 + ei * 1013 + i * 131), life = mix(e.life[0], e.life[1], R()), born = P.loop ? (i + R() * 0.6) / N : mix(e.t[0], e.t[1], R()), seed = R(), pick = R(), ang = R() * 2 * Math.PI;
      const age = P.loop ? ((u - born) % 1 + 1) % 1 / life : (u - born) / life; if (age < 0 || age >= 1) continue;
      // up = 1 straight up, 0 along the ground; in between a cone or dome
      const el = e.up >= 1 ? 1 : e.up > 0.9 ? mix(e.up, 1, pick) : clamp(mix(0.02, e.up * 2, pick), 0, 1), hz = Math.sqrt(1 - el * el), v = mix(e.v[0], e.v[1], R()) * sp, tau = age * life * 1.1, go = (1 - Math.exp(-e.drag * tau)) / e.drag;
      const r0 = e.r * (e.edge ? 1 : Math.sqrt(R())), a2 = ang + (R() - 0.5), g = e.g * p.grav / 100;
      let x = (Math.cos(a2) * r0 + Math.cos(ang) * hz * v * go) * wide, z = (Math.sin(a2) * r0 + Math.sin(ang) * hz * v * go) * wide, y = e.y + el * v * go + e.rise * age * age - g * tau * tau / 2;
      const k = Math.exp(-e.drag * tau); let vx = Math.cos(ang) * hz * v * k * wide, vz = Math.sin(ang) * hz * v * k * wide, vy = el * v * k - g * tau;
      if (p.swirl) { const w = p.swirl * D2R * age, c = Math.cos(w), s = Math.sin(w); [x, z] = [x * c - z * s, x * s + z * c]; [vx, vz] = [vx * c - vz * s, vx * s + vz * c]; }
      if (y < 0 && (e.k === 'drop' || e.k === 'streak')) continue; if (y < 0) y = 0;
      const q = { k: KIND[e.k], x, y, z, ax: 0, ay: 0, az: 0, s: mix(e.s[0], e.s[1], e.k === 'ring' || e.k === 'puff' ? 1 - (1 - age) * (1 - age) : age) * size, seed, age, a: e.a * (one ? share : Math.min(1, 0.4 + share * 0.6)), h: mix(e.h[0], e.h[1], age), er: 0, lick: 0 };
      if (e.k === 'puff') { q.s *= mix(0.75, 1.25, seed); q.er = step(0.45, 1, age); if (!P.side) q.a *= step(0, 0.06, age);
        if (e.lick) { const l = q.s * e.lick * 2; q.lick = 1; q.s *= mix(0.45, 1, step(0, 0.2, age)); q.ax = Math.cos(ang) * hz * wide * l; q.ay = el * l; q.az = Math.sin(ang) * hz * wide * l; } }
      else if (e.k === 'streak') { const l = 0.055 * mix(0.7, 1.3, seed); q.ax = vx * l; q.ay = vy * l; q.az = vz * l; q.a *= 1 - step(0.6, 1, age); }
      else if (e.k === 'star') q.a *= step(0, 0.12, age) * (1 - step(0.65, 1, age)) * (0.7 + 0.3 * Math.sin(age * 20 + seed * 9));
      else if (e.k === 'glow') q.a = Math.min(1, q.a) * (P.loop ? 0.8 + 0.2 * Math.sin(age * 2 * Math.PI) : (1 - age) * (1 - age));
      else if (e.k === 'ring') q.a = Math.min(1, q.a) * step(0, 0.12, age) * (1 - step(0.35, 1, age));
      else if (e.k === 'drop') { q.s *= mix(0.45, 1.5, seed * seed); q.ax = vx * 0.045; q.ay = vy * 0.045; q.az = vz * 0.045; }
      if (P.side) { [q.x, q.y] = [q.y, -q.x]; [q.ax, q.ay] = [q.ay, -q.ax]; } // sprays to the right instead of up
      if (q.a > 0.004 && q.s > 0) out.push(q);
    }
  });
  return out.slice(0, MAX);
}
function bolt(out, p, u, share) { // strikes three times, a new path each time
  const n = Math.min(2, Math.floor(u / 0.24)), age = (u - n * 0.24) / 0.24; if (age > 1.6 || age > 1 && n < 2) return; const a = clamp(1.25 - age, 0, 1) * Math.min(1, share), w = p.size / 100;
  const run = (R, from, to, th, forks) => {
    const S = 11; let prev = from;
    for (let i = 1; i <= S; i++) {
      const k = i / S, j = i < S ? 0.2 * p.spread / 100 * Math.min(1, from.y - to.y) : 0, q = { x: mix(from.x, to.x, k) + (R() - 0.5) * j, y: mix(from.y, to.y, k) + (R() - 0.5) * j * 0.4, z: mix(from.z, to.z, k) + (R() - 0.5) * j };
      out.push({ k: KIND.bolt, x: (prev.x + q.x) / 2, y: (prev.y + q.y) / 2, z: (prev.z + q.z) / 2, ax: q.x - prev.x, ay: q.y - prev.y, az: q.z - prev.z, s: th * w, seed: 0, age: 0, a, h: 1, er: 0 });
      if (forks && R() < 0.35 * p.amount / 100) { const l = 0.35 + R() * 0.5; run(R, q, { x: q.x + (R() - 0.5) * 1.3, y: Math.max(0, q.y - l), z: q.z + (R() - 0.5) * 1.3 }, th * 0.5, false); }
      prev = q;
    }
  };
  run(rng(p.seed * 911 + n * 77), { x: (n - 1) * 0.12, y: 2.4 * p.speed / 100 + 0.2, z: 0 }, { x: 0, y: 0, z: 0 }, 0.05, true);
}

// ---------------------------------------------------------------- drawing
const NL = 12, uni = { ...U, uAmb: { value: 1 }, uC1: { value: new THREE.Vector3() }, uC2: { value: new THREE.Vector3() }, uC3: { value: new THREE.Vector3() }, uNL: { value: 0 }, uLP: { value: Array.from({ length: NL + 1 }, () => new THREE.Vector4()) }, uLC: { value: Array.from({ length: NL + 1 }, () => new THREE.Vector3()) } };
const mat = new THREE.ShaderMaterial({
  uniforms: uni, transparent: true, depthTest: false, depthWrite: false, side: THREE.DoubleSide, blending: THREE.CustomBlending, blendSrc: THREE.OneFactor, blendDst: THREE.OneMinusSrcAlphaFactor, premultipliedAlpha: true,
  vertexShader: `attribute vec3 iPos, iAxis; attribute vec4 iA, iB; varying vec2 vP; varying vec4 vA, vB; varying vec3 vV;
    void main() {
      vP = position.xy; vA = iA; vB = iB; float s = iA.x; vec4 mv = modelViewMatrix * vec4(iPos, 1.0);
      if (abs(iA.y - 2.0) < 0.5) mv = modelViewMatrix * vec4(iPos + vec3(position.x, 0.0, position.y) * s, 1.0); // rings lie on the ground
      else if (dot(iAxis, iAxis) > 0.0) { vec2 a = (modelViewMatrix * vec4(iAxis, 0.0)).xy; float l = length(a); vec2 d = l > 1e-6 ? a / l : vec2(0.0, 1.0); mv.xy += d * position.y * (l * 0.5 + s) + vec2(-d.y, d.x) * position.x * s; }
      else mv.xy += position.xy * s;
      vV = mv.xyz; gl_Position = projectionMatrix * mv;
    }`,
  fragmentShader: `uniform int uMode, uNL; uniform float uNear, uFar, uAmb; uniform vec3 uC1, uC2, uC3; uniform vec4 uLP[${NL + 1}]; uniform vec3 uLC[${NL + 1}]; varying vec2 vP; varying vec4 vA, vB; varying vec3 vV;
    float hash(vec3 p) { p = fract(p * 0.3183099 + 0.1); p *= 17.0; return fract(p.x * p.y * p.z * (p.x + p.y + p.z)); }
    float noise(vec3 x) { vec3 i = floor(x), f = fract(x); f = f * f * (3.0 - 2.0 * f);
      return mix(mix(mix(hash(i), hash(i + vec3(1, 0, 0)), f.x), mix(hash(i + vec3(0, 1, 0)), hash(i + vec3(1, 1, 0)), f.x), f.y), mix(mix(hash(i + vec3(0, 0, 1)), hash(i + vec3(1, 0, 1)), f.x), mix(hash(i + vec3(0, 1, 1)), hash(i + vec3(1, 1, 1)), f.x), f.y), f.z); }
    float fbm(vec3 p) { return noise(p) * 0.5 + noise(p * 2.1 + 7.0) * 0.27 + noise(p * 4.3 + 3.0) * 0.15 + noise(p * 8.7) * 0.08; }
    vec3 light(vec3 n) { vec3 c = vec3(uAmb * (0.34 + 0.16 * n.y)); for (int i = 0; i < ${NL + 1}; i++) { if (i >= uNL) break; vec3 l = uLP[i].xyz; float k = 1.0; if (uLP[i].w > 0.5) { l -= vV; k = 1.0 / max(dot(l, l), 1e-3); } c += uLC[i] * k * max(0.0, dot(n, normalize(l)) * 0.75 + 0.25); } return c; }
    void main() {
      float k = vA.y, seed = vA.z, age = vA.w, r = length(vP), a = 0.0, g = 1.0; vec3 c = uC1, N = vec3(0.0, 0.0, 1.0), id = vec3(0.0);
      ${FX_IDS.map(([, q], i) => `if (abs(k - ${i}.0) < 0.5) id = vec3(${q.map(v => (v / 255).toFixed(4)).join(', ')});`).join('\n      ')}
      if (k < 0.5) { // a noisy ball: glows where it is hot, takes the light where it has cooled to smoke
        vec2 w = vP; if (vB.w > 0.5) { w.x /= mix(1.0, 0.22, smoothstep(-0.5, 1.0, vP.y)); w.x += (noise(vec3(vP.y * 1.6 - age * 2.0, seed * 50.0, 3.0)) - 0.5) * 0.9 * (vP.y * 0.5 + 0.5); r = length(w); } // a tongue: thin and wavy toward its tip
        float cool = 1.0 - smoothstep(-0.7, 0.2, vB.y); if (r >= 1.0) discard; vec3 s = vec3(w, sqrt(1.0 - r * r)), q = s * 1.55 + vec3(seed * 37.0, seed * 91.0 - age * 1.4, seed * 13.0 + age * 0.7); float n = fbm(q), e = 0.11;
        vec3 grad = vec3(fbm(q + vec3(e, 0, 0)) - n, fbm(q + vec3(0, e, 0)) - n, fbm(q + vec3(0, 0, e)) - n) / e; N = normalize(s - grad * mix(1.1, 0.6, cool));
        a = smoothstep(0.0, mix(0.22, 0.75, cool),(1.0 - r) * 1.3 + (n - 0.5) * 1.7 - vB.z * 1.55); float h = vB.y + (n - 0.5) * 1.7 - r * 0.25; g = smoothstep(0.08, 0.42, h);
        vec3 fire = mix(uC2 * 0.55, uC2, smoothstep(0.1, 0.45, h)); fire = mix(fire, uC1, smoothstep(0.5, 0.95, h)); c = mix(uC3 * light(N), fire, g);
      } else if (k < 1.5) { float t = vP.y * 0.5 + 0.5; a = smoothstep(1.0, 0.25, abs(vP.x) / mix(0.2, 1.0, t)) * smoothstep(0.0, 0.5, t) * smoothstep(1.0, 0.93, t); c = mix(uC2, uC1, smoothstep(0.35, 0.95, t) * (1.0 - age * 0.7)); }
      else if (k < 2.5) { float n = fbm(vec3(normalize(vP + 1e-5) * 2.4, seed * 9.0 + age)); a = smoothstep(1.0, 0.95, r) * smoothstep(0.72 - n * 0.35, 0.97, r); c = mix(uC2, uC1, smoothstep(0.86, 0.96, r)); }
      else if (k < 3.5) { a = pow(max(0.0, 1.0 - r), 1.7); c = mix(uC2, uC1, smoothstep(0.75, 0.2, r)); }
      else if (k < 4.5) { vec2 q = abs(vP); a = clamp((0.028 / (q.x * q.y + 0.012) - 0.25) * (1.0 - r) + smoothstep(0.3, 0.05, r), 0.0, 1.0); c = mix(uC2, uC1, smoothstep(0.55, 0.05, r)); }
      else if (k < 5.5) { a = smoothstep(1.0, 0.8, r); N = normalize(vec3(vP, sqrt(max(0.0, 1.0 - r * r)))); vec3 l = light(N); c = mix(uC2, uC1, smoothstep(0.2, 0.95, N.y * 0.5 + 0.5) * 0.7) * (0.45 + l * 0.45) + vec3(smoothstep(0.93, 1.0, dot(N, normalize(vec3(-0.4, 0.6, 0.7))))) * 0.8; g = 0.0; }
      else { float x = abs(vP.x); a = max(smoothstep(0.5, 0.3, x), 0.45 * (1.0 - x)); c = mix(uC2, uC1, smoothstep(0.55, 0.25, x)); }
      a *= clamp(vB.x, 0.0, 1.0); if (a < 0.004) discard; c = clamp(c, 0.0, 1.0);
      if (uMode == 1) c = N * 0.5 + 0.5; else if (uMode == 2) c = vec3(1.0 - clamp((-vV.z - uNear) / (uFar - uNear), 0.0, 1.0)); else if (uMode == 3) c *= g; else if (uMode == 4) c = id; else if (uMode == 5) { c = vec3(0.0); a *= k < 0.5 ? 1.0 - g * 0.7 : k > 4.5 && k < 5.5 ? 1.0 : 0.0; }
      gl_FragColor = vec4(c * a, a);
    }`,
});
const geo = new THREE.InstancedBufferGeometry(); geo.setAttribute('position', new THREE.BufferAttribute(new Float32Array([-1, -1, 0, 1, -1, 0, 1, 1, 0, -1, 1, 0]), 3)); geo.setIndex([0, 1, 2, 0, 2, 3]);
const AT = { iPos: 3, iAxis: 3, iA: 4, iB: 4 }; for (const [k, n] of Object.entries(AT)) geo.setAttribute(k, new THREE.InstancedBufferAttribute(new Float32Array(MAX * n), n).setUsage(THREE.DynamicDrawUsage));

// Sorted back to front for this camera, then handed to the GPU. Called right before each picture.
export function fxDraw(theta, c) {
  const s = Math.sin(c.elev * D2R), o = Math.cos(c.elev * D2R), ct = Math.cos(theta), st = Math.sin(theta), A = geo.attributes, V = a => [1, 3, 5].map(i => parseInt(a.slice(i, i + 2), 16) / 255);
  const flat = q => q.k === KIND.ring ? -9 : 0, list = parts.map(q => [q.y * s + (-q.x * st + q.z * ct) * o + flat(q), q]).sort((a, b) => a[0] - b[0]);
  list.forEach(([, q], i) => { A.iPos.setXYZ(i, q.x, q.y, q.z); A.iAxis.setXYZ(i, q.ax, q.ay, q.az); A.iA.setXYZW(i, q.s, q.k, q.seed, q.age); A.iB.setXYZW(i, q.a, q.h, q.er, q.lick || 0); });
  for (const k in AT) A[k].needsUpdate = true; geo.instanceCount = list.length;
  const p = S.animNow && S.animNow.fx; if (p) { uni.uC1.value.set(...V(p.c1)); uni.uC2.value.set(...V(p.c2)); uni.uC3.value.set(...V(p.c3)); }
  // key light and light box, in view space (the camera only tilts)
  const lit = c.shading !== 'unlit'; uni.uAmb.value = lit ? c.ambient * 0.8 : 2; const L = lit ? [{ d: keyDir(c), col: [1, 1, 1], k: c.key * 0.2 }, ...c.lights.map(l => ({ d: [l.x, l.y, l.z].map(v => v / 100 * 2), sun: l.type === 'sun', at: l.type !== 'sun', col: V(l.color), k: l.type === 'sun' ? l.power * 0.25 : l.power }))] : [];
  uni.uNL.value = L.length; L.forEach((l, i) => { let [x, y, z] = l.d; if (l.at) y += S.height / 2; const Y = y * o - z * s, Z = y * s + z * o; uni.uLP.value[i].set(x, Y, l.at ? Z - S.radius * 4 : Z, l.at ? 1 : 0); uni.uLC.value[i].set(...l.col).multiplyScalar(l.k); });
}
export function setupFx() { // makes the workspace look like it has a model
  const mesh = new THREE.Mesh(geo, mat); mesh.frustumCulled = false; const g = new THREE.Group(); g.add(mesh);
  S.model = g; S.offset.add(g); S.mixer = new THREE.AnimationMixer(g); S.height = 1.5; S.radius = 3; S.pts = new Float32Array(MAX * 18);
  S.onPose = t => { const a = S.animNow; parts = a && a.fx ? particles(a.fx, a.loop ? t / a.raw.duration % 1 : Math.min(0.985, t / a.raw.duration + 0.02)) : []; };
  S.gather = () => { let k = 0; const P = S.pts, ct = Math.cos(S.pivot.rotation.y), st = Math.sin(S.pivot.rotation.y); for (const q of parts) { const r = q.s * (q.k === 0 ? 0.85 : 1), x = Math.abs(q.ax) / 2 + r, y = Math.abs(q.ay) / 2 + (q.k === KIND.ring ? 0 : r), z = Math.abs(q.az) / 2 + r; for (const [i, j, l] of [[x, 0, 0], [-x, 0, 0], [0, y, 0], [0, -y, 0], [0, 0, z], [0, 0, -z]]) { const X = q.x + i, Z = q.z + l; P[k++] = X * ct + Z * st; P[k++] = q.y + j; P[k++] = Z * ct - X * st; } } return k; };
}
