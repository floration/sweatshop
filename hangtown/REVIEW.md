# HANGTOWN: adversarial review

22 December 2026. The list below is the review as it was written, before any fixes. Line numbers refer to the code as it was then.

## What was done about it

- **1 music:** fixed. Every level asks for its own style and tune.
- **2, 3 lost scores:** leaving a run any way at all records its score, and every gate records it too. One run has one line in the list.
- **4 dash:** the recharge never gets shorter than 0.45 s, twice the time a dash protects you.
- **5, 6 farming:** after a minute of standing threat, small kills pay less and less, down to nothing. A twin that was called back pays nothing.
- **7 to 9, 11 bosses:** the swarm arrives shut, the king's guards travel with him, orbs count damage after the shield, a revived twin stays in step.
- **10 shield:** rings, beams, dives and bites are halved, not erased. Blocking wears the guard down until it breaks for 1.5 s.
- **12, 19 models:** seven new boss models. The storm has an eye that opens, the swarm a heart, and the twins' cores and the maw's throat are visible.
- **13, 14 weapons:** rifle, missiles and shotgun hit harder. The revolver stops at 6 clicks a second and puts the rest into damage.
- **15, 16 upgrades:** fire rate, magazine and burst rounds do something for the shield. The shop says bosses toughen with you.
- **17 stage 1:** wasps join in the second minute, and gold enemies appear after the boss.
- **18 length:** the campaign is saved at each gate and can be carried on. Its length was not changed.
- **20 hits:** shots are tested against the model itself as well as the ball round it. Bosses have a smaller ball.
- **21 rope:** ropes catch on trees, cars and lamps; you still pass through them. Roof solids follow the roof. Waterfalls still can't be hooked.
- **22 to 26:** triangles, menu text, "endless is open", the death screen and the README are corrected.
- **27 long lines:** the source is formatted, with the style in `.clang-format`.
- **28, 29:** saves are written beside the old file and swapped in. An endless boss with no room is tried again.
- **30 leftovers:** removed. `--gate` now opens the gate.
- **31 tests:** 16 new checks. `run_tests.bat` runs the whole suite in six parts side by side, in about 15 seconds.

Still not checked: nobody has played the fixed game by hand, and it has not been looked at on screen or run with the validation layer.

# The review

How it was checked: all of `src/` and `shaders/` was read (except the generated `shaders_spv.h`), the game's own self-test was
run, and a throwaway headless program drove the real game code to test suspicions and draw every model.

- **[measured]** means it was reproduced with numbers.
- **[read]** means it follows from the code but was not run.
- **[opinion]** means design judgement.

Not covered: nobody played it by hand, the Vulkan validation layer was not run, and shaders were read but not looked at on
screen. Sounds were checked by numbers, not by ear. Bot results are not human results.

## Fix first

1. **Seven levels never get their own music. [measured]** `game.h:103` has a `//` comment in the middle of the line, and the code
   that sets the music style and seed sits after it, so it never runs. All eight levels asked for level 1's style and tune. The
   log line that reports entering a level is dead for the same reason. The self-test misses it because it sets the style itself.
2. **Leaving a run throws the score away. [read]** Only dying or winning calls `record()`. "Start over", "back to the weapons",
   "title screen", "quit" and closing the window all drop the run, with no warning. A long endless run can vanish on one click.
   (`main.cpp:105`)
3. **Beating the campaign may not count either. [read]** With a new weapon, stage 8 leads to the hollow, and the score is only saved
   when that ends. Quit in between and the win unlocks things but never reaches the best-runs list. (`main.cpp:86`)
4. **Endless: air dash level 10 makes you untouchable. [measured]** The cooldown keeps shrinking below the 0.22 s of invulnerability.
   At level 10, six presses a second blocked 600 of 600 hits. It costs about 299,000 points in total. (`game.h:90`, `game.h:177`)
5. **You can farm forever. [measured]** Threat stops while a boss lives, but enemies keep coming and paying. With a boss kept
   alive, a bot sat at threat 2 for ten minutes and its score climbed the whole time. An open gate does the same: threat stayed at
   13 while the score went from 39,000 to 181,000 in four minutes. (`game.h:371-377`)
6. **The twins can be farmed. [measured]** Kill one, let the other bring it back, repeat. Every kill paid the full 20,400.
   (`game.h:323`)

## Bosses

7. **The swarm starts wide open. [measured]** It checks its drones before it has made any, so it takes double damage for its first
   six seconds, with no drones out. After that it is shut (x0.15). (`game.h:338-341`)
8. **The shepherd king can be skipped by leaving. [measured]** From 200 m away its four guards despawned and it opened for its full
   seven seconds without a shot fired. (`game.h:212`, `game.h:297`)
9. **Shielded bosses leak health. [measured]** Healing orbs are worked out from the damage before the shield cuts it. The king gave 26
   orbs shielded and 8 unshielded over the same half of its health. (`game.h:118`)
10. **The shield weapon ignores boss tricks. [measured]** Facing an attack with fire held cuts it to 5%: rings, beams, mines, even the
    maw's bite. Anything reduced below 1.5 does nothing at all. There is no cost or time limit. (`game.h:116`)
