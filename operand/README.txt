OPERAND
A first-person real time strategy game on planets, tori and halos.

You are a hovering command drone. Dig ore, grow grain, refine flux, train
soldiers, build vehicles and aircraft, and flatten every building the others
have. Matches take roughly 10 to 30 minutes.

RUN
  operand_prebuilt.exe, or build.bat and then operand.exe.
  Needs Windows 10 or 11 and a graphics card with Vulkan 1.3.
  Settings go to operand.cfg and messages to operand.log, both next to the exe.

WAYS TO PLAY
  Alone against 1 to 3 bots, 1 v 1, 2 v 2, any teams, free for all.
  Two people on one PC: split screen, the second one with a gamepad.
  Online or on a local network, up to 4 people, bots in the empty places.
  Bots against bots, with you looking on (see BOT V BOT).
  Bots: Easy, Normal, Hard, Brutal, Unfair (Brutal that digs more per load).

BOT V BOT
  "Bot v bot" on the title: 1 v 1, 2 v 2, three or four teams, and three sliders
  for every team.
    APM         10 to 300. The most orders a minute its hands can give. In quiet
                moments nobody needs them all. What is left over in a fight goes
                into shooting at one enemy at a time.
    Intellect   0 to 100. When to expand and attack, how many haulers, what to
                train against what it has seen, which orders to drop when the
                hands are too slow, where a plan fits.
    Creativity  0 to 100. How often it leaves the book: early rush, big economy,
                air force, siege, hit and run, human wave, giants, a Barracks on
                the enemy's doorstep, raids, attacks from two sides. New ideas
                are not always good ones.
  The buttons below set up a few contests at once.
  While you watch: F lets the camera follow the action (flying by hand turns it
  off), - and + change the speed up to 16 times. The upper right shows the APM of
  the last 15 seconds, the plan and what each bot is doing; what they decide comes
  up on the left. "Again" keeps the settings, takes a new land and counts the wins.

ONLINE
  One person picks "Host for others". On the same network the others see the
  match under "Join a game" by themselves. Over the internet the host has to
  open TCP port 47600 in the router ("Ask the router" tries it by UPnP), and the
  others type the host's public address. UDP port 47601 is used to find matches
  on the local network. Everybody needs the same version. If somebody leaves, a
  bot takes over; if the host leaves, everybody else goes on against bots.

WORLDS (made anew from a number every time)
  Planets: Tillage, Oxide, Hoarfrost
  Tori:    Cruller, Michaelmas, Clinker
  Halos:   Long Acre, Selvage, Rind

CONTROLS
  W A S D           fly                     Mouse wheel   higher, lower
  Left click        select                  Hold + sweep  select a box
  Double/Ctrl+click all of that kind        Shift         add, or queue orders
  Right click       go, attack, dig, repair, set the rally point
  Ctrl+right click  attack towards there
  With units:       Q attack towards  E stop  R hold  T patrol  Z deploy
                    They act at once, where the crosshair points.
  Training:         Q Rifleman  E Lancer  R Mender  T Whippet  Z Anvil
                    X Longbow  C Stilt  V Shrike  F Pelican  G Hauler
                    H cancels the last one. Shift makes five.
  Building:         B, then Q Hall  E Farm  R Refinery  T Barracks  Z Factory
                    X Airfield  C Lab  V Turret. The nearest hauler goes.
                    Shift+click places another one.
  Alt + Q E R T     Overclock, Mend, Scan, Barrage (paid with charge)
  F1 idle hauler    F2 army    F3 all that trains    F4 Halls (twice: jump)
  Ctrl+F2           only the army that is in the picture
  0 to 9            groups: Ctrl sets, Shift adds, twice jumps there
  N                 half of the selection, those nearest to the crosshair
                    Shift+N: the other half
  Y                 one kind out of the selection, then the next, then all
  Space             to the last message
  Tab               free pointer, to click the card and the map
  M                 big map          Enter   chat (online)
  Esc               cancel, pause    F11     fullscreen     F12  screenshot

  Gamepad (player 2): sticks fly and look, triggers down and up, A select (hold
  to sweep), X go/attack/dig, Y attack towards, B cancel, RB build menu, LB +
  cross + A the card, LB + X Y B R3 the powers, cross army/training/idle/Halls,
  R3 all of that kind, L3 last message, Start pause.

GOOD TO KNOW
  Quick hands are safe: keys and clicks count in the order they were made, each
  with the view and the Shift or Ctrl of its moment. A key pressed before the
  mouse button is up already goes to what was just clicked, and picking anything
  puts away a building you were about to place.
  The wheel keeps what the crosshair is on under it. A box stays on the ground
  where it began, so you can hold the button and fly over your troops. Right click
  goes for an enemy even when one of your own soldiers stands in front.
  With nothing selected (double click bare ground) the panel at the bottom
  shows what every building is making and which ones stand idle. Click to pick one.
  Pointing at a Hall or Refinery tells how many haulers work there. The supply
  number turns amber when three or fewer places are left.
  The last match you set up is remembered.
  A building is paid for when the hauler gets there, not when you click.
  If buildings close off the only way, your units slip through your own ones;
  an enemy's have to be shot down.
  Farms feed eight each. Green soil grows more, and ripe wheat cut by hand (click
  it, or sweep over several farms) gives half as much again.
  Refineries stand on vents and want three haulers.
  Lancers beat armor, Riflemen beat Lancers, Whippets beat Riflemen, Anvils beat
  Whippets. Longbows only fire when deployed.
  Whoever has no Hall left can be seen by everybody.
  After 23 minutes the world comes apart: buildings crumble until one shot fells
  them. At 29:30 whoever has more left wins.

BUILD
  build.bat finds the Visual Studio Build Tools (or g++), builds operand.exe and
  copies it to operand_prebuilt.exe. With the Vulkan SDK the shaders are compiled
  again; without it the ones in src\spv are used. No libraries are needed.

SOURCE
  src\rules.h    every number in the game     src\world.h   the lands
  src\sim.h      the match itself             src\bot.h     the bots
  src\plans.h    what the bots of BOT V BOT can set out to do
  src\net.h      online play (lockstep)       src\app.h     control and camera
  src\hud.h, menu.h, ui.h                     what lies on top
  src\mold.h, models.h, scene.h, render.h     models and drawing
  src\audio.h    sounds and music, all made at startup
  src\tests.h    checks without a window (lines in test.req, run by build.bat)
  ggs\           the ground and plant generators, from ggscapes
  universebox_src\  UniverseBox, which makes the skies
  assets\        Warroom and Tactician, from the fonts project
