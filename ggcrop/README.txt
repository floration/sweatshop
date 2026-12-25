GGCROP
Drop in a video, set the start and end frame, export the cut. Export never re-encodes,
Save for Discord does, to fit 20 MB.

USE
  Drop a video on the window (or click, or Ctrl+O). mp4, mov, m4v, mkv, webm.
  Drag the two handles on the timeline. The picture shows the exact frame you are on.
  Export writes <name>_cut next to the original. It never overwrites anything.

  Left / Right     move the handle you touched last (or the playhead) by one frame, Shift = 10
  I / O            set start / end to the frame you are looking at
  Home / End       jump to start / end
  Space            play to the end mark
  Mouse wheel      zoom the timeline, middle drag moves it
  Enter            export, Esc cancels

SAVE FOR DISCORD
  Encodes the marked part as <name>_discord.mp4, never over 20.0 MB (20,000,000 bytes, so it is under
  the limit whichever way megabytes are counted). It measures the result and encodes again if it was
  too big or left room, so expect one to three passes. It starts on the exact frame in every player.
  Long clips get a smaller picture, and 30 instead of 60 fps, when 20 MB would not look good otherwise.
  The limit is about 13 minutes. Short clips come out smaller than 20 MB: more bits would add nothing.
  If the plain cut already fits and starts on a key frame, it is copied without quality loss.
  Only the first sound track goes in, that is the one Discord plays. H.264 and AAC, encoded by Windows.

HOW EXPORT CUTS
  The compressed picture and sound are copied byte for byte. Both marked frames are included.
  Compressed video can only begin at a key frame (the small marks along the top of the timeline).
  If the start is not on one, the few frames before it are copied too and the file tells players to
  skip them (an mp4 edit list). Browsers do that. Windows' own reader ignores it and shows them, so
  put the start on a key frame if the file has to begin exactly there everywhere.

  All sound tracks are kept. Subtitles, chapters and other data tracks are not.
  mkv and webm come out as mp4. Codecs: H.264, HEVC, AV1, VP9 / AAC, Opus, MP3, FLAC, AC-3, PCM.
  From mp4 and mov any codec can be cut. VP8, Vorbis, DTS and E-AC-3 in mkv or webm are refused.
  The preview uses the decoders in Windows; HEVC and AV1 may need Microsoft's free or paid
  extension from the Store. Without one there is no picture, but cutting still works.

BUILD
  build.bat (Visual Studio Build Tools, or g++). Raw C++17 and Windows system libraries only,
  no Vulkan: it is one picture and a bar, so the window is drawn on the CPU.
  src\media.h   reads mp4 / mov / mkv, writes the cut
  src\decode.h  preview frames, sound, playback
  src\encode.h  Save for Discord
  src\main.cpp  window and timeline
  src\test.h    self test, runs from build.bat when obj\autotest exists, results in test_results\
