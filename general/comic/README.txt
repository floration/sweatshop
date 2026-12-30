THE PIE IN THE SKY - A Sweatshop Mystery
========================================
A 10 page comic. The last cherry pie in town disappears from the counter of the Tall Order diner,
and the only one who asks questions is the trash can.

READ IT
  the_pie_in_the_sky.pdf     the whole book
  book.html                  the same in a browser, opens without internet (needs the img folder next to it)
  pages\page_01.jpg ...      single pages, 1650 x 2550

WHO IS IN IT (all of them are the real models of their games)
  Binny                      DOORWAYS 97 (netscape-navigation)
  the waiter, the guests     TALL ORDER, the diner is the one from the game too
  Boss, Gus, Linda, Kev, Dale   ZERO INCIDENTS (dwc-1)
  Gubby                      GUBBY'S LAYERS
  the cat                    GATO
  the mailman                TRAVELLING SPACEMAN
  the diver                  DIVERS
  Wick, the candle           AREA 69

HOW IT IS MADE
  tools\stage.py     loads the models of the games (it only reads them), poses them, renders, draws the ink lines and dots
  tools\sets.py      the places: diner inside and outside, factory, space, underground, sky
  tools\panels.py    one function for every picture
  tools\layout.py    where the panels are on the pages
  tools\text.js      everything that is said
  tools\page.html    draws balloons, captions and sounds
  Pictures:  blender -b -P tools\panels.py -- 4d        (only panel 4d; no name = all; "draft" = small and quick)
  Pages:     ..\build.bat puts pictures and words together and prints the PDF. New words need no new pictures.

  Blender 5.3 with Cycles, no other libraries. Some models (tall-order\obj\cache, dwc-1\obj\cache, divers, area-69\obj)
  are build leftovers of those games and are not in git, so new pictures can only be rendered on the PC that built them.
  Fonts: Brawlhaus and Knockout from the sweatshop's own fonts folder.
