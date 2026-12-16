-- batch C: Hellfire Mesa (stage 5), Devil's Due (final boss), Ride Into the Sunset (ending), Pale Rider (extra boss)
math.randomseed(1899)

-- HELLFIRE MESA, B minor, 144 bpm, 32 bars: pipe organ, choir and blast beats
do
  local bars = {}
  span(bars, 1, 8, {d = "half", c = "half", k = "whole", b = "half", org = 96, ch = 90, bell = true, tp = "hit"})
  span(bars, 9, 16, {d = "rock", c = "gallop", k = "half", b = "gallop", st = "8", ch = 70})
  span(bars, 17, 24, {d = "blast", c = "sixteenths", k = "whole", b = "eighths", ch = 115, br = "stab", org = 90, st = "16"})
  span(bars, 25, 32, {d = "half", c = "off", k = "off", b = "whole", ch = 80})
  over(bars, 29, 30, {d = "rock", c = "gallop", b = "gallop", k = "whole"})
  over(bars, 31, 31, {d = "blast", c = "sixteenths", b = "eighths", k = "whole", st = "16"})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", b = "eighths", k = "whole", tp = "roll"})
  local A = {"B4:2 D5:1 F#5:1", "F#5:3 E5:1", "D5:2 B4:1 G4:1", "B4:4", "C#5:2 E5:1 A5:1", "G5:2 E5:1 C#5:1", "A#4:2 C#5:1 F#5:1", "F#5:4"}
  local B = {"E5:1 G5:1 B5:1.5 A5:0.5", "G5:1 D5:1 B4:2", "A4:1 D5:1 F#5:1.5 E5:0.5", "C#5:2 A#4:2",
    "B4:1 E5:1 G5:1 B5:1", "A5:1 G5:1 D5:2", "E5:1 A5:1 C#5:1 E5:1", "F#5:3 r:1"}
  local C = {"B5:1 A5:0.5 B5:0.5 F#5:1 D5:1", "E5:1 C#5:0.5 E5:0.5 A5:2", "G5:1 F#5:0.5 G5:0.5 D5:1 B4:1", "A#4:1 C#5:1 F#5:2",
    "D5:1 F#5:1 B5:2", "A5:1 E5:1 C#5:2", "B5:1.5 A5:0.5 G5:1 D5:1", "C#5:2 F#5:2"}
  local D = {"E5:1 G5:1 B5:1 E6:1", "D6:1 B5:1 G5:2", "F#5:1 B5:1 D6:1 F#6:1", "E6:1 D6:1 B5:2",
    "G5:1 B5:1 D6:1 G6:1", "E6:1 C#6:1 A5:2", "F#5:1 A#5:1 C#6:1 F#6:1", "C#6:2 A#5:2"}
  make_song({
    tag = "hell", title = "Hellfire_Mesa", bpm = 144,
    chords = {"Bm", "Bm", "G", "G", "A", "A", "F#", "F#", "Em", "G", "D", "F#", "Em", "G", "A", "F#",
              "Bm", "A", "G", "F#", "Bm", "A", "G", "F#", "Em", "Em", "Bm", "Bm", "G", "A", "F#", "F#"},
    bars = bars,
    tracks = {"drums", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "brass", "choir", "org", "str", "bells", "timp"},
    mel = {
      {key = "lead", from = 1, bars = A, vel = 110, legato = 1.0},
      {key = "trumpet", from = 9, bars = B, vel = 108},
      {key = "lead", from = 17, bars = C, vel = 114, legato = 1.0},
      {key = "trumpet", from = 17, bars = C, vel = 106},
      {key = "org", from = 25, bars = D, vel = 104},
    },
  })
end

