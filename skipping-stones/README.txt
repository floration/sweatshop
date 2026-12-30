SKIPPING STONES
===============
A quiet lake, a beach full of stones, and the throw. There is no hidden skip number: a stone skips when the
water it is pushing on throws it back up.

Run skipping-stones_prebuilt.exe, or build it yourself with build.bat. Windows, needs a graphics card with
Vulkan 1.3. The very first start takes a few seconds longer, while the graphics driver prepares the shaders.


CONTROLS
--------
  W A S D            walk (Shift faster, Ctrl or C crouch). You can wade in until it gets deep
  Mouse              look, which is also the aim
  Left click, E, F   pick up the stone in the crosshair. The dot gets a ring when there is one, and the ring is struck
                     through when your pouch is full
  Hold left mouse    throw, see below
  Right mouse        turn the stone over in your hand
  Mouse wheel        how far the front edge of the stone is up
  Q, 1 to 6          choose a stone from the pouch, which holds six
  X                  put the stone down
  G                  take the bucket along, or set it down (not in the water)
  R                  drop the stone in your hand into the bucket, when you carry it or stand next to it
  Tab                notebook, with your best throws
  Esc                menu: wind, light, mouse, sound, picture
  F11, Alt+Enter     full screen


THE THROW
---------
Stand at the edge of the water with a stone in your hand. Hold the left mouse button, follow the curved line
from right to left, and let go at its end.

  Speed along the line       the speed of the stone. Heavy stones have a longer line
  The flick at the end       the spin, which keeps the stone level
  Staying on the line        leave it and the stone wobbles, leans, and loses speed and spin
  How high you let go        too high and it comes down steep
  When you let go            early goes off to the right, late to the left
  Smoothness                 one long pull that speeds up is best. Hitches and trembling cost speed and spin and make
                             the stone wobble

The arm alone gets a stone to skip a few times however fast it is. Half the speed of a
real throw comes from the body. While you hold the mouse button:

  Hold S     lean back, weight on the back foot. It takes 0.4 seconds to get all of it
  W          step forward, best 0.30 seconds before you let go
  A          turn the hips, best 0.15 seconds before you let go

So it goes back... step, hips, hand, in even beats. With a fast arm you step before the hand starts moving. A late step
throws the stone down into the water, hips too early pull it to the left, hips too late leave it to the right. S
again starts the body over, the right mouse button calls the throw off.

After a throw a line shows the last 0.7 seconds, with the moment you let go at its right end. The tick above it is your
step, the one below your hips, and the short bars are where they belong. The thick piece is the time you leaned
back. It fades away together with the guide line as you get better.

Every movement of the mouse is used with its own time, so the frame rate makes no difference to a throw.
The line fades away as you get better. In the menu it can also be always there, or never. If the movement feels
too long or too short for your mouse, change "Mouse, throwing". "Size of the line" changes how big it is drawn.

There is no arrow for the wind. Look at the grass, the trees and the dark patches on the water.


THE BUCKET
----------
A white five gallon bucket for the stones you like. It stands to the left of where you start. Look into it to see what
you have, and pick a stone out of it the same way as from the beach. Stones really lie in it and it can get full.
The heavier it is, the slower you walk with it. What is in it and in your pouch is there again the next time you play.


WHO LIVES THERE
---------------
Wade in and your legs push the water: rings and wakes run off, bounce back from the shore, and get bigger the faster you
go. The bucket drags one too. Whatever swims makes its own.

  On the water   a mallard with seven ducklings, two drakes and a hen, two loons that dive, water striders
  In it          trout that rise and jump, schools of minnows in the shallows
  In the air     swallows that dip into the lake, an osprey, dragonflies, butterflies, midges, fireflies in the evening
  On the shore   a heron, sandpipers, frogs, a squirrel, and a doe with a fawn that come down to drink

They mind you. Walk slowly and they let you closer; run, or land a stone next to them, and they dive, scatter or fly.
They get out of the way of a stone, so none of them can be hit.


WHAT IS SIMULATED
-----------------
  Stones    ten kinds, 500 different ones, and about 85000 lie on the beach. All of them can be picked up and thrown,
            only fine gravel, boulders and logs stay where they are. Weight, balance and spin come from the shape. Every wet triangle is
            pushed by the water on its own, 7680 times a second.
  Water     the wind waves you see are the ones the stone hits. Around the stone the lake is a grid of 5 cm
            squares: rings spread, bounce off the shore and the boulders, and disturb the next stone.
  A skip    counts when the stone has been off the water for at least 0.07 seconds.
            A decent throw with a decent stone gets about 5 to 8, a very good one 10 or a few more. Over 20 is rare.
  Sound     all calculated, nothing recorded. Each kind of rock has its own note, and the mountains answer.
Thrown stones stay on the bottom of the lake. In the shallows you can wade out and get them back.


NOT IN YET
----------
Breaking rocks and shaping stones, the rest of the shore, multiplayer, contests and replays. There is also
no hand: the stone and the bucket float where your hands would be.


BUILDING
--------
build.bat finds the Visual Studio Build Tools (or uses g++), compiles the shaders into the source, builds
skipping-stones.exe and copies it to skipping-stones_prebuilt.exe. No external libraries.
The mountains, trees, plants and boulders are grown by code from ggscapes, and the sky comes from UniverseBox.

Settings and records are in stones.sav next to the exe, messages in stones.log. stones.cache can be deleted.

A file obj\autotest makes build.bat run self-tests in a hidden window, with pictures in test_results\. It holds
any of these words: easy pick look bed hand throw mouse same bucket page wind walk sound loss wade zoo lively, or all. The word film makes
test_results\throws.mp4 instead, a video of a bad, a normal, a good and a perfect throw. A file obj\throwtest runs
the stone physics alone.