11. **A revived twin comes back out of step. [measured]** Its clock restarts at zero. The pair averaged 54 m apart at first, then
    anywhere from 21 to 51 m, so the beam between them gets easier or harder by luck. (`game.h:323`)
12. **Seven of the eight campaign bosses are their small enemy scaled up two to three times and tinted. [opinion]** Only the
    keeper has its own model.

## Weapons and upgrades

13. **The first unlock is weaker than the starter. [measured, on paper]** Damage per second with reloads and no upgrades: revolver 88,
    shotgun 88, rifle 69, missiles 59 (before splash). The rifle passes a 5-clicks-a-second revolver at mid upgrades.
14. **Fire rate outruns your finger on the revolver. [measured]** Full upgrades allow 10.8 shots a second, one click each. At 5
    clicks a second you get 613 damage per second instead of the 863 you'd get at 8.
15. **The shop sells the shield useless things. [measured]** Magazine and burst rounds do nothing for it, and fire rate only
    shortens the lunge. With all three full, a ram still did 108, while fire rate and burst rounds raised boss health by 81%.
16. **Fire rate and burst rounds raise boss health for every weapon. [read]** That is intended, but nothing tells the player.
    (`game.h:250`)

## Pace

17. **Stage 1 is gnats and nothing else. [measured]** 41 gnats in two minutes, and the pool never grows during the stage. This is
    the first thing every new player sees, and sees again after every death.
18. **It is long for one life. [measured, by bots]** The best bot took about 400 s a stage, so roughly 50 minutes a campaign, with no
    way to save and continue. None of 12 bot campaigns finished; the best four all died on stage 6. **[opinion]** Saving at the gate
    would keep the one-life rule and allow a break.

## Models, sound, text

19. **The storm has no visible eye. [measured]** Its tip says "wait for the eye to open", but the glowing core is buried inside the
    hull. The twins' and swarm's cores and the maw's throat light are hidden the same way. (`models.h:103-106`)
20. **Hit areas are loose, and miss some parts. [measured]** Every enemy is hit as a sphere. That is generous on thin ones, but 28% of
    the keeper you can see (spikes), 22% of the gnat mother (rotors) and 18% of the lancer (barrel, legs) can't be hit.
21. **"Throw a rope at anything" isn't true. [measured]** Trees, cars, lamps and waterfalls have no collision, so ropes and bodies
    pass through. The park has 4,478 trees. Roofs have a smaller solid box than they show. (`land.h:70`, `land.h:112-115`)
22. **Wasted triangles. [measured]** Blob models contain zero-area triangles, 233 of 1,336 on the swarm. Harmless.
23. **The menu explains weapon switching that doesn't exist. [read]** "1 2 3 wheel: change weapon" is on the title screen, but a run
    has one weapon and the keys do nothing. (`main.cpp:109`, `main.cpp:309`)
24. **"Endless is open" is hidden from winners. [read]** After your first win the next screen only shows the other message. You see
    this one if you then die in the hollow, but not if you win. (`main.cpp:85`, `main.cpp:154`)
25. **The death screen can disagree with the list. [measured]** The score is saved at the moment of death, but a missile in flight can
    still score: saved 0, shown 100. (`main.cpp:310`)
26. **README errors. [read]** Flow doesn't "drain" on the ground, it drops to zero at once. `--level 5` only changes the title
    backdrop unless you add `--play`. The `e` rope key is listed, but `b` for the shop and `c` for slide are not.

## Code

27. **Line length caused bug 1. [read]** Many lines hold a whole function, some over 1,000 characters. A `//` anywhere hides
    everything after it, and diffs are unreadable. Splitting lines matters more than any other cleanup.
28. **Saves can be lost in a crash. [read]** The settings and unlocks file is overwritten in place. Write a new file, then rename.
    (`main.cpp:30`)
29. **Endless can stop adding enemies. [read, rare]** If a boss finds no room to appear, its turn is skipped anyway, and new enemies
    only unlock from the matching boss dying. (`game.h:364`, `game.h:119`)
30. **Leftovers. [read]** Unused weapon input, the "from level" menu option, the `--gate` flag, hit counting, a boss branch inside
    the bell that can never run, and a second hornet wall-hit that is never reached.
31. **Test gaps. [read]** Nothing checks music per level, abandoned runs, the first seconds of a boss, or dash uptime. All of those had
    bugs.

## Tried to break, held up

- Self-test: everything passed, including 1,008 menu and HUD layouts over 12 screen sizes.
- Frame rate: the same swing from 20 to 1,000 fps ended within about 8% in speed and 1 m in place. Reeling in drifted up to about 5 m.
- Rays and solid shapes agreed on 1,001 of 1,001 tests. Same seed, same world, every time.
- Sixty of every upgrade did not break the physics (top speed 95 m/s).
- All 12 bosses fight, can be killed, and hit a player who just circles them. The maw is weakest: 3 hits in 40 s.
- Sound: no clipping, all ten lead instruments in tune. Writing a new track takes about 15 ms of a 50 ms buffer.
- A new world takes 80 to 95 ms to grow, a small hitch when you hover over a level.
- No memory or Vulkan errors found by reading.
