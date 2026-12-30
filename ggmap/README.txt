GGMAP
=====
A level editor for Quake style games. You build with solid brushes on a grid, looking around in 3D the way the Reflex Arena
editor does it, and save for the game you want. Windows, Vulkan, no installation: start ggmap_prebuilt.exe.


GETTING AROUND
--------------
Tab               look around with the mouse / free the mouse for the panels
W A S D           fly, Space and C go up and down
Wheel             flying speed while looking, zoom otherwise
Right button      hold to look around while the mouse is free
Middle button     pan the flat views
Numpad 7 1 3      top, front and right view, with Ctrl the opposite side. Numpad 5 goes back to 3D
F                 go to the selection
0                 walk around in the map, 0 again to go on editing
F1                all keys


AI (LET A MODEL BUILD WITH YOU)
-------------------------------
"AI" in the top bar opens a window next to the 3D view. The model works in the map you have open, you watch it and go on editing.
Every call is one undo step, "Undo ... AI steps" takes back everything at once. A call that fails changes nothing.

Chat              pick a server under "Change", say what you want. Claude, ChatGPT, Gemini, OpenRouter with a key of yours; Ollama,
                  LM Studio, llama.cpp and other OpenAI style servers on this PC without one. The key is stored encrypted for your
                  Windows user in ggmap.cfg and only goes to the address shown. Local models have to be ones that can use tools.
                  What you write and what is in the map goes to that server, nothing else does
Desktop programs  Claude Desktop, Cursor, LM Studio, Windsurf...: "Connect other programs", tick "Let AI programs connect", press "Copy
                  setup (JSON)", paste it into the program's MCP settings, restart it. In Claude Desktop that is Settings, Developer,
                  Edit Config. It looks like this, with the path of your ggmap:
                  { "mcpServers": { "ggmap": { "command": "C:\\...\\ggmap_prebuilt.exe", "args": ["--mcp"] } } }
                  If ggmap is not open, the first call starts it. After moving the exe, copy the setup again
Claude Code       claude mcp add ggmap -- "C:\...\ggmap_prebuilt.exe" --mcp     ("Copy Claude Code command" has it ready)
By address        http://127.0.0.1:7420/mcp for programs that take an MCP address (streamable HTTP)
Own scripts       GET http://127.0.0.1:7420/api/tools lists the tools, POST /api/<tool> with a JSON object runs one, /api/openai-tools is
                  the list for chat/completions, /api/guide the instructions for the model. For example
                  curl http://127.0.0.1:7420/api/add_brushes -d "{\"shapes\":[{\"min\":[0,0,0],\"max\":[64,64,64]}]}"

The tools: boxes, ramps, cylinders, cones, prisms and hulls, rooms with doors and windows, cutting, live stairs, pipes and cliffs, entities,
doors out of brushes, textures, moving, turning, copying, the brush operations, map check, saving and exporting. It can also ask for
pictures of the map from any side, with ids written on the objects or without the roof, to look at its own work.
More shapes        arches, domes, spheres, tubes, walls and walkways along a path, hilly ground that can be sculpted, decals and signs
Changing           live stairs, pipes and cliffs after they were placed; single faces, aligned, fitted or wrapped around corners
Libraries          prefabs and stair designs (place, save, update all copies), texture sets, plain textures and signs, PNG import, skies
Light              pictures lit by the lights, the sky and the lamps of the map, with shadows. Close to the game, not the same: no
                  bounced light, no light styles
Testing            walks through the map with collision, finds the way between two places (steps, jumps, drops, teleporters, jump pads,
                  lifts, ladders, water), measures jumps, travel times, dead ends, sight lines. The map check also finds holes to the
                  outside, triggers and doors that point at nothing and items nobody can reach. It knows plain running and jumping,
                  no rocket or strafe jumps
Compile and start  with the compilers and commands you set up, see COMPILING. The AI can run them but never change them
Safety: connecting is off until you switch it on, only programs on this PC get in and web pages are turned away. An AI can
save the project you have open and export it to where you exported it last, everything else it writes goes into the maps folder next to
ggmap. It has to ask for overwriting other files there, and can not undo your own steps. Any program on this PC
can connect while it is on, there is no password.


