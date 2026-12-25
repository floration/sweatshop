SWEATSHOP LAUNCHER
==================

One window for everything in this repo. It downloads, updates and runs the games, and it can freeze a game
while you play so you can click on things in the picture, write a note about them and send it to Discord.

Run launcher_prebuilt.exe from anywhere. The first time, it makes a Sweatshop folder on your desktop, copies itself in, adds
a shortcut to the desktop and one to the Start menu, and opens. Games, notes and settings all live in that folder. To
remove it, delete the folder and the two shortcuts.


GAMES

- The list is made from the repo itself: every <folder>/<name>_prebuilt.exe on main, plus the folders that are a
  web page (those open in your browser). New projects show up on their own. Titles and descriptions come from
  the table in the main README.
- It checks for updates when it starts and every ten minutes. Games you have update by themselves (you can turn
  that off in Settings). The launcher updates itself too.
- Each game has its own folder in Sweatshop\games, and that's where its saves go. Remove only deletes the exe.
- Hide (or right-click a game in the list) takes a project out of the list. Hidden ones are under the Hidden tab, where
  Show in list brings them back. A hidden game you have still gets its updates.
- Every download is checked against the hash GitHub gives for the file before it replaces the old one.
- fonts and q are left out: their exes are build tools that need the rest of the repo.


FREEZING A GAME

Press F8 while playing (Settings has other keys). The game stops completely and its last frame opens:

  click          pick the thing under the mouse, and look up what it is inside the game
  wheel          pick more or less: the thing, the line of text it's in, everything drawn with it, what lies under it
  drag           pick a box
  Not it?        shows the next object that could be meant
  Game files     search the game's own pictures, sounds and shaders in the repo and add one to the note
  Ctrl+Enter     send
  F8 or Esc      back to the game

An online match goes on without you while the game is frozen.


WHAT A CLICK FINDS OUT

1. What drew it. The launcher puts a small vulkan-1.dll (src\probe) beside the game's exe. It passes everything on to
   the real one. When you press F8 it draws one frame a second time into a hidden picture that says for each pixel
   which draw, triangle and copy it belongs to. So the outline is the real shape, and the shaders, positions, colours
   and settings behind it are known.
2. What it is. With the game frozen, the launcher reads its memory and looks for the object that stands where the
   shape was drawn. The game's own source, from this repo, says how each struct is laid out, so you get
   Game.objs[12] with every field by name.
3. The game's state. The big structs that hold the whole game are read out the same way.

It's a match by position, so it can be wrong. "its place is 0.4 away" tells how far off it was, and Not it? goes to the
next one. Fields are only right when the exe was built from the source in the repo. Some things have no object: ground,
menus, decoration that's made up as it's drawn. Flat games often keep other coordinates than they draw with, so there you
get the shape and the state but seldom the object. Games that paint the whole picture themselves and show it as one
image only give their state, and there a click picks by colour.

Settings has a switch (Look inside games) that turns this off and takes the dll away again.


NOTES

A note is saved on your PC first (Sweatshop\notes), then posted with the picture, your marks on it and a close-up
of each pick. The message has the note and the main facts about each pick. context.txt, attached to it, has everything:
all fields, the draw, the source of the struct, every draw of the frame and the game's state. If sending fails it's kept and tried again every ten minutes.

Where notes go is set by Discord webhook links, in Settings:

  https://discord.com/api/webhooks/...          every note goes to that channel
  shiny=https://discord.com/api/webhooks/...    notes about shiny go to that one

Anyone who has a webhook link can post in that channel, and this repo is public, so never commit one. To hand
somebody a launcher that already has the links, put them in hooks.txt (one folder=link per line, * for the rest) and run

  launcher.exe --stamp hooks.txt sweatshop_private.exe

A new channel needs no new launcher. Post a links.txt with the same lines (plus name.folder=channel where the names differ)
through a webhook in a private channel, and put directory=<that webhook link>/messages/<message id> in hooks.txt. Edit
that message when channels change: every launcher reads it when it starts, every ten minutes and before it sends.

It adds the links to the end of a copy. They are copied to that PC's settings on first start, and stay there when
the launcher updates itself. The updated exe carries them too. Only pass that copy to people who should be able to post.


BUILD

build.bat finds Visual Studio Build Tools (or g++), builds the probe and the launcher around it, runs the self-test and copies the result to
launcher_prebuilt.exe. Plain C++ and Windows' own libraries, no others. It draws with GDI instead of Vulkan, so
it still opens on a PC where a game's graphics don't.

pics\ has the pictures in the list, named after the exe (or the folder, for web pages).
tools\fake_site.py plays GitHub and Discord for testing.
