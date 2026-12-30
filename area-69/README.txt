AREA 69
=======
The only dating app cleared for contact. Sixty aliens, monsters and otherworldly beings, all sculpted in clay, inside a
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
          Turn the wheel or drag the bar on the right to see all of them.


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


DATES (work in progress, its own program for now)
  Run area69_dates_prebuilt.exe. A date is a card puzzle on a clay table in a gloomy
  room: figure out the one order of cards that works.

  Everybody has three dates, a hard one, a medium one and an easy one, and how attracted they are to you decides which one you
  get: below 50% the hard one, below 80% the medium one, from there on the easy one. Winning a date raises it to 50, 80 and
  100%. The faces on the right pick who you see (18 to a page: the wheel, or the
  little balls above them, turns the page), the balls under them count the dates you have won with them. Until the app
  and the dates are one game you can click the hearts on the board to change the attraction and try any of the three.
  The easy ones take 4 rounds, the medium ones 5 (a few 4), and taking the biggest hit every round never wins one of them.
  The hard ones take 6 or 7 rounds and are about time: countdowns, and numbers that grow or double every round, on both sides.

  The table has four rows, two of theirs and two of yours: deep talk and small talk. Small talk is opposite small talk,
  deep talk is opposite deep talk. A row holds up to 9 cards and stays centered. The number in a card's heart is its health,
  and often how hard it hits. Point at a card to read what it does.
  TALKING POINT   goes in one of your rows and stays there until its number reaches 0
  ARGUMENT, JOKE  does its thing once and is used up
  Deploy happens when a card is played, Death when it reaches 0, Round start and Round end every round (nothing starts
  in round 1). Effects go off like you read a page: top row first, left to right. The draw pile is never random, point
  at it to see what is coming, click it (or press D) to spread it out: every card in the order you will draw it, the round it
  comes in, and which ones come too late unless something pulls them out. Ring the bell to end the round. The goal is checked at the end of every round.

  Click or drag a card, then a place in a row (the others make room), then a target. Before you click, the table shows
  what the click does.

  A talking point is Sweet, Heated, Personal or Dull. Some cards hit one of these harder or softer, or boost it instead.
  Countdown   the clock in the corner of a card says how many rounds are left. All clocks go down at the end of a round, after
              the Round end effects, and whoever is at 0 goes off once, top row first. A card that dies takes its countdown along.
  Tally       the green pebble on some cards with a clock: how hard it will go off. It changes with what happens until then.
  Passing     cards that push past others do more damage the more cards they pass.
  Next to     directly to the left or right in the same row.
  Plus, minus Icebreaker, Eye Contact, Mixed Signals, The Big Question, Humblebrag, My Two Cents, Low Blow, Keep It Light, Get Real
              and Backhanded Compliment only ever add or take 1 or 2, but how much and which of the two depends on the row: the
              row the card is in, or the row of the card you point it at. A plus is a boost, a minus is damage.
  Pulling     Speaking Of, Receipts, Funny Story, Cheat Sheet and Afterthought take a card out of the draw pile early: the next
              talking point, argument or joke, any one you like, or the last one. The rest of the pile keeps its order.
  Growing     Little Crush doubles at the end of every round, Old Grudge hits and gets 1 stronger, Inside Joke doubles any card,
              The Long Game hits a whole row after 3 rounds with whatever number it has by then. No number goes over 99.

  Space  end the round     D  draw pile     Z  undo     R  restart     H  stuck? says if it can still be won, and which card is next
  Right click, Esc  put a card back     Enter  next date     M  music     F11, Alt+Enter  full screen
  F1  dev menu with a font picker: one font for the text, one for titles and buttons, one for the numbers, or the same for all. Every
      font is brought to about the size of the usual one, Size changes that. Up and down flip through the fonts, left and right change
      the size, CAPS writes everything in capitals, RESET goes back to Chekharda in capitals, and the menu can be dragged out of the way. The table keeps working behind it. The choice is kept in
      area69_dates_fonts.sav next to the exe, which is plain text.

  src/dates/dev.h       the dev menu. Its fonts are in assets/fonts.bin; to add one see tools/font.py
  src/dates/cards.h     every card, one line each          src/dates/rules.h   the rules and the solver
  src/dates/puzzles.h   180 dates, three each               src/dates/table.h   the table and the mouse
  dates_guide.html      spoilers: every card, every date, its trick and its solution. Made by tools/guide.py (how is written there),
                        the tricks themselves are in tools/tricks.txt
  src/dates/felt.h      cards in perspective, shadows, candlelight
  src/dates/ruletest.h  every card tried on its own, then all of them against each other on 12000 random tables
  tools/props.py        the 64 sculptures on the cards and the cardback. blender -b -P tools/props.py [-- draft] [-- name name]
  tools/leather.py      the two leather mats and every stitch in them. table.py uses it.
  tools/table.py        the room, the table, the frames. Packs everything into assets/dates.bin and writes the camera and
                        every place on the table to src/dates/board.h. blender -b -P tools/table.py [-- draft] [-- ui scene pack]
                        (ui badges: only the clock and the tally, scene beads: only the date buttons)
  A new card needs a line in cards.h and a sculpture at the same place in props.py.
  With obj\autotest_dates the build solves every date, fails any that doesn't have exactly one winning order of cards or that
  isn't easier than the one before it, any hard one with less than 6 rounds or 3 cards that grow or wait, and plays them all through with the mouse. Copies of a card with the same number count as
  the same card. Hardness is how rarely somebody who plays anything anywhere would win: 2 is one in 100, 4 one in 10000.
  Nobody should win by just playing whatever does the most right now: src/dates/grow.h makes dates harder (a round and a card or
  two more, sometimes one you never need) and throws away all that can be won like that. Put "75" and lines like "4 3.75 4.7" (date from
  0, lowest and highest hardness) in obj\grow, build with obj\autotest_dates, then blender -b -P tools/grow.py writes them to puzzles.h.
  To find numbers for a new date, put it in puzzles.h with 0 for every number and -1 for their rows, and make a file obj\tune
  with "45 9" in it (seconds, then date numbers from 0): it writes what it finds to obj\tune.txt. Delete it afterwards.


