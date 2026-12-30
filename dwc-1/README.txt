ZERO INCIDENTS
==============
You work on the line. A card says what to build, a machine spits out the parts, and also everything else it has in it.
Everybody around you is having accidents. Nobody has noticed, and the boss least of all.

Run zero-incidents_prebuilt.exe. Windows 10 or 11 and a graphics card with Vulkan 1.3. Nothing to install.
The save is zero-incidents.sav, next to the exe.


CONTROLS
  Mouse               look
  Left / right button your left / right hand: grab, put down, press, hold. Aim at nothing with a full hand to throw.
  W A S D             shuffle about your place
  C, Ctrl or Space    duck
  Q / E               rip off whatever is stapled on as your left / right hand
  Esc                 pause (sound, music, mouse speed)
  F11, Alt+Enter      full screen
The mouse is locked to the window while you play. Esc or alt-tab lets it go.


THE JOB
  The card (top left) lists the parts. Grab them off the belt and put them on the turntable on the bench to your right. The glass
  dome behind the bench shows what it should look like. Hit the red button to ship it.
  You can ship anything: missing parts, too many parts, a foot. It always passes. It only pays less.
  Exactly as drawn pays most, and a bit more if you are quick. Make the quota before the shift ends (3:30) to get the next day.

  PRESS (left)      "PRESSED" parts go in here. Letting go of the mouse button takes your hand back. Do that before it comes down.
  LATHE (behind)    "SPINDLE - TURNED BAR": clamp a steel bar, hold the handwheel until it dings, let go. If you hold on, it takes you
                    along. Anything that isn't a bar gets thrown.
  GRINDER (behind)  eats anything for $1. When its light flashes it is hungry and takes the hand too: throw things in from a distance.

  Hand stuck?       Shake the mouse. It comes out flat, or it doesn't come out.
  No hand?          Click any object and it gets stapled on. A hand off the belt works best. A duck works.
  Knocked out?      You wake up at your place, $10 poorer.
  Duck when it says DUCK, step aside when it says STEP ASIDE, and give the dynamite to somebody else.

  There are 15 products and 15 kinds of accident. New products turn up over the first five days.


BUILDING
  build.bat finds Visual Studio or its Build Tools (or g++), builds zero-incidents.exe, runs the self-test and copies the result to
  zero-incidents_prebuilt.exe. Raw C++17, Win32 and Vulkan, no libraries. With the Vulkan SDK installed the shaders are recompiled,
  otherwise the ones in src\spv are used. The Blender models are already packed into data\pack.bin.

  src\game.h      your hands, the belt, the press, the lathe, the grinder, the shift    src\orders.h  products and what the boss says
  src\crew.h      the coworkers and every accident                                      src\audio.h   all sound, made in code
  src\draw.h      where everything is drawn                                             src\bot.h     works whole shifts in the self-test
  src\screens.h   cards, hints, menus, pay slip                                         tools\        the models (Blender, Python)

  Extras, each used up by one build:
    shots.req     (any text) renders a tour of pictures into shots\
    models.req    "pack all" rebuilds data\pack.bin, "look people" or "things NAME" only makes pictures in obj\ (needs Blender 5.3)
    only.req      stops after models.req

  The lettering is "Punch Clock", drawn for this game (src\font_punchclock.h).
