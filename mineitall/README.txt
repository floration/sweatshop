MINE IT ALL
===========

An incremental / idle game about mining the entire world.

You start in your backyard with your bare hands. Dig dirt, sell it, buy a trowel.
Then a sieve, a kiln, a stonecutter, a stamp mill, a bloomery, coke ovens, blast
furnaces, foundries, wire mills, electro-refineries, arc smelters, reactors...
Hire miners, haulers, operators, engineers, brokers and foremen. Research 52
technologies. Buy claims further afield - the creek, the hills, the mountains,
the desert - and eventually the crust, the mantle and the core itself.
The game is won when the whole planet (about 6 x 10^21 tonnes) has been dug up.

THE TABS
  MINE      The current claim as a cross-section. Click it (or hold SPACE) to dig.
            Upgrade your tool, hire miners and haulers, open deeper layers,
            widen the mine for more work faces, and buy rigs.
  WORKS     Machines. Each needs an operator. Turn recipes on and off.
            Some machines burn coal, some need power from generators.
  MARKET    Sell what you make. Flooding the market drives the price down; it
            recovers over time. AUTO hands an item to a broker. BUY imports
            things you are short of, at a markup.
  CREW      Hire and fire, and build bunkhouses (beds) for more crew.
            Wages are paid every second; if you can't pay, work slows down.
  RESEARCH  Spend research points (plus cash and materials) on technologies.
  WORLD     Every claim on Earth, from your backyard to the inner core.
  LEDGER    Statistics, sound and music, save and reset.

CONTROLS
  Left click        everything; click the mine to dig
  SPACE (hold)      dig
  1 - 7             switch tabs
  Left / Right      previous / next claim
  Mouse wheel       scroll lists
  Shift / Ctrl      hire or buy x10 / x100 where it makes sense
  Right click       on a buy button you can't afford: import the missing
                    materials from the market and buy it in one go
  F11 / Alt+Enter   fullscreen
  Esc               leave fullscreen

SAVING AND IDLE
  The game saves to mineitall.sav next to the exe every 30 seconds and on exit.
  While it is closed your crew keeps working (up to 12 hours). Brokers keep
  selling the items you set to AUTO, so set some before you leave.

BUILDING
  Run build.bat. It finds Visual Studio (or the Build Tools) with vswhere and
  falls back to g++ (MinGW). Shaders are compiled with glslc from the Vulkan
  SDK if it is installed; otherwise the pre-compiled SPIR-V in src\spv is used.
  The result is mineitall.exe, copied to mineitall_prebuilt.exe.
  Needs Windows and a Vulkan 1.3 driver. No libraries.

  If an empty file obj\autotest exists, build.bat also runs "mineitall --shots":
  a bot plays ten simulated hours from scratch and writes a progress log and
  screenshots into test_results\.

  Pure C++17 + Vulkan (loaded at runtime from vulkan-1.dll) + Win32 + waveOut.
  The pixel font ("Facet") is hand-drawn in src\font_facet.h.
