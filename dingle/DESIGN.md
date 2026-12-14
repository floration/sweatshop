# THE DINGLE — design plan (v2, after adversarial review)

A *dingle* is a deep wooded hollow. Winter 1931. You are a surveyor sent to
measure one for a reservoir board. "Hollis will hold the staff." First person,
~25–40 minutes.

## What the review changed (v1 -> v2)
- **Cut the predecessor's explanatory note.** In its place: his *field book*,
  numbers only. Angle sums climb, the depth column climbs with every reading,
  and the other hand's "Observer ..." lines appear. His last entry is just "Stn 1".
  The player works out the rule from the data.
- **Cut "visible only through the scope" and "never moves while watched".** The
  staffman (Hollis) is ordinary and visible, and he is *helpful*. He is always
  already standing at the station you need next, staff plumb, turned toward you.
  He is never seen walking. His staff reading follows your eye height, crouch
  included.
- **Cut the second set of footsteps.** Audio wrongness now comes from absence
  only: the wind stops while you carry the instrument late in the game, and the
  stream goes silent while the water still moves.
- **The escalation is not weather or darkness.** Day 1 is a clear morning, day 2
  bright and overcast, days 3 and 4 a flat, shadowless noon. The horror is the
  geometry, and it gets *brighter*.
- **No visible countdown.** The other survey's stake numbers skip and repeat.
  Each tag's bearing and distance point at your current position. They are
  re-rolled whenever the stake is off-screen, so the tag is always correct.
- **Causation is visible.** S (corruption) rises with every reading you take, and
  each night sets a floor under it. The book prints a "floor depth below rim"
  figure after every reading, so the player sees the depth rise with each one.
- **Re-observing is optional and makes things worse.** You're never forced to.
- **The form explains the maths.** It is pre-printed "Σ angles = 180°00'00" ±
  0°01'". Day 1 gets a tick. The difference is written in red ink.
- **One consistent leaving rule.** If you are not carrying the instrument, you
  can always walk out. If you carry it, the rim wraps you back only once
  S > 0.3. Before that, you can leave with it and get an ordinary "job
  unfinished" ending, so leaving early isn't punished. Setting the instrument
  down gives observable relief: the wind returns, no new stakes appear, and
  Hollis is gone.
- **FIXED ending:** the arithmetic is the reveal. "Dist 0.00. Closed. Misclosure
  nil. Station 1 = Observer."
- **Paranoia ledger.** The other hand records your behaviour as survey data:
  "Observer turned to look behind: 14 times", "Observer stood at hut door
  3 min", "book opened 22 times", "Observer approached staff to 6 m".
- **The other hand finishes your arithmetic first.** On day 3 the sum is already
  in the book before you take the readings, and your readings then match it.
- **Tech: no ray bending.** The world warps instead: y += K·d² from the camera,
  plus the depth scaling. Sphere tracing stays valid and collision stays exact.
  The sky closes into a disc on its own as the far moor rises overhead.
- **Cut:** lantern, weather systems, handwriting animation (ink fades in),
  uphill stream.

## Post-build review (v3): what got fixed
- **Day 4 was a dead end.** Players walked to the S1 cairn. Now the poles are
  gone on day 4, the banner says "at the stream", and stakes numbered 3, 2, 2, 2
  wait at the hut door.
- **The day-1 "closed" tick broke on one extra click.** The excess curve now
  starts at S = 0.3.
- **The day-3 "already written" beat.** The bearings are now pre-entered per pair
  in the other hand, and yours are written beside them. They match exactly,
  whatever order you take them in.
- **Readings made the world jump.** The land now eases toward S over a few
  seconds, so you watch the floor sink. Each row gets a "+0.41" depth delta in
  the other hand.
- **Readings went through hills and walls.** Line of sight is now checked.
- **Stake tags** show your exact position when read. Stake pop-in uses the
  unscoped field of view.
- **Hollis** moves away once you get close and look away. The other station is
  chosen out of sight.
- **Pause and input:** the game pauses on focus loss, Tab no longer works while
  paused, and look-behind counting is frame-rate independent.
