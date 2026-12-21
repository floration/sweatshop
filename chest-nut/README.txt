CHEST NUT
=========
A browser game you leave open in a tab. Open index.html. That's the install.

You start with 100 chests. One more shows up every minute, and the tab title
counts them: (101) chest nut, (102) chest nut... Forget about it, keep browsing,
notice it says (539), go pop them all.

CONTROLS
  Hold and drag    pop every chest you touch (mouse or finger)
  Pop 1            pop a random one
  Pop them all     chain-pops the pile, faster and faster; click again to stop
  Stash            your items; smush 5 of a kind into 1 of the next rarity
  E-peen           build pieces onto your monument; scroll or drag to look down it
  Brags            stats, 20 brags, brag card PNG, save codes, start over

RULES
  - Chests only arrive while the tab is open. A background tab counts, and so
    does a refresh or a tab the browser unloaded by itself. A closed tab earns
    nothing.
  - 1 chest in 50 is golden and never drops junk.
  - Any drop can be shiny (0.6%). Each different shiny makes new pieces 5% taller.
  - Every repeat of a piece costs 12% more and stands 12% taller.
  - One tab collects at a time. Opening a second one puts the first to sleep.

NOTES
  Plain HTML, CSS and JS, no libraries, no network. Saves to localStorage in
  that browser; use Copy save code on the Brags tab to move it.
  Edit the files in src\, then run build.bat: it folds them into index.html,
  runs test\test.js in headless Chrome or Edge, and puts screenshots in
  obj\shots\. The "Conker" pixel font lives in src\font.js.
