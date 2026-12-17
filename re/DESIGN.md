# re: rendering architecture for a PS1 / Resident Evil 2 (1998) style engine

The key choice: **we emulate the PS1's fixed-function hardware instead of approximating it in shaders.** The PS1 GPU is a 2D
triangle rasteriser fed by a fixed-point geometry coprocessor (the GTE). Its "look" comes from specific integer behaviours:
whole-pixel vertices, affine UV stepping, a 15-bit framebuffer, a 4x4 dither, CLUT textures in VRAM, and drawing order instead
of a depth buffer. At 320x240 a CPU can do all of that per pixel with no shortcuts, so each trait is a real pipeline stage you
can switch off, not a filter. Vulkan only puts the finished framebuffer on screen (integer scale, nearest filtering).

Pre-rendered backgrounds are made the way the originals were: an offline renderer at high quality, then degraded to what
the disc held (320x240, MDEC compression, 15-bit). Characters are real low-poly geometry composited over them, with a
baked depth mask for occlusion.

## 1. Architecture

```
 scene.scn ──► Scene (rooms, openings, boxes, lights, cameras+zones, spawn)
                 │ build()
                 ├─► Faces ──► BVH ─────────► BackgroundRenderer (offline bake) ──► .rbg: RGB555 + RGB888 + depth mask
                 ├─► WalkGrid (walkable-area mask, 5cm cells)
                 └─► WorldMesh (tessellated, textured, vertex-lit room polygons for real-time mode)

 per frame (30 fps):
   game logic (Game) ─► CameraSystem picks camera ─► LightingSystem builds a 3-light rig per object
        │
        ▼
   Compositor: background → draw buffer (VRAM) + bind depth mask
               GeometryRenderer: character parts / room polys → GTE → primitives → OT
               TransparencySystem: blob shadow (B-F), glows/sparks (B+F), sorted in the same OT
               OT walked far→near through the Rasterizer (Gpu)
               overlays (fade B-F, flash B+F/4) → Framebuffer display area → RGBA → Vulkan present
```

| Component | Where | Responsibility |
|---|---|---|
| BackgroundRenderer | `bake.h` | Offline: ray-trace each camera's view (soft shadows, AO, supersampled), MDEC-degrade, RGB555 + dither, write the occluder depth mask. Runtime: load and blit the background into the draw buffer. |
| GeometryRenderer | `world.h`, `actor.h` | Model → GTE transform per part, back-face cull, per-vertex lighting/fog, build primitives, insert into the OT at average depth (floors forced to the far end). |
| TextureManager | `psx.h` `TexMgr` | VRAM allocation: 4-bit texture pages, CLUT rows, texture windows for tiling. |
| Rasterizer | `psx.h` `Gpu::tri` | Triangles from integer vertices with top-left fill; quads as two triangles (0-1-2, 1-2-3); affine or perspective UVs; CLUT fetch; texel 0 = transparent; modulation (128 = 1.0); dither; 4 semi-transparency equations; mask bit; size limits. |
| LightingSystem | `game.h` `rigAt`, `psx.h` `LightRig` | Picks the 3 strongest scene lights for an object (with a shadow ray) and turns them into the GTE's directional light matrix + ambient; depth cueing toward a far colour. Rooms use baked vertex colours. |
| CameraSystem | `game.h` `pickCamera`, `Gte::setCamera` | Fixed cameras, zone polygons (current camera first) with a visibility fallback, cut or fade transitions, camera-relative input that holds its basis through a cut. |
| AnimationSystem | `actor.h` `Anims` | Keyframed clips (idle, walk, run, back, aim), linear or stepped 15 fps playback, clip cross-fades; rigid one-matrix-per-part skinning; a vertex animation (breathing chest). |
| TransparencySystem | `actor.h`, `game.h` | Alpha test (texel 0000), STP-bit semi-transparency, additive / subtractive / average / quarter modes, blob shadows, particles, screen tiles. |
| Framebuffer | `psx.h` `Gpu` | 1024x512 16-bit VRAM, double-buffered draw areas at (0,0)/(0,240); optional 24-bit target for comparison. |
| Compositor | `game.h` `Engine::frame` | Orders the frame: background, depth mask, OT build, OT draw, overlays, display. |

Game logic (`Game::update`: input, movement, walk-grid collision, firing, particles) never touches the GPU; rendering reads
its state once per frame.

## 2. The frame pipeline

1. **Camera**: `Gte::setCamera` builds the view rotation (rows right, -up, forward) and the projection distance
   H = 120 / tan(fov/2). The baker uses the exact same H and centre, so backgrounds and polygons line up to the pixel.
2. **Background**: the camera's 320x240 RGB555 image is copied into the draw buffer (as RE2's MDEC output was), and its
   depth mask (mm, walls/boxes/ceilings only; floor = "never occludes") is bound.
3. **Geometry**: for each part, CPU composes object×camera into a 4.12 fixed-point matrix + mm translation. Vertices
   (quantised to 1mm or 16mm) go through integer RTPS: `sx = 160 + H*x/z` with integer division. This is where jitter
   comes from. Polygons with a vertex behind the near plane are rejected (no clipping, like hardware).
4. **Lighting**: per vertex, `ambient + Σ(3 lights) max(0, n·L)·colour`, saturated to 0..2 in 1/4096 steps; flat mode
   uses the face normal. Depth cue mixes toward the fog colour by view depth.
5. **Sorting**: each primitive goes into OT bucket `avgZ >> 4`. Last-in draws first inside a bucket. Optional
   z-buffer mode for comparison.
