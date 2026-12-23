// The hand-written half of the map: what every part is for, in plain words.
//   @ id | Title | row | aspect | description        a module (top level box)
//   # id | Title | description                       a subsystem inside it
//   path | description                               a unit: path.cpp + path.h (+ .hlsl/.glsl)
//   name = path path... | description                several files shown as one unit
//   * path | description                             a folder of assets or a library
'use strict';

exports.TREE = `
@ assets | Game files | 0 | 1.7 | Everything in base/: maps, models, sounds, textures and the HUD script. All of it is loaded into memory at startup and reloaded live when a file changes.
# a_loadout | Loadout | One folder per weapon or gadget with its model, icon, sounds and effects. The code finds them by name, like "loadout/deagle/fire".
* loadout/* | Model, icon, sounds and effects for this item.
# a_perks | Perks | Icons, sounds and effects for each perk.
* perks/* | Files for this perk.
# a_sounds | Sounds | Announcer, vsays, menu music and everything else that makes noise. The .cdsfx text files say which recordings to play, how loud and at what pitch.
* sounds/* | Sound files and the .cdsfx text files that play them.
# a_world | World and players | Maps, the player model, entities placed in maps, gibs and hats.
* maps | The maps, compiled by dieselmap.
* maps/* | Small arenas that get dropped into the gladiator map.
* models | Basic shapes used by the game.
* models/* | Models for this set of props.
* players | Shared player files.
* players/* | A player model with its skeleton, animations and sounds.
* entities/* | Model, material and sounds for a thing mappers can place.
# a_look | Textures, effects and fonts | Effects are .cdvfx text files that list which particles, decals and lights to throw out.
* vfx | Particle effects that are not tied to one item.
* vfx/* | Particle effects.
* textures/* | Textures for this group.
* fonts | Fonts baked by dieselfont into distance field images.
* hud | The HUD script and its materials.
* hud/* | HUD icons.
* shaders | Compiled shaders end up here.
# a_dev | For mappers | Setup files for the level editors and notes on the asset formats.
* dev/* | Editor setup and docs.

@ shaders | Shaders | 0 | 1.5 | Code that runs on the graphics card, written in HLSL and compiled to SPIR-V for Vulkan (and on to Metal for Macs).
# s_world | World and models | Shaders that draw surfaces.
client/renderer/hlsl/standard | The main surface shader. Maps, players and weapons all go through it with different switches turned on (skinning, fog, shadows, decals and lights).
client/renderer/hlsl/depth_only | Draws only depth. Used for the shadow maps and the early depth pass that saves work later.
client/renderer/hlsl/skybox | The sky.
client/renderer/hlsl/outline | Fattens a model along its normals to draw the outline around it.
client/renderer/hlsl/write_silhouette_mask | Writes a flat color for things that should glow through walls.
# s_post | Screen effects | Passes that work on the whole picture.
client/renderer/hlsl/postprocess_world_gbuffer | Finds edges in the depth image and draws the black outlines on the world.
client/renderer/hlsl/postprocess_silhouette_mask | Turns the silhouette mask into colored outlines.
client/renderer/hlsl/postprocess_preui | Color grading before the HUD is drawn: exposure, saturation, vignette, damage effects.
client/renderer/hlsl/postprocess | The old CRT TV look, with glitches and lens distortion.
client/renderer/hlsl/srgb | Final conversion of the picture to what the monitor expects.
# s_compute | Particles and light culling | Compute shaders and the particle drawing.
client/renderer/hlsl/particle_compute | Moves every particle, on the graphics card.
client/renderer/hlsl/particle_setup_indirect | Works out how many particles there are so the GPU can size its own next jobs.
client/renderer/hlsl/particle | Draws the particles as sprites from one big atlas.
client/renderer/hlsl/tile_culling | Splits the screen into tiles and lists which decals and lights touch each one, so pixels only check those.
# s_ui | Interface | Shaders for 2D stuff.
client/renderer/hlsl/imgui | Draws all 2D boxes, icons and menus.
client/renderer/hlsl/text | Draws sharp text at any size from distance field fonts.
client/renderer/hlsl/scope | The sniper scope overlay.
client/renderer/hlsl/vfx | Simple textured geometry for beams and trails.
# s_inc | Shared shader code | Pieces that other shaders include.
client/renderer/hlsl/include/common | Shared helpers: color conversion, unpacking numbers, matrix math.
client/renderer/hlsl/include/decals | Projects blood, bullet holes and sprays onto surfaces.
client/renderer/hlsl/include/lights | Adds up the dynamic lights that touch a pixel.
client/renderer/hlsl/include/lighting | Basic diffuse and specular light formulas.
client/renderer/hlsl/include/shadows | Reads the cascaded shadow maps with soft edges.
client/renderer/hlsl/include/fog | Distance fog and the void fog at the bottom of maps.
client/renderer/hlsl/include/dither | A touch of noise that hides color banding.
client/renderer/hlsl/include/skinning | Blends bone matrices for animated models.
client/renderer/hlsl/include/standard_material | Inputs every material shares.
client/renderer/hlsl/include/standard_renderpass | Inputs every world pass shares: view, shadow map, decals, lights.
client/renderer/hlsl/include/trace | Ray tracing against the map on the GPU, from an older map format.

@ tools | Tools | 0 | 1.2 | Separate programs that prepare maps, fonts and textures for the game.
# t_map | dieselmap | The map compiler. Turns .map files from Radiant or TrenchBroom into .cdmap files.
tools/dieselmap/dieselmap | Builds the visible triangles and a KD tree of collision brushes, then writes the .cdmap file.
tools/dieselmap/parsing | Reads the .map text format, with both Quake 1 and Quake 3 style faces.
# t_other | Other tools | Fonts and textures.
tools/dieselfont/dieselfont | Bakes a TTF font into a distance field image plus letter sizes.
tools/dieselfont/font_metadata | The letter size table shared by dieselfont and the game.
tools/bc4/bc4 | Compresses single channel textures.
tools/tools | Error popups for the tools.

@ libs | Libraries | 0 | 1.7 | Code by other people that the game is built on.
# l_gfx | Graphics | Talking to the graphics card, reading images and models, drawing interfaces.
* volk | Loads the Vulkan functions at runtime.
* vulkan-headers | Vulkan definitions.
* metal-cpp | Lets C++ talk to Apple's Metal.
* cgltf | Reads .glb model files.
* imgui | Immediate mode interface library. Draws the console, the dev tools and all 2D shapes.
* clay | Layout library that places boxes in the menus and HUD.
* stb | Image loading, image writing, font reading and ogg decoding.
* rgbcx | Texture block compression.
* msdfgen | Makes distance field letters for dieselfont.
* freetype | Font reading.
* meshoptimizer | Reorders triangles so the GPU draws them faster.
* renderdoc | Hook for capturing a frame in the RenderDoc debugger.
# l_net | Network and data | Downloads, encryption and compression.
* curl | Downloads maps and demos over HTTP.
* mbedtls | Encryption for curl.
* picohttpparser | Parses requests for the server's built-in web server.
* monocypher | Cryptography, used for secure random numbers.
* zstd | Fast compression for packets, demos, maps and assets.
* jsmn | Tiny JSON reader, used for extra data in models.
* discord | Shows what you are playing on your Discord profile.
# l_sys | Sound, input and the rest | Windows, sound, scripting and profiling.
* sdl | Window, keyboard, mouse, controller and sound output.
* openal | 3D sound mixing.
* dr_mp3 | Decodes mp3 files.
* luau | The Lua dialect that runs the HUD script.
* tracy | Profiler that shows where frame time goes.
* gg | The developers' own small helpers, such as text formatting.
* nanosort | Fast sorting.

@ client | Client | 1 | 1.35 | The program you run. Owns the window, the connection to the server, input, menus and assets.
# c_core | Client core | The main loop and connection state.
client/cl_main | The heart of the client: connecting, sending and receiving packets, and running each frame.
client/client | The big shared client header with the connection and frame state.
client/cl_sdl | Where the program starts. Opens the window through SDL and passes on keys, mouse and sound.
client/cl_vid | Window mode, resolution and vsync settings.
client/cl_game | The bridge between the client and the client game code.
client/cl_screen | Draws one full frame in the right order: world, screen effects, HUD, menus, console.
# c_net | Server data | Turning packets back into a game.
client/cl_parse | Reads messages from the server and hands them out. Starts map downloads when one is missing.
client/snap_read | Rebuilds a snapshot of the game from the differences the server sent.
client/downloads | HTTP downloads through curl.
client/server_browser | Asks the master servers for a list, then asks each server about its map and players.
client/discord | Shows your game on your Discord profile.
# c_input | Input | From key press to command.
client/cl_input | Packs your keys and mouse into a user command for the server.
client/keys | Key names, bindings, and running the command bound to a key.
# c_ui | Menus and console | All the 2D that is not the HUD.
client/cl_menus | The main menu, settings, server browser, loadout and in-game menus.
client/ui = client/ui | Shared menu colors and declarations.
client/cl_clay | Connects the Clay layout library to the renderer.
client/clay = client/clay client/clay_init | Fonts and custom elements used with Clay.
client/cl_imgui | Sets up Dear ImGui and sends its shapes to the renderer.
client/console | The drop down console with history and tab completion.
client/subtitles | A list of subtitles under the game's name.
client/dev_tools | The model viewer.
client/vid | Window mode declarations.
client/icon | The window icon.
# c_assets | Assets | Getting files into memory.
client/assets | Loads all of base/ into memory at startup and watches the files, so edits show up while the game runs.
client/cl_maps = client/cl_maps client/maps | Loads maps for drawing and collision and swaps them live when recompiled.
client/gltf | Loads .glb models and keeps the list of them.
# c_demo | Demos | Recording and replaying matches.
client/cl_demo | Records and plays demos, with pausing and seeking.
client/demo_browser | Finds demo files and reads their details for the menu.
# c_plat | Client platform code | Small differences between operating systems.
client/platform/client = client/platform/api client/platform/windows_client client/platform/linux_client client/platform/macos_client | Error popups and opening the web browser.
client/platform/livepp = client/livepp client/platform/windows_livepp client/platform/unix_livepp | Live++ support: change C++ code while the game runs.
client/platform/renderdoc | Triggers a RenderDoc frame capture.

@ cgame | Client game | 1 | 1.4 | What the player sees and feels. Turns server snapshots into a smooth moving picture and guesses ahead so your own moves feel instant.
# g_core | Core and prediction | Startup, commands, input, and guessing ahead of the server.
cgame/cg_main | Starts and stops the client game and holds its global state.
cgame/cg_local | The big shared header for this module.
cgame/cg_public = cgame/cg_public cgame/cg_syscalls | The list of functions the client may call in here.
cgame/ref | Small shared types for drawing.
cgame/cg_predict | Runs your movement and shooting locally right away, then corrects it if the server disagrees.
cgame/cg_input | Turns bound keys into movement, view angles and buttons.
cgame/cg_cmds | Commands from the server and game console commands, such as weapon switching.
cgame/cg_media | Loads a few assets that are always needed.
cgame/cg_teams | Team colors, including the colorblind set.
# g_view | Camera and entities | Working out where everything is this frame.
cgame/cg_view | Places the camera and draws the 3D view in order.
cgame/cg_ents | Blends every entity between two snapshots and draws it.
cgame/cg_events | Reacts to things that happened: shots, impacts, jumps, deaths, announcer lines.
cgame/cg_democams | The free camera for watching demos.
# g_models | Players and weapons | How players and their weapons look and move.
cgame/cg_pmodels | Player models: which animation plays, leaning, hats, and the weapon in hand.
cgame/cg_wmodels | Model, icon and sound lookups for every weapon and gadget.
cgame/cg_vweap | The weapon in front of your camera, with recoil, bob and switching moves.
cgame/cg_players | Player voices and pitch.
cgame/cg_anim | Small animation curves, such as the health bar gliding.
# g_hud | HUD | Everything drawn flat over the game.
cgame/cg_hud | Runs hud.lua every frame and gives it drawing functions. Also writes the kill messages.
hud/hud | The HUD itself, written in Lua. Saving this file changes the HUD while the game runs.
cgame/cg_screen | Crosshair, damage numbers, player names, bomb markers and the red flash when hurt.
cgame/cg_chat | The chat box.
cgame/cg_draw | Turns world positions into screen positions.
cgame/death_messages = cgame/mini_obituaries cgame/obituaries cgame/prefixes | Thousands of words for kill messages.
# g_fx | Effects | Particles, beams, trails, sprays and gibs.
cgame/cg_particles | Reads .cdvfx effect files and sends out particles, decals and lights.
cgame/cg_dynamics | Collects decals and lights each frame and hands them to the light culling shader.
cgame/cg_effects | Laser and rail beams.
cgame/cg_trails | Ribbon trails behind fast things.
cgame/cg_sprays | Player sprays on walls.
cgame/cg_lents | Flying gibs that splash blood where they land.

@ renderer | Renderer | 1 | 1.35 | Everything between "draw this model" and the graphics card.
# r_front | Frame and passes | What gets drawn, in what order.
client/renderer/renderer | Sets up each frame: render targets, camera, shadow cascades and the list of render passes.
client/renderer/api | The interface the rest of the game draws through.
client/renderer/shader | Loads the compiled shaders and reloads them when they change.
client/renderer/shader_variants | The list of every shader and the switches it is built with. The build script reads it too.
client/renderer/shader_shared | Structs used by both the C++ code and the shaders.
# r_draw | Drawing things | Models, maps, text and sky.
client/renderer/gltf = client/renderer/gltf client/renderer/model | Uploads models, plays skeletal animations and draws them.
client/renderer/cdmap | Uploads and draws map geometry.
client/renderer/material | Textures and materials: loading, compressing and packing sprites into one atlas.
client/renderer/text | Draws text from distance field fonts.
client/renderer/skybox | Draws the sky.
client/renderer/noise = client/renderer/blue_noise client/renderer/rgb_noise | Noise images baked into the program.
client/renderer/dds | The DDS texture file format.
# r_back | Graphics backends | The only code that talks to the graphics card.
client/renderer/vulkan_backend | Draws through Vulkan on Windows and Linux.
client/renderer/metal_backend | Draws through Metal on Macs.
client/renderer/generic_backend | GPU memory and uploads, shared by both backends.
client/renderer/private = client/renderer/private client/renderer/renderer_private client/renderer/spirv | Declarations only the renderer should see.

@ audio | Audio | 1 | 0.9 | Sound playback.
# u_all | Sound | Loading, mixing and playing.
client/audio/audio | Loads sounds, plays effects in 3D space and runs the menu music.
client/audio/api = client/audio/api client/audio/types client/audio/backend | How the rest of the game asks for a sound.

@ shared | Shared rules | 2 | 1.5 | Code that the client and the server both run, which is why your own shots and moves feel instant. Both sides must get the same answer.
# h_move | Movement | How players move.
gameshared/gs_pmove | Player movement: sliding along walls, steps, gravity, friction and ladders.
gameshared/gs_slidebox | Bending a velocity along a surface, and where a straight flying thing is at a given time.
gameshared/movement |Shared declarations for the perks' movement.
gameshared/pmove_shared | Pieces the perks share: stamina, jumping, dashing, wall jumping.
gameshared/pmove_hooligan | Hooligan: wall jump and dash.
gameshared/pmove_midget | Midget: charged jump and wall climbing.
gameshared/pmove_wheel | Wheel: fast, slow to turn, with a dash.
gameshared/pmove_jetpack | Jetpack: flight that burns stamina.
gameshared/pmove_ninja | Ninja: climbing. Switched off right now.
gameshared/pmove_boomer | Boomer: big and slow. Switched off right now.
# h_weap | Weapons | What each weapon is, and when it may fire.
gameshared/gs_weapons | The weapon state machine: ready, firing, reloading, switching, cooking a grenade.
gameshared/gs_weapondefs | The numbers for every weapon, gadget and perk: damage, fire rate, ammo, speed, price.
# h_state | Game state | What travels over the network.
gameshared/gs_synctypes | The structs sent over the network: game state, players, entities and user commands.
gameshared/gs_public | Event names, movement types and the hooks each side fills in.
gameshared/gs_misc | Jump pad math and damage type packing.
gameshared/gs_gameteams | Team names.
gameshared/vsays | The list of voice lines.
gameshared/q_comref | Version numbers, connection states and master servers.
gameshared/demo | The demo file format, reading and writing.
# h_coll | Collision | What touches what.
gameshared/collision = gameshared/collision gameshared/q_collision | Collision shapes for maps, models and players, and tracing against one entity.
gameshared/intersection_tests | The geometry: rays, boxes and capsules swept against brushes, maps and models.
gameshared/spatial_hash_grid | A grid that quickly finds which entities are nearby.
gameshared/cdmap | The compiled map format and its loader.
gameshared/editor_materials | Special editor textures such as clip and trigger.
# h_util | Math and text | Helpers used all over.
gameshared/q_math | Vectors, angles, rotations and random directions.
gameshared/q_shared | Text helpers: parsing, comparing, trimming and paths.

@ core | Core | 2 | 1.6 | The foundation under both client and server. It knows nothing about the game itself.
# k_run | Startup, console and settings | Starting up, running frames, commands and settings.
qcommon/common | Starts everything in order, runs the frame, prints to the console and handles fatal errors.
qcommon/qcommon | The main shared header with the network message numbers.
qcommon/cmd | Console commands, config files and tab completion.
qcommon/cvar | Settings you can change in the console.
qcommon/application | The game's name.
qcommon/version | The game's version.
qcommon/maplist | The list of installed maps.
# k_net | Networking | From structs to packets and back.
qcommon/net | Sockets and addresses.
qcommon/net_chan | The channel on top of UDP: drops old packets, splits large ones, compresses.
qcommon/msg | Writes and reads messages, sending only the fields that changed.
qcommon/snap_write | Builds a snapshot for one player: picks what they can see or hear and sends the changes.
qcommon/compression | zstd decompression.
qcommon/serialization | Saves structs to bytes and back.
# k_mem | Memory and containers | Allocators, arrays, tables and strings, used instead of the C++ standard library.
qcommon/allocators | Memory allocators, including arenas that are wiped in one go every frame.
qcommon/base | The basics nearly every file includes.
qcommon/types | Spans, vectors, optionals, colors: the everyday types.
qcommon/array | Growable and fixed size arrays.
qcommon/arraymap | A small sorted map.
qcommon/hashmap | Hash map with stable slots.
qcommon/hashtable | A fast table from hash to index.
qcommon/pool | Reusable slots with handles.
qcommon/span2d | 2D grids, such as images.
qcommon/string | Fixed and growable strings.
qcommon/hash | Hashing, and StringHash, which is how assets get looked up by name.
qcommon/opaque | Hides platform types from headers.
qcommon/locked | A value that can only be touched while holding its lock.
qcommon/initializer_list | A tiny copy of a standard header.
# k_math | Math, random and time | Vectors, dice and clocks.
qcommon/linear_algebra = qcommon/linear_algebra qcommon/linear_algebra_kernels | Vector and matrix math.
qcommon/math | Small number helpers.
qcommon/rng | Random numbers that repeat with the same seed, so client and server roll the same spread.
qcommon/csprng | Secure random numbers for connection challenges.
qcommon/f16 | Half precision numbers.
qcommon/srgb | Color space conversion.
qcommon/time | Clocks and durations.
qcommon/fpe | Crash on bad math in debug builds.
qcommon/utf8 | Unicode text decoding.
# k_work | Threads, files and testing | Using all CPU cores, reading files and checking for bugs.
qcommon/threadpool | Runs jobs on all CPU cores.
qcommon/fs | Reading, writing and listing files.
qcommon/testing | Small unit tests that live next to the code.
qcommon/tracy | Profiler hooks.
qcommon/asan | Memory error checking hooks.
qcommon/source_location | Remembers which line made a call.

@ platform | Platform | 2 | 0.95 | Everything that differs between Windows, Linux and macOS.
# p_all | Operating system layer |
qcommon/platform/fs = qcommon/platform/fs qcommon/platform/windows_fs qcommon/platform/unix_fs qcommon/platform/linux_fs qcommon/platform/macos_fs | Files, folders and noticing when a file changes.
qcommon/platform/net = qcommon/platform/net qcommon/platform/windows_net qcommon/platform/unix_net qcommon/platform/windows_net_headers qcommon/platform/unix_net_headers | Raw sockets.
qcommon/platform/threads = qcommon/threads qcommon/platform/windows_threads qcommon/platform/unix_threads qcommon/platform/linux_threads qcommon/platform/macos_threads | Threads, locks and semaphores.
qcommon/platform/sys = qcommon/platform qcommon/platform/windows_sys qcommon/platform/unix_sys qcommon/platform/memory_usage | System setup and memory use.
qcommon/platform/time = qcommon/platform/windows_time qcommon/platform/unix_time | Dates and sleeping.
qcommon/platform/console = qcommon/platform/windows_console qcommon/platform/unix_console | Typing into a dedicated server's terminal.
qcommon/platform/windows_text = qcommon/platform/windows_utf8 qcommon/platform/windows_mini_windows_h | Windows text conversion.

@ server | Server | 2| 1.3 | Owns the match. Reads everyone's inputs, runs the game and sends each player what they should see. Also built into the client for local games.
# v_run | Server loop | Starting the server and keeping time.
server/sv_main | The server frame: read packets, run the game in 16 ms steps, send snapshots 20 times a second.
server/server | The shared server header, plus the entry point of the dedicated server.
server/sv_init | Starts the server and loads maps.
server/sv_ccmds | Server console commands such as map and status.
server/platform/server = server/platform/windows_server server/platform/unix_server | Quit signals and error messages for the dedicated server.
server/sv_game | Functions the game code uses to reach the server.
# v_net | Clients and packets | Talking to every player.
server/sv_client | Each connected player: joining, their commands and their inputs.
server/sv_send | Packs snapshots and messages and sends them.
server/sv_oob | Packets from people who are not connected yet: server list replies and the join handshake.
server/sv_web | A small web server that hands out maps and demos to joining players.
server/sv_demos | Records demos on the server.

@ game | Game | 2| 1.7 | The rules and the world, running only on the server: players, weapons, damage, bombs, doors and spikes.
# m_core | World and frame | The world itself: entities, physics, traces and the game step.
game/g_main | Starts and stops the game and holds its global state.
game/g_local = game/g_local game/g_public | The big shared header with the entity and player structs.
game/g_frame | One game step: run players, run entities, run the game mode, prepare the snapshot.
game/g_spawn | Reads the entities out of a map and creates each one.
game/g_maps = game/g_maps game/hotload | Loads maps and collision models on the server.
game/g_utils | Creating and freeing entities, sounds, events and messages.
game/g_phys | Moves entities that are not players: falling, bouncing, pushing.
game/g_clip | Traces against the whole world. Keeps past positions so shots can be checked against what you saw.
# m_modes | Game modes | The match, its rounds, its teams and who wins.
game/g_gametypes | Runs the match from warmup to the end and calls into the current mode.
game/gt_bomb | Bomb mode: carrying, planting, defusing, rounds and scoring.
game/gt_gladiator | Gladiator mode: small arenas, random weapons, last one standing.
game/gt_utils | Loadout and shop helpers for the modes.
game/g_teams | Joining teams, keeping them even, respawn queues.
game/g_spawnpoints | Finding a place to spawn.
# m_player | Players | Joining, living, dying, talking and voting.
game/p_client | Everything about a player on the server: connecting, moving, dying, respawning.
game/p_view | Damage feedback and the stats sent to each player.
game/g_chase | Spectating other players.
game/g_ai | Bots, which mostly stand around.
game/g_cmds | Chat, vsays, sprays, joining and other player commands.
game/g_callvotes | Votes for maps, kicks and timeouts.
game/g_svcmds | Extra console commands for the server owner.
# m_combat | Combat | Firing, hitting and hurting.
game/g_weapon | What every weapon does when fired: bullets, rockets, lasers, sawblades and gadgets.
game/g_combat | Damage, knockback, explosions and assists.
# m_ents | Things in maps | What mappers can place.
game/g_func | Doors, trains and rotating things.
game/g_trigger | Trigger zones: push, hurt and teleport.
game/g_jumppad | Jump pads.
game/g_spikes | Spikes that pop up and kill.
game/g_target | Laser beams and named positions.
game/g_shooter | A trap that fires on a timer.
game/window | Windows that break.
game/g_misc | Decals, models, lights and paths placed by mappers.
game/g_speakers | Wall speakers.
game/g_cinematic | The map name shown in the world.
`;

