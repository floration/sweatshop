// Gear for the "Main" tab: extra model files worn by the character. Pieces skinned to the same skeleton follow it by themselves,
// everything else hangs on a bone. Each piece is its own layer.
import * as THREE from 'three';
import { $, S, D2R, slug } from './state.js';
import { normName } from './rig.js';
import { syncMesh } from './maps.js';

const GUESS = [[/helm|hat|hood|hair|mask|crown|head/i, /head$/i], [/shield/i, /left_?(forearm|hand)$|hand[_.]?l$/i], [/sword|axe|mace|gun|rifle|bow|staff|spear|dagger|weapon|hammer|wand/i, /right_?hand$|hand[_.]?r$/i], [/cape|cloak|back|quiver|wing/i, /spine_?0?[12]$|chest$/i]];
export const layerGuess = n => /helm|hat|hood|crown/i.test(n) ? 'head' : /shield/i.test(n) ? 'shield' : /sword|axe|weapon|gun|rifle|staff|spear|dagger/i.test(n) ? 'weapon' : /armou?r|plate|cape|cloak/i.test(n) ? 'armor' : 'body';

// The rig must be in its rest pose. Returns the piece; the caller registers its meshes.
export function wearGear(obj, src) {
  const used = new Set(['body', ...S.gear.map(g => g.name)]), base = slug(src); let name = base, k = 2; while (used.has(name)) name = base + '_' + k++;
  const skins = [], find = b => S.nodeNames.get(b.name) || S.nodeNames.get(S.nodeNorm.get(normName(b.name)));
  obj.updateMatrixWorld(true); obj.traverse(o => { if (o.isSkinnedMesh) skins.push(o); });
  const bones = new Set(skins.flatMap(m => m.skeleton.bones)), hits = [...bones].filter(b => { const t = find(b); return t && t.isBone; }).length;
  const g = { name, src, obj, worn: true, bone: '', x: 0, y: 0, z: 0, rx: 0, ry: 0, rz: 0, scale: 1, skinned: bones.size > 0 && hits >= bones.size * 0.6, holder: new THREE.Group(), auto: 1, len: 1, ws: 1 };
  if (g.skinned) {
    for (const m of skins) { const s = m.skeleton; m.bind(new THREE.Skeleton(s.bones.map(b => { const t = find(b); return t && t.isBone ? t : S.rootBone; }), s.boneInverses.map(i => i.clone())), m.bindMatrix); g.holder.add(m); }
    S.model.add(g.holder);
  } else {
    const box = new THREE.Box3().setFromObject(obj), len = Math.max(...box.getSize(new THREE.Vector3()).toArray(), 1e-9), want = 0.45 * S.height;
    g.auto = [0.001, 0.01, 0.1, 1, 10, 100, 1000].reduce((b, s) => Math.abs(Math.log10(len * s / want)) < Math.abs(Math.log10(len * b / want)) ? s : b, 1); g.len = len * g.auto;
    const names = [...S.nodeNames.keys()].filter(n => S.nodeNames.get(n).isBone), rule = GUESS.find(([r]) => r.test(src)); g.bone = rule && names.find(n => rule[1].test(n)) || names.find(n => /right_?hand$|hand[_.]?r$/i.test(n)) || '';
    g.holder.add(obj); hangGear(g);
  }
  g.holder.traverse(o => { if (o.isMesh) { o.userData.layer = name; o.userData.gear = g; } });
  S.gear.push(g); return g;
}
export function hangGear(g) {
  if (g.skinned) return; const node = S.nodeNames.get(g.bone) || S.model;
  if (g.holder.parent !== node) { node.updateWorldMatrix(true, false); const s = node.getWorldScale(new THREE.Vector3()); g.ws = Math.max(1e-9, (Math.abs(s.x) + Math.abs(s.y) + Math.abs(s.z)) / 3); node.add(g.holder); }
  const k = 1 / g.ws, u = g.len * k / 100; g.holder.position.set(g.x * u, g.y * u, g.z * u); g.holder.rotation.set(g.rx * D2R, g.ry * D2R, g.rz * D2R); g.holder.scale.setScalar(g.auto * g.scale * k);
}
export function setWorn(g, on) { g.worn = on; g.holder.traverse(o => { if (o.isMesh) { o.userData.notWorn = !on; syncMesh(o); } }); }
export function dropGear(g) { g.holder.removeFromParent(); g.holder.traverse(o => { if (o.isMesh) S.origMat.delete(o); }); S.gear = S.gear.filter(x => x !== g); }

// ---------------------------------------------------------------- list and fields
const FIELDS = ['x', 'y', 'z', 'rx', 'ry', 'rz', 'scale'], fid = f => 'gr' + f[0].toUpperCase() + f.slice(1);
let sel = null, hook = null; // hook(what): 'move' or 'remove'
export function refreshGear(pick) {
  if (pick !== undefined) sel = pick; if (!S.gear.includes(sel)) sel = S.gear[0] || null;
  $('gearList').replaceChildren(...S.gear.map(g => {
    const row = document.createElement('div'), on = document.createElement('input'), b = document.createElement('button'), del = document.createElement('button'); row.className = 'row';
    on.type = 'checkbox'; on.checked = g.worn; on.title = 'Worn in the combined picture. Unticked gear still gets its own layer sheet.'; on.onchange = () => { setWorn(g, on.checked); hook('worn'); };
    b.className = 'pick' + (g === sel ? ' on' : ''); b.textContent = g.name + (g.skinned ? '  (skinned)' : ''); b.onclick = () => refreshGear(g); del.textContent = 'x'; del.title = 'Remove'; del.onclick = () => hook('remove', g); row.append(on, b, del); return row;
  }));
  $('gearProps').hidden = !sel || sel.skinned; if (!sel) return;
  const names = [...S.nodeNames.keys()].filter(n => S.nodeNames.get(n).isBone); $('grBone').replaceChildren(new Option('Model root', ''), ...names.map(n => new Option(n, n))); $('grBone').value = sel.bone; for (const f of FIELDS) $(fid(f)).value = sel[f];
}
export function initGear(h) {
  hook = h; $('grBone').oninput = () => { sel.bone = $('grBone').value; hook('move', sel); };
  for (const f of FIELDS) $(fid(f)).addEventListener('input', () => { const v = parseFloat($(fid(f)).value); if (!sel || !isFinite(v)) return; sel[f] = f === 'scale' ? Math.max(0.001, v) : v; hook('move', sel); });
}
