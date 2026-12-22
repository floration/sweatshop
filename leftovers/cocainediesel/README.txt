COCAINE DIESEL - custom build
=============================

A custom build of Cocaine Diesel (https://github.com/mikejsavage/cocainediesel).
Windows, 64 bit. Adds the Powermatch mode, two maps (relay and switchyard) and
a map importer.

PLAY
----
Download the whole cocainediesel folder, not just the exe, and run client.exe.
The exe needs the base folder next to it.

HOST A MATCH
------------
PLAY > "Host Bomb match", pick a map, "Create server".
The map decides the mode:
  relay, switchyard   Powermatch
  carfentanil         Bomb
"Host Gladiator match" starts Gladiator.

For friends outside your network, forward UDP port 44400 to your PC and allow
the game through Windows Firewall. server.exe is the dedicated server, on the
same port.

JOIN A MATCH
------------
Open the console with the ` key (above Tab) and type:
  connect HOST_IP
Everyone needs this same build. Other versions of the game will not connect.

POWERMATCH
----------
Each team shares one HP pool and players respawn while the round runs. Damage
comes out of the pool, and falling into the void costs 50. Empty the other
team's pool to win the round. First to three rounds wins. The pool is 100 to
2000 HP per player on the bigger team, set in the settings menu.

DEFAULT CONTROLS
----------------
W A S D        move              Mouse 1        attack
Space          ability 1         Mouse 2        alt attack
Left Shift     ability 2         Mouse 3        gadget
Left Ctrl      plant             Wheel, 1-6     weapons
R              reload            Q              last weapon
B              loadout           G              drop
T              spray             Tab            scores
Enter or Y     chat              U              team chat
F1 / F2        vote yes / no     F3             join
F4             ready             F5             spectate
F12            screenshot

IMPORT A MAP
------------
From this folder:  arena_import.exe input.map newname
Takes a Quake 3 .bsp, or a .map with plain brushes and at least two player
starts. Only the solid world shape and the spawns come across.

BUILD FROM SOURCE
-----------------
The modified source is in source\ and tools\. build.bat will not work from
this folder alone: it also needs the libs\ and ggbuild\ folders, which are left
out because of their size. Get those from the original project linked above.

LICENSE
-------
Engine: see source\gnu.txt. Assets: see base\license.txt.
