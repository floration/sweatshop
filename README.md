# sweatshop

A collection of games and other projects. Each one lives in its own folder.

| Folder | What it is |
|---|---|
| [murk](murk/) | Foggy one-shot FPS with a thermal scope and tracers. Two maps: rainy wrapping hills and snowy wrapping hills. Tribes-style skiing, a grapple, a heavy revolver, and post-effect settings (depth view, gradient maps, dithering). Hazards: lightning, hunter drones, barbed wire. Ragdolls, pixel blood, gibs and a datamoshing death cam. Raw C++ and Vulkan for Windows, no external libraries. |
| [hangtown](hangtown/) | Grapple-swing shooter in an upside-down procedural sky city: an 8-stage one-life campaign, a boss for every enemy, secret bosses that unlock five weapons, endless mode, and procedural jungle music. Same engine as murk. |
| [grap](grap/) | Edgy physics tower-toppler in a PS2 style: throw iron, bombs and skulls at stacked stone, rust and bone on an altar over a sea of fire, knock down the effigies. Solo rites, hot-seat versus with bots, and online play for up to 8. Own rigid-body physics, raw C++ and Vulkan, no libraries. |
| [portark](portark/) | Potark: instagib 6DOF arena shooter inside a cube (or other space-filling room) that wraps, so you see endless copies of the arena and rails wrap through walls. Vulkan ray tracer in a Bryce 3D style, bots, seven maps, dedicated server. Imported from floration/Potark. |
| [blockoban](blockoban/) | Sokoban-style tetromino sandbox with gravity: tumble pieces left/right by rotating them, climb onto lower stacks, shove whatever blocks you. HTML + JS, open `index.html` in a browser. |
| [clampire](clampire/) | Survivors-like with base building: an undead vampire clam auto-fights an endless abyssal horde while building coral walls, turrets, mortars and eel coils that enemies path around. Weapon evolutions, blueprints, bosses every 5 minutes, risograph art, synthesized sound. Single `index.html`, open it in a browser. |
| [jjquint](jjquint/) | First-person microgame party: one word, five seconds, pop guns. 32 microgames (SHOOT!, DUCK!, SMASH THE SHOP!, HOT POTATO!, DON'T LOOK!, WATCH YOUR STEP!, a boss...) that speed up as you go; fail one and lose a heart, last one standing wins. Bots, and online play for up to 8. Raw C++ and Vulkan, no libraries. |
| [hearsay](hearsay/) | Pitch-black 1v1 you fight by sound: binaural audio (Brown-Duda head model, sound that goes around corners), footsteps that differ on concrete/grating/water/glass, shell-by-shell reloads, sonar pings, thrown decoy stones. A gunshot lights the room for one frame and leaves an afterimage. Bots that hunt by ear, plus LAN/online 1v1. Raw C++ and Vulkan, no libraries. |
| [pevil](pevil/) | Meaty Besiege in an open world: grow an abomination out of bone, muscle, ligament, gut sacks, spider legs, claws, jaws, tentacles, horns, spines and eyes, paint it, then drive it out to butcher villages for their skulls. Skulls buy more parts and spread living flesh across the land from the Pit; parts get torn off in fights, and warbands march to burn your flesh nodes. IK-legged creatures, raw C++ and Vulkan, no libraries. |
| [experiments](experiments/) | Sprite Baker: turns a rigged FBX/GLB/GLTF character and its animation files into 4/8/16/32-direction 2D sprite sheets (orthographic, adjustable elevation, fixed scale and pivot) with metadata JSON, frame PNGs, GIF previews, a contact sheet, pixel-art/palette modes and a QC report. HTML + JS (three.js), open `index.html` in a browser. |
| [idea-generator](idea-generator/) | Brainstormed game ideas for future projects (`ideas.md`). |

Each game folder has a `README.txt` with controls and build notes, a `build.bat` for Visual Studio, and a `*_prebuilt.exe` you can run straight away.