-- DEVIL'S DUE (final boss), D minor, 184 bpm, 32 bars: the title theme played by the devil's own band
do
  local bars = {}
  span(bars, 1, 8, {d = "blast", c = "sixteenths", k = "whole", b = "eighths", org = 96, ch = 100, pc = "gong"})
  span(bars, 9, 16, {d = "drive", c = "gallop", k = "half", b = "gallop", st = "16", br = "stab"})
  span(bars, 17, 24, {d = "blast", c = "sixteenths", k = "whole", b = "eighths", ch = 120, bell = true, org = 90, tp = "hit", st = "16"})
  span(bars, 25, 32, {d = "half", c = "whole", k = "off", b = "whole", ch = 100, pc = "gong"})
  over(bars, 31, 31, {tp = "roll"})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", b = "eighths", k = "whole", tp = "roll"})
  local A = {"D5:3 A4:1", "D5:1 E5:1 F5:1 G5:1", "F5:3 D5:1", "A#4:2 D5:1 F5:1", "E5:3 C5:1", "G5:2 F5:1 E5:1", "C#5:3 E5:1", "A4:4"}
  local B = {"A4:1 D5:1 F5:1.5 E5:0.5", "F5:1 A5:1 C6:2", "G5:1.5 E5:0.5 C5:1 E5:1", "C#5:2 E5:1 A5:1",
             "A5:1.5 F5:0.5 D5:1 F5:1", "A5:1 C6:1 A5:1 F5:1", "G5:1.5 A#5:0.5 D6:1 A#5:1", "A5:3 r:1"}
  local C = {"D5:2 A5:1 F5:1", "E5:1 G5:1 C6:2", "A#5:1.5 A5:0.5 F5:1 D5:1", "C#5:2 E5:1 A5:1",
             "D5:1 F5:1 A5:2", "G5:1 E5:1 C5:1 E5:1", "F5:1.5 E5:0.5 D5:1 A#4:1", "C#5:2 E5:1 A4:1"}
  local D = {"G5:1 A#5:1 D6:2", "C6:1 A#5:1 A5:1 G5:1", "F5:1 A5:1 D6:2", "C6:1 A5:1 F5:2",
             "D6:1.5 C6:0.5 A#5:1 F5:1", "E5:1 G5:1 C6:2", "C#6:2 E6:2", "A5:4"}
  make_song({
    tag = "devil", title = "Devils_Due", bpm = 184,
    chords = {"Dm", "Dm", "A#", "A#", "C", "C", "A", "A", "Dm", "F", "C", "A", "Dm", "F", "Gm", "A",
              "Dm", "C", "A#", "A", "Dm", "C", "A#", "A", "Gm", "Gm", "Dm", "Dm", "A#", "C", "A", "A"},
    bars = bars,
    tracks = {"drums", "perc", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "brass", "choir", "org", "str", "bells", "timp"},
    mel = {
      {key = "lead", from = 1, bars = A, vel = 114, legato = 1.0},
      {key = "trumpet", from = 9, bars = B, vel = 110},
      {key = "lead", from = 17, bars = C, vel = 116, legato = 1.0},
      {key = "trumpet", from = 17, bars = C, vel = 108},
      {key = "org", from = 25, bars = D, vel = 106},
    },
  })
end

-- RIDE INTO THE SUNSET (story and ending), D major, 88 bpm, 16 bars
do
  local bars = {}
  span(bars, 1, 8, {ag = true, pad = 56, b = "half", pc = "clop"})
  span(bars, 9, 16, {ag = true, pad = 70, b = "half", d = "brush", pc = "clop"})
  local A = {"F#5:2 A5:1 F#5:1", "E5:1 D5:1 A4:2", "B4:1.5 D5:0.5 G5:2", "F#5:3 r:1", "D5:1.5 F#5:0.5 B5:2", "A5:1 G5:1 D5:2", "C#5:1 E5:1 A5:1.5 G5:0.5", "E5:4"}
  local B = {"A5:2 F#5:1 D5:1", "E5:1.5 F#5:0.5 A5:2", "B5:2 A5:1 G5:1", "F#5:3 r:1", "G5:1.5 A5:0.5 B5:1 D6:1", "C#6:2 A5:2", "D6:3 A5:1", "D5:4"}
  make_song({
    tag = "sunset", title = "Ride_Into_The_Sunset", bpm = 88, brush = true, ubass = true, room = 0.85,
    chords = {"D", "D", "G", "D", "Bm", "G", "A", "A", "D", "D", "G", "D", "G", "A", "D", "D"},
    bars = bars,
    tracks = {"drums", "perc", "bass", "ag", "pad", "whistle", "harmonica"},
    lv = {perc = -26, drums = -22},
    mel = {
      {key = "whistle", from = 1, bars = A, vel = 96},
      {key = "harmonica", from = 9, bars = B, vel = 98},
    },
  })
