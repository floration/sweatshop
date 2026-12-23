QUARKANE-DIESEL
Cocaine Diesel's movement, weapons, models, sounds and shaders without qfusion under them.
Netcode in Quark's design, UniverseBox sky, microhrtf 3D sound, maps from Hangtown's city generator.
Windows, C++17, Vulkan 1.3, no external libraries. One exe, everything is inside it.

KEYS
wasd                 move
space                jump, or the perk's first ability
shift / right mouse  dash, or the perk's second ability (right mouse zooms the longshot)
left mouse           fire            r        reload
e or g               gadget          q        last weapon
1-5, wheel           weapons         b        loadout
tab                  scores          t        chat
k                    respawn         esc      menu
f11                  fullscreen

GAME
Free for all to 25 or teams to 50, ten minutes, up to 16 players, bots fill in. A new city every round.
27 weapons, 5 gadgets, 6 perks. Pick them in LOADOUT.

MULTIPLAYER
PLAY hosts on UDP port 27977. JOIN lists games on the LAN or takes an address. For the internet, forward that port.
125 ticks a second. Client prediction and replay, delta snapshots, lag compensation, reliable events.

BUILD
build.bat finds Visual Studio Build Tools, or g++, and writes quarkane-diesel.exe and quarkane-diesel_prebuilt.exe.
The Vulkan SDK is only needed to change shaders/sky.*. Cocaine Diesel's shaders ship as SPIR-V in src/assets.pak.
Names listed in a file called test.req (sim, net, play, team, shots) run as self-tests after the build. Pictures land in obj.
Settings go to quarkane-diesel.cfg. The baked sky is cached in %LOCALAPPDATA%\quarkane-diesel.

CREDITS
Cocaine Diesel   code and shaders under the GPL, see GPL.txt; assets see CD_LICENSE.txt
Quark            the networking design
UniverseBox      sky, src/ubx
microhrtf        src/nanohrtf*, github.com/floration/microhrtf; head measurements SADIE II (University of York), Apache-2.0
dr_mp3, stb_image, stb_vorbis
