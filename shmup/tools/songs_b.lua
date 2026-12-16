-- batch B: Bitterwell (stage 2), Silver Creek (stage 3), Thunderhead (stage 4), Sundown Showdown (bosses 3-4)
math.randomseed(1877)

-- BITTERWELL, C minor, 140 bpm, 32 bars: a haunted shuffle. Celesta music box, organ, theremin, surf twang.
do
  local bars = {}
  span(bars, 1, 8, {d = "shuffle", c = "off", b = "half", oo = 60, org = 64, mb = true})
  span(bars, 9, 16, {d = "shuffle", c = "eighths", k = "late", b = "eighths", trem = 78, mb = true})
  span(bars, 17, 24, {d = "rock", c = "gallop", k = "whole", b = "gallop", oo = 96, bell = true, org = 86, tp = "hit"})
  span(bars, 25, 32, {d = "half", c = "off", k = "off", b = "half", mb = true, oo = 70})
  over(bars, 29, 30, {d = "shuffle", c = "eighths", b = "eighths", trem = 80})
  over(bars, 31, 31, {d = "rock", c = "gallop", b = "gallop", k = "whole", trem = 90})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", b = "eighths", k = "whole", tp = "roll"})
  local A = {"G4:2 C5:1 D#5:1", "D5:3 C5:1", "C5:2 D#5:1 G#5:1", "G5:4", "G5:1.5 F5:0.5 D#5:1 A#4:1", "D#5:2 G5:2", "D5:1.5 B4:0.5 G4:1 B4:1", "D5:3 r:1"}
  local B = {"C4:0.5 D#4:0.5 G4:0.5 C5:0.5 A#4:1 G4:1", "A#4:1.5 D5:0.5 F5:2", "G#4:0.5 C5:0.5 D#5:0.5 G#5:0.5 G5:1 D#5:1", "D5:2 B4:1 G4:1",
    "C5:0.5 D#5:0.5 G5:0.5 C6:0.5 A#5:1 G5:1", "F5:1.5 D5:0.5 A#4:2", "C5:1 D#5:1 G#5:1 G5:1", "G5:2 F5:1 D5:1"}
  local C = {"F5:2 G#5:1 C6:1", "A#5:1 G5:1 D#5:2", "G#5:1.5 G5:0.5 D#5:1 C5:1", "D5:2 G5:2",
    "F5:1 G#5:1 C6:1 G#5:1", "G5:1.5 D#5:0.5 C5:2", "F#5:2 A5:1 F#5:1", "G5:3 r:1"}
  local D = {"C5:0.5 D#5:0.5 G5:0.5 D#5:0.5 C5:0.5 D#5:0.5 G5:0.5 C6:0.5", "A#5:0.5 G5:0.5 D#5:0.5 G5:0.5 C5:2",
    "C5:0.5 D#5:0.5 G#5:0.5 D#5:0.5 C5:0.5 D#5:0.5 G#5:0.5 C6:0.5", "A#5:0.5 G#5:0.5 G5:0.5 D#5:0.5 C5:2",
    "F4:0.5 G#4:0.5 C5:0.5 F5:0.5 G#5:1 F5:1", "G5:1 G#5:1 F5:2", "D5:0.5 F5:0.5 G5:0.5 B5:0.5 D6:1 B5:1", "G5:1 F5:1 D5:1 B4:1"}
  make_song({
    tag = "bitter", title = "Bitterwell", bpm = 140,
    chords = {"Cm", "Cm", "G#", "G#", "D#", "D#", "G", "G", "Cm", "A#", "G#", "G", "Cm", "A#", "G#", "G",
              "Fm", "Cm", "G#", "G", "Fm", "Cm", "D", "G", "Cm", "Cm", "G#", "G#", "Fm", "Fm", "G", "G"},
    bars = bars,
    tracks = {"drums", "chug", "chugR", "crunch", "bass", "lead", "ooh", "org", "mb", "trem", "bells", "timp", "whistle", "twang", "hpsi"},
    mel = {
      {key = "whistle", from = 1, bars = A, vel = 100},
      {key = "twang", from = 9, bars = B, vel = 104, trem = true},
      {key = "lead", from = 17, bars = C, vel = 110, legato = 1.0},
      {key = "whistle", from = 17, bars = C, vel = 92},
      {key = "hpsi", from = 25, bars = D, vel = 100},
    },
  })
