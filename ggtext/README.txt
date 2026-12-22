ggtext
======
A plain text editor for Windows: everything you want for writing or reading
.txt / .log / .md / .json / .csv files, nothing you don't. Opens a 1 GB file
in a couple of milliseconds (you can scroll it, jump to the end and search
it straight away).

Run ggtext_prebuilt.exe. To make it your default, right-click a .txt file >
Open with > Choose another app > More apps > Look for another app on this PC,
and pick ggtext_prebuilt.exe. You can also drop files on the window, or run
"ggtext_prebuilt.exe somefile.txt".

What it does
------------
- New / Open / Save / Save As / Open Recent / Reload, New Window
- Undo / redo (unlimited-ish, typing is grouped), cut / copy / paste
- Find bar at the bottom (Ctrl+F): finds as you type, highlights every match
  on screen, shows "3 of 12", Enter / Shift+Enter for next / previous,
  Aa for match case, Esc to close. Ctrl+H adds Replace / Replace all.
  (Files over 32 MB: press Enter to search instead of search-as-you-type.)
- Go To Line
- Word wrap, line numbers, status bar (line, column, selection, size,
  line endings, encoding), dark mode, font picker, zoom, tab width 2/4/8
- Reads UTF-8, UTF-8 with BOM, UTF-16 LE/BE and ANSI; saves in any of them
- Keeps Windows (CRLF) or Unix (LF) line endings; can convert either way
- Notices when another program changes the file and reloads it
  (asks first if you have unsaved changes)
- Auto-indent on Enter, smart Home, Ctrl+arrow word jumps,
  double-click selects a word, triple-click or line-number click selects a line
- Saves safely: writes a temp file, then swaps it in
- Remembers window size, settings and recent files in %APPDATA%\ggtext\ggtext.ini

Fonts
-----
View > Font lists 541 fonts from the other sweatshop projects (89 used or
drawn by the projects, the rest from the fonts project's collections) plus
everything installed on the PC. Each name is written in its own font, and
clicking one shows it in your document. They are inside the exe, nothing gets
installed. Letters a font doesn't have are shown in Consolas.

Effects
-------
The Effects menu holds the effects of the other projects. They only change
how the page looks on screen, never the file, and you can keep typing.
- Text Effects: 196 animated ones from fonts (fire, explosions, weather, food,
  gems, old screens, moving letters...)
- Paints: 109 letter fills from ggpaint
- Screen Looks: 61 looks modeled on what the games do to their picture
  (palettes, dithering, old TVs, film, under water...). They combine with a
  text effect or a paint.
- Picture Effects: 110 from funt. These are still pictures: they appear when
  you stop typing for a moment. Pick the same one again for another version.
- Random picks any of them, Off turns everything off.
Everything but the picture effects needs a graphics driver with OpenGL 3.3.
With effects off none of it is loaded, so ggtext stays as small and fast as it was.
Some effects flash (Strobe, Blink, Lightning, Police lights).

Keys
----
Ctrl+N new, Ctrl+Shift+N new window, Ctrl+O open, Ctrl+S save, Ctrl+Shift+S save as
Ctrl+Z undo, Ctrl+Y / Ctrl+Shift+Z redo, Ctrl+A select all
Ctrl+X / C / V cut / copy / paste (Shift+Del, Ctrl+Ins, Shift+Ins work too)
Ctrl+F find, Enter / Shift+Enter or F3 / Shift+F3 next / previous, Esc close
Ctrl+H replace (Enter in the Replace box replaces and moves on), Ctrl+G go to line
Ctrl+Backspace / Ctrl+Del delete a word, F5 insert time and date
Alt+Z word wrap, Ctrl+Plus / Ctrl+Minus / Ctrl+0 or Ctrl+wheel zoom
Ctrl+Up / Ctrl+Down scroll without moving the cursor

How big files are fast
----------------------
- Files over 32 MB are memory-mapped, not read in. Only what's on screen is
  ever touched, so opening is instant whatever the size.
- Edits go into a piece table (the original file plus a buffer of new text),
  so typing in a 1 GB file never copies it.
- Line numbers come from a background count (SSE2, all cores) that takes
  about 0.1 s per GB when the file is cached, longer straight off a cold
  disk. Until it finishes the status bar says "Counting lines" and the
  scrollbar works by position in the file; everything else already works.
- Lines longer than 16K characters are laid out in 16K pieces, so a 1 GB
  file with no line breaks still scrolls smoothly.

Self-test results (1 GB file, 14 million lines, file in disk cache):
open + first screen 2 ms, jump to end 0.7 ms, all lines counted 0.1 s,
go to a line 1 ms, search whole file 0.3 s, save in place 0.7 s.

Memory: an empty document idles at about 0.3 MB private (Task Manager's
"Memory" column). The file/font dialogs, drag-and-drop support and the find
bar are only loaded the first time you use them, the back buffer is one line
tall instead of the whole window, and once startup settles (and whenever
the window is minimized) the pages that were only needed for startup are
handed back to Windows.

Limits: search is plain text (no regex), case-insensitive only for A-Z.
While a big file (over 32 MB) is open, other programs can still read and
append to it but can't truncate or delete it.

Building
--------
Run build.bat. It finds Visual Studio / Build Tools via vswhere (falls back to
g++), builds ggtext.exe and copies it to ggtext_prebuilt.exe.
Set GGTEXT_SELFTEST=1 first to also run the self test, which writes logs and
pictures of every font and effect to obj\ (it makes and deletes a 1 GB file
in %TEMP%).
Plain C++17, Win32 and GDI, OpenGL for the effects; no libraries.
  src/main.cpp      the editor
  src/fonts.h, picker.h, fontgen.cpp   imported fonts and the font window
  src/fx.h          effects; looks.glsl has the screen looks, funt.cpp the
                    picture effects
  src/imported/     what tools/import.cpp copied from the other projects. The
                    build refreshes it when those folders are there.
