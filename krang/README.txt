KRANG
A lighthouse keeper's laser puzzles on chunky little islands, drawn like a 1990s console game (240 lines,
wobbly textures, jittery vertices, 15-bit colour). Walk the hub, step into a puzzle, push mirrors, glass and
prisms around until every crystal gets exactly the light it wants. Each puzzle you solve raises new land out
of the sea. Between the four island groups stand gates: light puzzles built right into the hub that you solve
with what the islands just taught you. Light all sixteen crystals and all four gates and walk to the lighthouse.
Raw Win32 + Vulkan 1.3 in C++, no libraries.

build.bat   compiles krang.exe (Visual C++ or g++). Before that it builds and runs obj\verify.exe, which solves
            every puzzle and every gate by brute force and walks the hub from start to finish, so a broken
            puzzle fails the build.
krang_prebuilt.exe   ready to run.

KEYS
arrows / wasd   walk, push
z (or backspace) undo, as far back as you like (on the hub too)
r               reset the puzzle (undo brings it back). On the hub it puts every hub piece back.
q / e           turn the view a quarter (walking follows the view)
esc             leave the puzzle; on the hub press twice to quit
m               music on/off       f11 or alt+enter  fullscreen
In the hub, walk into a stone pedestal to enter its puzzle.

THE PIECES
lamp            shines one colour in one direction. Fixed.
crystal         wants exactly the colour on its pedestal. Lights mix: red + blue = magenta, red + green = yellow,
                green + blue = cyan, all three = white. Too much is as bad as too little; a ring on the pedestal
                shows what it is getting. Black crystals want no light at all and flash red when touched.
mirror  / \     turns light 90 degrees, both faces. Push it.
half mirror     lets light through and turns a copy of it.
turnstile       a mirror bolted to a pink stone. Walk into it to swing it the other way.
coloured glass  only lets its own colours through (yellow glass = red + green, and so on). Push it.
prism           red turns left, green goes straight on, blue turns right (left and right as the light travels).
crate           blocks light. Push it into the sea and it sinks into a bridge you can walk on.
you             block light too.

THE ISLANDS
the shore      A first light  B dogleg  C low tide  D swivel           then the west gate (crates and mirrors)
the glasshouse E two panes  F half light  G stand here  H glasshouse   then the north gate (glass)
the prism isles I prism  J magenta  K backwards  L rainbow road        then the east gate (a prism)
the reach      M double duty  N no blue  O two prisms  P lighthouse keeper   then the last gate (everything)
A gate stays open once its crystal has been lit.
Progress is saved in krang.sav next to the exe (delete it to start over).

SOURCE
src/logic.h    the rules: moving, pushing, sinking, tracing light, and the breadth-first solver
src/levels.h   the sixteen puzzles as text, and the hub laid out by coordinates with its four gate courtyards
src/verify.cpp build-time check: prints the shortest solution to each puzzle and gate, then walks the hub
src/main.cpp   window, input, hub, puzzles, drawing, UI       src/mesh.h  shapes and the 5x7 font
src/render.h   Vulkan: draws at ~240 lines, no AA, blows the pixels up    src/audio.h synthesised sounds, sea, marimba
shaders/       GLSL: vertex snapping, affine procedural textures, ordered dither. build.bat recompiles them into
               src/spv/ when the Vulkan SDK is installed; otherwise the committed SPIR-V headers are used.
krang.exe --level K --moves URDR --shot k.png   jumps into a puzzle, plays moves and saves a screenshot.
krang.exe --solved 8 --gates 1 --pos 4,12 --shot h.png   the same on the hub.
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