end

-- SILVER CREEK, F# minor, 160 bpm, 32 bars: down the mine on a runaway ore cart. Harmonica, banjo, xylophone bones.
do
  local bars = {}
  span(bars, 1, 8, {d = "train", c = "gallop", k = "late", b = "gallop", bj = true, pc = "mine"})
  span(bars, 9, 16, {d = "rock", c = "gallop", k = "half", b = "gallop", st = "8", pc = "mine"})
  span(bars, 17, 24, {d = "drive", c = "sixteenths", k = "whole", b = "eighths", ch = 100, st = "16", bell = true, br = "stab"})
  span(bars, 25, 32, {d = "train", c = "eighths", k = "off", b = "eighths", bj = true, pc = "mine"})
  over(bars, 31, 31, {d = "rock", c = "sixteenths", k = "whole", bj = false})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", k = "whole", bj = false, tp = "roll"})
  local A = {"F#4:1 A4:1 C#5:1.5 A4:0.5", "B4:1 A4:1 F#4:2", "F#4:1 A4:1 D5:1.5 C#5:0.5", "B4:2 G#4:1 E4:1",
    "F#4:1 A4:1 C#5:1 F#5:1", "E5:1 C#5:1 A4:2", "D5:1.5 C#5:0.5 B4:1 A4:1", "G#4:3 r:1"}
  local B = {"B5:0.5 D6:0.5 F#6:0.5 D6:0.5 B5:1 F#5:1", "A5:0.5 D6:0.5 F#6:0.5 D6:0.5 A5:2", "C#6:0.5 E6:0.5 A6:0.5 E6:0.5 C#6:1 A5:1", "B5:1 G#5:1 E5:2",
    "B5:0.5 D6:0.5 F#6:0.5 D6:0.5 B5:1 D6:1", "F#6:1 E6:1 D6:1 A5:1", "G#5:1 C#6:1 F6:1 C#6:1", "G#5:3 r:1"}
  local C = {"F#5:2 A5:1 C#6:1", "B5:1.5 A5:0.5 G#5:1 E5:1", "A5:2 F#5:1 D5:1", "F5:2 G#5:1 C#5:1",
    "F#5:1 A5:1 C#6:1 A5:1", "G#5:1 B5:1 E5:2", "F#5:1.5 E5:0.5 D5:1 F#5:1", "G#5:3 F5:1"}
  local D = {"C#5:1.5 F#5:0.5 E5:1 C#5:1", "D5:1.5 F#5:0.5 A5:2", "G#5:1 E5:1 B4:1 E5:1", "F#5:4",
    "D5:1 F#5:1 B5:1.5 A5:0.5", "F#5:2 D5:2", "C#5:1 F5:1 G#5:1 F5:1", "C#5:2 r:2"}
  make_song({
    tag = "mine", title = "Silver_Creek", bpm = 160,
    chords = {"F#m", "F#m", "D", "E", "F#m", "F#m", "D", "C#", "Bm", "D", "A", "E", "Bm", "D", "C#", "C#",
              "F#m", "E", "D", "C#", "F#m", "E", "D", "C#", "F#m", "D", "E", "F#m", "Bm", "D", "C#", "C#"},
    bars = bars,
    tracks = {"drums", "perc", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "brass", "choir", "str", "bells", "timp", "banjo", "harmonica", "xylo"},
    mel = {
      {key = "harmonica", from = 1, bars = A, vel = 102},
      {key = "xylo", from = 9, bars = B, vel = 100},
      {key = "lead", from = 17, bars = C, vel = 112, legato = 1.0},
      {key = "trumpet", from = 17, bars = C, vel = 106},
      {key = "harmonica", from = 25, bars = D, vel = 102},
    },
  })
