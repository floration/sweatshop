AREA 69
=======
The only dating app cleared for contact. Eighteen aliens, monsters and otherworldly beings, all sculpted in clay, inside a
biomechanical media player skin from about 2001. You have ten nights to find a plus one for the Gala.

Run area69_prebuilt.exe (Windows, a GPU with Vulkan). Nothing to install.


HOW TO PLAY
  Make a profile and pick 3 interests. Shared interests make beings like you back and give you a head start.

  SCAN    Drag the picture left (no) or right (yes), or use the round buttons. A like is free but may not be returned
          until tomorrow, or ever. The saucer button (BEAM) costs 1 charge and always lands.
  CHAT    A message costs 1 charge. What you say counts, and so does your tone, which is the EQUALIZER: warmth, weird,
          flirt, menace, jokes. Everyone likes a different mix and their profile gives it away. After each message
          the band that was furthest off blinks, and "signal lock" says how close you are.
  DATE    From 55% attraction and after the first four messages. Costs 3 charges. Everyone has one place they love
          and one they can't stand.
  STEADY  Two dates and 80% attraction. Below 40% at the end of a date things go wrong in the way that being does things.
          The app has backups of you.
  SLEEP   Refills your 6 charges and brings new faces. After night 10 comes the Gala.
  ALBUM   Every being has a good ending and a bad one, and the album keeps the ones you have seen across trials.


CONTROLS
  Mouse               everything
  Left / Right / Up   no / yes / beam
  1 2 3               pick a reply
  Enter               the lower right button
  Wheel               scroll a chat or the list
  Click on the text   skip ahead
  Drag the top plate  move the window
  Square button       window size: 1x, 1.5x, 2x and up, full screen
  F11 / Alt+Enter     full screen, Esc leaves it

The game saves by itself to area69.sav next to the exe. Delete that file to start from nothing.


BUILDING
  build.bat           finds Visual Studio (or its Build Tools), else g++, and makes area69.exe and area69_prebuilt.exe
  Raw C++17, Win32 and Vulkan, no libraries. All sound and music is synthesized while it plays.
  If obj\autotest exists, build.bat also runs the self test (area69.exe --test): text checks, bots that play 5000 trials
  for balance, and pictures of every page in obj\.

  The art is in assets\art.bin, made by Blender scripts and only needed again when you change it:
    blender -b -P tools/cast.py      the eighteen beings and you, six moods each (slow)
    blender -b -P tools/places.py    the eight places
    blender -b -P tools/skin.py      the chassis; also writes src/layout.h
    blender -b -P tools/skin.py -- deck    only the three glass buttons, in four lights: off, on, hover, pressed
    blender -b -P tools/pack.py      packs all of it into assets/

  tools/guests.py and src/guests.h hold the second batch of six singles.

  src/cast.h    everybody's profile, taste and every line of dialogue
  src/game.h    the rules
  src/app.h     the pages
  src/audio.h   sound and music
  src/vk.h      Vulkan
