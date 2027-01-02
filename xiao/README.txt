XIAO
====
A stick figure platform fighter for two people on one PC, with an editor for
every move in it. Run xiao_prebuilt.exe.


CHOOSING
--------
Each player picks a class and two of the four elements. Everybody is the same
plain stick figure; the class sets its color, its speed and weight and its
eight base moves. If both pick the same class, player 2 is drawn hollow.

  Rogue    black   fast, light, flies far when hit
  Knight   red     slow, heavy, hard to launch
  Mystic   blue    falls slowest, the best control in the air
  Brawler  green   close range, strings of hits

One element is up at a time and changes what all eight base moves do. It also
brings its own recovery and ground pound (the special button).

  Wind    windup x0.75, reach x1.2, damage x0.9 split over 3 hits,
          knockback x0.8, launches upward
  Earth   windup x1.45, reach x1.35, damage x1.5, knockback x1.35
  Vine    reach x1.8, windup x1.1, damage x0.9, launches flat
  Fire    windup x0.9, reach x1.1, damage x1.2 split over 2 hits
(all of these numbers can be changed in the move editor under NUMBERS)

Each element has two extras. Under the two element names, every move has one
button per element: click it to go through none, first, second. An extra adds
recovery frames to that move (the line above the controls says how many).

  Wind    gust      a dash out in the direction of the strike, once per flight
          cutter    a fast shot
  Earth   boulder   a heavy rock that flies in an arc
          armor     one hit during the move does damage but does not stop it
  Vine    whip      a shot that pulls them toward you
          tether    after the hit you are pulled along behind them
  Fire    fireball  a shot
          blast     an explosion at the end of the strike

Every move also has three dials, each from -5 to +5:
  weight   per step x1.10 damage, x1.07 knockback, x1.10 windup, x1.08 recovery
  reach    per step +10% reach, -5% damage; above 0 also +3% recovery
  angle    per step turns the launch by 9 degrees
"frames" shows windup/active/recovery at 60 frames a second, "dmg" the damage,
for the element whose name is black above the list.
The choice is kept in loadout.txt.


CONTROLS
--------
                   player 1     player 2             gamepad
  move             WASD         arrows               stick / d-pad
  jump             Space        Num 0 or Right Shift A / cross
  attack           F            Num 1 or ,           X / square
  special          G or H       Num 2, 3, . - or /   B / circle
  switch element   R            Num 4 or L           Y / triangle, LB / L1
  dodge            Q            Num 6 or Right Ctrl  RB, LT / R1, L2
  dash             E            Num 5 or K           RT / R2

  Attack + direction    a different move: neutral, side, down on the ground,
                        neutral, forward, back, up, down in the air
  Back air              press back and attack together: holding a direction
                        in the air turns you around
  Special               recovery (goes up), with down in the air: ground pound
  Double tap a side     dash
  Down in the air       fast fall
  Down + jump           drop through a small platform
  Jump against a wall   wall jump
  Dodge                 roll on the ground, air dodge in the air
  Direction while hit   bends the launch a little (DI)
  Switch element        also right after a hit. In one string every move works
                        once per element, so switching opens them all again

  F2   show hitboxes and hurtboxes during the fight
  F11  fullscreen (also Alt+Enter)
  Esc  back

Damage is a percentage: the higher it is, the harder you get launched. Hitstun
is a fixed number per move and never grows.


MOVE EDITOR
-----------
Left: pick a class (its base moves), an element (its recovery and ground
pound), BODY (hurtboxes outside of moves) or NUMBERS (what each element does to
a base move, and the damage, speed, size and cost of every extra), then a move.
Bottom: the frames. White is windup, black is active, striped is recovery.
Click or drag in them to go to a frame. The diamonds are pose keys.
Right, one tab each:
  MOVE   windup, active, recovery, hitstun, hitlag, landing lag, cancels
  HIT    hitboxes: shape, size, frames, damage, knockback, growth, angle
  HURT   where the fighter can be hit during the move
  PUSH   speed the move gives its user
  POSE   the animation: drag the joints in the picture, or set the numbers

  Left / Right     one frame back or forward
  Space            play (1/1, 1/2 or 1/8 speed)
  Wheel            zoom
  Right drag       move the view
  Ctrl+Z           undo
  Ctrl+S or SAVE   write moves.txt
  RESET            put this move back to the built-in one
  TRY IT           straight into a fight, with the classes and elements
                   picked on the first screen

Hitboxes, hurtboxes and poses are separate: changing one never changes another.

moves.txt is written next to the exe and read at the next start. It is plain
text. Delete it to get all the original moves back. A moves.txt or loadout.txt
from the first version (with weapons) is not read any more.


BUILDING
--------
Run build.bat. It needs Visual Studio Build Tools, or g++ as a fallback. It
builds xiao.exe, runs the self-test, prints BUILD OK and copies the result to
xiao_prebuilt.exe. Raw C++17, Win32 and Vulkan, no external libraries.

  src\moves.h  move data, elements, saving    src\pose.h  skeleton and poses
  src\sim.h    the fight, fixed 60 Hz         src\draw.h  figures and effects
  src\app.h    screens and the editor         src\vk.h    renderer

For pictures without opening a window, put one of these words in a file named
shots.req before building: sheet, fight, states, close, ui, all. They end up in
shots\.