COMPILING (F9)
--------------
"Compile" in the top bar, or F9. F9 again exports the map and compiles it.
Entities only     updates lights, items and so on in a map compiled before. Not for changed brushes
No light          quick, to run around in it. The game shows it fully bright
Basic light       fast vis and fast light with shadows
Final             full vis and the best light of each compiler. Can take hours on a big map
My own command    whatever you write. Full paths, && between steps, no shell. {map} is the exported file, {base} the same without
                  ending, {name} its name, {dir} its folder, {game} the folder of the game
Every game has its own compiler. q3map2 only makes maps for Quake 3, Warsow and Warfork:
  Quake 3, Warsow, Warfork   q3map2, for example out of NetRadiant-custom
  Quake 1, Quake 2           ericw-tools (qbsp, vis, light). Quake 2 needs version 2.0
  GoldSrc                    SDHLT, VHLT works too
  Half-Life 2                vbsp, vvis, vrad out of the Source SDK Base 2013, a free tool on Steam
  Doom 3, Quake 4            the game itself (dmap). No light to compile, the game does it live
  Cocaine Diesel             ggmap itself, or dieselmap. No light to compile either
"Default" is the one ggmap finds: in a folder named compilers next to ggmap.exe (subfolders are fine), near the game, or in the
usual places. ggmap comes without compilers. "Another one" is a path of your own, a program or its folder. Click between the
two whenever you like, the path stays.
The result is copied into the maps folder of the game, a file of the same name that is not from ggmap is kept as .bak. With a
start command in the Settings, like "C:\Quake III\quake3.exe" +devmap {name}, the game can start right after it.


GAME FOLDERS (SETTINGS)
-----------------------
"Settings" in the top bar has one folder per game: Quake 1, Quake 2, GoldSrc, Quake 3, Warsow, Warfork, Doom 3, Quake 4,
Half-Life 2, Cocaine Diesel. Type or browse to it (the folder of the game itself is fine, ggmap finds id1, baseq3, basewf and so on
in it), or let "Find installed games" look through your Steam libraries. The game picked in the top bar is the one that is loaded:
Textures          out of .pak, .pk3, .pk4, .vpk and .wad files and loose folders, archives in the order the game uses. In the Textures
                  tab under "From the game". For Quake 1 also those inside its maps, an export puts the used ones into
                  <map>_tex.wad
Shaders           .shader, .mtr, .vmt and .cdmaterial files: which picture to show, see-through, holes, two sides, not solid
Entities          the .def, .ent or .fgd in the game's folder, for Doom 3 and Quake 4 the .def files of the game. Another list can be
                  set below the folders. Without any there is a small built-in one
Models            entities show the model the game gives them. For the ones with a model key, "Pick a model" in the Entities tab lists
                  all models of the game. Reads MD3, MD2, MDL (Quake, Half-Life, Source), MD5, ASE, OBJ, LWO, IQM and GLB. They stand
                  still. "Show models" turns them off
"Load again" reads everything once more after you changed files. ggmap changes nothing in there, only exported texture sets go there.


THEMES
------
"Look" at the bottom of the Settings has the colors of the interface: Stone (the first look), Plum, Midnight, Coal, Moss, Lilac,
Ice and Mono. Click one and it is there, ggmap remembers it. To make another one, add a row to THEMES in src\theme.h and build.


SKIES
-----
"Pick a sky" on the left lists the skies of the picked game with a small picture of each. Click one and the map has it, the 3D view
shows it right away through the sky faces and wherever there is nothing. The right button still looks around next to the window.
On the selection  turns the selected faces or brushes into sky. New ones can also get the texture tools/sky
Show the sky      off: sky faces show their plain texture (also the "Sky" checkbox on the left)
Moving            clouds drift and layers turn as in the game
Where the pick goes, and what is drawn:
Quake 3, Warsow, Warfork    the sky shader on all sky faces: its box far away, then its cloud layers with their blending, scrolling,
                            scaling, turning, stretching, waves and turbulence, at the height the shader gives
Doom 3, Quake 4             the material on all sky faces, its cube map only
Quake 1                     the sky texture on all sky faces with its two layers, or six pictures from gfx/env into the sky key
Quake 2                     the sky key of worldspawn, with skyrotate and skyaxis
GoldSrc, Half-Life 2        the skyname key of worldspawn
Cocaine Diesel              nothing to pick, the game has one sky for all maps. ggmap draws its own version of it



