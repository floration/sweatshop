GGCROP
Drop in videos, put them in order, set the start and end frame of each, export them as one.
Export does not re-encode, unless the clips are of different kinds (it says so before you press it).
Export to 20 MB encodes the result so it is never bigger than that. Click the number to change it.

USE
  Drop videos on the window (or click, or Ctrl+O, or + for more). mp4, mov, m4v, mkv, webm.
  Every clip is a block on the strip, always the same width. Drag blocks to reorder them.
  Ten blocks fit a 1280 wide window. With more there is a scroll bar; the mouse wheel works there too.
  Click a block to work on that clip. The bar at the bottom of a block shows which part of it is kept.
  Drop files between two blocks to put them there, anywhere else to add them at the end.
  Drag the two handles on the timeline. The picture shows the exact frame you are on.
  Export writes <name of the first clip>_cut next to the first clip. It never overwrites anything.

  Left / Right     move the handle you touched last (or the playhead) by one frame, Shift = 10
  I / O            set start / end to the frame you are looking at
  Home / End       jump to start / end
  Space            play to the end mark, then on through the clips after it
  Delete           take the selected clip off the strip (or the x on its block)
  Mouse wheel      zoom the timeline, middle drag moves it. Over the strip: scroll the strip
  Ctrl + wheel     over the zoomed in timeline: scroll it. The bar under it can be dragged too
  Enter            export, Esc cancels

EXPORT TO 20 MB
  Click the number in the button to type another limit, 0.1 to 9999 MB. Enter or a click anywhere
  else takes it, Esc leaves it as it was. It is 20 again at the next start, the size Discord takes.
  Encodes the marked parts as <name>_20mb.mp4, never over 20.0 MB (20,000,000 bytes, so it is under
  the limit whichever way megabytes are counted). It measures the result and encodes again if it was
  too big or left room, so expect one to three passes. It starts on the exact frame in every player.
  Long clips get a smaller picture, and 30 instead of 60 fps, when 20 MB would not look good otherwise.
  20 MB are enough for about 13 minutes. Short clips come out smaller than 20 MB: more bits would add nothing.
  If a single clip already fits and starts on a key frame, it is copied without quality loss.
  Only the first sound track goes in, that is the one Discord plays. H.264 and AAC, encoded by Windows.

HOW EXPORT CUTS
  The compressed picture and sound are copied byte for byte. Both marked frames are included.
  Compressed video can only begin at a key frame (the small marks along the top of the timeline).
  If a start is not on one, the few frames before it are copied too and the file tells players to
  skip them (an mp4 edit list). Browsers do that. Windows' own reader ignores it and shows them, at
  every join, so put the starts on key frames if the file has to be exact everywhere, or use Export
  to 20 MB, which never has this problem. Opening a joined file in ggcrop gives you the clips again.

SEVERAL CLIPS
  Clips are joined without re-encoding when codec, picture size and sound format are the same, which is
  the case for recordings made with the same settings. H.264 clips may differ in their encoder settings.
  Otherwise Export encodes them to one H.264 mp4 at high quality: the picture takes the shape most of
  the running time has, other shapes get black bars, clips without sound are silent.

  All sound tracks are kept. Subtitles, chapters and other data tracks are not.
  mkv and webm come out as mp4. Codecs: H.264, HEVC, AV1, VP9 / AAC, Opus, MP3, FLAC, AC-3, PCM.
  From mp4 and mov any codec can be cut. VP8, Vorbis, DTS and E-AC-3 in mkv or webm are refused.
  The preview uses the decoders in Windows; HEVC and AV1 may need Microsoft's free or paid
  extension from the Store. Without one there is no picture, but cutting still works.

LINUX
  ggcrop_linux is the same program for 64 bit Linux in one file: chmod +x ggcrop_linux, then run it.
  Install ffmpeg with your package manager. The preview, the sound and Export to 20 MB go through it.
  Without it there is no picture, but cutting still works. Its H.264 encoder can be x264 or openh264.
  Sound comes out through pacat (PulseAudio, PipeWire) or aplay (ALSA), whichever is there.
  Picking files with a click needs zenity or kdialog, dropping them on the window needs nothing.
  The window talks X11 directly, on Wayland it runs through XWayland. Seeking is slower than on
  Windows, because ffmpeg is started again for every jump.

BUILD
  build.bat (Visual Studio Build Tools, or g++). Raw C++17 and Windows system libraries only,
  no Vulkan: it is one picture and a few bars, so the window is drawn on the CPU.
  It also makes ggcrop_linux, with the Zig compiler. That is fetched from ziglang.org into obj\ the
  first time (about 90 MB). On Linux itself: sh build.sh (g++ or clang++, no libraries), makes ./ggcrop
  assets\nokiafc22.ttf is Nokia Cellphone FC Small by zeh (www.fatorcaos.com.br), drawn at 8 pixels.
  assets\ggcrop.ico (exe, shortcuts) and assets\title.ico (title bar) are drawn by tests\icons.h.

  The code in src\, from the bottom up. Each file only knows the ones above it:
  base.h     files, big-endian numbers, the mp4 box writer
  movie.h    what a video is to us: tracks and samples
  mp4.h      reads mp4 and mov
  mkv.h      reads mkv and webm
  open.h     opens any of them, works out which frames are shown
  cut.h      Export without re-encoding, joins clips
  picture.h  resizing, turning and color conversion (SSE2)
  soundtrack.h  a movie's sound from any position
  decode.h   pictures and sound through the decoders in Windows
  soundout.h the way to the speakers
  player.h   shows any frame, plays
  encoder.h  writes H.264 and AAC with the encoders in Windows
  encode.h   Export to 20 MB, and Export for clips of different kinds
  canvas.h   rectangles, text and images in the window
  dialog.h   asks for files
  app.h      the window
  main.cpp   starts it

  src\linux\ has its own canvas.h, decode.h, encoder.h, soundout.h and dialog.h, and under them:
  win32.h    the few pieces of Win32 that the rest is written against
  x11.h      talks to the X server
  process.h  starts ffmpeg and others, with pipes on them
  mkvpipe.h  the stream that ffmpeg gets from us
  font.inc, icon.inc   letters and icons, drawn by tests\icons.h

  tests\ is an exe of its own. build.bat makes and runs it when obj\autotest exists, results in
  test_results\. The word in that file picks the part: all, cuts, join, fit, window, bench, icons.
  obj\autotest_linux does the same for the Linux version, inside WSL (tools\linux_test.sh), and then
  uses its real window on an X server without a screen. xwindow is only that.
