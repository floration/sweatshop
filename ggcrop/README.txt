GGCROP
Drop in a video, set the start and end frame, export the cut. Nothing is re-encoded.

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

HOW IT CUTS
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
  src\main.cpp  window and timeline
  src\test.h    self test, runs from build.bat when obj\autotest exists, results in test_results\
