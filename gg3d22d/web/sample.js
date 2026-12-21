// A built-in rifle with gloved arms and five animations, so the viewmodel tab can be tried without any files.
// Written in view space (x right, y up, -z forward), then turned around to face +Z like a normal model.
import * as THREE from 'three';

export function sampleRifle() {
  const mat = (color, metalness, roughness) => new THREE.MeshStandardMaterial({ color, metalness, roughness });
  const steel = mat(0x3c4046, 0.85, 0.42), dark = mat(0x1d1f22, 0.4, 0.6), wood = mat(0x54290f, 0, 0.7), glove = mat(0x2d3026, 0, 0.9), sleeve = mat(0x5c6241, 0, 0.95), brass = mat(0xc09040, 0.8, 0.35);
  const root = new THREE.Group(); root.name = 'ViewModel';
  const turn = new THREE.Group(); turn.name = 'Turn'; turn.rotation.y = Math.PI; root.add(turn);
  const node = (name, parent, x = 0, y = 0, z = 0) => { const g = new THREE.Object3D(); g.name = name; g.position.set(x, y, z); parent.add(g); return g; };
  const mesh = (name, geo, m, parent, x, y, z, rx = 0, rz = 0) => { const o = new THREE.Mesh(geo, m); o.name = name; o.position.set(x, y, z); o.rotation.set(rx, 0, rz); parent.add(o); return o; };
  const box = (n, m, p, w, h, d, x, y, z, rx, rz) => mesh(n, new THREE.BoxGeometry(w, h, d), m, p, x, y, z, rx, rz);
  const tube = (n, m, p, r, len, x, y, z) => mesh(n, new THREE.CylinderGeometry(r, r, len, 16), m, p, x, y, z, Math.PI / 2);
  const limb = (n, m, p, a, b, r0, r1) => { // tapered cylinder from a to b
    const A = new THREE.Vector3(...a), d = new THREE.Vector3(...b).sub(A), o = new THREE.Mesh(new THREE.CylinderGeometry(r1, r0, d.length(), 14), m);
    o.name = n; o.position.copy(A).addScaledVector(d, 0.5); o.quaternion.setFromUnitVectors(new THREE.Vector3(0, 1, 0), d.normalize()); p.add(o);
  };
  node('Camera', turn);
  const G = [0.105, -0.135, -0.3], gun = node('Gun', turn, ...G);
  box('Receiver', steel, gun, 0.044, 0.06, 0.27, 0, 0, -0.09);
  box('TopCover', dark, gun, 0.036, 0.018, 0.25, 0, 0.037, -0.08);
  box('RearSight', dark, gun, 0.03, 0.022, 0.014, 0, 0.056, -0.15);
  box('Handguard', wood, gun, 0.044, 0.05, 0.2, 0, -0.002, -0.325);
  tube('Barrel', steel, gun, 0.0095, 0.28, 0, 0.004, -0.55);
  tube('GasTube', dark, gun, 0.0075, 0.2, 0, 0.03, -0.42);
  tube('Brake', dark, gun, 0.015, 0.05, 0, 0.004, -0.705);
  box('FrontSight', dark, gun, 0.006, 0.045, 0.012, 0, 0.034, -0.64);
  box('Grip', wood, gun, 0.032, 0.1, 0.042, 0, -0.075, 0.03, 0.35);
  box('Stock', wood, gun, 0.036, 0.075, 0.24, 0, -0.025, 0.16, 0.1);
  box('Guard', dark, gun, 0.01, 0.006, 0.07, 0, -0.06, -0.03);
  const mag = node('Magazine', gun, 0, -0.03, -0.14);
  box('MagUpper', dark, mag, 0.028, 0.08, 0.06, 0, -0.035, 0, 0.18);
  box('MagLower', dark, mag, 0.028, 0.08, 0.06, 0, -0.1, -0.022, 0.42);
  const bolt = node('Bolt', gun, 0.028, 0.014, -0.1);
  box('BoltHandle', brass, bolt, 0.03, 0.01, 0.012, 0.006, 0, 0);
  node('Muzzle', gun, 0, 0.004, -0.735); node('Eject', gun, 0.03, 0.02, -0.12);
  const cap = (n, m, p, r, len, x, y, z, rx, rz) => mesh(n, new THREE.CapsuleGeometry(r, len, 4, 10), m, p, x, y, z, rx, rz);
  const right = node('RightArm', gun, 0, -0.07, 0.03);
  box('RightPalm', glove, right, 0.055, 0.08, 0.06, 0.012, -0.005, 0.022, 0.3);
  for (let i = 0; i < 4; i++) cap('RightFinger' + i, glove, right, 0.0105, 0.045, -0.002, 0.026 - i * 0.021, -0.026 + i * 0.007, 0, Math.PI / 2);
  limb('RightWrist', glove, right, [0.018, -0.01, 0.04], [0.045, -0.045, 0.12], 0.031, 0.036);
  limb('RightSleeve', sleeve, right, [0.04, -0.04, 0.105], [0.13, -0.17, 0.42], 0.044, 0.066);
  const left = node('LeftArm', gun, 0, -0.035, -0.33);
  box('LeftPalm', glove, left, 0.066, 0.03, 0.09, -0.002, -0.008, 0.005);
  for (let i = 0; i < 4; i++) cap('LeftFinger' + i, glove, left, 0.0105, 0.034, 0.031, 0.02, -0.03 + i * 0.022, 0, 0.12);
  cap('LeftThumb', glove, left, 0.011, 0.034, -0.032, 0.022, 0.01, 0.3, -0.15);
  limb('LeftWrist', glove, left, [-0.014, -0.014, 0.03], [-0.06, -0.06, 0.09], 0.031, 0.035);
  limb('LeftSleeve', sleeve, left, [-0.052, -0.052, 0.08], [-0.25, -0.26, 0.34], 0.042, 0.066);

  // keys: [time, x, y, z, pitch, yaw, roll] relative to the rest position
  const track = (name, rest, keys, rot = true) => {
    const t = keys.map(k => k[0]), p = [], q = [], Q = new THREE.Quaternion();
    for (const k of keys) { p.push(rest[0] + k[1], rest[1] + k[2], rest[2] + k[3]); Q.setFromEuler(new THREE.Euler(k[4] || 0, k[5] || 0, k[6] || 0, 'YXZ')); q.push(Q.x, Q.y, Q.z, Q.w); }
    const r = [new THREE.VectorKeyframeTrack(name + '.position', t, p)]; if (rot) r.push(new THREE.QuaternionKeyframeTrack(name + '.quaternion', t, q)); return r;
  };
  const M = [0, -0.03, -0.14], L = [0, -0.035, -0.33], B = [0.028, 0.014, -0.1];
  const clip = (n, T, ...tr) => new THREE.AnimationClip(n, T, tr.flat());
  const clips = [
    clip('idle', 2.4, track('Gun', G, [[0, 0, 0, 0], [0.6, 0.002, 0.003, 0, 0.006], [1.2, 0, 0.005, 0, 0.01], [1.8, -0.002, 0.003, 0, 0.006], [2.4, 0, 0, 0]])),
    clip('fire', 0.32, track('Gun', G, [[0, 0, 0.002, 0.02, 0.03], [0.05, 0.003, 0.01, 0.055, 0.09, 0, 0.02], [0.16, 0, 0.003, 0.02, 0.03], [0.32, 0, 0, 0]]),
      track('Bolt', B, [[0, 0, 0, 0.03], [0.05, 0, 0, 0.07], [0.12, 0, 0, 0], [0.32, 0, 0, 0]], false)),
    clip('reload', 2.2, track('Gun', G, [[0, 0, 0, 0], [0.3, -0.02, 0.03, 0.03, 0.3, 0.15, 0.35], [0.8, -0.02, 0.02, 0.03, 0.32, 0.15, 0.4], [1.3, -0.02, 0.035, 0.03, 0.34, 0.15, 0.35], [1.65, -0.01, 0.01, 0.02, 0.14, 0.08, 0.1], [2.2, 0, 0, 0]]),
      track('Magazine', M, [[0, 0, 0, 0], [0.4, 0, 0, 0], [0.75, -0.06, -0.4, 0.1, 0.4], [0.95, -0.06, -0.4, 0.1, 0.4], [1.3, 0, 0, 0], [2.2, 0, 0, 0]]),
      track('LeftArm', L, [[0, 0, 0, 0], [0.35, 0, -0.1, 0.18], [0.75, -0.06, -0.48, 0.28], [0.95, -0.06, -0.48, 0.28], [1.3, 0, -0.1, 0.18], [1.4, 0, -0.1, 0.18], [1.8, 0, 0, 0], [2.2, 0, 0, 0]])),
    clip('draw', 0.5, track('Gun', G, [[0, 0.05, -0.42, 0.1, -0.7, 0, -0.3], [0.32, 0, 0.012, 0, 0.05], [0.5, 0, 0, 0]])),
    clip('holster', 0.4, track('Gun', G, [[0, 0, 0, 0], [0.4, 0.05, -0.42, 0.1, -0.7, 0, -0.3]])),
  ];
  return { scene: root, clips };
}
