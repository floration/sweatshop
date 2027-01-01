XIAO
====
A black and white stick figure platform fighter for two people on one PC,
with an editor for every move in it. Run xiao_prebuilt.exe.


CHOOSING
--------
Each player picks a fighter and two weapons. Every base move can get an element
(wind, earth, vine, fire) and be tuned:
  weight   heavier hits harder and is slower, lighter is the opposite
  reach    farther out, or closer
  angle    turns the direction it launches in
"frames" shows windup/active/recovery at 60 frames a second, "dmg" the damage.
The choice is kept in loadout.txt.

  Rogue    fast, light, flies far when hit
  Knight   slow, heavy, hard to launch
  Mystic   floaty, the best control in the air
  Brawler  close range, strings of hits

  Daggers (wind)   Greatsword (earth)   Spear (vine)   Gauntlets (fire)


CONTROLS
--------
                   player 1     player 2             gamepad
  move             WASD         arrows               stick / d-pad
  jump             Space        Num 0 or Right Shift A / cross
  base attack      F            Num 1 or ,           X / square
  weapon attack    G            Num 2 or .           Y / triangle
  special          H            Num 3, - or /        B / circle
  switch weapon    R            Num 4 or L           LB / L1
  dodge            Q            Num 6 or Right Ctrl  RB, LT / R1, L2
  dash             E            Num 5 or K           RT / R2

  Attack + direction    a different move: neutral, side, down on the ground,
                        neutral, forward, back, up, down in the air
  Special               recovery (goes up), with down in the air: ground pound
  Double tap a side     dash
  Down in the air       fast fall
  Down + jump           drop through a small platform
  Jump against a wall   wall jump
  Dodge                 roll on the ground, air dodge in the air
  Direction while hit   bends the launch a little (DI)
  Switch weapon         also right after a hit, to go on with the other weapon

  F2   show hitboxes and hurtboxes during the fight
  F11  fullscreen (also Alt+Enter)
  Esc  back

Damage is a percentage: the higher it is, the harder you get launched. Hitstun
is a fixed number per move and never grows.


MOVE EDITOR
-----------
Left: pick a fighter, a weapon, BODY (hurtboxes outside of moves) or ELEMENT
(what each element does to a base move), then a move.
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
  TRY IT           straight into a fight, with the fighters and weapons
                   picked on the first screen

Hitboxes, hurtboxes and poses are separate: changing one never changes another.

moves.txt is written next to the exe and read at the next start. It is plain
text. Delete it to get all the original moves back.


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
