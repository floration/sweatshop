The scores behind the classical MIDI files, as LilyPond text.

They come from the Mutopia Project (https://www.mutopiaproject.org), which prints music whose
composers are long dead. Only scores were taken whose typesetter also gave them away: every
file here says "Public Domain" or "CC0" in its own header. Who typed it in is in there too.

list.txt says which score becomes which file, how fast it goes and which instruments play it.
tools\midimaker reads the scores (src\score.h) and writes music\Classical\*.mid. Do that again with
the word music in obj\autotest and a build. It also measures how loud each song has to be played
(music\loudness.txt), so that a piano alone is not lost after a drum kit.
