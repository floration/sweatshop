re - a PS1 survival-horror rendering engine + scene maker
=========================================================

Run re_prebuilt.exe. It opens scenes\sample.scn (a placeholder wing until real floor plans arrive).
Other scenes: re_prebuilt.exe path\to\scene.scn, drag a .scn onto the window, or ctrl+O.
re_prebuilt.exe --play starts straight in the test mode. Architecture and roadmap: DESIGN.md.

WORKFLOW
  1. A floor plan comes in -> it is traced into a .scn file (rooms, doors, windows, boxes; see the
     comment block at the top of scenes\sample.scn). "plan <image> <px per metre> <x> <z>" shows the
     plan image under the map.
  2. In the editor, place cameras, aim them, draw their switch zones, move lights and the spawn.
     The panel shows the selected camera live through the PS1 pipeline; a test figure stands
     wherever the mouse points on the map.
  3. B bakes every stale camera into bake_<scene>\<camera>.rbg (+ a .png preview): 320x240,
     15-bit, MDEC-style compression, plus the occluder depth mask.
  4. Enter walks it: fixed cameras, zone switching, the character composited into the backgrounds.
  The scene file is hot-reloaded when it changes on disk; your unsaved camera edits are kept.

EDITOR
  drag a camera square            move it          drag its ring        aim it
  C  new camera at the mouse       Del  delete      Tab  next camera
  Z  draw the camera's zone (click points, right click or Z to finish, Backspace undo)   X  clear zone
     (a camera with no zone takes over when it can see the player)
  PgUp/PgDn  camera height   Home/End  aim height   [ ]  or ctrl+wheel  field of view   (shift = fine)
  L  new light   drag light   +/- radius   ctrl +/- power   U/J light height
  G  spawn at the mouse        B  bake stale  shift+B  bake all  ctrl+B  bake selected
  Enter  play from spawn       shift+Enter  play from the mouse
  space  live polygons / baked background in the preview      W  walkable mask   I  plan image   F  fit
  ctrl+S save   F5 reload   ctrl+O open   right/middle drag pan   wheel zoom

TEST MODE (30 fps, like the original)
  arrows / WASD  tank controls    shift  run    space  aim    ctrl or F (while aiming)  fire
  C  camera-relative controls (direction held through cuts)   T  hard cut / fade between cameras
  [ ]  lock and cycle cameras  L  automatic cameras again      H  help overlay   F12  screenshot
  Renderer toggles: 1 affine/perspective UVs  2 GTE integer snapping  3 dither  4 15/24-bit framebuffer
  5 ordering table / z-buffer  6 depth mask off/polygon/pixel  7 gouraud/flat  8 fog  9 textures
  0 16mm vertex quantisation   P polygon size limits   N stepped 15fps animation
  R real-time room polygons instead of the baked background   V VRAM viewer   M depth mask   K zones/walls
  Esc  back to the editor

BUILD
  build.bat: Visual Studio Build Tools (found via vswhere), falling back to g++. Raw C++17, Win32,
  Vulkan loaded from vulkan-1.dll at runtime (GDI fallback), no libraries, no shaders.
  If obj\autotest exists, the build also runs re.exe --shots: bakes the sample scene and renders test
  frames into test_results\.
