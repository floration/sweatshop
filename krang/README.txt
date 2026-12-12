KRANG
A lighthouse keeper's laser puzzles on chunky little islands. Walk the hub, step into a puzzle, push mirrors,
glass and prisms around until every crystal gets exactly the light it wants. Each puzzle you solve raises new land
out of the sea, leading to the next one. Light all sixteen and walk to the lighthouse.
Raw Win32 + Vulkan 1.3 in C++, no libraries.

build.bat   compiles krang.exe (Visual C++ or g++). Before that it builds and runs obj\verify.exe, which solves
            every puzzle by brute force and walks the hub from start to finish, so a broken puzzle fails the build.
krang_prebuilt.exe   ready to run.

KEYS
arrows / wasd   walk, push
z (or backspace) undo, as far back as you like
r               reset the puzzle (undo brings it back)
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
the shore      A first light  B dogleg  C low tide  D swivel
the glasshouse E two panes  F half light  G stand here  H glasshouse
the prism isles I prism  J magenta  K backwards  L rainbow road
the reach      M double duty  N no blue  O two prisms  P lighthouse keeper
Progress is saved in krang.sav next to the exe (delete it to start over).

SOURCE
src/logic.h    the rules: moving, pushing, sinking, tracing light, and the breadth-first solver
src/levels.h   the sixteen puzzles and the hub map, as text (the key is at the top of the file)
src/verify.cpp build-time check: prints the shortest solution to each puzzle
src/main.cpp   window, input, hub, puzzles, drawing, UI       src/mesh.h  shapes and the 5x7 font
src/render.h   Vulkan (4x MSAA, one shader pair)              src/audio.h synthesised sounds, sea and marimba
shaders/       GLSL. build.bat recompiles them into src/spv/ when the Vulkan SDK is installed; otherwise the
               committed SPIR-V headers are used, so no SDK is needed to build.
krang.exe --level K --moves URDR --shot k.png   jumps into a puzzle, plays moves and saves a screenshot.
vkheaders/ is Khronos' own declaration of the Vulkan API (Apache 2.0 / MIT).
