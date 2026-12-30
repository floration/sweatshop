BLIND SIDE
==========

A small demo made of three printed pictures. Every picture has its own look and its own rules, and you travel between
them from any title: Q and E, or a click on the two bottom corners.

1. BLIND SIDE, a photocopied occult diagram: acid green ink on near black, crossed sheets, one big head.
   You are the little ink person walking on the sheets. The head keeps turning to look at you. It cannot see through a
   sheet, and every sheet has two sides. Trace every ring without being looked at for too long. Eight plates.
     Blots on a sheet      the head is looking at this side of it
     Small rings           the head is looking at the other side
     Solid person          you are on the side of the sheet that faces you
     Outlined person       you are on the far side

2. THE COVER, a pulp magazine from the fifties that somebody cut up with scissors.
   You are the flying saucer. Lift the cut-outs with the beam and put them back into their holes. Three covers.
     A piece only fits from the printed side of its hole. Its line turns red when you carry the right piece
     The person and the longhorn only see what is on their printed side. Your shadow there makes them run
     The car keeps driving, and dust devils knock what you carry out of the beam

3. THE TABLE, a dark photograph: a black cat asleep on white fur, a glass ball and three black cards.
   The silver drawings are gone. Follow the lines with the pen to draw them again.
     Fast lines are loud and wake the cat; when you wait it sleeps deeper again
     When the purring stops and the ears twitch, lift the pen. If the eye opens and the pen is down, a paw wipes
     your last lines away

Controls
  Blind side   WASD or arrows walk, mouse turns the diagram, Space slips straight through the sheet
  The cover    WASD or arrows fly, mouse looks around, hold the left button or Space for the beam, let go to drop
  The table    hold the left button on the ring and follow the line
  R            start again
  M            sound on or off
  Esc          stop (gives the mouse back)
  F11, Alt+Enter   fullscreen

To play, run images_prebuilt.exe. It needs Windows and a graphics card with Vulkan 1.3. The first start can take some
seconds while the graphics driver prepares the pictures. Best times go into images.sav.

Building
  build.bat finds Visual Studio (Build Tools) or g++, builds images.exe, lets bots play every plate, cover and card, and
  copies the result to images_prebuilt.exe. With the Vulkan SDK installed the shaders are compiled again, otherwise the
  ones in src\spv are used. An empty file called shots.req also renders pictures into shots\.

Source
  src\sim.h, levels.h, bust.h   the diagram: rules, plates, and the head, sculpted when the game starts
  src\desert.h                  the cover: rules, layouts, what is drawn, its bot
  src\table.h                   the table: the cards' drawings, the cat
  src\pictures.inl              traveling between the pictures, camera and lettering of the cover and the table
  src\game.h                    the diagram's camera, controls, drawing, menus
  src\pen.h                     pen strokes and SPECIMEN, the lettering made for this game
  src\bot.h, tour.h             the self tests and the picture tour
  src\render.h, audio.h         Vulkan; all sounds are synthesised
  shaders\pulp.*, table.*       the paint and printing dots of the cover; fur, cat, glass and cards of the table
