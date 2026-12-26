# Review notes

Every box on the map gets one comment: an engineer's honest opinion of that piece of code,
written after reading it. `tools/notes.js` pins them to the map and the build lists what is
missing in `obj/todo/<module>.txt`.

## Format

    ; a line starting with ; is ignored
    sub:c_core | ? | what I think of this group as a whole
    unit:client/cl_main | + | what I think of this file
    @ client/cl_main.cpp
    CL_Frame | = | what I think of this function
    CL_Frame#2 | = | the second box with that name in the same file

One line per box, no line breaks inside a note. Names are written exactly as in the todo list
(without the kind and line numbers after them). Paths after `@` are relative to
`cocainediesel/source/`.

Verdicts: `+` good, worth copying. `=` fine, does its job. `?` questionable: awkward, fragile,
dated, slow or surprising. `!` a real problem: a bug, or something that will bite someone.

## What a note says

The panel already shows the name, a description, the code, who wrote it and what calls it.
So a note is an opinion, not a summary: is this a good way to do it, why, what does it cost,
what would break it, what would be better. Name the actual thing in the code (the constant, the
branch, the missing check). If a box is a trivial one-liner, a short remark is enough, such as why
it exists or whether it should. Most code is ordinary, and `=` with one concrete remark is the
right answer for it.

- 40 to 220 letters for functions, types and data. 150 to 450 for files and groups.
- Never the same text twice, no filler ("simple and clean", "does what it says").
- Only what can be seen in the code. Check callers before calling something unused, unchecked or
  broken. If it is a hunch, say "looks like" and use `?`, not `!`.
- `!` names the input or state that goes wrong. Follow the callers first; about one box in fifty
  is normal, and zero in a file is fine.
- Plain words, American spelling, no insults about the authors. Dry humor is welcome.
- No em dashes, and no " | " inside a note.

## Not in here

This repository is public and the game has live servers. Anything a stranger could use against
a server or another player (crashing it with a packet, reading or writing past a buffer from
network data, cheating) does not go into a note, not even as a hint. Give the box an ordinary
note about something else and report the finding separately.