BRUSHES
-------
Click            select. Ctrl adds or removes. Dragging from an empty spot draws a rubber band
Drag              move at the same height. Alt moves up and down
White line        point near an edge of a selected brush: the white line shows which side a drag will resize
Shift             holds on to the selection, also when you point past it
V                 vertices: drag the dots, Alt up and down. The small dots move whole edges. Hold Shift while dragging to
                  snap onto the corner or edge under the pointer, of the same or any other brush. A pulled edge snaps to a
                  corner with the end that is closer, and lies flush on edges that run the same way
Holding a key     Shift, Ctrl and Alt light up what they do in the status bar, the panels, tooltips and the list of keys
G                 clone, a step closer to you and a step up
Backspace         delete
Z, X              undo, redo
R                 turn 90 degrees. Arrows, PgUp and PgDn nudge by one grid step
J                 hide the selection, or show everything when nothing is selected
L                 select everything that touches. Shift+L: everything with the same texture
[ ]               grid size. Ctrl+G snapping, Alt+G grid on faces, Shift+X moves the cursor and the floor grid
I                 edge lengths
Ctrl+C X V A      copy, cut, paste at the cursor, select all


DRAWING AND CUTTING
-------------------
B N P K           box, cylinder, prism, stairs. Drag or click the floor plan, move for the height, click
U                 pipes, see below. Shift+U pipe brushes. With boxes selected both connect them
O                 cliffs, see below. Shift+O makes one out of the selected boxes
Shift+B N P       the same shapes cut out of the brushes they touch (or only out of the selected ones)
Hold Shift        while drawing the floor plan: a turned box, first the side, then the width
Q                 clip along a line. R picks what stays, E does it
E or Enter        the next obvious step. It is shown in the bottom line:
                    after a box: turns it into a room
                    after a cut that goes past the brush: lines it with walls, a corridor
                    two selected faces: a bridge between them
                    brushes that fit together: one brush
                    after placing two prefabs: another one, the same step further
While you draw, a grid lies on the surface you draw on. It covers the shape, fades out past it and grows along with it.
In the flat views cuts go all the way through.
Cuts and Subtract first cut a tight box around the hole out of the brush, so the big brush stays in a few straight pieces. Only the
small block in that box is cut to the shape of the hole, with the small pieces in its corners. A hole that does not go through gets
one piece under it.


STAIRS
------
K draws stairs. With "Grow mode" on the left (the default) you sketch them:
Click             where they start (the middle of the first step). Then they grow after the pointer in whole steps of the size on
                  the left, 8 high and 16 deep unless you change it. The height follows from the number of steps
R                 turns them. Shift+R or arrow right the other way
1                 sets the flight down, the next one goes left. 1 again: right, and so on
2, 3              sets it down and splits into two or three. A new piece is as long as the one before until you move the pointer
4                 sets it down and comes back beside it, over a double landing. 4 again: on the other side
5                 side walls on and off. While they are on, the wheel changes their height and Shift+wheel their width. Ctrl+wheel
                  still moves the view
Arrow up, down    the running flight goes up, level or down
Shift+click       sets it down and goes straight on, for longer sketches. Backspace takes the last piece back
Click, E          builds them. Esc drops the sketch
Afterwards click any flight of the stairs to pick it. Pull the white square to change its length, click the arrow next to it for up
or down. The keys: arrow up and down add and take a step, PgUp and PgDn go up, level, down, arrow left and right pick another
flight, Esc lets go. The window has the same, plus its width, "Grow on" to keep drawing from the end of that flight, and Remove.
What comes after a flight moves along. Works for stairs from the designer too, and the designer opens these.

Grow mode off: draw the floor plan, then the height. R turns them.

Either way they are built as usual, one triangular brush per step and one big caulked triangle that fills the rest down to the
ground, and they stay live until you say otherwise:
Dots on the box   drag them to make the stairs longer, wider or higher. Steps are added and removed as needed
Window            shows one step. Click its tread, riser or side, pick a texture, and every step gets it. Scale, shift, turn, or
                  Fit U and Fit V, which keep filling the step after a resize. "Step U +" shifts the texture a bit more on each step