end

-- THUNDERHEAD, G minor, 168 bpm, 32 bars: a storm on the open plains. Taiko, toms, horns, tremolo strings.
do
  local bars = {}
  span(bars, 1, 8, {d = "toms", c = "half", b = "half", trem = 90, pc = "taiko"})
  over(bars, 8, 8, {tp = "roll"})
  span(bars, 9, 16, {d = "drive", c = "gallop", k = "half", b = "gallop", st = "16", br = "stab"})
  span(bars, 17, 24, {d = "drive", c = "sixteenths", k = "whole", b = "eighths", ch = 110, trem = 84, bell = true, tp = "hit"})
  span(bars, 25, 28, {d = "toms", c = "off", k = "off", b = "half", st = "8", pc = "taiko"})
  span(bars, 29, 32, {d = "rock", c = "gallop", k = "whole", b = "gallop", st = "16", br = "swell"})
  over(bars, 31, 31, {d = "drive", c = "sixteenths"})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", tp = "roll"})
  local A = {"G3:2 A#3:1 D4:1", "G4:3 F4:1", "D#4:2 G4:1 A#4:1", "G4:4", "F4:2 D4:1 A#3:1", "D4:1 F4:1 A#4:2", "A4:2 F#4:1 D4:1", "A3:4"}
  local B = {"G4:0.5 A#4:0.5 D5:0.5 G5:0.5 F5:1 D5:1", "C5:0.5 F5:0.5 A5:0.5 F5:0.5 C5:1 A4:1", "D#5:0.5 G5:0.5 A#5:0.5 G5:0.5 D#5:1 G5:1", "F#5:2 A5:1 F#5:1",
    "G5:1 A#5:1 A5:1 G5:1", "F5:1 A5:1 C6:2", "A#5:1 G5:1 D#5:1 G5:1", "F#5:2 D5:1 A4:1"}
  local C = {"C5:2 D#5:1 G5:1", "A#5:2 A5:1 G5:1", "G5:1.5 F5:0.5 D#5:1 A#4:1", "A4:2 D5:1 F#5:1",
    "G5:1 D#5:1 C5:1 D#5:1", "D5:2 G5:2", "F5:1.5 D5:0.5 A#4:1 D5:1", "F#5:3 r:1"}
  local D = {"D4:2 G4:2", "A#4:2 G4:1 D#4:1", "D4:2 F4:1 A#4:1", "C5:2 A4:2", "A#4:1 A4:1 G4:1 D4:1", "D#4:2 G4:2", "F#4:2 A4:2", "D4:4"}
  make_song({
    tag = "thunder", title = "Thunderhead", bpm = 168,
    chords = {"Gm", "Gm", "D#", "D#", "A#", "A#", "D", "D", "Gm", "F", "D#", "D", "Gm", "F", "D#", "D",
              "Cm", "Gm", "D#", "D", "Cm", "Gm", "A#", "D", "Gm", "D#", "A#", "F", "Gm", "D#", "D", "D"},
    bars = bars,
    tracks = {"drums", "perc", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "horn", "brass", "choir", "str", "trem", "bells", "timp"},
    mel = {
      {key = "horn", from = 1, bars = A, vel = 108},
      {key = "lead", from = 9, bars = B, vel = 110, legato = 1.0},
      {key = "trumpet", from = 17, bars = C, vel = 110},
      {key = "horn", from = 17, bars = C, tr = -12, vel = 104},
      {key = "horn", from = 25, bars = D, vel = 106},
      {key = "lead", from = 29, bars = {"G5:2 A#5:1 G5:1", "G5:1 D#5:1 A#4:2", "A5:2 F#5:2", "D5:4"}, vel = 110, legato = 1.0},
    },
  })
end

