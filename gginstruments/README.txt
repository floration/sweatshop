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


WHAT IS IN IT
-------------
Rooms         Anechoic chamber, tracking studio, dead booth, bedroom, living room, garage, tiled bathroom, jazz club,
              concert hall, stone church. Every size can be changed, and each of the six surfaces can be any of 16 materials.
Instruments   Drum kit, acoustic guitar, electric guitar and amp, bass and amp, grand piano, tine (electric) piano, and a
              singer who plays back a sound file of yours from the mouth.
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
Drums         Membrane modes of both heads coupled by the air between them; snare wires that bounce on the lower head.
Cymbals       Thin bronze plates with up to 1680 modes each and stretching forces that turn a hard hit into a wash. The hi-hat
              is two plates that really touch.
Imperfection  Every stroke differs in place, force, hardness and angle; strings, heads and unisons are never quite in tune
              with each other, and no plate is quite round.
Room          Early echoes are mirror images of the source, each with wall losses, air loss, the instrument's directivity and
              the microphone's pickup. The late tail follows from the volume and the materials.


HOW CLOSE IS IT
---------------
The material values were searched for by comparing with 33 recordings from sample libraries on drive I:. The score is the
average difference in level over 28 pitch regions and 6 stretches of time. The simulation is 7.9 dB away on average; for the
14 sounds with a second real recording, two real instruments are 8.2 dB away from each other. A single number does not
mean it is indistinguishable. By instrument, in dB (lower is closer):

    Grand piano      4.8 to 9.1       Kick and toms     6.8 to 9.4
    Acoustic guitar  5.1 to 9.7       Hi-hat            6.9 and 10.0
    Electric guitar  6.0 to 8.3       Crash, ride       6.4, 9.2
    Bass guitar      5.5 to 10.3      Snare             8.6 and 13.1
    Tine piano       7.7 to 13.0

Known weak spots: the snare is too dark and too short, the lowest bass notes lack upper harmonics, crash and ride are short of
air at the very top, some tine piano notes have the wrong overtone balance. The stone church rings longer than the
textbook formula says (9.7 s measured against 6.1 s).
The recordings are not included. Without them the Compare panel says so; your own files still work.


BUILDING
--------
Run build.bat. It uses Visual Studio or its Build Tools, or g++ if there is none. With the Vulkan SDK installed the shaders are
recompiled; otherwise the committed ones are used. Every build checks tuning, stability and room acoustics, and fails if
one is off. A good build is copied to gginstruments_prebuilt.exe.

Extra jobs run when a file of this name exists in the folder, and the file is removed afterwards:
    shots.req     works the whole interface with made-up input, checks the results, draws pictures into shots\
    compare.req   writes the comparison with the recordings to obj\compare.txt
    mixes.req     renders the demo songs to obj\mix_*.wav (they run side by side, so trust shots.req for speed)
    fit.req       searches for better material values, e.g. "gijk 60": groups by letter (a acoustic, b electric, c bass,
                  d piano, e tine, f kick, g snare, h toms, i hi-hat, j crash, k ride) and seconds. Updates src\fitted.h;
                  build once more to use it.


FILES
-----
src\strings.h, drums.h      the instruments             src\room.h            rooms, materials, microphones
src\materials.h, fitted.h   ranges and found values     src\engine.h          mixing the sound in real time
src\song.h                  stages, songs, MIDI files   src\analyze.h         comparison, search, checks
src\app.h, ui.h             the interface               src\render.h, mesh.h  Vulkan and the 3D models
src\font_backline.h         "Backline", a typeface drawn for this program
src\tour.h                  the walkthrough behind shots.req
shaders\                    GLSL sources, embedded into the program as SPIR-V