In the 3D view    painting any single step (Shift+M, Alt+click, T, the Face tab) also changes all of them
Settings          step height or step count, whole units, side walls, and other builds: solid blocks, sloped slab, open steps
Shape             straight, or a 90 degree turn to the left or right. The box is then the corner the stairs turn around in, and
                  "Stair width" says how wide the steps are. Everything else works the same. A curve can not have one big
                  triangle under it, so every step gets its own caulked piece of filler. Step depth is measured along the
                  middle. With the angle locked, the turn gets wider as steps are added
L-shaped          for straight stairs: adds a landing, as deep as the stairs are wide, and the same stairs again on top of it,
                  turned by 90 degrees to the left or right. The landing and the filler under the upper half reach down to the
                  ground, so nothing is open. The box and its sizes are those of the lower half, the upper half follows
Side walls        run at the angle of the stairs. Rail height is their height at the first step: the height of one step makes
                  them flush with the front edges of all steps, more makes them stick out
Lock angle        every step keeps its height and depth, and resizing only adds or removes whole steps. Pull the stairs longer
                  and they also get higher along the same slope, and the other way round. The opposite end stays in place.
                  The window then has fields for the number of steps and the size of one. If the last tread was deeper than
                  the others, it gets the same size. Also in the settings for new stairs drawn as a box: they are locked once
                  drawn. Sketched stairs always are
Finalize          turns them into plain brushes, each on its own
Moving, turning, flipping, cloning and copying keep them live. Cutting into them makes plain brushes of them, undo brings the
live ones back. "Whole units" picks a number of steps that puts the corners on whole units when there is one close by, so stairs
100 high get 10 steps of 10 instead of 7 of 14.29. The sides of the filler are caulk too: give them a texture (Filler in the
window) where they can be seen. Copies of a prefab are always plain brushes.


STAIRS DESIGNER
---------------
"Stairs designer" on the left (or "Open in the designer" in the window of live stairs) shows the stairs as a plan from above, with
the 3D view live next to it. Dots are landings, the flights run between them. The number at a landing is its elevation.
+ signs           click one to add a flight, or drag it out to aim it. Left, Straight and Right in the column do the same
Drag a landing    moves it on the grid. Shift: only longer or shorter, same angle
Wheel             over a landing: its elevation. Elsewhere: zoom. Drag the empty paper to scroll, F shows everything
Column            elevation, length, width, turn in degrees and rise as numbers. Turn is measured from the flight before
Split 2, Split 3  two or three flights go on from the landing. Split angle sets the angle for all of them at once, All long
                  and All rise their length and height. Every flight still has its own numbers
Back              a double landing, and back beside the flight before (Shift: on the right)
Up, Level, Down   which way the picked flight goes. "Going up" and "Going down" do it for the flights you add next, "All up" and
                  "All down" for all of them. The start stays where it is
Lock angle        every flight gets steps of the same size: longer flights go higher, higher ones get longer. New designs are
                  locked to steps 16 deep and 8 high. Stairs you open in the designer keep their steps, one button locks them to
                  that size too
Start from a      L, turn back, splits, a square tower and so on, made from the first flight
shape
Move the rest     changing a landing takes everything after it along. Ctrl while dragging does the other thing
Under it          landings and flights are filled down to the ground. Where they cross above another flight they stay open below,
                  "Thickness" thick. Can be set for each one. A design that stays level all over becomes a walkway that thick
Delete            over the plan: removes the flight and what comes after it. Esc or Done closes the designer
Saved designs     the row above the plan. Type a name and Save, then pick it from "My designs..." in any map. A loaded design
                  replaces the open one, starts at the same place and in the same direction, and brings its settings and textures.
                  Saving under the name of another design asks for a second click. The files are in the stairs folder next to
                  the exe (.ggstairs), so they can be copied and shared. Delete only renames the file to .deleted
Landings take the shape their flights need, so everything is sealed. The bar below the plan says when flights run into each other,
have no room for their steps or leave less than 72 units of headroom; click it to go there. All of it is one set of live stairs:
one texture for all steps, undo, Finalize, projects and export work as above. Flights at odd angles can not have all corners on
whole units, so leave "Whole units" in the top bar off when exporting those.


