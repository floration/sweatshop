// Touch-ups: pixels painted by hand on a finished frame. They are kept apart from the render and put back on
// after every change and every bake. An edit belongs to tab + model file + animation + frame count + direction + frame + size.
import { S, api } from './state.js';

const edits = new Map(); // key -> Map(pixel index -> 0xAABBGGRR, 0 = erased)
let undo = [], stroke = null, timer = 0;
const owner = () => S.id + '|' + (S.touchName || S.id) + '|'; // the loaded file, so changing the output name loses nothing
export const touchKey = (c, name, frames, d, f) => owner() + [name.replace(/\|/g, '/'), frames, c.dirs, d, f, c.aw + 'x' + c.ah].join('|');
export const touchCount = mine => mine ? [...edits.keys()].filter(k => k.startsWith(owner())).length : edits.size;
export function renameTouch(from, to) { // an animation got a new name
  const a = owner() + from.replace(/\|/g, '/') + '|', b = owner() + to.replace(/\|/g, '/') + '|'; if (a === b) return; let n = 0;
  for (const [k, e] of [...edits]) if (k.startsWith(a) && !edits.has(b + k.slice(a.length))) { edits.delete(k); edits.set(b + k.slice(a.length), e); n++; } if (n) { undo = []; save(); }
}
export function applyTouch(img, key) {
  const e = edits.get(key); if (!e) return;
  const px = new Uint32Array(img.data.buffer, img.data.byteOffset, img.width * img.height); for (const [i, v] of e) if (i < px.length) px[i] = v;
}
export function touchBox(key, w) { const e = edits.get(key); if (!e) return null; const b = [Infinity, Infinity, -1, -1]; for (const [i, v] of e) if (v) { const x = i % w, y = (i - x) / w; b[0] = Math.min(b[0], x); b[1] = Math.min(b[1], y); b[2] = Math.max(b[2], x); b[3] = Math.max(b[3], y); } return b[2] < 0 ? null : b; }

export function beginStroke(key) { stroke = { key, was: new Map() }; undo.push(stroke); if (undo.length > 200) undo.shift(); }
// v: a color, 0 to erase, null to bring the rendered pixel back
export function dab(w, h, x, y, size, v) {
  let e = edits.get(stroke.key); if (!e) edits.set(stroke.key, e = new Map()); const o = Math.floor((size - 1) / 2);
  for (let j = 0; j < size; j++) for (let i = 0; i < size; i++) { const X = x - o + i, Y = y - o + j, p = Y * w + X; if (X < 0 || Y < 0 || X >= w || Y >= h) continue; if (!stroke.was.has(p)) stroke.was.set(p, e.get(p)); if (v === null) e.delete(p); else e.set(p, v); }
  if (!e.size) edits.delete(stroke.key); save();
}
export function undoStroke() {
  const s = undo.pop(); if (!s) return false; let e = edits.get(s.key); if (!e) edits.set(s.key, e = new Map());
  for (const [p, v] of s.was) if (v === undefined) e.delete(p); else e.set(p, v); if (!e.size) edits.delete(s.key); save(); return true;
}
export function clearTouch(key) { const e = edits.get(key); if (!e) return; undo.push({ key, was: new Map(e) }); edits.delete(key); save(); }
export const colorOf = hex => (0xff000000 | parseInt(hex.slice(5, 7), 16) << 16 | parseInt(hex.slice(3, 5), 16) << 8 | parseInt(hex.slice(1, 3), 16)) >>> 0;

function save() { clearTimeout(timer); timer = setTimeout(() => api('store?name=touch', JSON.stringify(Object.fromEntries([...edits].map(([k, e]) => [k, [...e].flat()])))).catch(() => {}), 500); }
export async function loadTouch() {
  try { const o = JSON.parse(await (await api('store?name=touch', null, 'GET')).text() || '{}'); for (const [k, l] of Object.entries(o)) if (Array.isArray(l)) { const e = new Map(); for (let i = 0; i + 1 < l.length; i += 2) if (l[i] >= 0) e.set(l[i] | 0, l[i + 1] >>> 0); if (e.size) edits.set(k, e); } } catch (e) { console.warn(e); }
}
export function forgetTouch() { edits.clear(); undo = []; }
