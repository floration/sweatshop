SWEATSHOP LAUNCHER
==================

One window for everything in this repo. It downloads, updates and runs the games, and it can freeze a game
while you play so you can click on things in the picture, write a note about them and send it to Discord.

Run launcher_prebuilt.exe. Nothing to install. Everything it keeps is in %LOCALAPPDATA%\Sweatshop.


GAMES

- The list is made from the repo itself: every <folder>/<name>_prebuilt.exe on main, plus the folders that are a
  web page (those open in your browser). New projects show up on their own. Titles and descriptions come from
  the table in the main README.
- It checks for updates when it starts and every ten minutes. Games you have update by themselves (you can turn
  that off in Settings). The launcher updates itself too.
- Each game has its own folder in Sweatshop\games, and that's where its saves go. Remove only deletes the exe.
- Every download is checked against the hash GitHub gives for the file before it replaces the old one.
- fonts and q are left out: their exes are build tools that need the rest of the repo.


FREEZING A GAME

Press F8 while playing (Settings has other keys). The game stops completely and its last frame opens:

  click          pick the thing under the mouse
  wheel          make the pick bigger or smaller
  drag           pick a box
  Game files     search the game's own pictures, sounds and shaders in the repo and add one to the note
  Ctrl+Enter     send
  F8 or Esc      back to the game

Clicking the background gives a box around that spot instead. A click picks by colour in the frozen picture. It can't tell which file or object drew it, so if you know the
file, add it from Game files. An online match goes on without you while the game is frozen.


NOTES

A note is saved on your PC first (Sweatshop\notes), then posted with the picture, your marks on it and a close-up
of each pick. If sending fails it's kept and tried again every ten minutes.

Where notes go is set by Discord webhook links, in Settings:

  https://discord.com/api/webhooks/...          every note goes to that channel
  shiny=https://discord.com/api/webhooks/...    notes about shiny go to that one

Anyone who has a webhook link can post in that channel, and this repo is public, so never commit one. To hand
somebody a launcher that already has the links, put them in hooks.txt (one folder=link per line, * for the rest) and run

  launcher.exe --stamp hooks.txt sweatshop_private.exe

It adds the links to the end of a copy. They are copied to that PC's settings on first start, and stay there when
the launcher updates itself. Only pass that copy to people who should be able to post.


BUILD

build.bat finds Visual Studio Build Tools (or g++), builds, runs the self-test and copies the result to
launcher_prebuilt.exe. Plain C++ and Windows' own libraries, no others. It draws with GDI instead of Vulkan, so
it still opens on a PC where a game's graphics don't.

pics\ has the pictures in the list, named after the exe (or the folder, for web pages).
tools\fake_site.py plays GitHub and Discord for testing.
