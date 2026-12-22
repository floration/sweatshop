gginstruments
=============
A band, a room and microphones, simulated from physics. Put instruments in a room, put microphones in front of them, and
hear what those microphones would pick up.

Run gginstruments_prebuilt.exe. Needs 64-bit Windows, a graphics card with Vulkan 1.3 and a processor with AVX2.


CONTROLS
--------
Drag empty space, or right-drag     look around
Wheel, middle-drag                  closer or further, slide sideways
Drag an instrument or microphone    move it across the floor
Shift and drag a microphone         move it up and down
Click a selected instrument         play it where you click
Z to M, Q to U                      two octaves on the selected instrument, or the drum kit
Shift or Ctrl with those keys       play harder or softer
Up, Down                            raise or lower the velocity those keys play at
Page Up, Page Down                  change octave
Left, Right                         turn what is selected (Up and Down tilt a microphone)
Space                               play or stop the song
Delete                              remove what is selected
Escape                              let go of the selection, close a panel
Knobs                               drag up or down, Shift for fine, right-click to reset
Drop a file on the window           a MIDI file becomes the song, a sound file becomes the voice
F11 or Alt+Enter                    full screen
F12                                 save a picture in shots\

A MIDI keyboard works too if it is plugged in before the program starts.
Your session is saved as gginstruments.sav next to the program. Recordings and exports go to recordings\.


VELOCITY
--------
Every note has a velocity from 1 to 127 as well as a pitch. The slider in the instrument's panel sets it for the computer
keyboard and for clicking the instrument itself, with a little human variation. On the on-screen piano, clicking lower on a key
is harder; on the drum pads, further right is harder. MIDI keyboards and MIDI files bring their own. The bars under the
slider show the last 40 notes. "Your recording" in the Compare panel has a velocity too.

It isn't a volume knob: it is how fast the stick, hammer or mallet lands, how far the string is pulled, how fast and heavy the
bow moves, or how hard the player blows, so the tone changes as well. Most instruments cover 15 to 32 dB from softest to
hardest. The electric and bass guitar cover less, because their amps squash loud notes. An organ key is only a switch, so
there velocity works the volume pedal instead. A sound file loaded into the singer plays as it was recorded.


WHAT IS IN IT
-------------
Rooms         Anechoic chamber, tracking studio, dead booth, bedroom, living room, garage, tiled bathroom, jazz club,
              concert hall, stone church. Every size can be changed, and each of the six surfaces can be any of 16 materials.
Instruments   Drum kit, hand percussion (congas, bongos, cowbell, tambourine, shaker), acoustic, nylon and electric guitar,
              banjo, bass guitar, upright bass, grand piano, tine (electric) piano, drawbar organ with a spinning speaker,
              vibraphone, marimba, violin, cello, flute, alto sax, trumpet, and a singer who plays back a sound file of
              yours from the mouth.
Stages        Eleven ready-made setups with ten songs: full band, solo piano, singer and guitar, drums, jazz quintet, violin
              with cello and guitar, percussion and flute, banjo and fiddle, organ group, or an empty room.
Microphones   Measurement omni, small and large condenser, dynamic, kick dynamic, ribbon, short shotgun. Position, height,
              direction and pickup pattern are free. The panel shows the pattern and the frequency response, including the
              bass lift of being close.
Compare       "Compare with real" puts each simulated note next to a real recording: spectrum, decay, a score, and buttons to
              hear both. "Your recording" at the end of the list takes any file.


HOW IT WORKS
------------
Nothing but the voice is a sample. Everything else is computed while you listen.
Strings       Stiff strings with losses, plucked or struck at a real position, coupled to a wooden body, a soundboard, or a
              pickup and tube-style amp.
Bowed         The bow hair sticks to the string and slips, thousands of times a second; that friction makes the tone.
Blown         A reed (sax), lips (trumpet) or an air jet (flute) drives the resonances of the tube. The player listens and
              corrects the pitch, as a real one does. Notes start with the tongue letting pent-up breath go.
Bars          Tuned bars with real mallet contact over resonator tubes; the vibraphone's motor opens and shuts them.
Organ         Tone wheels, drawbars, key click, valve amp, and a horn and drum that turn.
Drums         Membrane modes of both heads coupled by the air between them; snare wires that bounce on the lower head.
Cymbals       Thin bronze plates with up to 1680 modes each and stretching forces that turn a hard hit into a wash. The hi-hat
              is two plates that really touch.
Imperfection  Every stroke differs in place, force, hardness and angle; strings, heads and unisons are never quite in tune
              with each other, and no plate is quite round.
Room          Early echoes are mirror images of the source, each with wall losses, air loss, the instrument's directivity and
              the microphone's pickup. The late tail follows from the volume and the materials.