BUILDING
  build.bat           finds Visual Studio (or its Build Tools), else g++, and makes area69.exe, area69_dates.exe and their prebuilts
  Raw C++17, Win32 and Vulkan, no libraries. All sound and music is synthesized while it plays.
  If obj\autotest exists, build.bat also runs the self test (area69.exe --test): text checks, bots that play 5000 trials
  for balance, and pictures of every page in obj\.

  The art is in assets\art.bin, made by Blender scripts and only needed again when you change it:
    blender -b -P tools/cast.py      all 60 beings and you, six moods each (slow: two minutes each).
                                     -- [draft] name name mood mood   only those
    blender -b -P tools/places.py    the eight places
    blender -b -P tools/skin.py      the chassis; also writes src/layout.h
    blender -b -P tools/skin.py -- deck    only the three glass buttons, in four lights: off, on, hover, pressed
    blender -b -P tools/clay_new.py -- cast missing idle idle2 blink talk love mad all
                                     the beings in the current clay (obj/raw/new_*.png); finished pictures are skipped,
                                     so it can be stopped and started again. Sculptures rebuilt in this clay: tools/redo.py
    blender -b -P tools/pack.py      packs all of it into assets/. The beings are JPEGs with a 1-bit outline, QUALITY sets the size

  Concepts for the dating show screen (pictures only, nothing in the game yet):
    blender -b -P tools/show.py -- [preview] [stage] [console] [machine] [control]     writes obj/show_<name>.png
  The host, Chip Sterling, is tools/sterling.py (six moods and four glitches, not in the game yet):
    blender -b -P tools/sterling.py -- [moods] [sparks cheek reset error] [big] [check]     then tools/sterling_sheet.py writes obj/sterling.png
  He is a mix of number 1 (tools/chip.py) and number 2 of eight ideas:
    blender -b -P tools/chips.py -- [names] [broken]     then tools/chips_sheet.py writes obj/chips.png and obj/chips_broken.png

  tools/guests.py and src/guests.h hold the second batch of six singles. The third batch of thirty is sculpted in
  tools/crowd.py, tools/crowd2.py and tools/aliens.py; everything they say is in tools/crowd_a.txt, crowd_b.txt, crowd_c.txt and crowd_d.txt, and
  blender -b -P tools/crowd_text.py turns that into src/crowd.h. New ones go at the end, saved games count on the order.
  Hands come from tools/hands.py: twenty poses (point, pinch, grip, thumb, claw ...) that can hold things. Run it on its
  own for a sheet of all of them (obj/raw/hands.png). Give every being its own gesture.
  Quality check, needed before tools/pack.py will pack anything:
    blender -b -P tools/check.py              fingers all there, thumb on the right side, held things held, nothing clipping or floating
    blender -b -P tools/check.py -- look      every hand cut out large (obj/check_hands_N.png), to look at
    blender -b -P tools/check.py -- broken    tests the check with hands that are wrong on purpose
  It measures hands, what they hold and loose pieces, in all six moods. No finger, claw, palm or forearm may come near the
  body, and no two parts may be apart in one mood and run into each other in another. Contact that is meant (a hand on a hip,
  crossed arms) is listed with its reason in TOUCH and MEET in check.py. Parts that touch in every mood are not reported,
  so still look at the whole figure.

  src/cast.h    everybody's profile, taste and every line of dialogue
  src/game.h    the rules
  src/app.h     the pages
  src/audio.h   sound and music
  src/vk.h      Vulkan

FONTS
  Everything on a display is in Samsung CRT TV (extremely close to) 3x by Aximen, free to use. It is drawn dot for dot;
  assets/crt.ttf.z is the font file packed by tools/font.py. It dims a little on the scanlines and has a phosphor glow:
  SCAN_DIM, HALO_NEAR and HALO_FAR in src/canvas.h.
  The card game is in Chekharda by Evgeniy Agasyants, in capitals (DEFNAME and DEFCAPS in src/dates/dev.h).
  The buttons and the plates of the app are in 256 Bytes by Ray Larabie (Typodermic), CC0.
  The dev menu of the dates also has Bigdex, Jreeng and Virus Killer by Khurasan (Bigdex is free for personal use only), Suplexmentary
  Comic NC by NipCen, Canted FX by Nils Cordes (CC BY-SA 4.0), Loosey Sans by Darko Kuzmanovic, Chekharda by Evgeniy Agasyants,
  Ambambo by Art vs Accounting and VTC Scream It Loud by the Vigilante Typeface Corporation.
  Letters are drawn on their own layer: at twice the resolution of the picture in
  the app, and at 1920 x 1080 in the dates, see src/canvas.h.
