q: one picture per game
=======================

sheet_1.png and sheet_2.png show one labelled shot for each game in the Discord "games"
category (idea-generator left out because it isn't a game). The single shots are in shots/.

Where the pictures came from
  - Most are the games' own test screenshots (shots/, test_results/, obj/ in each game folder).
  - hangtown and potark were rendered by their own screenshot modes (--auto --shotevery, -shot).
  - beamr, coastr, muskism, fpts, slickerz and realn were grabbed from their windows by q.exe.
  - clampire is missing: it runs in a browser and the grab didn't get a clean shot.

The tool
  q.exe reads snap.txt. For each game it copies the exe into obj/run/<id>/ (so saves never
  touch the real game folder), launches it, sends keys and mouse moves, and grabs its window.
  The "sheet"/"tile" lines then tile the chosen shots into contact sheets (GDI+, Determination font).

  Grabbing uses the real keyboard and mouse and copies the screen, so only run it on a PC
  nobody is using. Input is only sent while the game window is in front.

Build
  build.bat finds Visual Studio Build Tools (or g++), builds q.exe, copies it to q_prebuilt.exe,
  then runs snap.txt. By default it only remakes the sheets. To grab again, put game ids in only.txt
  (e.g. "beamr,coastr") or "all"; "none" skips running entirely.
