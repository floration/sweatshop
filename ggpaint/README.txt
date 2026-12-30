GGPaint
=======
A paint program in the spirit of the classic one, laid out after goochie's concept image
(uploads/image.png), with layers and shader paints: animated paint (rainbow, waves, fire,
plasma, ...) that lives in the picture and keeps moving.

Run ggpaint_prebuilt.exe. Drop a picture on the window or run "ggpaint_prebuilt.exe file.png" to open one.

AI connector
------------
AI programs can paint in the open window, and you watch them do it. It's off until you tick "Let AI programs use
GGPaint" under AI in the menu bar. The same window has a Copy button for each way to connect:

- Desktop programs that start MCP servers (Claude Desktop, Cursor and so on): paste the copied text into their MCP
  settings file. For Claude Code:  claude mcp add ggpaint -- "C:\path\to\ggpaint_prebuilt.exe" --mcp
  This opens GGPaint by itself when it isn't running (with the connector on for that run only). If GGPaint is
  already open, the connector has to be ticked.
- Programs that take an MCP address (Streamable HTTP): paste the copied http://127.0.0.1:7801/mcp?key=... address.
- Local models and API models:  python connect\ask.py "draw a lighthouse at night"
  It uses Ollama on this PC unless told otherwise (--base-url for LM Studio, llama.cpp or an online API in the OpenAI
  chat format, --anthropic for Claude's API). The model must be able to call tools. API keys are read from the
  environment variables AI_API_KEY and ANTHROPIC_API_KEY. --help shows examples.
- Your own scripts: GET /tools lists the tools in the OpenAI function format, POST /api/TOOL calls one with its
  arguments as JSON, with "Authorization: Bearer KEY". Send "Accept: text/event-stream" to get every step as it happens.
  GET / explains the rest (/openapi.json, /canvas.png, /window.png).

What it can do: 19 tools for drawing with every tool in the toolbox, colours, patterns, shaders, options, text,
selections, layers, undo, canvas size, opening and saving files, zoom, and looking at the picture. For anything else
it can list the buttons on screen and use the mouse and keyboard like a person would.

What you see: a second, blue pointer with the program's name goes to the buttons it clicks and draws the strokes at a
speed you can follow. The AI panel lists every step while it happens. Its buttons:
- Pause: finishes the stroke, then the canvas is yours until you press Resume.
- Stop (or Esc): stops at once. What was drawn so far is one undo step. The AI can only look until you press Allow.
- Slow / Normal / Fast / Instant: the drawing speed. A call that would take over 20 seconds is sped up to fit.

Safety: only programs on this PC can connect, each needs the key, and web pages are refused. "New key" makes the old
addresses useless. It only opens and saves pictures, and it has to say so explicitly to overwrite a file or throw
away unsaved changes. A connected program can read and save pictures anywhere your Windows account can, so only
give the key to programs you trust. What it paints doesn't count for your achievements.

Shader paints
-------------
Under the colours: a row of 32 dither patterns (the concept's 14 plus diagonals, grid,
cross-hatch, bricks, checkers, diamonds, rings, zigzag, stripes, weave, plus signs, hearts...),
then a row of "no shader" and 31 shader paints (Rainbow, Strobe, Waves, Plasma, Sparkle, Fire,
Pulse, Static, Ocean, Hue Spin, March, Shine, Matrix, Lava, Galaxy, Checker, Glitch, Aurora,
Neon, Disco, Chrome, Rain, Electric, Shimmer, Bubbles, Hypno, Camo, Heartbeat, Candy, Ripples,
Embers). Both rows are as wide as the colour rows. The pattern swatches are always black and white;
the big Preview box (far left of the paint bar, before all the pickers) shows the picked pattern 4x in your colours with the shader on it.
The small box under the colour pair shows just the shader. The first well of both rows (white with a red slash) means "none". March (diagonal stripes), Checker and Candy are
two-colour paints: they use both the foreground and the background colour (right-click swaps them).
Scale: for the brush, calligraphy, stamp, marker, shader brush, line, curve and fill, the left
options box under the toolbox picks how big the pattern and shader are drawn (1x to 4x, each
showing the current pattern at that size). The right box is the brush size (number with - / +).
The swatches are live previews. Pick one and every tool paints with it:
brush, pencil, shapes, fill, text, gradient. Most of them use the colour you paint with as their
base (Waves of blue, Fire tinted green...). Rainbow and March also flow along the stroke.
Shaders have their own row under the patterns; its first well (white with a red slash) is
"no shader" for plain colour. Patterns and shaders are picked separately and combine: with a
pattern the shader fills the pattern's dots and the gaps get the background colour.
The Shader Brush tool (rainbow brush icon) is a soft brush that always paints with a shader.
Scrolling patterns: the first 8 wells on page two of the shader row (arrows, right after "no shader") paint the picked pattern in your foreground
and background colours and keep it sliding that way: up, up-right, right, down-right, down,
down-left, left, up-left (8 px a second, loops seamlessly in GIFs). They draw the pattern at 1x
(the Scale setting doesn't apply) and the background colour is kept slightly rounded (RGB565).

Pages: between the preview boxes and each row (colours, patterns, shaders) are two scrollbar
arrows that flip that row's pages (they wrap round; the mouse wheel over a row flips it too).
Transparent, no pattern and no shader are always the first well of their row, on every page; the
other wells flip. Patterns have 4 pages: the first set, a ramp of ordered (Bayer) dithers from almost
empty to almost full, and more textures (lines, dashes, chevrons, dots, stars, hearts, tartan, squares,
waves, triangles...). Shaders have 4 pages, 109 in all, grouped: the 8 scrolling patterns (arrows), the
two-colour patterns that use both your colours (March, Checker, Candy, Halftone, Stripes, Polka,
Zigzag, Argyle, Tide, Blend, Target, Ooze), then the special shaders with colours of their own,
and last only rainbows (Rainbow, Rainbow Bands, Rainbow Swirl, Rainbow Rings, Rainbow Glitter,
Rainbow Tiles, Rainbow Wave, Strobe, Plasma, Hue Spin, Disco, Tie-Dye, Holo, Confetti, Kaleido,
Trippy, Prism, Spectrum). The shaders include Sunset, Ice, Toxic, Stars,
Scanlines, Lightning, Tie-Dye, Lava Lamp, Zebra, Leopard, Wood, Marble, Gold, Holo, Confetti, Snow,
Clouds, Smoke, Caustics, Radar, Kaleido, Trippy, Swirl, Blocks, Equalizer, Marquee, Fireflies, Sonar,
Thermal, X-Ray, Night Vision, Sepia, VHS, TV Snow, Halftone, Stripes, Polka, Zigzag, Argyle, Tide,
Blend, Target, Ooze (those nine from Halftone on use both colours), Magma, Inferno, Laser Grid,
Circuit, Stained Glass, Prism, Opal, Rust, Slime, Jelly, Fish Scales, Honey, Wormhole, Sparks, Blink,
Breathe, Invert, Dither Fade, Interference, Spectrum and Bokeh. The colour arrows will flip
between palettes once there are more of them (greyed out until then).

Each pixel stores its colour plus which shader it was painted with, so the paint stays animated,
survives layer moves, merges, copy / paste and undo, and is saved in .ggp files.
God Rays (the yellow beams, next to the laser): click to shine a ray of light down from the top edge of the
picture through that spot. Every ray is a random width (up to "Widest ray"), glows, breathes and has dust
glinting in it. The mouse wheel over the picture tilts it (the dotted lines show where the next one goes);
"Brightness %" sets how strong. Right-click uses the background color for the light. The light brightens
what's under it and tints it its own colour (more so the lighter the picture is), so rays show on white too;
where rays cross, their light adds up into one moving beam (no hard edge), and it never darkens anything.
Googly Eyes (next to God Rays): click to stick on a googly eye the set size, or press and drag out to its rim
to size it yourself. The pupil either rolls back and forth along the bottom with a wobble, or round and round
the rim; pick which in the tool options. Each eye starts at a different point so a row of them isn't in sync.
Each eye looks like it has a drop of water over it: a clear dome with a crisp window reflection and a sparkle
at the top left, light glowing through at the bottom right and a darker bluish edge. The shine stays put while
the pupil rolls about underneath, and the dome bends the view a little near its edge like a lens.
Barbed Wire (the last tool, the little heart-monitor trace): draw freehand and it's drawn as barbed wire:
two chrome strands twisted round each other along your stroke (smoothed a little), with a barb (four
spikes) every so often, turning with the wire round curves and loops. Once a second a pulse
sweeps along it, the chrome flashing white-hot as it passes. The options set the barb spacing (left) and
the wire thickness (right, also the mouse wheel); hold Shift for a straight line from where you started,
snapped to 15 degree steps. While you draw, the finished part of the wire is committed in steps and only
the last few pixels near the mouse are redrawn, so even very long strokes stay smooth.

Neon Sign (the pink heart, last in the toolbox): draw with a glowing glass tube in the foreground colour
(right-click: the background colour). The middle is white-hot and the glow lights up whatever is round it. Both
the glass and the glow use the picked pattern and shader (at the brush's pattern / shader scale): the pattern's
gaps glow in the background colour, dark ones hardly glow and see-through ones stay see-through. The foreground
colour is always lit at full brightness, so a dark colour gives its bright version and black gives neon's own
red-orange. Shift draws a straight tube snapped to 15 degrees. Options: flicker speed from 0 (a steady light) to
10 (frantic), a faulty tube that also cuts out in bursts, and the tube's thickness. Each tube flickers at its own
moment. It keeps animating in the picture, is kept in the .ggp and loops seamlessly in a GIF.

Balloons (the red balloon): click to put one there in the foreground colour, right-click
for the background colour. It's made with the picked pattern and shader (at the brush's pattern / shader
scale), which bob along with it; see-through pattern gaps stay see-through. Each bobs up and down on its own beat, floating over
everything that's in the picture when you place it. Whatever you paint afterwards, with any tool, goes in front of it, and a
balloon placed after that floats in front again. The eraser doesn't rub balloons out. A balloon stays until
something pops it: the laser's beam, fire (torch, flames or lava), a bomb's blast or the drift car. The
option sets their size. Placing and popping are undo steps. Balloons are kept in the .ggp and drawn into
every saved picture; in a GIF they bob and loop seamlessly. Flip, rotate and scale carry them along.
Paintballs don't pop them: the paint sticks to the balloon it hits and bobs along with it, dripping down round
its belly to the bottom edge, while whatever misses the balloon lands on the picture behind (which stays clean
where the balloon was in the way). Shooting the transparent colour wipes splats off again.
The graphics card draws them, and only the one in front at each spot, so a full 256 of them (the most a
picture can hold) stays smooth whatever their shaders.

Termites (the plank with tunnels, after the marker): click to let a colony loose on the active layer;
hold the button to keep more coming out under the cursor. They scuttle through the paint leaving tracks
in the foreground paint (colour / pattern / shader) walled in the background paint; right-click swaps
them. When the foreground is transparent the tracks are see-through tunnels, and when the background is
transparent the walls are the picture gnawed darker. They turn back at the edge of the paint (so they eat the
picture from the inside and never stray onto empty canvas), and disappear once they've had their fill.
The options set how many come out per click (left) and the tunnel width (right). The whole colony is
one undo step.
Pencil pixel perfect: the pencil's options box has Normal (top) and Pixel perfect (bottom). Pixel perfect works
like Aseprite's: while you draw freehand, any doubled-up L-shaped corner pixel is taken back out, so the line
stays a clean one-pixel staircase with no clumps and no gaps. Remembered between runs.
Brush hatching: the brush's options have a hatch button next to AA (click to cycle solid / hatched /
cross-hatched). Hatched, the brush only paints along hand-drawn ink lines (slightly wobbly, at 45 degrees;
cross-hatched adds the other diagonal). The lines are fixed to the canvas, so overlapping strokes join into
one even hatch; the scale on the left (1x..4x) spaces them 4, 8, 12 or 16 px apart. Works with any colour,
pattern or shader.
Red Arrow (the concept's red arrow, next to the bomb): drag from one point to another and you get a fat red
arrow, outlined in black, pointing at the second point. You see it while dragging; Shift snaps the angle to
15 degrees; the right options box sets its thickness (also the mouse wheel). The left box picks just the
arrow, or the arrow with a magnifier: then the second point is the middle of a red ring with the arrow's tip
touching it, and inside the ring the picture is shown 2x bigger. With the magnifier on, the mouse wheel sizes
the ring (even while you drag; a dotted circle shows it when hovering) and the number under the buttons is
the ring's thickness. The Marker (highlighter) that used to sit
in that cell is now in the 11th row, after Lightning (K still picks it).
Lightning (the yellow bolt, in the 11th row of the toolbox): click and lightning strikes down from the top
of the picture to that spot; press and drag and a bolt arcs between where you pressed and where you let go
(you see it while dragging). Two different jagged paths are made for each bolt and they take turns, so it
flashes, flickers, fades and then strikes again along a new path, about once a second; the forks die away
first. It's your colour with a white-hot core (right-click: the background colour). The options pick how
much it forks (none, a few, plenty, lots) and the bolt thickness (also the mouse wheel).
PNG and BMP saves are flat pictures with the shaders frozen at that moment.
What you put down last is on top: paint over grass stays in front of the blades (they never sway over
newer paint), and a bouncy ball dropped on shader paint, grass, lava, flames or a laser leaves them
moving round it instead of freezing its whole bounce box.

Layers
------
Narrow right-hand panel: each layer is just an eye toggle (show / hide) and a preview of the
same size; click a row to make it active. The slider under the list sets the active layer's
opacity. Buttons, the same 18 x 18 size in the same two columns: new, duplicate / delete,
merge down / move down, move up.
Up to 64 layers. No blend modes, on purpose.

Tools (left, same grid as the concept)
-----
Free-form select, Select, Ellipse select, Polygon select / Eraser, Fill, Gradient /
Pick colour, Magnifier / Pencil, Brush, Calligraphy pen, Clone stamp /
Spray can, Text / Line, Curve, Polygon / Rectangle, Ellipse, Rounded rectangle, Speech bubble /
Paintball Gun (bottom row of the toolbox: click to fire; each paintball flies in from the bottom right,
shrinking into the picture, and bursts where you aimed into a lumpy splat that sprays out evenly in
every direction, with spikes of paint, a drop on the end of some, loose droplets and drips that run down
afterwards, all in your colour / pattern / shader; the options pick single shot, full auto (hold to
keep firing, sweep it around) or shotgun (a spread of five), and the splat size; right-click fires the
background colour; one undo step per pull of the trigger, drips included),
Fire (three buttons of their own, as in gqpaint: the blowtorch, the flame and the lava drip):
  Blowtorch - hold it over the picture and it cooks whatever's there: yellowed, browned, charred black,
    and if you keep at it, it burns a hole right through, the edges left glowing with flickering embers.
  Flames - paint real fire: tongues that leap and flicker (and loop like the shader paints), showing
    what's behind them wherever the flame isn't reaching just then; the size is the flame height.
  Lava - hold to pour, let go and watch: over several seconds it runs downhill in drippy fingers,
    each colour it meets first scorching, then glowing red, then melting into it (light colours give way
    quickly, dark ones hold it back so it pools); when it's used up what you poured, its edge crusts
    over into embers. Molten lava crawls and glows. The size is how much you pour.
  Each is one undo step.
Laser Pointer (first button of the toolbox's new 10th row: press where the pointer is and drag to aim;
the beam shoots out, bouncing off the canvas edges up to 50 times, and you see it live while you aim;
the beam glows in your colour with a white-hot core, pulses running along it and a faint flicker (it
loops like the shader paints); the options pick whether it bounces off the edges only or off paint too -
anything clearly a different colour from where the pointer starts is a wall, so draw some lines and it
ricochets between them - and the beam width; Shift snaps the aim to 15 degrees; one undo step per beam),
Drift Car (bottom row of the toolbox, the little red car: click to put the car down with its front
passenger tire under your cursor, then hold that tire and fling the car around; it's a real little
rigid body on four tires that grip sideways up to a limit and then slide, so it swings, drifts and
spins out, and every sliding tire lays down a tire mark in your colour / pattern / shader, darker the
harder it slides; let go and it coasts and slides on until it stops; the canvas edges are walls;
click near the car to grab it again, away from it to move it there; the options pick the tires (ice,
drift or sticky) and the car's size; one undo step per fling, from grabbing it until it stops),
Possessed Marker (bottom row of the toolbox: hold the button down and something else takes the pen; it
draws on its own around your cursor, even when you hold still, in your colour / pattern / shader, with
two red eyes over the tip; the six sigils pick the spirit: the Eye wanders and curls round your cursor on
a leash, the Spiral grows out of it ring by ring (every stroke its own width, ring gap and direction,
winding back in when it's full size), the Broken Arrow sends your strokes off in a random
direction that keeps changing, the Pentagram draws stars round you (each stroke from a random corner, going
round a random way), the Lightning follows you trembling
with sudden jerks, and the Rage scribbles like someone drawing angrily out of their mind: furious
back-and-forth hatching, stabs, slashes and pressure all over the place; the right box sets the nib size
and, under it, how far it strays (click the horns); one undo step per stroke),
Tree (click to plant: a bare trunk and branches, no roots and no leaves, grow up through the
picture over three seconds, shoving the picture aside and dragging it along as they go; the bark is
your colour / pattern / shader; the options
pick the shape (slim, oak, wide, weeping) and height; plant more while one grows and they all keep
growing together (one undo step for the lot); using any other tool while they grow finishes them at once),
Bouncy Ball (click to drop a ball in your colour / pattern / shader; it bounces up and down forever,
squashing flat when it lands and stretching when it's fast, on screen, in GIFs and in saved .ggp files;
a dotted line shows how high it'll go; the options set the bounce height (left), the ball size and the
squash: none, a little, cartoon or jelly (right, click to cycle); balls bounce in front of and behind each
other; undo takes one away; right-click uses the background colour),
Grass (drag along the ground to grow tapered blades of grass in your colour, darker at the roots;
they sway in the wind on screen and in GIF exports, each little patch catching its own gusts so the
field ripples in spots rather than stripes, the gaps the wind opens fully transparent, so the layers
below show through (GIFs keep the transparency too); it paints with
shaders and dither patterns like any brush (the shader's pattern sways along with each blade, and each
blade is still lightened or darkened a little, darkest at the roots, so they stay distinct);
the options pick how thick it grows and how tall the blades are; right-click uses the background colour),
Pixel Sort (drag a box: in each row or column, runs of pixels brighter than the threshold get sorted
dark to light; the options pick the direction and the threshold), Pixel Drain (hold it over the
picture and the paint melts down in drippy streaks, each column at its own speed), Bottle Rocket (drag a
flight path, or just click: a bottle rocket whooshes along it, sparks spitting out the back, and on off
the canvas, puffing a smoke trail in your colour / pattern / shader, painted into the picture right
behind its tail as it flies; rockets always fly over every trail, their own and other rockets', with a
little shadow underneath; you can keep painting while it's in the air, and the whole trail is one undo
step that only undoes the trail; it works like any other brush: picking a shader or dither keeps the
rocket selected, and the options set the pattern / shader scale and the trail size (the rocket itself
is always the same size); if two rockets
crash into each other over the canvas they blow up in a fireball and splatter their paint where they
met, each one thrown on the way it was flying),
Bomb (click to drop a lit bomb: the fuse burns down for about two seconds, then it blows the paint on
that layer: the picture is stretched outward from the bang (harder along some rays), rippled by rings
of shock waves, with a few gritty broken-up patches near the middle, and debris flung out; it only uses the paint that was
already there, just moved around, never darkened; the options set the blast size; the bombs
are always the same size, a bigger blast just drops more of them in a loose round pile, back ones first: 1 bomb up to 59 px, 2 from 60, 3 from
100, 4 from 140, 5 from 170, 6 from 200, 7 from 250, 8 from 300, 10 from 350, 12 from 420, 15 from 480, 18 from
540 and 21 at 600; the pile goes off as one bang, which is one undo step), Marker (see-through highlighter),
Twirl (the swirl icon: hold it over the picture and it turns round, most in the middle, fading out to
the rim; the longer you hold the more it twists, and you can drag it around while it turns; it never
goes mushy however long you twirl; the options pick clockwise or counter-clockwise and slow / steady /
fast (left), the radius and smooth or crisp pixels (right); right-click twirls the other way; one undo
step per hold).
The toolbox has 5 tools to a row, packed with no empty slots (more to a row only when the window, or a big
interface size, is too short for the options box to fit under 5).
Speech bubble: the right options box picks the style on top - speech, thought (a cloud of bumps with a trail of
shrinking puffs to the corner) or zigzag (a spiky shout bubble with one long spike as its tail) - and the outline
width below (the wheel and [ ] go to any width). Thought and zigzag bubbles come out a little different every
time: the bumps / spikes are randomly spaced and sized. The left box picks outline / outline + fill / fill.
The box under the tools holds the current tool's options (size, outline / fill, smooth edges,
text size, tolerance, opaque / clear selections). Left button paints the foreground colour,
right button the background colour.
Anti-aliasing is off by default everywhere: the AA button (shapes, lines, brush, Options) and the text tool's
Smooth / Crisp both start crisp. Turn them on and ggpaint remembers it.
Text tool (T): click to place text, type, Enter for a new line, Esc or click away to finish. Its options box has
Font (opens the font picker), Smooth / Crisp edges, and the size in pixels with - / + (also the mouse wheel and
[ ]). While the Text tool is on, a Fonts toolbar floats over the top of the canvas (drag it anywhere by its grip
on the left): a font dropdown that shows every font's name written in that font (wheel to scroll), a size
dropdown, a Smooth button and a Vertical button; click away or press Esc to close an open list. The font picker lists every TrueType font installed on the computer (.ttf / .ttc, including ones installed
just for you) plus the built-in Determination; type in the Font box to filter, pick or type a size (4-400 px),
and the preview shows it in your colour. Changing the font or size while typing redraws the text.
Vertical text (the toolbar's Vertical button, the picker's Vertical box, or Vert. in the options box): letters
stand upright stacked top to bottom, each centred in its column, and Enter starts the next column to the right. Determination
is a pixel font, so it looks cleanest at multiples of 12 px with Crisp. (.otf fonts with PostScript outlines
aren't listed.)
Text boxes (image width / height in Options, the colour editor's numbers and hex, file names): the first
click into a box selects all of it so you can just type over it; drag across text, double-click (all), Shift
with the arrows / Home / End, or Ctrl+A to select; typing or Backspace replaces the selection; Ctrl+C / X / V
copy, cut and paste. Number boxes only take digits and the hex box only 0-9 / A-F, typed or pasted.
Shader paints: click a swatch in the shader row (the bottom one) and every painting tool (brush, spray can, shapes,
fill, text...) paints with it. Picking a colour, dither or shader never changes the tool you're using.
The shader wells are always drawn in your own foreground / background colours (black, white and greys too), and the
small fg/bg box beside the pattern and shader rows shows the picked pattern + shader in those colours.
Spray can (the can with drips, under the pencil): lays paint down fast (a solid patch in about half a
second, sweeps are filled along the whole path), with a blotchy overspray mist that fades out around it.
The strip under the size +/- buttons sets the overspray (click or drag: left none, right lots).
The left options box picks the cap (nozzle): Stock, Skinny (thin sharp lines, little overspray),
Fat (wide and soft-edged, more overspray) and Flat / calligraphy (a tilted flat fan: thick one way,
thin the other). The cursor outline shows the cap's shape.
Some of the paint drips. Wherever paint piles up (holding still, or going over the same spot again
and again) it sags and drips run from the bottom edge of the wet patch at random points along the
whole stroke, while you spray and for a moment after you let go, like real spray paint. Drips start
right away, grow out from inside the paint, and their width follows the cap and size (skinny cap:
hairline drips, fat cap: fat ones). Holding the can still in one
spot makes more drips there, and the drips under it keep getting longer and thicker until you move
away or let go; after you let go they keep running, slow down and settle, each ending in a round
blob. Spraying again while they run lets them keep running, but every stroke is still its own undo step
(likewise each pull of the paintball gun's trigger), so one Ctrl+Z only ever takes away the last stroke.
Gradient: draw a line where the gradient should go (foreground colour at the start, background at
the end; only the line shows while you drag). Letting go fills the layer or selection along it.
Shift snaps the line to 45 degrees, Esc cancels. Linear or radial in the options box.

Selections: drag inside one to move it, Ctrl+drag to copy it, arrows nudge it, Del deletes it.
To rotate one freely, grab just outside its box (within about 24 px; the cursor becomes an up/down arrow)
and drag down to turn it clockwise or up for anticlockwise, in whole 1 degree steps (one every 2 px; the
angle shows at the bottom right while you turn it; Shift snaps to 15 degrees).
It turns round its middle and always from the pixels you first picked up, so turning it back and forth
never smears it. Further out than that, a drag starts a new selection as before.
Flip / Rotate in the menu act on the selection if there is one, otherwise on the whole picture.

Keys
----
Ctrl+N new, Ctrl+O open, Ctrl+S save, Ctrl+Shift+S save as, Ctrl+Z undo, Ctrl+Y redo
Ctrl+A select all, Ctrl+D or Esc deselect, Ctrl+C / X / V copy / cut / paste (works with other programs)
The Preview box at the left end of the paint bar (left of the colour / pattern / shader pickers) shows what you're painting with: foreground and background colours,
the pattern (drawn 4x so it's easy to see) and the shader (animated) all together. It fills the rest of the
left panel. Click it for plain colour.
Drag the little dots at the picture's corners and edges to resize the canvas: right / bottom dots grow or crop
that side, left / top dots grow or crop from the other side (the picture stays put). New space is filled with
the background colour; a dotted outline shows the new size while you drag, and one Ctrl+Z puts it back.
Ctrl + / Ctrl - make the whole interface bigger or smaller (100%, 125%, 150%, 175%, 200% ... 400%, as far as
the window has room for; remembered between runs; until you change it, it follows the monitor's DPI).
Ctrl+wheel zooms the picture, Ctrl+0 fit, Ctrl+1 100%, wheel over the canvas changes the tool's size
(brush, eraser, spray, laser and so on, within the same limits as its - / + buttons; tools without a size
scroll instead), Shift+wheel scrolls up/down, Alt+wheel scrolls sideways, Space-drag or middle-drag pans
[ and ] brush size, X swap colours, Ctrl+Shift+N new layer, Ctrl+J duplicate layer, Ctrl+E merge down
P pencil, B brush, E eraser, F fill, I pick, T text, L line, C curve, R rectangle, O ellipse,
S select, M brush with a shader paint, G gradient, A spray can, K marker, Z magnifier, F1 help
The big first palette well (checker with a red slash, above the "none" wells) is Transparent: pick it as the foreground or
background colour and any tool paints see-through with it (brush, pencil, fill, shapes...).

Files
-----
Opens PNG (any kind, including interlaced), BMP and .ggp. Saves PNG, BMP and .ggp (GGPaint's own
format: all layers + shader paint data) and GIF.

Looping GIFs: everything that moves (every shader paint, grass, bouncy balls, flames, lava, the laser, god
rays, googly eyes, the heartbeat wire, lightning) repeats exactly every 4 seconds (the self-test puts all of
them on one picture and checks it pixel for pixel one loop later at every GIF speed's frame times), so "Save GIF.." in the menu bar (or Save As with the GIF type) writes one
seamless loop. Pick the speed under "GIF speed" in the save dialog: 12 fps (48 frames), 24 fps (96 frames),
both exactly 4 s, or 60 fps (240 frames; GIF timing is in 1/100 s and browsers slow 1/100 s frames down, so
these play at 50 fps and one loop takes 4.8 s, still seamless). The palette is shared by all frames
and the dither is fixed in place, so nothing shimmers; frames after the first only store what changed.
Pictures without shader paint save as a single-frame GIF. Settings, palette and recent files live in
%APPDATA%\ggpaint\ggpaint.ini (~/.config/ggpaint on Linux). ggpaint_shaders.bin next to it is the graphics
driver's finished shaders, so only the first start after an update takes a few seconds; it's safe to delete.

Achievements: click Achievements in the menu bar for the list (26 of them, with 1-bit icons and your
progress on the locked ones). When you unlock one, a light yellow "Achievement unlocked!" popup shows at the
bottom right of the canvas for 5 seconds; several queue up one after another. They include using every
tool (each fire kind counts), the bomb once / 50 times, 16 / 32 / 64 / 128 / 256 colours, every pattern,
10 shaders / every shader, 16 layers, 100 undos, saving, an animated GIF, a dithered save, 25 trees,
10 termite colonies, popping 10 balloons, every possessed-marker sigil, zooming all the way in, painting after midnight and
opening Dev mode. Progress is kept in ggpaint.ini. To pause tracking, untick "Track achievements" in
Options: nothing is counted or unlocked until you tick it again (what you already have is kept).

Dev mode (editing the interface's own art): click Dev at the end of the menu bar, then click anywhere in the
window (a tool button, the title bar, a palette well, a dialog...). Everything drawn inside the dashed circle
opens as a new picture, zoomed in, one layer per piece in drawing order: the face behind, each bevel and frame,
each icon or skin bitmap, each line of text. Layers rebuild the spot pixel for pixel. Each layer's name says
what it is and where it sits ("toolbox / tool button Brush / skin SK_TOOL_13 (Brush) 22x22 @62,104 15x16"); the
hidden bottom layer is the window as it looked, for reference. Mouse wheel sizes the circle, Esc or right-click
stops. Edit the layers with any tool, Save As (it offers ui_edit_<x>_<y>.ggp) and drop the .ggp in the Discord:
when it's in uploads/, the build's self-test writes test_results/uiedit_<name>_NN.png (each layer at 8x) and
test_results/uiedit_<name>.txt (what each layer is and how many pixels changed), and the assets get updated
from that. (The canvas and the shader swatches are drawn by the GPU, so they come through as see-through.)

Dithered saves (style): Save As has four rows under the type for PNG, BMP and GIF. Click > (or the value)
for the next choice and < for the one before; the box on the right previews the middle of the picture at 2x.
  Dither:     Off (save exactly as it looks), None (posterize), Floyd-Steinberg, Atkinson, Jarvis-Judice-Ninke,
              Stucki, Burkes, Sierra, Sierra Lite, Bayer 2x2 / 4x4 / 8x8, Halftone dots, Diagonal lines,
              Scanlines, Crosshatch, Blue noise, White noise
  Colors:     Adaptive 256 / 64 / 16 / 8 / 4 / 2 (picked from the picture), Black and white, Your two colors
              (the current fore- and background colours), Grays 4 / 16, Handheld green, CGA cyan + magenta,
              CGA red + green, 16-color PC, RGB 8, Web safe 216, Sepia 8, Newsprint, Blueprint, Neon night,
              Sunset, Risograph, Terminal green
  Pixel size: 1, 2, 3, 4, 6 or 8 px blocks (dither a chunky version of the picture)
  Strength:   25 / 50 / 75 / 100% (how far the error or pattern spreads)
A dithered save is an export, like a GIF: the document keeps its own name, and a plain Save (Ctrl+S) never
dithers, so it can't overwrite your picture with a dithered copy. Animated GIFs use the dither on every frame
(error diffusion crawls a little from frame to frame; the patterns stay put). art/dither_styles.png shows
every pattern side by side.

Pixel-exact skin
----------------
The window chrome copies goochie's 1280x720 concept pixel for pixel (regenerated only when it is
present as uploads/concept.png; otherwise the committed src/skin.inc is used): colours, bevels, title bar dither, tool
icons, palette, patterns, fg/bg boxes and status icons. src/skingen.h cuts those bitmaps from the
concept into src/skin.inc during the self-test, and the self-test diffs a 1280x720 screenshot against
the concept (test_results/concept_diff.png; currently 0 mismatched pixels outside text, the canvas,
and the layers panel). UI text uses W95font (uploads/W95font.otf, goochie's pick): regular for
everything, the bold cut (W95font-Bold.otf) only in title bars; drawn pixel exact (no AA) with
1 px between letters, the same size as before (capitals 9 px). The font has no comma or backtick,
so those two are drawn to match.

Icon set
--------
icons/icons200.png: 200 extra numbered 16x16 icons in the toolbox style (names in icons/icons200.txt).
They live in src/iconkit.h as short drawing scripts; the build self-test redraws the sheet.

Build
-----
Windows: build.bat (Visual Studio Build Tools, falls back to g++). Recompiles the shaders if the
Vulkan SDK's glslc is installed, otherwise uses the SPIR-V already in src\spv.
Linux: build.sh (g++ and libx11-dev). The X11 platform layer is written but not tested yet.

How it's made: C++17, no libraries. Vulkan (loaded at runtime) composites all layers in one
fullscreen fragment shader every frame, evaluating the shader paints live; the UI is drawn on the
CPU and drawn on top. The shader paint code (shaders/fx.glsl) is compiled both as GLSL and as C++,
so exports look exactly like the screen. PNG / zlib codecs, the TrueType rasteriser (Determination,
the Text tool's built-in font) and the OpenType CFF reader (W95font, the UI) are hand-written. Platform layer: src/platform_win32.h, src/platform_x11.h.
"ggpaint.exe --selftest" (build.bat runs it when obj\autotest exists) drives the real UI with fake
input, checks the file formats and writes screenshots to test_results\.
Speed: the graphics card puts the layers, shader paints and balloons on screen. The tools themselves work in
normal memory (undo, saving and the next tool need those pixels there), and the heavy ones share the work between
up to 10 processor threads, at most half of what the PC has (parRows in src\base.h). Put "time" in obj\perf and run
build.bat to time every tool on a 4K picture instead of testing (src\perftest.h).
Custom artwork (the paintings and cartoons made for the channel, in art\) is not part of the app: its code is in
src/artwork.h, compiled only into the developer exe ggpaint_art.exe. Create obj\makeart and run build.bat to build
it and repaint art\ once (obj\checkart only compiles it). ggpaint.exe and ggpaint_prebuilt.exe never contain it.