6. **Depth mask**: a character primitive is skipped where `mask[pixel] <= its OT depth` (per polygon, authentic popping)
   or interpolated per-pixel depth (mode 2).
7. **Rasterise** each primitive (see Rasterizer above).
8. **Overlays** go straight to the GPU after the OT: fade (B-F), muzzle flash (B+F/4).
9. **Display**: draw area → RGBA → Vulkan (upload, blit with nearest filtering at integer scale).

Background bake: per 320x240 pixel, 3x3 rays → BVH hit → procedural "1998 CG" material (tile, checker, wood, panel
wainscot, brick, carpet, concrete, crate, metal) → irradiance (ambient×AO + point lights with 3 jittered shadow rays) →
exposure/tonemap → grain → 8x8 DCT with JPEG tables on YCbCr 4:2:0 (MDEC-style) → RGB555 with the PS1 dither matrix.

## 3. Data structures

- `Scene`: `Room{pts, h, floor/wall/ceil material+colour}`, `Opening{a, b, lo, hi, depth, door}`, `Box`, `Light{p, col,
  radius, power}`, `Cam{name, pos, tgt, fov, zone}`, `spawn`, `BakeCfg`. Derived: `Face` (3/4 verts, normal, kind,
  material, local frame), `Seg` collision walls, `BVH`, `WalkGrid`, `geoHash` (for stale-bake detection).
- `Background{c555, c888, depth, hash}`: the `.rbg` file.
- `psx::Prim{n, flags (TEX GOUR SEMI RAW 3D), semi mode, tpage, depth, clut, texture window, maskZ, Vert[4]}` and
  `Vert{x, y, z, r, g, b, u, v}` with u8 UVs and colours like the GP0 packets.
- `psx::Tex{tpage, clut, depth, u0, v0, w, h, window}`; `OT{head[4096], pool}`; `Gte{R 4.12, T mm, H, offsets}`;
  `LightRig{dir[3], col[3], amb, fog}`.
- `RPoly` (room polygon: Z-order verts, baked vertex colours, UVs, texture slot).
- `BoneDef{parent, offset, box, taper, texture region}`, `Key{rootY, euler[16]}`, `Clip{keys, duration}`.

## 4. Subsystem contracts

- Rendering takes `(camera index, mode, actor pose, position, effects)` and produces a frame. It owns no game state.
- `Scene` is the only file format; the editor rewrites just the ambient/light/camera/spawn block and keeps hand-traced
  geometry verbatim.
- Bakes are keyed by a hash of geometry, lighting, camera and bake settings, so stale backgrounds get flagged
  instead of silently misaligned.

## 5. Hard problems (and what we did)

- **Background / polygon alignment**: one projection function shared by the baker and the GTE. Integer snapping still
  moves polygons up to a pixel, as on hardware.
- **Occlusion against a flat image**: the depth mask excludes the floor (feet never sink in) and stores walls, boxes and
  ceilings. RE2 used hand-placed mask sprites; a per-pixel baked mask gets the same result automatically. Per-polygon
  testing keeps the authentic edge popping.
- **No depth buffer**: OT sorting artefacts are kept on purpose; floors go to the far end of the OT, as games did.
- **Affine warping and near-plane holes** on room polygons: tessellate to ≤0.5m cells, as games did.
- **Lighting a character to match a baked room**: boil point lights down to 3 directional lights per object with a
  shadow ray, plus ambient. This is the PS1 limit, and it reads right in the bakes.
- **Camera cuts vs controls**: tank controls by default; camera-relative mode keeps the old basis while the stick is held.
- **Bake cost**: BVH + all cores, about 0.1s per camera for the sample scene.

## 6. Roadmap

1. *(done)* PS1 GPU/GTE emulation, VRAM, OT, toggles; Vulkan presenter.
2. *(done)* Scene format, geometry from rooms/doors/windows/boxes, walk grid, BVH.
3. *(done)* Background baker + depth mask + MDEC/15-bit degradation; stale detection.
4. *(done)* Editor: plan underlay, cameras, zones, lights, spawn, live preview, background baking, hot reload.
5. *(done)* Test mode: skeletal character, tank/camera-relative controls, zone switching, shadow, particles, overlays.
6. *(done)* Floors (levels at an elevation, each with its own plan image), transition doors with a door-opening
   scene, door links across floors (stairs), a full object editor (draw rooms, place doors/windows/boxes/lights/
   cameras, select/move/rotate/rename/describe, undo), scene-as-text export to the clipboard, and a room window.
7. Next: real floor plans → scenes; real stair geometry; animated background layers (flickering lights, fans) as sprite overlays; mesh import (OBJ) for characters/props;
   hand-placed mask overrides; per-camera lighting presets for characters; sound.
8. Later: enemies and items, save rooms, inventory UI, CD-style loading, interlacing/CRT output options.

## 7. Minimal working prototype (this build)

- Input: a `.scn` traced from a floor plan (+ optional plan image underlay).
- Editor: place/aim cameras, draw zones, move lights and spawn, preview through the PS1 pipeline, bake to
  `bake_<scene>/*.rbg|png`.
- Test: walk a 16-part skeletal figure through the baked rooms at 30 fps with camera switching, depth-masked
  occlusion, blob shadow, gunfire flash and sparks; every PS1 trait on a key; real-time room mode for comparison;
  VRAM viewer.
- Self test: `re.exe --shots scene.scn` bakes every camera and renders reference frames into `test_results/`.
