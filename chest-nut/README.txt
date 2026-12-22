CHEST NUT
=========
A browser game you leave open in a tab. Open index.html. That's the install.

You start with 100 chests. One more shows up every minute, and the tab title
counts them: (101) chest nut, (102) chest nut... Forget about it, keep browsing,
notice it says (539), go pop them all.

THE SCREEN
  Left      your squirrel: level, attributes, e-peen monument, brags
  Middle    the ground, where loot lands under a pile of name labels
  Tower     the chests, one wide, standing next to the inventory
  Right     what you wear, and a 12 x 8 bag where gear takes up real space

CONTROLS
  Tower         click a chest, or hold for faster and faster (Space pops one)
  Labels        click to pick up, or hold and sweep across several
  Showing all   loot filter: everything, no junk, rare and up
  Grab good     picks up everything that stacks, then rare or better gear
  Sell rest     sells what is left on the ground
  Bag           click or drag to move, right click to use:
                  gear       wear it
                  trinkets   smush 5 into 1 of the next rarity
                  orbs       then click a piece of gear
                Ctrl click sells. Escape puts back what you are holding.
  Gamble        gold for a random piece of gear

PICKING A FONT
  F1 or the Dev button opens the font list. Click one, or flip through with the
  up and down arrows, and the running game changes right away. Size, spacing and
  capitals are in there too. "Copy my pick" copies the settings as text.
  Every font is scaled to the same capital height, so you compare looks, not size.
  More fonts: put .ttf, .otf or .zip files in uploads\ and run build.bat, or drop
  them on the page to try them until you reload.
  The game's default is DEFAULT_FONT at the top of src\dev.js.
  Roman Victory is a personal-use demo with no real numbers in it.

RULES
  - Chests only arrive while the tab is open. A background tab counts, and so
    does a refresh or a tab the browser unloaded by itself. A closed tab earns
    nothing.
  - Golden chests (2% to start with) never drop junk trinkets or plain gear.
  - Gear gets one bonus per rarity step. Some bonuses do nothing at all.
  - E-peen = (monument + cm on your gear) x (girth and % on your gear).
  - Each different shiny trinket makes new monument pieces 5% taller.
  - Labels that don't fit are buried, worst first, and come up as you clear the
    pile. The ground holds 600 things; past that the worst get sold.
  - One tab collects at a time. Opening a second one puts the first to sleep.

NOTES
  Plain HTML, CSS and JS, no libraries, no network. Saves to localStorage in
  that browser; use Copy save code on the Brags tab to move it. Saves from the
  first version carry over.
  Edit the files in src\, then run build.bat: it folds them into index.html,
  runs test\test.js in headless Chrome or Edge, and puts screenshots in
  obj\shots\. The old "Conker" pixel font lives in src\font.js, gear in src\gear.js.
