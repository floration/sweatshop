# Aerials: progress list

Asked for by goochie, 2026-12-24. Restore point: "before-aerials-2" in CHECKPOINT.md. If a job is restarted, go on at the first open box.

## Stages (each one: finish, build, test, then the next)

- [x] 0. CHECKPOINT.md: before-aerials-2 = 821af12a (older entry untouched)
- [x] 1. TRICKS: front flip, back flip, barrel roll, half twist to the back. Full rotations + bonus for a clean stop
- [x] 2. RISK: lower = more, counts toward the ring streak
- [x] 3. TUCK / SPREAD: real physics in body.h
- [x] 4. BACK FLYING
- [x] 5. TRICK EXIT: gainer / front flip, still judged by the exit minigame
- [x] 6. FEEL: swoop, near miss, dodge

Tests: `aero` in obj\autotest runs only the aerials (src/aerotests.h) and their screenshots, `aerop` only the screenshots (a*.png).
All 96 poses are packed (5952 pictures, src/sprites.bin).

## Clay

Order: sculpt:aero, aerocheck, aerokeys / aeroclose / aerostrips draft (look!), sprites (resumable, 62 views a pose), pack (writes
obj/pack.raw and sprites_box.inc), then build.bat packs src/sprites.bin from it.

- [x] tools/clay_aero.py: poses tuck, back, dodge, start, catch, pull and the edges between them
- [x] looked at every key pose, hands and clipping
- [x] looked at a strip of every transition
- [x] all sprites rendered (obj/clay/move/<name>_<view>.npy, picks up where it stopped)
- [x] packed into the game, no popping (test counts jumps between frames that are not neighbors)

## Last

- [x] full self test, rings, physics tests
- [x] README.txt, ../README.md
- [x] pictures of every new pose and a strip of each transition sent

## Left for later

- [ ] played by a person: nobody has flown it with real hands yet, the numbers come from the bot and the tests
- [ ] the canopy and landing figure is still the old box-built one