end

-- PALE RIDER (extra boss), F minor, 190 bpm, 32 bars: surf-tremolo guitar, a choir, and no mercy
do
  local bars = {}
  span(bars, 1, 8, {d = "drive", c = "sixteenths", b = "eighths", oo = 80})
  span(bars, 9, 16, {d = "blast", c = "sixteenths", k = "whole", b = "eighths", ch = 100})
  span(bars, 17, 24, {d = "drive", c = "gallop", k = "half", b = "gallop", st = "16", br = "stab", bell = true})
  span(bars, 25, 32, {d = "half", c = "off", k = "off", b = "half", ch = 110, bell = true})
  over(bars, 31, 31, {d = "drive", c = "sixteenths", b = "eighths", k = "whole"})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", b = "eighths", k = "whole", tp = "roll"})
  local A = {"F4:1 G#4:1 C5:1 F5:1", "D#5:2 C5:2", "C#5:1 F5:1 G#5:1 F5:1", "E5:2 G5:2", "F5:1 G#5:1 C6:2", "A#5:1 G#5:1 G5:1 F5:1", "F5:1 C#5:1 G#4:1 C#5:1", "C5:2 E5:2"}
  local B = {"A#4:0.5 C#5:0.5 F5:0.5 A#5:0.5 G#5:1 F5:1", "G#5:1.5 G5:0.5 F5:1 C5:1", "E5:0.5 G5:0.5 C6:1 A#5:0.5 G5:0.5 E5:1", "C5:4",
    "C#5:1 F5:1 A#5:2", "C6:1 G#5:1 F5:2", "F5:1 G#5:1 F5:1 C#5:1", "E5:2 G5:1 C6:1"}
  local C = {"F5:2 G#5:1 C6:1", "A#5:2 G5:1 D#5:1", "G#5:1.5 F5:0.5 C#5:2", "E5:1 G5:1 C6:2",
    "C6:1 G#5:1 F5:1 G#5:1", "G5:1 A#5:1 D#5:2", "F5:1 C#5:1 G#4:1 C#5:1", "C5:2 E5:1 G5:1"}
  local D = {"C5:4", "G#4:2 C5:2", "C#5:4", "F5:2 C#5:2", "A#4:4", "C#5:2 F5:2", "E5:4", "G5:2 E5:1 r:1"}
  make_song({
    tag = "pale", title = "Pale_Rider", bpm = 190,
    chords = {"Fm", "Fm", "C#", "C", "Fm", "Fm", "C#", "C", "A#m", "Fm", "C", "C", "A#m", "Fm", "C#", "C",
              "Fm", "D#", "C#", "C", "Fm", "D#", "C#", "C", "Fm", "Fm", "C#", "C#", "A#m", "A#m", "C", "C"},
    bars = bars,
    tracks = {"drums", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "brass", "choir", "ooh", "str", "bells", "timp", "twang", "whistle"},
    mel = {
      {key = "twang", from = 1, bars = A, vel = 106, trem = true},
      {key = "lead", from = 9, bars = B, vel = 112, legato = 1.0},
      {key = "trumpet", from = 17, bars = C, vel = 110},
      {key = "lead", from = 17, bars = C, vel = 108, legato = 1.0},
      {key = "whistle", from = 25, bars = D, vel = 98},
      {key = "twang", from = 25, bars = D, tr = -12, vel = 100, trem = true},
    },
  })
end
