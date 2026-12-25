# Checkpoints

Exact saved states of this folder. To go back, restore the files from the commit. Never rebuild an old version from memory
or undo the changes by hand.

## before-aerials (2026-12-24 21:30 PC time)

The game as it was before tricks, tuck, back flying and the trick exit.

    commit  c90284e9a61b7fb77231286d13f5de477d4f842e

Restore everything, byte for byte (run in the sweatshop folder):

    git restore --source=c90284e9a61b7fb77231286d13f5de477d4f842e --worktree -- divers

That also removes files that were added and committed later, this one included. It holds the source, shaders, clay tools,
rendered sprites and divers_prebuilt.exe. It does not hold obj/, test_results/, the logs, or the local .cfg files, which git ignores.

Just to look at one old file: `git show c90284e9a61b7fb77231286d13f5de477d4f842e:divers/src/game.h`

## before-aerials-2 (2026-12-24 22:58 PC time)

The same, plus everything made since the first one: clean UI, moving target, orbit camera on the edge, level 7 LONG SHELF, F1 options,
aggressive flight path, 1-3 path indicators. Taken right before the first line of the aerials work.

    commit  821af12a87b7eabbff5fdc02365c61161bff96a3

Restore everything, byte for byte (run in the sweatshop folder):

    git restore --source=821af12a87b7eabbff5fdc02365c61161bff96a3 --worktree -- divers
