LGV - lightning gun vampire
===========================

No menu. Start it and you're in. You're a cylinder, so is everyone else. Big flat grey world, black sky,
tennis-ball yellow players, bright blue lightning beams.

Hold fire to beam (30 m range, 120 damage per second). 90% of the damage you deal comes back to you as health
(capped at 100). Die and you're back in 5 seconds.

Everything runs in 1 ms steps: 1000 Hz simulation, input sent to the server 1000 times a second, snapshots back
1000 times a second. Rendering is uncapped (no vsync, immediate present).

Controls
--------
  Mouse        aim
  Left click   fire (the first click also grabs the mouse)
  W A S D      move
  Space        jump (hold to bunny hop, air strafing works)
  - / =        mouse sensitivity down / up (Quake-style: 0.022 degrees per count x sens, saved to lgv.cfg)
  Esc          let go of the mouse
  F11          fullscreen / window (Alt+Enter too)
  F10          quit
  F3           frame timing overlay (on by default): microseconds per frame spent waiting on the GPU fence,
               acquiring the next image, building the frame, submitting, presenting, and in the rest of the loop
               (input, network, 1 ms ticks), plus the GPU's own time from timestamp queries
  F5           present mode: immediate / mailbox / vsync
  F6           frames in flight: 1-4
  F7           swapchain images: 2-6
  F8           fullscreen exclusive: driver default / allowed / forced / off (if the driver has it)
  F5-F8 settings are saved to lgv.cfg.

Playing online
--------------
  lgv.exe                 hosts a server on UDP port 28960 and plays a bot until someone joins
  lgv.exe 1.2.3.4         joins that host (or 1.2.3.4:port)
  Or put "connect 1.2.3.4" in lgv.cfg next to the exe.
A second copy on the same PC joins the first one automatically. The bot leaves as soon as a real person is
on, and comes back when you're alone again. Up to 7 people. Forward UDP 28960 on the host's router for internet
play. If the host can't be reached in 2.5 s you just host your own game instead.

How it stays fast
-----------------
  - Almost nothing is shaded: the frame is a hardware fast clear to whichever of sky or ground covers more of
    the screen, plus one flat rectangle for the other (the horizon is always level). Every fragment shader is
    "output this colour". No textures, no depth buffer, no per-pixel lighting.
  - Cylinders are built in the vertex shader from the instance number (no vertex buffer), hide their own back
    faces, and are drawn back to front. Beams are flat blue ribbons.
  - Command buffers are recorded once and replayed every frame (one set per clear colour); all draw counts come
    from an indirect buffer, so nothing is re-recorded during play. The HUD is only rebuilt when it changes,
    and the network socket is only read when a tick is due.
  - Raw mouse input, applied to the view the moment it arrives, so the camera is never a tick behind.
  - Clients move themselves (no waiting on the server to see your own movement); the server checks beams
    against where the shooter actually saw everyone, using a 1 second per-millisecond position history.

Building
--------
Run build.bat. It uses Visual Studio / Build Tools (found with vswhere) or falls back to g++, and writes
lgv.exe, then copies it to lgv_prebuilt.exe. If the Vulkan SDK is installed the shaders in shaders/ are
recompiled into src/spv/; otherwise the committed SPIR-V is used. Windows only, raw C++17 + Vulkan, no libraries.
The HUD font, "Arc", is a 5x7 pixel face hand-drawn in src/main.cpp (diagonal-clipped corners, stepped lean).
