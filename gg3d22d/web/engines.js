// Files other programs can open directly: a packed atlas with JSON, Godot SpriteFrames, a Unity importer, and an .aseprite document.
// A frame is { name, tag, loop, ms, cv, maps: { normal: canvas, ... }, sheet, x, y, w, h, pivot: { x, y } }; frames with the same tag follow each other.
import { canvasBlob } from './encode.js';

const mk = (w, h) => { const c = document.createElement('canvas'); c.width = w; c.height = h; return c; };
const read = cv => cv.getContext('2d', { willReadFrequently: true }).getImageData(0, 0, cv.width, cv.height);
function trimBox({ data: d, width: w, height: h }) {
  let x0 = w, y0 = h, x1 = -1, y1 = -1; for (let y = 0; y < h; y++) for (let x = 0; x < w; x++) if (d[(y * w + x) * 4 + 3]) { if (x < x0) x0 = x; if (x > x1) x1 = x; if (y < y0) y0 = y; if (y > y1) y1 = y; }
  return x1 < 0 ? { x: 0, y: 0, w: 1, h: 1 } : { x: x0, y: y0, w: x1 - x0 + 1, h: y1 - y0 + 1 };
}
const tagsOf = frames => { const t = []; frames.forEach((f, i) => { const l = t[t.length - 1]; if (l && l.name === f.tag) l.to = i; else t.push({ name: f.tag, from: i, to: i, loop: f.loop, ms: f.ms }); }); return t; };

// ---------------------------------------------------------------- packing (skyline, lowest spot first)
export function packRects(list, W, H) { // sets x, y on what fits, returns the rest
  let sky = [{ x: 0, y: 0, w: W }]; const rest = [];
  for (const r of [...list].sort((a, b) => b.h - a.h || b.w - a.w)) {
    let best = null;
    for (let i = 0; i < sky.length; i++) {
      const x = sky[i].x; if (x + r.w > W) break; let y = 0; for (let j = i; j < sky.length && sky[j].x < x + r.w; j++) y = Math.max(y, sky[j].y);
      if (y + r.h <= H && (!best || y < best.y)) best = { x, y };
    }
    if (!best) { rest.push(r); continue; }
    r.x = best.x; r.y = best.y; const e = r.x + r.w, next = [];
    for (const s of sky) { const end = s.x + s.w; if (end <= r.x || s.x >= e) { next.push(s); continue; } if (s.x < r.x) next.push({ x: s.x, y: s.y, w: r.x - s.x }); if (end > e) next.push({ x: e, y: s.y, w: end - e }); }
    next.push({ x: r.x, y: r.y + r.h, w: r.w }); next.sort((a, b) => a.x - b.x); sky = next;
  }
  return rest;
}
async function writeAtlas(out, root, name, frames, point) {
  const seen = new Map(), rects = [];
  for (const f of frames) { // same picture twice = stored once
    const im = read(f.cv), b = trimBox(im); let h = b.w * 31 + b.h; const px = new Uint32Array(im.data.buffer); for (let y = 0; y < b.h; y++) for (let x = 0; x < b.w; x++) h = Math.imul(h ^ px[(b.y + y) * im.width + b.x + x], 16777619);
    const same = (seen.get(h) || []).find(r => { if (r.box.w !== b.w || r.box.h !== b.h || r.maps) return false; for (let y = 0; y < b.h; y++) for (let x = 0; x < b.w; x++) if (px[(b.y + y) * im.width + b.x + x] !== r.px[(r.box.y + y) * r.iw + r.box.x + x]) return false; return true; });
    const r = same || { w: b.w + 2, h: b.h + 2, box: b, f, px, iw: im.width, maps: Object.keys(f.maps).length > 0 }; if (!same) { rects.push(r); if (!seen.has(h)) seen.set(h, []); seen.get(h).push(r); }
    f.at = r; f.box = b;
  }
  const big = Math.max(...rects.map(r => Math.max(r.w, r.h))), area = rects.reduce((s, r) => s + r.w * r.h, 0); let left = rects, page = 0; const kinds = [...new Set(frames.flatMap(f => Object.keys(f.maps)))], files = [];
  while (left.length) {
    const todo = left; let W = 64, H = 64; while (W < big || H < big || W * H < Math.min(area, 8192 * 8192)) { if (W <= H) W *= 2; else H *= 2; }
    for (;;) { left = packRects(todo, W, H); if (!left.length || W >= 8192 && H >= 8192) break; if (W <= H) W *= 2; else H *= 2; }
    const on = todo.filter(r => !left.includes(r)); for (const r of on) r.page = page;
    const base = page ? `${name}_atlas_${page + 1}` : `${name}_atlas`, sheet = pick => { const cv = mk(W, H), x = cv.getContext('2d'); for (const r of on) { const s = pick(r.f); if (s) x.drawImage(s, r.box.x, r.box.y, r.box.w, r.box.h, r.x + 1, r.y + 1, r.box.w, r.box.h); } return cv; };
    await out.write(root + base + '.png', await canvasBlob(sheet(f => f.cv))); for (const k of kinds) await out.write(root + `${base}_${k}.png`, await canvasBlob(sheet(f => f.maps[k])));
    const mine = frames.filter(f => f.at.page === page);
    const json = { frames: Object.fromEntries(mine.map(f => [f.name, { frame: { x: f.at.x + 1, y: f.at.y + 1, w: f.box.w, h: f.box.h }, rotated: false, trimmed: f.box.w !== f.w || f.box.h !== f.h, spriteSourceSize: { ...f.box }, sourceSize: { w: f.w, h: f.h }, pivot: { x: +(f.pivot.x / f.w).toFixed(5), y: +(f.pivot.y / f.h).toFixed(5) }, duration: Math.round(f.ms) }])),
      meta: { app: 'gg3d22d', version: '1.0', image: base + '.png', format: 'RGBA8888', size: { w: W, h: H }, scale: '1', filter: point ? 'nearest' : 'linear', maps: Object.fromEntries(kinds.map(k => [k, `${base}_${k}.png`])), frameTags: tagsOf(mine).map(t => ({ name: t.name, from: t.from, to: t.to, direction: 'forward' })) } };
    await out.write(root + base + '.json', JSON.stringify(json, null, 1)); files.push(base + '.png'); page++;
  }
  return files;
}