-- SUNDOWN SHOWDOWN (bosses 3 and 4), C# minor, 176 bpm, 32 bars
do
  local bars = {}
  span(bars, 1, 8, {d = "drive", c = "sixteenths", k = "stabs", b = "eighths", st = "16"})
  span(bars, 9, 16, {d = "rock", c = "gallop", k = "half", b = "gallop", ch = 80, st = "8"})
  span(bars, 17, 24, {d = "drive", c = "sixteenths", k = "whole", b = "eighths", ch = 110, bell = true, br = "stab", tp = "hit", st = "16"})
  span(bars, 25, 32, {d = "half", c = "off", k = "off", b = "half", bj = true})
  over(bars, 29, 30, {d = "rock", c = "gallop", b = "gallop", k = "whole", bj = false, st = "8"})
  over(bars, 31, 31, {d = "drive", c = "sixteenths", b = "eighths", k = "whole", bj = false, st = "16"})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", b = "eighths", k = "whole", bj = false, tp = "roll"})
  local A = {"G#4:0.5 C#5:0.5 E5:0.5 G#5:0.5 F#5:1 E5:1", "G#5:1 A5:0.5 B5:0.5 A5:1 G#5:1", "C#5:0.5 E5:0.5 A5:1 G#5:0.5 F#5:0.5 E5:1", "C5:2 D#5:1 G#4:1",
    "G#4:0.5 C#5:0.5 E5:0.5 G#5:0.5 F#5:1 E5:1", "G#5:1 B5:1 A5:1 G#5:1", "A5:1 E5:1 C#5:1 E5:1", "D#5:1.5 C5:0.5 G#4:2"}
  local B = {"F#5:1.5 A5:0.5 F#5:2", "E5:1.5 G#5:0.5 E5:2", "D#5:1 C5:1 D#5:1 G#5:1", "E5:3 r:1",
    "A5:1.5 F#5:0.5 C#5:1 F#5:1", "G#5:1 E5:1 C#5:2", "C#5:1 E5:1 A5:1 G#5:1", "C5:2 D#5:2"}
  local C = {"C#5:2 E5:1 G#5:1", "F#5:2 D#5:1 B4:1", "E5:1.5 C#5:0.5 A4:1 C#5:1", "C5:2 D#5:1 G#5:1",
    "G#5:1 E5:1 G#5:1 B5:1", "B5:1 A5:0.5 G#5:0.5 F#5:2", "E5:1 A5:1 G#5:1 E5:1", "G#5:3 r:1"}
  local riff = "C#3:0.75 C#3:0.25 E3:0.5 G#3:0.5 B3:0.5 G#3:0.5 F#3:0.5 E3:0.5"
  local W = {"G#5:4", "F#5:2 E5:2", "D#5:2 E5:1 F#5:1", "G#5:4", "A5:3 G#5:1", "E5:4", "D#5:2 F#5:2", "C5:2 D#5:1 r:1"}
  make_song({
    tag = "sundown", title = "Sundown_Showdown", bpm = 176,
    chords = {"C#m", "C#m", "A", "G#", "C#m", "C#m", "A", "G#", "F#m", "C#m", "G#", "C#m", "F#m", "C#m", "A", "G#",
              "C#m", "B", "A", "G#", "C#m", "B", "A", "G#", "C#m", "C#m", "C#m", "C#m", "A", "A", "G#", "G#"},
    bars = bars,
    tracks = {"drums", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "brass", "choir", "str", "bells", "timp", "banjo", "twang", "whistle"},
    mel = {
      {key = "lead", from = 1, bars = A, vel = 110, legato = 1.0},
      {key = "trumpet", from = 9, bars = B, vel = 108},
      {key = "lead", from = 17, bars = C, vel = 114, legato = 1.0},
      {key = "trumpet", from = 17, bars = C, vel = 110},
      {key = "twang", from = 25, bars = {riff, riff, riff, riff}, vel = 106},
      {key = "twang", from = 29, bars = {riff, riff}, tr = -4, vel = 106},
      {key = "twang", from = 31, bars = {riff, riff}, tr = -5, vel = 106},
      {key = "whistle", from = 25, bars = W, vel = 96},
    },
  })
end