PIPES
-----
Pipes run from box to box. Where they turn they get a bend, where they split a fitting, and where the radius changes a cone.
There are two kinds, and "Patches" and "Brushes" in their window switch between them at any time:
Pipes (U)         smooth ones out of curved patches. Connectors are curved too: pipes of about the same size melt into each other,
                  thin ones leave thick ones through a proper hole
Pipe brushes      (Shift+U) the same out of brushes, with as many sides as you pick
Patches exist in Quake 3, Warsow, Warfork, Doom 3 and Quake 4 maps. All other games have none, Cocaine Diesel neither: there the
pipes are saved as brushes with the Sides and Cuts they would have as pipe brushes. In the project they stay curved.
Connect boxes     draw a few boxes, select them, then either of the two. The boxes turn into joints and each is connected along
                  the shortest way. The size of a box sets how thick its pipe is. Long flat brushes do not count as joints
By hand           with nothing selected: click joint after joint. The wheel changes the radius of the next piece, Alt goes up and down,
                  Shift stays on one axis. Click a pipe or a joint to branch off or to connect to it, Ctrl+click makes a box a joint.
                  Backspace takes the last piece back, E or Esc ends it
Afterwards        click any piece of a pipe to pick it. Pull the white square for its radius, or arrow up and down. Arrow left and
                  right pick the next piece, Delete removes it
Joints            drag the yellow boxes, Alt for up and down. Click one to pick it, then Ctrl+click another to put a pipe between
                  them, also to close a ring. Any number of pipes can meet at a joint
Window            the radius ("Use for all" copies it to every piece), "Add a joint" in the middle of a piece, "Branch off", the
                  place of a joint in numbers, and the textures for the outside, the inside and the ends
Curves            patches: 4 around is the usual Quake 3 cylinder with its corners on the grid, 8 is rounder
Sides             brushes: how round the pipes are
Bend, Cuts        how wide the turns are, and into how many pieces they are cut. Few cuts make fewer brushes. For patches Bend also
                  sets how softly connectors flow into each other. Turns steeper than 90 degrees always get extra pieces
Fit to bends      pipe brushes: the texture is always slanted to follow the cuts, but a flat side of a bend can only come close. This
                  button cuts the brushes in bends and cones into triangles, so it lines up exactly. A 90 degree turn with 12 sides
                  goes from 4 brushes to about 90. The straight parts stay whole. Click again to go back
Rings             flanges at the ends of the pieces, 0 for none
Hollow            open pipes with a wall, open through all bends and splits, so big ones can be walked through. "Lids" closes the ends
Finalize          turns them into plain brushes, also the curved ones. To keep the curves just leave them live
A red box means the pipes there are too short or thick, so the bend or fitting has no room. Move the joint or make them thinner. Faces between the pieces are caulk. Like stairs they stay live when moved, turned, cloned and saved in a project, and cutting
into them makes plain brushes of them. Copies of a prefab are always plain brushes. Few corners of a pipe are on whole units, so
leave "Whole units" in the top bar off when exporting.


CLIFFS
------
A cliff is a set of cubes you put together. They melt into one outline and the rock is cut into their sides, so it never sticks out
of them. Like stairs it stays live until you finalize it.
O                 draws cubes: floor plan, then height. Keep drawing, every cube joins the same cliff. Esc is done
Shift+O           turns the selected boxes into one cliff ("Boxes to cliff" on the left)
Cube shapes       Cube, and three bends: Round, Angled and Inner (curved inwards). A bend looks at the cubes next to it and leads
                  from one to the other. R turns it. "Angle" turns a single cube, so walls can meet at any angle
Click a cube      at the dot in its middle to pick it. Drag the middle to move it, Alt for up and down
Other dots        drag: resize. Ctrl+drag: pulls a new cube out of that side. Shift+click: that side gets flat, or rock again.
                  Sides that lie on other brushes are flat by themselves. Delete removes the cube
Rock              layered sandstone, granite blocks, basalt columns, jagged slate, worn limestone, alpine crag, canyon gullies.
                  Picking one sets all numbers below it. "New shape" breaks the same rock in another way