// Connections the name search cannot see: function tables, the network, files on disk.
exports.LINKS = `
CL_Netchan_Transmit > SV_ReadPackets : over the network: your inputs
SV_Netchan_Transmit > CL_ReadPackets : over the network: snapshots and commands
CL_CheckForResend > SVC_GetChallenge : over the network: getchallenge
CL_SendConnectPacket > SVC_DirectConnect : over the network: connect
SVC_DirectConnect > CL_ConnectionlessPacket : over the network: client_connect
SVC_GetChallenge > CL_ConnectionlessPacket : over the network: challenge
ServerBrowserFrame > SVC_InfoResponse : over the network: server info
StartDownload > WebServerThread : over HTTP: map or demo file
SV_AddGameCommand > CL_ParseServerCommand : over the network: reliable text command
CL_AddReliableCommand > SV_ExecuteUserCommand : over the network: reliable text command
UpdateWeapons > G_PredictedEvent : through the game hooks, on the server
UpdateWeapons > CG_PredictedEvent : through the game hooks, on the client
UpdateWeapons > G_PredictedUseGadget : through the game hooks, on the server
UpdateWeapons > CG_PredictedUseGadget : through the game hooks, on the client
FireWeaponEvent > G_PredictedEvent : through the game hooks, on the server
FireWeaponEvent > CG_PredictedEvent : through the game hooks, on the client
PM_SlideMove > G_GS_Trace : through the game hooks, on the server
PM_SlideMove > CG_GS_Trace : through the game hooks, on the client
PM_GroundTrace > G_GS_Trace : through the game hooks, on the server
PM_GroundTrace > CG_GS_Trace : through the game hooks, on the client
G_CallThink > BombThink : entity callback
SDLAudioCallback > AudioCallback : sound output callback
KeyEvent > IN_Attack1Down : through the key binding for +attack1
G_AddEvent > CG_EntityEvent : event carried in a snapshot
G_AddPlayerStateEvent > CG_FirePlayerStateEvents : event carried in a snapshot
G_SnapFrame > CG_NewFrameSnap : game state carried in a snapshot
WriteCDMap > DecodeMap : through a .cdmap file on disk
unit:tools/dieselfont/dieselfont > RegisterFont : through a font file on disk
unit:client/renderer/shader_variants > mod:shaders : list used to build the shaders
LoadShaders > mod:shaders : loads the compiled shaders
CG_InitHUD > unit:hud/hud : loads and runs the script
CG_DrawHUD > unit:hud/hud : calls the script every frame
LoadAssets > mod:assets : loads every file
SV_Init > InitWebServer : starts it for map downloads
`;

