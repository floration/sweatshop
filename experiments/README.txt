SPRITE BAKER
============
Turns a rigged 3D character (FBX / GLB / GLTF) plus separate animation files into
classic directional 2D sprite sheets (Ragnarok Online / DOOM / isometric RPG style).

Stack: one HTML file + JavaScript, three.js 0.160 (FBXLoader, GLTFLoader) loaded
from the jsDelivr CDN. The GIF encoder, ZIP writer, palette quantizer and pixel-art
filters are written in the page itself. Needs an internet connection the first time
so the browser can fetch three.js.

HOW TO USE
----------
1. Open index.html in Chrome or Edge (Firefox works too, but only with ZIP output).
2. Base model: pick the character file, e.g. uploads/Paladin_J_Nordstrom.fbx.
   Embedded textures load automatically. If the textures are separate files, add
   them under "External textures" first, then load the model.
3. Animation files: pick every action file at once, e.g. uploads/sword_and_shield_*.fbx.
   Tracks are matched to the base skeleton by bone name (Mixamo "mixamorig:" prefixes
   and numbered prefixes are handled). The Tracks column shows how many matched.
4. In the table, choose which animations to export, rename them (the name becomes
   the file name: idle.png, attack.png ...), set the frame count, loop, and root motion:
     keep          - leave the root bone's movement alone
     remove drift  - remove net travel but keep sway and bob (walk/run in place)
     lock in place - pin the hips horizontally over the pivot
   "auto" picks "remove drift" for clips that travel more than 8% of body height.
5. Check the live preview (all directions at once, with the pivot and ground line),
   then press "Bake to folder..." (Chrome/Edge) or "Bake to ZIP".

SETTINGS
--------
Directions 4 / 8 / 16 / 32 (S, SE, E, NE, N, NW, W, SW ... compass names).
Camera elevation (0 = side view, 26.57 = 2:1 pixel iso, 30 = iso, 35.26 = true iso).
Facing offset for models that don't face +Z.
Framing: one scale and pivot shared by every animation (default), or per animation.
Padding and zoom. Sprite size 64 / 128 / 256 / 512. Supersampling 1x / 2x / 4x.
Shading lit / toon / unlit, ambient and key light, force-opaque materials.
Pixel-art mode: pixel size 1/2/4/8, nearest-neighbor or area downscale, hard alpha,
1px outline. Palette reduction to 4..256 colors, shared by every frame (median cut).

HOW IT WORKS
------------
- Orthographic camera, fixed. The character spins on a pivot at its feet, so camera,
  lights, scale and framing are identical in every direction.
- Before rendering, the skinned mesh is posed on the CPU for every frame and the
  exact silhouette is projected for every direction. The tightest frame that fits
  all of them sets one fixed scale, so nothing gets cropped and nothing shifts.
- Each animation frame is posed once and all directions are rendered from that pose,
  so the directions stay perfectly in sync.
- Looping clips sample N frames over [0, length) (frame N would equal frame 0);
  one-shot clips sample N frames over [0, length] so the final pose is included.

OUTPUT
------
output/<character>/
  idle.png, attack.png, ...   one sheet per animation: rows = directions, columns = frames
  frames/<anim>/<DIR>_000.png  every frame as its own PNG
  metadata.json                animation, direction, frame index, duration, size,
                               pivot and sheet coordinates for every frame, plus settings
  preview.gif                  all animations, all directions
  previews/<anim>.gif          one GIF per animation
  contact_sheet.png            every frame of every direction, pivot marked,
                               bad frames outlined in red
  qc_report.txt                quality-control results (also in metadata.json "qc")

QUALITY CONTROL
---------------
- Clipping: any frame with pixels on its outer edge is reported.
- Empty frames are reported.
- Jumps: the root bone is projected for every frame/direction, and steps larger than
  4% of the sprite size between frames are flagged.
- Same size and pivot for every frame (pivots differ only with per-animation framing).
- Ground contact: range of the lowest opaque pixel, and a warning if the character
  floats above the pivot.
- Missing standard actions (idle, walk, run, attack, cast, hit, death), tracks that
  match no bone, and animations that fail to render.

SAMPLE FILES
------------
uploads/ has a Mixamo paladin plus idle, crouch and attack clips to try it with.
