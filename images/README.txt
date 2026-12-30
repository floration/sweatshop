BLIND SIDE
==========

A small demo in the look of a photocopied occult diagram: acid green ink on near black, crossed sheets, one big head.

You are the little ink person walking on the sheets. The head keeps turning to look at you. It cannot see through a
sheet, and every sheet has two sides. Trace every ring without being looked at for too long.

  Blots on a sheet      the head is looking at this side of it
  Small rings           the head is looking at the other side
  Solid person          you are on the side of the sheet that faces you
  Outlined person       you are on the far side

There are eight plates, all open from the start.

Controls
  WASD or arrows   walk. Into another sheet: you walk up it. Over an edge: you are on the other side
  Mouse            turn the whole diagram
  Space            slip straight through the sheet (takes a second to come back)
  Stand in a ring  traces it
  R                start the plate again
  M                sound on or off
  Esc              stop (gives the mouse back)
  F11, Alt+Enter   fullscreen

To play, run images_prebuilt.exe. It needs Windows and a graphics card with Vulkan 1.3. Best times go into images.sav.

Building
  build.bat finds Visual Studio (Build Tools) or g++, builds images.exe, lets a bot play every plate, and copies the
  result to images_prebuilt.exe. With the Vulkan SDK installed the shaders are compiled again, otherwise the ones in
  src\spv are used. An empty file called shots.req also renders pictures into shots\.

Source
  src\sim.h      the rules: sheets, walking, what a head can see
  src\levels.h   the plates
  src\bust.h     the head, sculpted as a distance field when the game starts
  src\pen.h      pen strokes and SPECIMEN, the lettering made for this game
  src\game.h     camera, controls, drawing, menus
  src\bot.h      the bot of the self test
  src\render.h   Vulkan
  src\audio.h    all sounds are synthesised