exports.TOURS = [
  { id: 'start', title: 'Starting the game', text: 'From double click to main menu.', steps: [
    ['SDL_AppInit', 'The program starts here. SDL calls this once, and it opens the console and hands over to the core.'],
    ['Qcommon_Init', 'The core starts everything in order: clock, files, commands, settings, key bindings, networking, then the server and the client.'],
    ['SV_Init', 'Yes, the server starts too. Your copy of the game contains a full server, so local games work the same way as online ones.'],
    ['CL_Init', 'The client gets its thread pool, window, assets, renderer, sound and menus.'],
    ['InitAssets', 'Every file in base/ is read into memory. Compressed ones are unpacked on all CPU cores at once.'],
    ['InitRenderer', 'Shaders, textures, fonts and the screen buffers are created on the graphics card.'],
    ['UI_Init', 'The menus are ready, and you see the main menu.'],
  ] },
  { id: 'frame', title: 'One frame', text: 'What happens every time the screen updates.', steps: [
    ['SDL_AppIterate', 'SDL calls this over and over. Each call is one frame.'],
    ['InputFrame', 'Reads the mouse and controller.'],
    ['Qcommon_Frame', 'Runs the server first, if there is one, and then the client.'],
    ['SV_Frame', 'Reads packets, moves the world forward in 16 ms steps and sends snapshots 20 times a second.'],
    ['CL_Frame', 'Reads the latest snapshot, packs up your input and draws.'],
    ['HotloadAssets', 'If a file in base/ changed on disk, it is swapped in right now. No restart.'],
    ['SCR_UpdateScreen', 'Draws the world, then the HUD, menus and console on top.'],
    ['RendererEndFrame', 'All the render passes go to the graphics card, and the frame is on screen.'],
  ] },
  { id: 'shot', title: 'Pulling the trigger', text: 'Follow one bullet from click to kill message.', steps: [
    ['KeyEvent', 'Your click arrives as a key press and runs the command bound to it.'],
    ['CL_CreateNewUserCommand', 'Buttons, movement and view angles are packed into a user command and stamped with the time.'],
    ['CG_PredictMovement', 'Your own game does not wait. It runs the same movement and weapon code right away, so you hear and see the shot at once.'],
    ['SV_ParseMoveCommand', 'Meanwhile the command reaches the server.'],
    ['ClientThink', 'The server runs that command for your player: move first, then weapons.'],
    ['UpdateWeapons', 'The weapon state machine decides if the gun may fire. The client and the server both run this exact code.'],
    ['W_Fire_Bullet', 'The bullet is traced through the world.'],
    ['G_Trace4D', 'Other players are put back where they were when you clicked, to make up for your ping.'],
    ['G_Damage', 'A hit. Team damage is refused, knockback is added and health goes down.'],
    ['G_Killed', 'Health ran out. The game mode hears about it, and so does the victim.'],
    ['player_die', 'The victim leaves a corpse and becomes a ghost.'],
    ['CG_SC_Obituary', 'Every client gets the news and writes its own silly kill message.'],
  ] },
  { id: 'net', title: 'What the server sends you', text: 'How the world gets from the server to your screen.', steps: [
    ['G_SnapFrame', 'The game tidies up its state so it can be copied.'],
    ['SV_SendClientDatagram', 'The server builds a separate packet for each player.'],
    ['SNAP_BuildClientFrameSnap', 'Only things that player could see or hear are included.'],
    ['SNAP_WriteFrameSnapToClient', 'Only the differences from the last snapshot they confirmed are written.'],
    ['Netchan_Transmit', 'The message is split if it is too large for one packet, and sent.'],
    ['CL_ParseServerMessage', 'On your side the message is read piece by piece.'],
    ['SNAP_ParseFrame', 'The differences are added to the old snapshot to get the new one.'],
    ['CG_NewFrameSnap', 'The client game takes it over and queues up any events.'],
    ['CG_LerpEntities', 'Every frame, things are drawn part way between two snapshots. That turns 20 updates a second into smooth motion.'],
  ] },
  { id: 'join', title: 'Joining a server', text: 'The handshake, the map download and the spawn.', steps: [
    ['CL_Connect', 'You pick a server. The client starts knocking.'],
    ['SVC_GetChallenge', 'The server answers with a random number. Sending it back proves your address is real.'],
    ['SVC_DirectConnect', 'It checks the version, the challenge and how many players share your address, then gives you a slot. A bot gets kicked if it has to.'],
    ['CL_ParseServerData', 'You learn which map is running.'],
    ['CL_Precache_f', 'If you do not have the map, it gets downloaded.'],
    ['WebServerThread', 'The download comes from a small web server built into the game server.'],
    ['CL_FinishConnect', 'The client game starts up.'],
    ['ClientBegin', 'The server puts you in the match.'],
  ] },
  { id: 'draw', title: 'Drawing the picture', text: 'The passes that make up one image.', steps: [
    ['CG_RenderView', 'Places the camera, then asks everything to draw itself.'],
    ['RendererSetView', 'Sets up the camera and up to four shadow maps, and creates the passes in order.'],
    ['unit:client/renderer/hlsl/particle_compute', 'First the graphics card moves all the particles by itself.'],
    ['unit:client/renderer/hlsl/tile_culling', 'Then it sorts decals and lights into screen tiles.'],
    ['unit:client/renderer/hlsl/standard', 'Map and models are drawn with light, shadows, decals and fog in one go.'],
    ['unit:client/renderer/hlsl/postprocess_world_gbuffer', 'Edges get their black outlines.'],
    ['unit:client/renderer/hlsl/postprocess_preui', 'Color grading, before the HUD so the HUD stays clean.'],
    ['CG_DrawHUD', 'hud.lua runs and draws the HUD.'],
    ['unit:client/renderer/vulkan_backend', 'All of it ends up here as Vulkan commands.'],
  ] },
  { id: 'bomb', title: 'A round of Bomb', text: 'The rules, from warmup to boom.', steps: [
    ['G_Match_LaunchState', 'The match moves through warmup, countdown, playing and post match.'],
    ['Bomb_MatchStateStarted', 'The mode is a table of functions. This one runs when the match changes state.'],
    ['RoundNewState', 'Every round has its own countdown, play and finish.'],
    ['BombGiveToRandom', 'A random attacker gets the bomb.'],
    ['BombStartPlanting', 'Standing in a bomb site long enough plants it.'],
    ['BombThink', 'The bomb ticks. It also watches for someone defusing it.'],
    ['BombExplode', 'Time is up.'],
    ['RoundWonBy', 'The round is scored. The first team to ten wins the match.'],
  ] },
  { id: 'map', title: 'Making a map', text: 'From editor to playable level.', steps: [
    ['ParseEntities', 'dieselmap reads the .map text file from Radiant or TrenchBroom.'],
    ['GenerateRenderGeometry', 'Brushes become triangles, and touching ones are merged.'],
    ['GenerateCollisionGeometry', 'Brushes are also kept as solid shapes in a KD tree, so traces are fast.'],
    ['WriteCDMap', 'Everything goes into one .cdmap file.'],
    ['DecodeMap', 'The client and the server open it with the same code.'],
    ['SpawnMapEntities', 'The server creates every entity in the map: doors, spikes, spawns, bomb sites.'],
    ['HotloadMaps', 'Compile the map again while playing and it is swapped in under your feet.'],
  ] },
];
