HOW THE DEMO SONGS ARE WRITTEN

Every song in these files becomes one real .mid file. To make them again, put the word music in obj\autotest
and run build.bat. Mistakes are listed with the line they are in. (tools\midimaker.cpp, src\songs.h)

# Folder | Genre | Title
@ 165 Am kit=8 sw=20      speed, key, and if needed: drum kit, swing of the 16ths (sw8= for 8ths) in percent of a step,
                          beat=3 (steps in a quarter note, normally 4), bar=12 (steps in a bar, normally 16), noend
                          keys: C major, Cm minor, Cdor, Cphr, Clyd, Cmix, Chm harmonic minor, Chij, Cwoe the blues, Cpen, Cmpen, Cin, Cpel
i NAME 89 v90 p64 o1 g80 e3 w40 duck
                          an instrument and its General MIDI number (from 0): volume, pan, octave, length of the notes in
                          percent, echo after so many steps, vibrato, and room for the kick drum
c NAME Am7 | F G | %      chords, one bar between two |. Several in one bar share it. % is the bar before again

Patterns. One letter is one step, spaces and | do not count, (x.)4 is x.x.x.x.
b NAME INST 1.1.5...      bass: 1 the root, 3 5 7 of the chord, 8 the octave, 0 the fifth below
h NAME INST x...X.o.      the whole chord, normal, strong or soft
a NAME INST 12345432      an arpeggio: the notes of the chord from below
m NAME INST 1-3.5---      a melody in steps of the scale: 1 to 9, then a to g
d NAME kk=x... sn=....x   drums: x normal, X strong, o soft, , barely, 2 to 8 a roll inside of one step, f a flam
+ hh=x.x.                 more drums for the pattern above
  - holds a note, * holds it to the end of the bar, . is silence
  before a note: ^ strong, _ soft, > an octave up, < down, + half a tone up, = down, ~ slide there from the last note
  7<- and 7<. are the same as <7- and <7.   (but 7<2 is a normal 7 and a low 2)

s 8 CHORDS pattern pattern ... fill crash roll stop rise fade +2
                          a part of the song: how many bars, which chords, who plays. +2 is two half tones higher

THE OTHER ELEVEN

A genre needs one song here and one line in music\styles\<folder>.txt:
Genre | slowest-fastest | families of chords | - or pure | eleven titles with " / " between them
The families are in FAMILY in src\compose.h. pure means that the band stays as it is and nobody joins in.
The build then composes a song for every title: the sound, drums and form come from the song here, the chords from the
family, and the tune is new. The same title always gives the same song, so a song you don't like gets a new one with
a new title. Afterwards build once with the word music, which also measures how loud the new ones are.

Everything here was written for this program. No song is taken from anybody.
