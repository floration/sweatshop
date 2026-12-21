DIALBALL '27
============
A sports game for a sport that does not exist. Windows, raw C++17 and Vulkan, no external libraries.
Run sportsball_prebuilt.exe. It needs a graphics driver with Vulkan 1.3.


THE SPORT
---------
The field ("the dial") is a circle, 62 m from the middle to a low wall called the rim, split into twelve hours like a clock.
The striker stands at the pin in the exact middle. There are no fouls: the whole circle is fair, even straight behind you.

* The hurler throws from six o'clock. Every hurl must skip exactly once off a stone strip, the slate, before it arrives.
* Skipped cleanly and through the glowing frame: a lock. Swing and miss: a lock. Three locks and you are out.
* Off the slate or wide of the frame: dead. Four dead hurls gift a tally.
* Over the rim on the fly scores the number on that hour. The harder it is to send the ball there, the more it pays:
      6 o'clock 2    5 and 7: 2    4 and 8: 3    3 and 9: 4    1, 2, 10, 11: 5    12 o'clock, "midnight": 6
* One hop over the rim is a bounder, worth 1.
* Otherwise you may run: out to one of four lamps and back to the pin is a tally, as many times as you dare.
* If the latch (the fielder at the pin) has the ball while you are between safe circles, you are latched out.
* Caught on the fly, you are snared out. Hit it and stay home, and it counts as a lock.
* A striker stays up until they are out. Three outs a side. An inning is called a turn.
* Curfew: twelve tallies in one turn also ends that side's turn.
* Seven a side: a hurler, a latch and five wardens.


MODES
-----
PLAY NOW           One game against the computer. Eight clubs, four levels, 1 to 9 turns.
ROAD TO MIDNIGHT   Career. Create a player, play a 14 game season and the playoffs for the Midnight Cup. You only play your
                   own moments, the rest is simulated. Games earn XP, 100 XP is a training point. Saved next to the exe in
                   sportsball_career.sav.
ONLINE MATCH       One on one. The host needs UDP port 28571 open, or both players on the same VPN (Tailscale, ZeroTier,
                   Radmin). The guest types the host's address. Swings are timed on your own PC, so lag does not move them.


CONTROLS
--------
Menus       Arrows or mouse, Enter, Escape
Striking    Mouse              aim the ring at where the ball will cross the frame
            Left click, Space  swing
            Right click, F     power swing: smaller ring, more distance
            E, Shift           tap: bigger ring, less distance
            On time goes straight back. Early and late sweep it round the dial. Aim a little under the ball to lift it.
Running     Space, W, Up       run / round the lamp / run home
            S, Down            turn back
Hurling     1 to 4, Q, R       pick a hurl
            Mouse, click       aim and start the meter, click for power, click on the white line for accuracy
Any time    Escape pause, F11 window or full screen, F12 screenshot, F3 frame rate
Gamepad     Left stick aim, A swing / run / meter, X power, Y or LB tap, B turn back, LB and RB pick a hurl, Start pause


BUILDING
--------
Run build.bat. It finds the Visual Studio Build Tools through vswhere, or falls back to g++, and copies the result to
sportsball_prebuilt.exe. Shaders are embedded: src\spv holds the compiled ones, and they are rebuilt from shaders\ only if
glslangValidator is installed.

src\sport.h     rules, ball physics, fielders, bots, league      src\people.h    skeleton and poses, all by formula
src\show.h      cameras, replays, captions, in-game graphics     src\render.h    Vulkan
src\career.h    seasons, playoffs, XP, save file                 src\meshes.h    every model, built in code
src\netplay.h   online matches (src\net.h: UDP)                  src\audio.h     every sound and the theme, synthesized
src\font.h      "Scorebug", the hand-drawn font                  src\selftest.h  tests and the screenshot tour

Tests: create an empty obj\selftest.flag and/or obj\tour.flag, then run build.bat. The first plays hundreds of games, three
career seasons and an online match over loopback. The second plays the real game in an off-screen window and saves pictures.