Depth, Size       how far the rock goes into the cubes, and how big its layers, blocks or bumps are
Rough, Lean       small bumps on top, and how far the wall leans back
Top               flat to walk on, with a worn edge, or rough all over
Round top edge    the radius of the edge around the top, 0 for a sharp one. Cubes that end at the same height get one edge around
                  all of them with a level top, also when they start at different heights. The top's texture comes down over it.
                  Next to a higher cube it runs out. Cubes that are thin for the radius get a smaller one. With a worn top the
                  edge is uneven, "Deep" says how much. Takes a few more rows of quads, smaller quads make it smoother
Quads             Coarse, Medium, Fine, or any width and height. Every quad is two triangles and every triangle is a brush, so
                  half the size takes about four times as many. "Crooked quads" hides the grid, "Lines" shows the triangles
Texture           one each for the rock, the top, flat sides and the bottom of cubes that hang over. Painting one triangle in the
                  3D view changes all of its kind. "Top on steps" puts the top's texture on flat steps in the wall
Finalize          turns it into plain brushes. Cutting into it does too, undo brings the live cliff back
Sides inside the rock are caulk. The corners are not on whole units, so leave "Whole units" in the top bar off when exporting. Many
brushes make compiling slow: use func_detail or detail brushes for big cliffs where the game has them.


TEXTURES
--------
M                 current texture on the selection. Shift+M: only on the side under the pointer
2                 select faces. Drag a selected face to push or pull it
Alt+click         paints the last picked face onto this one. The texture runs on around corners
Alt+right click   picks texture and mapping
Shift+Alt+click   stretches it to fit. Ctrl+Alt+click copies the mapping but not the texture
T                 lays an edge of the texture along an edge of the face. Arrows pick the texture edge, F and Shift+F
                  fit it, R resets the scale
Shift+T           a frame to drag, scale and turn the texture. Ctrl snaps to pixels, Shift keeps the proportions
H                 hotspots: every face takes the piece of a trim sheet that fits it best. Shift+H fixes a face

Textures tab: add a folder (PNG, JPG, BMP, TGA, WAL, VTF, WAD), or drop it on the window. Right click makes a favorite.
A textures folder next to the exe is read at the start. The Hotspots button opens the editor that cuts a texture into pieces.


TEXTURE SETS
------------
ggtexture is built into ggmap. "Texture sets" in the Textures tab makes whole sets of matching textures: walls, plain walls, floors,
ceilings, trims, pillars and a trim sheet.
Look              theme, colors, how many textures, and a number: the same number always gives the same set
Right click       on one texture: another version of only that one
Save set          under the name you type. From then on its textures are in the Textures tab, in every map. The files are in the sets
                  folder next to the exe (.ggt). Delete only renames the file to .deleted. Projects remember which sets they use
Size in the map   pixels of one wall texture, and how many units it covers. More pixels later: the map looks the same, only sharper
Trim sheet        one texture with strips and panels in all sizes. Its hotspots come with it, so H fits any side to it at once
Drop a .ggt       on the window to open it. Sets saved in ggtexture itself are in the list too. When a set in the sets folder is
                  changed in ggtexture and saved, ggmap shows the change right away

"Texture the map" puts a set on the selection, or on the whole map when nothing is selected. Walls, floors and ceilings get the
matching textures and line up across brushes, edges and small sides get trims, pillars and pieces of the trim sheet, live stairs get
one step that repeats. Press it again for another try, one undo takes it back. Tool textures, glass and fixed sides stay.

"Export this set" writes the textures for the picked game. Pick the game's folder once. With "Also with every map export" on, a map
export brings the sets it uses along if they are missing or out of date.
  Quake 1             <set>.wad in Quake's own colors. The map names the WAD, so the compiler finds it
  GoldSrc             <set>.wad with 256 colors per texture, and <set>.rad for the lamps (give it to the compiler with -lights)
  Quake 2             .wal and .tga. Needs the game's colors, from pak0.pak in the folder. Lamps give light
  Quake 3, Warsow,    .tga and a shader file, with glow, also entered in shaderlist.txt
  Warfork
  Doom 3, Quake 4     color, normal, shine and glow pictures with a material file
  Half-Life 2         .vtf and .vmt with normal maps, and <set>.rad for the lamps
  Cocaine Diesel      .png files in textures/<set>
Names in Quake 1 and GoldSrc can only have 15 letters, so textures get shorter ones there.