// ---------------------------------------------------------------- Godot 4
function godot(frames) {
  const q = s => JSON.stringify(String(s)), sheets = [...new Set(frames.map(f => f.sheet))];
  let t = `[gd_resource type="SpriteFrames" load_steps=${sheets.length + frames.length + 1} format=3]\n\n`;
  sheets.forEach((s, i) => { t += `[ext_resource type="Texture2D" path=${q(s)} id="${i + 1}"]\n`; });
  frames.forEach((f, i) => { t += `\n[sub_resource type="AtlasTexture" id="f${i}"]\natlas = ExtResource("${sheets.indexOf(f.sheet) + 1}")\nregion = Rect2(${f.x}, ${f.y}, ${f.w}, ${f.h})\n`; });
  return t + '\n[resource]\nanimations = [' + tagsOf(frames).map(a => `{\n"frames": [${frames.slice(a.from, a.to + 1).map((_, i) => `{\n"duration": 1.0,\n"texture": SubResource("f${a.from + i}")\n}`).join(', ')}],\n"loop": ${!!a.loop},\n"name": &${q(a.name)},\n"speed": ${(1000 / a.ms).toFixed(3)}\n}`).join(', ') + ']\n';
}

// ---------------------------------------------------------------- Unity: one data file and one editor script that slices and animates
function unityData(name, frames, point) {
  const sheets = [...new Set(frames.map(f => f.sheet))].map(file => { const l = frames.filter(f => f.sheet === file); return { file, normal: l[0].normalSheet || '', sprites: l.map(f => ({ name: f.name, x: f.x, y: f.y, w: f.w, h: f.h, px: f.pivot.x / f.w, py: 1 - f.pivot.y / f.h })) }; });
  return JSON.stringify({ name, point, sheets, clips: tagsOf(frames).map(t => ({ name: t.name, sheet: frames[t.from].sheet, fps: 1000 / t.ms, loop: !!t.loop, sprites: frames.slice(t.from, t.to + 1).map(f => f.name) })) }, null, 1);
}
const UNITY = `// Written by gg3d22d. In Unity: right-click the "*_unity.json" file next to the sheets > gg3d22d > Slice and animate.
#if UNITY_EDITOR
#pragma warning disable 618
using System; using System.Collections.Generic; using System.IO; using System.Linq; using UnityEditor; using UnityEngine;
public static class GG3D22DImporter {
    [Serializable] class Spr { public string name; public float x, y, w, h, px, py; }
    [Serializable] class Sheet { public string file, normal; public Spr[] sprites; }
    [Serializable] class Clip { public string name, sheet; public float fps; public bool loop; public string[] sprites; }
    [Serializable] class Data { public string name; public bool point; public Sheet[] sheets; public Clip[] clips; }
    static bool Ok() { return AssetDatabase.GetAssetPath(Selection.activeObject).EndsWith("_unity.json"); }
    [MenuItem("Assets/gg3d22d/Slice and animate", true)] static bool Check() { return Ok(); }
    [MenuItem("Assets/gg3d22d/Slice and animate")] static void Run() {
        string path = AssetDatabase.GetAssetPath(Selection.activeObject), dir = Path.GetDirectoryName(path).Replace('\\\\', '/') + "/";
        Data d = JsonUtility.FromJson<Data>(File.ReadAllText(path)); var all = new Dictionary<string, Sprite>();
        foreach (Sheet s in d.sheets) {
            var im = (TextureImporter)AssetImporter.GetAtPath(dir + s.file); if (im == null) { Debug.LogWarning("Missing " + s.file); continue; }
            im.textureType = TextureImporterType.Sprite; im.spriteImportMode = SpriteImportMode.Multiple; im.maxTextureSize = 16384; im.mipmapEnabled = false;
            if (d.point) { im.filterMode = FilterMode.Point; im.textureCompression = TextureImporterCompression.Uncompressed; }
            int tw, th; im.GetSourceTextureWidthAndHeight(out tw, out th);
            im.spritesheet = s.sprites.Select(q => new SpriteMetaData { name = q.name, rect = new Rect(q.x, th - q.y - q.h, q.w, q.h), alignment = (int)SpriteAlignment.Custom, pivot = new Vector2(q.px, q.py) }).ToArray();
            if (!string.IsNullOrEmpty(s.normal)) {
                var ni = (TextureImporter)AssetImporter.GetAtPath(dir + s.normal);
                if (ni != null) { ni.textureType = TextureImporterType.NormalMap; ni.maxTextureSize = 16384; ni.mipmapEnabled = false; ni.SaveAndReimport(); im.secondarySpriteTextures = new[] { new SecondarySpriteTexture { name = "_NormalMap", texture = AssetDatabase.LoadAssetAtPath<Texture2D>(dir + s.normal) } }; }
            }
            EditorUtility.SetDirty(im); im.SaveAndReimport();
            foreach (Sprite sp in AssetDatabase.LoadAllAssetsAtPath(dir + s.file).OfType<Sprite>()) all[sp.name] = sp;
        }
        foreach (Clip c in d.clips) {
            var keys = c.sprites.Where(all.ContainsKey).Select((n, i) => new ObjectReferenceKeyframe { time = i / c.fps, value = all[n] }).ToList(); if (keys.Count == 0) continue;
            keys.Add(new ObjectReferenceKeyframe { time = keys.Count / c.fps, value = keys[keys.Count - 1].value }); // the last frame lasts as long as the others
            var clip = new AnimationClip { frameRate = Mathf.Max(1, c.fps) };
            AnimationUtility.SetObjectReferenceCurve(clip, EditorCurveBinding.PPtrCurve("", typeof(SpriteRenderer), "m_Sprite"), keys.ToArray());
            var set = AnimationUtility.GetAnimationClipSettings(clip); set.loopTime = c.loop; AnimationUtility.SetAnimationClipSettings(clip, set);
            AssetDatabase.CreateAsset(clip, dir + d.name + "_" + c.name + ".anim");
        }
        AssetDatabase.SaveAssets(); Debug.Log("gg3d22d: " + all.Count + " sprites, " + d.clips.Length + " clips");
    }
}
#endif
`;