- **Leaving the instrument:** a dropped instrument can't go through walls and is
  marked on the sketch map. The wrap note says "Instrument returned with him."
- **Field book:** the other hand writes occasionally while you walk, with a faint
  pencil sound. The ledger is in a larger hand.
- **Hollis's identity:** the predecessor's book is signed "E. Hollis, observer".
  The FIXED ending reads "Mr. Hollis will hold the staff."
- **Cut:** the breathing sound.
- **Visuals:** the stream is confined to the floor and is dark peat water.
  Distance-faded ground detail, rubble-stone walls, a leather book, a clearer
  day-1 sky, a smooth scope fade, and readable footers and tags.

## Rules (precise)
- Reading: carry the instrument, stand within 3 m of a cairn, hold RMB (scope;
  you're set up, movement locked), and LMB with the crosshair on another
  station's pole. Off-cairn: "Not set up over a station." Each reading adds
  0.035 to S.
- Each reading widens its vertex angle by excess(S)/6, where excess(S) = 125°·clamp(S−0.3)^1.6.
- Visual curvature: K = 0.0032·clamp((S−0.15)/0.85, 0, 1.4)². Depth = 28 + 30·S² m.
- Day floors for S: 0, 0.25, 0.6, 1.0. Sleep (E on the hut bed) advances the
  day once that day's required readings are done.
- Day 1: S1–S2–S3, 6 readings. Day 2: S3–S4–S5. Day 3: re-observe S1–S2–S3
  (sum pre-filled). Day 4: "Close on Stn 1". Hollis stands on the stream at
  the centre. Sighting him from anywhere ends the game: FIXED.
- G sets down or picks up the instrument anywhere. Walking past r > 165 m
  without it ends the game: UNMEASURED (the text depends on the day).

## Controls
WASD, mouse, Ctrl crouch, Shift slow, RMB scope, LMB read, Tab book (A/D page),
E interact (bed, predecessor's book, stake tag), G set down / pick up, Esc menu.

## Tech
C++17, raw Vulkan (runtime vulkan-1.dll), Win32 window/input, waveOut synth audio.
- Scene: a fullscreen raymarch at reduced resolution. Terrain heightfield plus
  domain-repeated bare trees go through sphere tracing. Props (cairns, poles,
  stakes, hut boxes, Hollis's capsules) use analytic ray intersection.
- Post: upscale, grain, vignette, scope mask, and the UI texture.
- UI: drawn by GDI into a DIB at 1600x900, coverage-composited, uploaded when
  dirty.
- build.bat compiles the shaders with glslc into src/spv. If selftest.flag
  exists, it also runs the game in screenshot mode for verification.

## v4: from a 6 to a 10 (what was added)
Rule held throughout: every new beat can be **checked** with the game's own tools, and none of them is announced.
- **Memory between runs.** A small field book lives in `%LOCALAPPDATA%\TheDingle\fieldbook.txt`. On the next launch:
  - the title reads "a re-survey";
  - Garrow's letter gains a postscript in the other hand, which depends on how you ended. If you quit, it says "You stopped on day 2. Mr. Hollis waited." If you looked behind often, it adds "He asks that you not look behind so often. (14 times.)";
  - the book on the table is no longer E. Hollis's. It is yours, under your Windows user name, with your sums, your floors and your ledger lines.
  - Quitting is saved as an entry too.
- **Paces.** Stride and walking rhythm stay the same, but each step covers less ground as the hollow deepens: `strideK = 1/(1+0.55 Sv^2)`.
  - Arriving at a station toasts "S2. 87 paces from S1." and the count goes in your book.
  - On a later day the same leg comes to 123 paces, and the other hand writes "Was 87." beneath it.
- **The book on the table predicts today.** Its last line is today's date and the floor depth you will reach after six clean readings. It is correct.
- **Hollis, rebuilt.**
  - Long coat, a neck slightly too long, and a left arm that hangs past the knee. The face under the brim is always in shadow, whatever the light.
  - From day 2 his staff carries a fresh chalk line at *your* eye height. Crouch and the staff reading follows you.
  - Watch him through the scope for a few seconds (day 2+) and his head slowly tilts over to one side. It resets only when nobody is looking.
  - From day 3 the head keeps facing you while the body does not. Walk round him and it turns past where a neck can.
- **Sound as absence.**
  - The first time each day (day 2+) that he is in your crosshair, wind and stream stop on the same sample for 7 s. Your own footsteps are then the only sound.
  - Day 2: for 18 steps, a second set of steps falls a beat behind yours. When you stop, it takes one more. The ledger then reads "Paces, observer: 412. Paces, other: 413."
- **He is behind you.**
  - Day 3: once, at 21 m. Day 4: twice, at 15 m and then 8 m. He is placed only out of sight, on open ground, with line of sight to you.
  - Turn round and he is there, and the silence lands. "Staff held 21.0 m behind observer." Look away and he is back at a station.
  - On day 4 a single footstep that is not yours comes first.
- **A second theodolite** appears on day 2, levelled and clamped, out of sight when it appears. It re-aims at you whenever you aren't looking at it. "The number on its plate is the number on yours."
- **The FIXED ending is now a scene.**
  1. After the last reading, cut to black.
  2. Then a view through *someone else's* scope, from behind and some way off (a near-level sightline is preferred). It shows a man in a tweed coat bent at a theodolite. The readout says "Stn 1 38.3 m".
  3. The staff stands on its own where Hollis was.
  4. After a while the man's head comes round over his shoulder to look into the lens. The face is pale and has nothing on it.
  5. A clamp clicks, and a hard cut to white.

## v5: adversarial review of the sound, and what changed
The review found the following problems:
- The silence cut mostly removed nothing. The wind was two one-poles around 35–100 Hz, and it was zero on days 3–4 anyway.
- The gust phase was a float that froze after about 8.5 minutes.
- Footsteps were a 143 Hz ring-mod buzz at 4.4 steps/s.
- The door was a cartoon sliding-sine creak, played on the bed.
- Every foley sound was raw white noise or a sine.
- The echo steps read as a delay effect.
- Pan and master zippered.
- Audio advanced the gameplay RNG.

All of it was rebuilt:
- **Wind** uses SVF band-passes. The body follows the gust at 250–600 Hz, tree whistle resonators (Q 22) come in only in strong gusts, and there is a little grass hiss. Gusts use random targets slewed over about 2 s, so they never freeze. When carrying, the wind never drops below 0.16, so the silence always has something to take away.
- **The silence** ramps out over 15 ms and the bed comes back over 2.5 s. There is a -60 dBFS floor so the device never sounds dead. Your breathing (only after standing still for 8 s) is what's left.
- **Footsteps** are granular frost crackle plus a heel thump. They have their own flagstone variant inside the bothy, alternate left and right, and come at about 2.8 steps/s at peaks near -20 dBFS.
- **The second walker** keeps its own stride, 3% slower. It starts on your off-beat, drifts, and locks onto your step. It is low-passed at 2.4 kHz and placed off to one side.
- **Foley:**
  - The clamp is three inharmonic partials and a second detent.
  - The pencil is stick-slip strokes. In your pocket it is muffled to 900 Hz.
  - Paper is crackle, a flap and a landing.
  - Setting the instrument down gives a turf thump plus three tripod feet and a brass rattle. Picking it up gives a rattle and swish.
  - The door creaks and latches when you actually go through the doorway.
- **Space:** a Schroeder room inside the bothy, with the outside low-passed through the wall. Outdoors there is a slapback off the hollow's wall, timed by the real distance to it. As the floor sinks, it comes back late.
- **Life, then none:** a far crow now and then on day 1, rarer on day 2, then nothing. Hollis never makes a sound.
- **Plumbing:** voices have their own RNG, and pan and master are slewed per sample.
- **Self-test:** the build renders every sound offline and logs peak and RMS. It also runs the bed for 10 minutes to prove the gusts still move.