SAVING AND EXPORTING
--------------------
Ctrl+S            saves the project as .ggmap: live stairs, groups, hotspots, hidden brushes, all of it still editable
Ctrl+E            exports the map for the game. Live stairs are plain brushes in it, and stay live in the project.
                  With Shift it asks for another name
Pick the family for the export in the top bar, and the game next to it:
  Quake 1 / Quake 2 / GoldSrc    classic .map
  Valve 220                      .map with texture axes, keeps every mapping
  Quake 3, Warsow, Warfork       .map, classic lines or brushDef
  Doom 3 / Quake 4               .map with brushDef3
  Half-Life 2 / Source VMF       .vmf
  Cocaine Diesel                 .map for dieselmap, plus the finished .cdmap the game loads
All of the formats can be opened too, and opening one and exporting as another converts it. The first time ggmap writes over a
file it did not make, it keeps the old one as .bak. Every two minutes unsaved work goes to autosave.ggmap. Projects from before
this were called .ggm, they still open.

Quake 3, Warsow and Warfork maps look alike. ggmap tells them apart by the weapons and items in them, and keeps the picked game when
there are none.
Each game has a small entity list built in. Set the game's folder in the Settings for the full one, or load a .fgd, .def or .ent.
Clip, sky, trigger, water and the other tool textures get the usual name of the picked game. Liquid and sky names differ from
game to game, so check those.

COCAINE DIESEL
--------------
Pick it on an empty map and you get a gladiator map with two spawns. For a bomb map, remove the gametype key of the world and
add spawn_bomb_attacking, spawn_bomb_defending, a bomb_site, and a plant_area that targets it. "Check the map" in the Map tab
says what is missing.
Entities tab: all entities of the game with their keys (point at one for what it does) and their flags as checkboxes. Triggers
and plant areas get the trigger texture when you tie brushes to them.
Export writes the .map, and the .cdmap unless you turn that off in the top bar. Put the .cdmap in the game's base/maps folder.
A .cdmap opens as well, also packed as .cdmap.zst like the maps that come with the game.
Everything here follows https://github.com/mikejsavage/cocainediesel, no fork of it: map format, special materials, entities and
what their keys do. Entities that only a changed build of the game knows are not in the list.
In that version shooters do not fire yet and lasers are always white, whatever their keys say.
Textures: editor/ holds the special ones (clip, playerclip, weaponclip, ladder, door, wallbangable, glass, trigger). For the
others set the game's folder in the Settings, the names in the map have to be the ones the game knows. Water, hint and
origin brushes are left out, the game has nothing like them. editor/door has the right collision, but the game has no picture for
it, so use a normal texture on doors that should look good. Times such as wait are in milliseconds.


LIMITS
------
What it does not do: vertex colors, several UV layers, open meshes (a brush is always closed and convex), editing single points
of a curve. Curves are made with the pipes. Patches in a Quake 3 or Doom 3 map you open are shown and written back untouched, but
can not be selected or changed. Play mode walks on the brush version of curved pipes and through patches of opened maps. Source
displacements become flat brushes.
Shaders other than skies are shown as one still picture, without moving or layered stages. Models do not play animations.


BUILDING
--------
Run build.bat. It needs the Visual Studio Build Tools (C++), or g++. With the Vulkan SDK installed the shaders are compiled
again, otherwise the ones in src\spv are used. Make a file obj\autotest to run the self test after the build; pictures and a
log go to test_results. For the Cocaine Diesel tests, clone https://github.com/mikejsavage/cocainediesel to obj\cdsrc: its maps have
to come out the same here as in the repository. If there is a dieselmap.exe in ..\leftovers\cocainediesel, both compile them again.

ggtexture is a module: every build takes the newest files from ..\ggtexture\src into src\ggtexture and compiles them through
src\ggtex.cpp, so do not edit that copy. New themes and designs made there are in ggmap after its next build. If the newest version
does not compile, the build says so and uses the last one that did. Without a ..\ggtexture folder the copy is used as it is.

The grid lines (shaders\world.frag) follow "The Best Darn Grid Shader (Yet)" by Ben Golus:
https://bgolus.medium.com/the-best-darn-grid-shader-yet-727f9278b9d8

The feature list follows Anvil Level Design by Alex Hetherington, a Blender add-on, and the controls follow the Reflex Arena
editor. All code here is our own.
