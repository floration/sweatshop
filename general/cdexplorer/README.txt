COCAINE DIESEL EXPLORER

A map of the whole Cocaine Diesel source code. Open index.html in a browser.
It is one file with everything inside, so it works offline and can be hosted anywhere.

Zoom in and boxes open up:
  module  >  group  >  file  >  functions, types and data  >  the code itself

CONTROLS
  Drag                 move
  Wheel or pinch       zoom
  Click                pick a box: what it does, what it uses, what uses it, its code
  Double click         fly to it
  / or the search box  find any function, file, console command, setting or asset
  Arrows, + and -      move and zoom
  Esc                  close
  Tours                guided walks: one frame, one bullet, joining a server and more
  Wires                turn kinds of connections on and off

The address changes to match what you picked, so you can share a link to one box.
Yellow wires go to what the picked box uses. Blue wires come from what uses it.

BUILDING
  Needs Node.js, nothing else. From the folder above, with a checkout of
  https://github.com/mikejsavage/cocainediesel in cocainediesel\ :
    build.bat
  To map a newer version, update the checkout, put its commit id in commit.txt and build
  again. The build stops and names any new source file that has no home on the map yet;
  give it a line in tools\atlas.js.

  tools\parse.js   finds the functions, types and data in the source
  tools\atlas.js   the hand-written part: groups, descriptions, tours, extra connections
  tools\gen.js     finds the connections, lays out the map, writes index.html
  tools\check.ps1  opens the page in a headless Chrome or Edge, tests it, takes pictures
  src\             the page

WHAT TO KNOW
  Connections are found by matching names in the code, not by compiling it, so a few can
  be missing or wrong. Links over the network and through function tables were added by hand.
  Where a function exists per platform, wires go to the Windows and Vulkan one.
  Helpers used nearly everywhere (Vec3, Min2, Span ...) only show their wires when picked.
  The two giant noise tables are cut short.

Cocaine Diesel is by its own developers, built on Qfusion, Warsow and Quake 2. Its source is
under the GNU GPL, and it is included in index.html for reading.
