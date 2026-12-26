COCAINE DIESEL - custom build
=============================

A custom build of Cocaine Diesel (https://github.com/mikejsavage/cocainediesel).
Windows, 64 bit. Adds the Powermatch mode, two maps (relay and switchyard) and
a map importer.

PLAY
----
Download cocainediesel_prebuilt.exe (one folder up) and run it. That one file is
the whole game. The first run unpacks it to %LOCALAPPDATA%\CocaineDiesel, which
is also where your settings are kept. To uninstall, delete that folder.

cocainediesel_prebuilt.exe --server starts the dedicated server instead.

You can also run client.exe from this folder, as long as base is next to it.
After changing anything here, delete cocainediesel_prebuilt.exe and run build.bat
one folder up to repack it.

VANILLA
-------
cocainediesel_vanilla_prebuilt.exe (one folder up) is the original game with no
changes, built from commit 70cfcb2adb8af7a22e71b63c01cddc79ba3197f6 of
https://github.com/mikejsavage/cocainediesel. It unpacks to
%LOCALAPPDATA%\CocaineDieselVanilla and keeps its settings in Documents\My Games.
The two versions can't join each other's matches.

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
