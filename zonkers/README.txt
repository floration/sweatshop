ZONKERS
=======
A first-person survivors game. It is eight in the evening and everything in town goes zonkers: the teeth, the gnomes,
the shopping carts, the ice cream van, in the end a house. It never ends: last as long as you can. The world is hangtown's city,
turned the right way up and put on the ground. It wraps, so there is no edge.

Run zonkers_prebuilt.exe. Windows 10 or 11 and a graphics card with Vulkan 1.3. Nothing to install.


CONTROLS
  W A S D            run
  mouse              look
  Space              jump, and once more in the air
  Shift              dash, straight through anything (you start with two)
  right mouse or Q   hook onto walls, roofs, trees; hold to reel in, jump to let go
  Ctrl or C          slide on the ground (downhill is fast), slam from the air
  E                  vending machines, ringing phone booths
  left mouse         your own gun (slingshot: hold, then let go)
  R                  reload; press R or fire in the green part of the bar and it is done at once
  F or middle mouse  zoom in
  1 2 3 4 or wheel   change guns
  with cards up      1 2 3 4 or mouse takes one, R rerolls, F skips
  Esc                pause
  F3                 frame time    F11 or Alt+Enter  full screen    F12  screenshot


A NIGHT
  One gun is yours to aim and fire. You start with a slingshot. Stop enough of them by hand and the next one comes down
  on a balloon: revolver, hunting rifle, MP9. Fetch it; the old ones stay with you. Every creature has a weak spot,
  mostly at the top. Hand kills and weak spots fill a meter; when it is full you are TOTALLY ZONKERS for a while and never
  reload.
  Street lamps, drums, grills, hydrants, parked cars, shooting stands and rubber ducks can all be shot. Trampolines work.
  The other weapons float beside you and fire by themselves. Up to six weapons and six bits of junk.
  Gems are experience. Every level you choose one card.
  A weapon at level 8 turns into its best self when you open a LOST AND FOUND box while carrying the junk that belongs
  to it. Whoever wears a crown drops a box; so do bosses and phone booths.
  A short line of light marks what is worth walking to: green a burger, pink a magnet, red a vending machine that still has
  something in it, blue a ringing phone. The tall ones are a box (gold) and a new gun (cyan).
  Red circles are where something lands. Low red waves can be jumped. Heads can be stomped.
  Trolleys can be lured into walls, boomloons popped over their friends, hydrants kicked open and ridden up,
  crates and bins broken for coins.

WAVES
  They come in waves with a name. The bar under the clock shows how many of this one are left. Clear it and there are coins
  (half as many again if you are quick), a little health, every gem lying about, and a few quiet seconds; every fifth cleared
  wave leaves a box. From wave 6 on some have a twist: in a hurry, extra large, travel size, payday, three crowns.
  A wave you cannot clear is followed by the next one anyway, but from minute 5 on they take it personally: THE GRUDGE. Each
  wave that is not cleared in time (90 seconds, less from the second night on, counted down next to the bar) makes everybody 8%
  faster, bosses 3%. Each wave you do clear takes one back, a quick one takes two. The red marks beside the clock are the grudge.
  Roofs are for catching your breath. Stay up for longer than seven seconds and those with wings come first, the others
  jump further, and lamps and falling things find you up there too.
  Creatures you have never met are introduced one at a time: at most one new kind a wave, alone, in front of you, with its
  name over its head. Crowds of a kind only come once you know it.

WHO IS OUT THERE
  20 kinds and 8 bosses. The field guide has everybody you have met. A few hints:
  Odd socks cling to your ankles: dash. Hosers sweep a jet of water: jump it or go round. Slouches soak up anything from the
  front: get behind them. Saucers pour hot tea along a line. Fixits mend the others: get them first. Flatirons only go
  straight. And not every LOST AND FOUND box is one. Watch if it blinks.
  First night: a boss at 4, 6, 8, 10, 12 and 14 minutes. The ones at 6 and 10 minutes are not the same every night.
  THE COLD SHOULDER (a fridge), THE 8:15 (a toy train), BABY GRAND and HIGH SOCIETY (a chandelier) are the newcomers.

IT NEVER ENDS
  A night takes 15 minutes. At six the sun comes up and pays you (more every time), a short day follows with a boss
  at noon, and at eight the next night begins: more of everything, tougher every minute, bosses every four minutes and
  from the third night on more than one at a time. Every evening the town is put back together: lamps, vending machines,
  phones, drums, shooting stands and ducks.
  Nobody is sent to collect you. From the second night on they get tougher faster than you do, so sooner or later you fall behind
  on the waves and the grudge does the rest. How much later is up to you.
  When there is nothing left to learn, the cards turn into overtime cards. Those have no last level.
  The clock under the hour counts how long you have lasted, and every place remembers your longest run. Coins are saved at
  every sunrise, when you die and when you go home.

SOUND
  Wear headphones: everybody makes a noise on the way over (teeth chatter, carts rattle, stone scrapes while you are not
  looking), and it is a bit louder when it comes from behind. Houses muffle and echo. Bone, metal, wood, china and cloth all
  break differently. The band has a tune of its own every night, gets faster with the grudge, and stops when you do.

BETWEEN NIGHTS
  Coins go to THE SHED: 22 upgrades that stay for good. You can take them all back for the full price.
  7 people, each with a weapon and a habit. 6 places. 30 chores. A field guide of everything you have met.
  Progress is in zonkers.sav next to the exe.


BUILDING
  build.bat finds the Visual Studio Build Tools (or g++ on the path), and if the Vulkan SDK's glslc is around it also
  compiles shaders/ again; otherwise the embedded SPIR-V in src/spv is used. It makes zonkers.exe and copies it to
  zonkers_prebuilt.exe. No libraries: Win32, vulkan-1.dll loaded at runtime, headers in vkheaders/. Every model, sound,
  letter and note of the music is made in code.

  Tests: put lines in test.req and run build.bat. It runs each line without a window and deletes the file.
    shots models | shots world | shots menus | shots font | shots game0 .. game5     pictures in shots/
    shots guns | shots toys | shots acts                                              hand guns; things to shoot; attacks
    shots debut                                                                       a newcomer meeting everybody
    bots <place 0-5> <skill 0-1> <shed 0-1> <nights> <met everybody before 0/1>       balance
    sound                                                                             levels of every sound
    mix                                                                               78 s of a night into shots/mix.wav, and levels
    camp <place> <0 ordinary, 1 roofs, 2 runner> <minutes>                            does running away work for ever?
    reload                                                                            the timed reload, with R and with fire
    shots marks                                                                     the lines over burgers, phones and so on
    shots grudge                                                                    what a grudge looks like

  src/rules.h   every number and name          src/game.h    one night, without any drawing
  src/land.h    the town                       src/dress.h   what stands around in it
  src/puppets.h how the creatures move         src/models*.h what everything is made of
  src/scene.h   the night into pictures        src/app.h     pages, HUD, shed
  src/ui.h      the Rattlebox font             src/audio.h   sounds and the mixer
  src/band.h    the band                       src/ears.h    what is heard from where