// ---------------------------------------------------------------- .aseprite (layers: the sprite, then its maps, hidden)
const zlib = async u8 => new Uint8Array(await new Response(new Blob([u8]).stream().pipeThrough(new CompressionStream('deflate'))).arrayBuffer());
class Buf {
  constructor() { this.p = []; this.n = 0; }
  raw(u8) { this.p.push(u8); this.n += u8.length; return this; }
  num(size, v) { const b = new Uint8Array(size); for (let i = 0; i < size; i++) b[i] = v >>> 8 * i & 255; return this.raw(b); }
  u8(v) { return this.num(1, v); } u16(v) { return this.num(2, v); } u32(v) { return this.num(4, v); } zero(n) { return this.raw(new Uint8Array(n)); }
  str(s) { const b = new TextEncoder().encode(s); return this.u16(b.length).raw(b); }
  chunk(type, b) { return this.u32(b.n + 6).u16(type).raw(b.done()); }
  done() { const o = new Uint8Array(this.n); let a = 0; for (const x of this.p) { o.set(x, a); a += x.length; } return o; }
}
export async function aseprite(frames) {
  const W = Math.max(...frames.map(f => f.w)), H = Math.max(...frames.map(f => f.h)), kinds = [...new Set(frames.flatMap(f => Object.keys(f.maps)))], layers = ['sprite', ...kinds], body = new Buf(), tags = tagsOf(frames);
  for (let i = 0; i < frames.length; i++) {
    const f = frames[i], b = new Buf(); let n = 0;
    if (!i) {
      layers.forEach((l, k) => { b.chunk(0x2004, new Buf().u16(k ? 2 : 3).u16(0).u16(0).u16(0).u16(0).u16(0).u8(255).zero(3).str(l)); n++; });
      const t = new Buf().u16(tags.length).zero(8); for (const g of tags) t.u16(g.from).u16(g.to).u8(0).u16(g.loop ? 0 : 1).zero(6).zero(3).u8(0).str(g.name); b.chunk(0x2018, t); n++;
    }
    for (let k = 0; k < layers.length; k++) {
      const cv = k ? f.maps[kinds[k - 1]] : f.cv; if (!cv) continue; const im = read(cv), r = trimBox(im), px = new Uint8Array(r.w * r.h * 4);
      for (let y = 0; y < r.h; y++) px.set(im.data.subarray(((r.y + y) * im.width + r.x) * 4, ((r.y + y) * im.width + r.x + r.w) * 4), y * r.w * 4);
      b.chunk(0x2005, new Buf().u16(k).u16(r.x).u16(r.y).u8(255).u16(2).u16(0).zero(5).u16(r.w).u16(r.h).raw(await zlib(px))); n++;
    }
    body.u32(b.n + 16).u16(0xF1FA).u16(n).u16(Math.max(1, Math.min(65535, Math.round(f.ms)))).zero(2).u32(n).raw(b.done());
  }
  const head = new Buf().u32(body.n + 128).u16(0xA5E0).u16(frames.length).u16(W).u16(H).u16(32).u32(1).u16(100).u32(0).u32(0).u8(0).zero(3).u16(0).u8(1).u8(1).u16(0).u16(0).u16(16).u16(16).zero(84);
  return new Blob([head.done(), body.done()]);
}

export async function writeEngines(out, root, name, c, frames) {
  const e = c.engines, made = []; if (!frames.length) return made;
  if (e.atlas) made.push(...await writeAtlas(out, root, name, frames, c.pixel));
  if (e.godot) { await out.write(root + name + '.tres', godot(frames)); made.push(name + '.tres'); }
  if (e.unity) { await out.write(root + name + '_unity.json', unityData(name, frames, c.pixel)); await out.write(root + 'Editor/GG3D22DImporter.cs', UNITY); made.push(name + '_unity.json', 'Editor/GG3D22DImporter.cs'); }
  if (e.ase) { if (frames.length > 65535) throw new Error('too many frames for one .aseprite file'); await out.write(root + name + '.aseprite', await aseprite(frames)); made.push(name + '.aseprite'); }
  return made;
}