HOW CLOSE IS IT
---------------
The material values were searched for by comparing with 82 recordings from sample libraries on drive I:. The score is the
average difference in level over 28 pitch regions and 6 stretches of time. The simulation is 3.7 dB away on average and never
more than 5.0; for the 21 sounds with a second real recording, two real instruments are 8.7 dB away from each other. A single
number does not mean it is indistinguishable. By instrument, in dB (lower is closer):

    Drawbar organ    2.2 to 2.6       Kick              3.5
    Tambourine       3.2              Toms              3.8 to 4.5
    Cowbell          3.6              Hi-hat            3.0 and 3.9
    Violin           2.9 to 4.5       Crash, ride       2.2, 3.0
    Cello            2.5 to 3.7       Snare             4.8, side snare 3.4
    Alto sax         2.2 to 4.1       Electric guitar   3.1 to 4.5
    Trumpet          3.8 to 4.6       Bass guitar       2.8 to 4.0
    Flute            1.8 to 4.4       Acoustic guitar   3.4 to 4.8
    Grand piano      4.0 to 5.0       Nylon guitar      3.2 to 4.6
    Tine piano       4.0 to 4.8       Banjo             4.1 to 4.9
    Vibraphone       2.1 to 3.5       Upright bass      3.0 to 4.7
    Marimba          2.6 to 4.3       Congas, bongos    3.2 to 4.8

The values were chosen on those same recordings, so the fairer test is 38 other notes and takes the search never heard: 4.6 dB
on average. Ten of them are above 5: banjo G3 8.9, upright bass F#1 7.5, acoustic guitar F#2 7.0 and C5 6.9, alto sax B4 6.1,
flute G4 6.0, piano F#2 5.4 and F#4 5.1, nylon guitar G4 5.4, marimba D4 5.2.

What the score includes besides the physics:
  - Each recording is compared with the simulation heard the way that library seems to have been made: close to the microphone,
    plugged straight in, or in a room. That is one choice per library, never one per note, and part of the match comes from it.
  - Each instrument has one fixed radiation curve, a smooth tone correction of at most 18 dB (12 with a single recording) for
    what the model leaves out about how sound leaves the instrument and reaches the microphone. All its notes share it.
  - Each wooden body is one of a thousand equally plausible random ones, picked because it suits the recordings.

Known weak spots: the trumpet hardly brightens when played hard (a real one doubles its brightness); the side snare gets darker
when hit hard, more than a real one; the main snare brightens where a real one doesn't; high piano notes ring too long; the
tine piano's low notes die too soon; the lowest bass guitar and upright bass notes lack upper harmonics; the electric guitar's
lowest string is too dark. The shaker has no recording to compare with. The stone church rings longer than the textbook
formula says (9.7 s measured against 6.1 s).
The recordings are not included. Without them the Compare panel says so; your own files still work.


BUILDING
--------
Run build.bat. It uses Visual Studio or its Build Tools, or g++ if there is none. With the Vulkan SDK installed the shaders are
recompiled; otherwise the committed ones are used. Every build checks tuning, stability, velocity and room acoustics, and that
no drum gets its sound from rounding errors, and fails if one is off. The checks use at most half of the PC's threads, at low
priority. If the program is running, the old copy is moved aside to obj\. A good build is copied to gginstruments_prebuilt.exe.

Extra jobs run when a file of this name exists in the folder, and the file is removed afterwards:
    shots.req     works the whole interface with made-up input, checks the results, draws pictures into shots\
    compare.req   writes the comparison with the recordings to obj\compare.txt
    mixes.req     renders the demo songs to obj\mix_*.wav (they run side by side, so trust shots.req for speed)
    dynamics.req  plays every instrument from soft to hard, next to real soft and loud recordings, into obj\dynamics.txt
    study.req     lists what each held bowed or blown note does over time; with "wires" in it, how the snare wires respond
    fit.req       searches for better material values, e.g. "gijk 60": groups by letter (a acoustic, b electric, c bass,
                  d piano, e tine, f kick, g snare, h toms, i hi-hat, j crash, k ride, l nylon, m upright bass, n banjo,
                  o violin, p cello, q sax, r trumpet, s flute, t organ, u vibraphone, v marimba, w congas,
                  x cowbell, y tambourine, z side snare, A bongos) and seconds for all of them together. Updates src\fitted.h; build once more
                  to use it.


FILES
-----
src\strings.h, drums.h      the instruments             src\room.h            rooms, materials, microphones
src\winds.h, mallets.h      bowed, blown, organ, bars, small percussion
src\materials.h, fitted.h   ranges and found values     src\engine.h          mixing the sound in real time
src\song.h                  stages, songs, MIDI files   src\analyze.h, fit.h  comparison, checks, search
src\app.h, ui.h             the interface               src\render.h, mesh.h  Vulkan and the 3D models
src\font_backline.h         "Backline", a typeface drawn for this program
src\tour.h                  the walkthrough behind shots.req
shaders\                    GLSL sources, embedded into the program as SPIR-V
