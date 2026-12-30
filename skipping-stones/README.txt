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
  Esc                menu: wind, light, mouse, sound, picture, and which arm is yours (T-shirt, rolled flannel, wool
                     sweater or raincoat; it changes nothing about the throw)
  F11, Alt+Enter     full screen


THE THROW
---------
There is no line to follow and nothing is scored. You have an arm, and you throw with it. Stand at the edge of the
water with a stone in your hand and hold the left mouse button: now the mouse is your hand.

  1  Swing back. The way you move the mouse is the way the arm goes back, and that decides the throw:
       right             sidearm, the classic. Then whip it to the left
       up                overhand. Then whip it down
       down              underhand. Then whip it up
       anything between  three-quarter, low sidearm and so on. Then whip it back the way it came
  2  Whip it the other way
  3  Let go of the button as the arm comes past

A stone has to land flat to skip, and your forearm can only turn so far: flat works up to about three-quarter and most of the
way to underhand. A full overhand throw leaves on edge, so it mostly cuts in. A quick flick to the left without
swinging back is a short sidearm throw.

The arm has weight. Hips, upper arm, forearm and wrist hang on each other and muscles of a certain strength pull them after
the mouse, so the hand is always a little behind, and it cracks like a whip if the parts get going one after the other. The
stone leaves with the speed, the direction and the spin the hand has when the fingers open.

  Letting go early           the fingers wait until the hand points straight ahead, but the longer that takes the looser
                             they hold: less speed and spin
  Letting go late            the stone goes off to the left. Overhand it goes into the water in front of you, underhand up in the
                             air. Letting go early overhand is a high lob
  Mouse off the line         drifting to the side of the swing during the pull tilts the stone and makes it wobble
  Looking up or down         at the lake you throw level; look at the sky or at your feet and you throw there
  Smoothness                 one clean pull is best. Hitches and trembling cost speed and spin, and the stone wobbles

The arm alone gets a stone to skip a few times however fast the mouse is. A real throw needs the body behind it.
While you hold the mouse button:

  Hold S     lean back, weight on the back foot
  W          step forward, best 0.2 seconds before you whip the arm around
  A          turn the hips, best 0.1 seconds before it

So it goes back... step, hips, arm, in a quick row. S again starts the body over, the right mouse button calls the throw
off. Letting go without a swing keeps the stone in your hand.

Every movement of the mouse is used with its own time, so the frame rate makes no difference to a throw. If the
movement is too long or too short for your mouse, change "Mouse, throwing" in the menu.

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
  The arm   four parts with their real weights and lengths, moved 2000 times a second by muscles that pull less the faster they go. A
            real wind-up goes behind your back, so it is drawn a little farther forward, where you can see it. Your chest turns away
            and your head goes along; then chest, upper arm, forearm and hand come around one after the other. The
            poses follow photos of real sidearm, overhand and underhand throws. The stone starts where you see it. The hand is made anew for every stone, so that the fingers lie on it.
  The end   below about 4 meters a second, or when it lies on the water instead of leaving it, a stone stops gliding: the
            water closes over it and it goes under. Only pumice floats, because pumice does.
  A skip    counts when the stone has been off the water for at least 0.07 seconds.
            A decent throw with a decent stone gets about 5 to 8, a very good one 10 or a few more. Over 20 is rare.
  Sound     all calculated, nothing recorded. Each kind of rock has its own note, and the mountains answer.
Thrown stones stay on the bottom of the lake. In the shallows you can wade out and get them back.


NOT IN YET
----------
Breaking rocks and shaping stones, the rest of the shore, multiplayer, contests and replays. You only have a
right arm: the bucket still floats where your left hand would be.


BUILDING
--------
build.bat finds the Visual Studio Build Tools (or uses g++), compiles the shaders into the source, builds
skipping-stones.exe and copies it to skipping-stones_prebuilt.exe. No external libraries.
The mountains, trees, plants and boulders are grown by code from ggscapes, and the sky comes from UniverseBox.

Settings and records are in stones.sav next to the exe, messages in stones.log. stones.cache can be deleted.

A file obj\autotest makes build.bat run self-tests in a hidden window, with pictures in test_results\. It holds
any of these words: arm sleeves easy stone pick look bed hand throw mouse bucket page wind walk sound loss wade zoo lively, or all. The word film makes
test_results\throws.mp4 instead, a video of a bad, a normal, a good and a perfect throw, and the word swings test_results\swings.mp4 with the
four ways to throw. A file obj\throwtest runs the stone physics alone, with the words "arm path when" in it the arm,
with "end" how fast stones go under at the end. The word arm also makes behind_*.png, the same throws seen from behind.
