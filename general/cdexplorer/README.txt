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
Wires only show for the box under the mouse (on a phone, the box you tapped).
Yellow wires go to what it uses. Blue wires come from what uses it.
The side panel makes itself wide enough for the code. Drag its left edge to size it yourself,
double click the edge to go back.

QFUSION OR CD
  Every box with code shows how much of it is still from qfusion, the engine Cocaine Diesel
  was forked from, and how much the CD devs wrote. The "Qfusion or CD" button colors the map
  by it. In the side panel, the stripe next to the code shows it line by line.
  It comes from git blame over the full history of both projects, following moved code and
  ignoring spacing. A line counts as qfusion if a qfusion commit last changed it, so a
  qfusion line the CD devs edited counts as CD. Comments, blank lines and lone braces are
  not counted, and neither are assets and libraries. A line that is only text, such as the
  obituary words, is not counted either.
  The result is saved in origin.json. It only has to be worked out again when commit.txt
  changes, and the build then says which two histories to clone.

CLAUDE'S NOTES
  Every module, group, file, function, type and data block has a short comment on how good it
  is, with a verdict: good, fine, questionable or problem. It is in the side panel of each box.
  The "Claude's notes" button colors the map by verdict and writes the notes into the boxes.
  Click a verdict in the list to see only those, then "Go to the next one" to walk them.
  The counts in the side panel ("13 problems") are buttons: click one to list those boxes with
  their notes, click a box in the list to go there, then "Next" or "Back to the list".
  Single asset files show the note on their folder.
  The notes come from reading the code, not from running it. They are opinions, and some may be
  wrong. They live in notes\ as plain text, see notes\README.md. The build stops if one names
  something that does not exist, and lists what still has no note in obj\todo\.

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
  tools\renote.js  applies a batch of changed review notes from obj\renote.txt, if there is one
  tools\origin.js  works out who wrote each line (origin_check.js double-checks it)
  tools\check.ps1  opens the page in a headless Chrome or Edge, tests it, takes pictures
  src\             the page

WHAT TO KNOW
  Connections are found by matching names in the code, not by compiling it, so a few can
  be missing or wrong. Links over the network and through function tables were added by hand.
  Where a function exists per platform, wires go to the Windows and Vulkan one.
  Helpers used nearly everywhere (Vec3, Min2, Span ...) only show their wires on themselves.
  The two giant noise tables are cut short.

Cocaine Diesel is by its own developers, built on Qfusion, Warsow and Quake 2. Its source is
under the GNU GPL, and it is included in index.html for reading.
