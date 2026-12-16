-- batch A: the title theme, Dust Devil (stage 1), High Noon (bosses 1-2), the General Store
math.randomseed(1849)

-- TITLE: "DEVIL'S GULCH", D minor, 132 bpm, 24 bars. Horses on the horizon, then the whole band rides in.
do
  local bars = {}
  span(bars, 1, 8, {d = "half", c = "off", k = "off", b = "whole", oo = 64, pc = "clop", tp = "none"})
  over(bars, 1, 1, {tp = "hit"}) over(bars, 5, 5, {tp = "hit", bell = true}) over(bars, 8, 8, {tp = "roll"})
  span(bars, 9, 16, {d = "rock", c = "gallop", k = "half", b = "gallop", oo = 80, st = "8", pad = 70})
  span(bars, 17, 24, {d = "drive", c = "sixteenths", k = "whole", b = "eighths", ch = 110, st = "16", br = "stab", bell = true, tp = "hit"})
  over(bars, 24, 24, {d = "fill", tp = "roll"})
  local A = {"D5:3 A4:1", "D5:1 E5:1 F5:1 G5:1", "F5:3 D5:1", "A#4:2 D5:1 F5:1", "E5:3 C5:1", "G5:2 F5:1 E5:1", "C#5:3 E5:1", "A4:4"}
  local B = {"A4:1 D5:1 F5:1.5 E5:0.5", "F5:1 A5:1 C6:2", "G5:1.5 E5:0.5 C5:1 E5:1", "C#5:2 E5:1 A5:1",
             "A5:1.5 F5:0.5 D5:1 F5:1", "A5:1 C6:1 A5:1 F5:1", "G5:1.5 A#5:0.5 D6:1 A#5:1", "A5:3 r:1"}
  local C = {"D5:2 A5:1 F5:1", "E5:1 G5:1 C6:2", "A#5:1.5 A5:0.5 F5:1 D5:1", "C#5:2 E5:1 A5:1",
             "D5:1 F5:1 A5:2", "G5:1 E5:1 C5:1 E5:1", "F5:1.5 E5:0.5 D5:1 A#4:1", "C#5:2 E5:1 A4:1"}
  make_song({
    tag = "title", title = "Devils_Gulch", bpm = 132,
    chords = {"Dm", "Dm", "A#", "A#", "C", "C", "A", "A", "Dm", "F", "C", "A", "Dm", "F", "Gm", "A",
              "Dm", "C", "A#", "A", "Dm", "C", "A#", "A"},
    bars = bars,
    tracks = {"drums", "perc", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "horn", "brass", "choir", "ooh", "str", "pad", "bells", "timp", "whistle", "twang"},
    mel = {
      {key = "whistle", from = 1, bars = A, vel = 100},
      {key = "twang", from = 1, bars = A, tr = -12, vel = 96},
      {key = "trumpet", from = 9, bars = B, vel = 108},
      {key = "lead", from = 17, bars = C, vel = 112, legato = 1.0},
      {key = "horn", from = 17, bars = C, tr = -12, vel = 104},
    },
  })
end

-- DUST DEVIL (stage 1), E minor, 150 bpm, 32 bars: the first arrangement, now with strings, brass and hoofbeats
do
  local bars = {}
  span(bars, 1, 8, {d = "train", c = "gallop", k = "late", b = "gallop", ch = 0, pc = "clop"})
  span(bars, 9, 16, {d = "rock", c = "gallop", k = "half", b = "gallop", ch = 70, st = "8"})
  span(bars, 17, 24, {d = "drive", c = "gallop", k = "whole", b = "gallop", ch = 105, bell = true, tp = "hit", st = "16", br = "stab"})
  span(bars, 25, 32, {d = "half", c = "off", k = "off", b = "half", ch = 0, bj = true})
  over(bars, 29, 30, {d = "rock", c = "eighths", b = "eighths", k = "whole", st = "8"})
  over(bars, 31, 31, {d = "rock", c = "sixteenths", b = "eighths", k = "whole", bj = false, st = "16"})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", b = "eighths", k = "whole", bj = false, tp = "roll", st = "16"})
  local melA = {"B4:1.5 E5:0.5 G5:1 F#5:1", "E5:3 r:1", "B4:1.5 D5:0.5 G5:1 A5:1", "F#5:3 r:1",
    "B4:1.5 E5:0.5 G5:1 B5:1", "A5:1 G5:1 F#5:1 E5:1", "E5:1.5 G5:0.5 E5:1 C5:1", "B4:3 r:1"}
  local melB = {"A4:1 C5:1 E5:1.5 D5:0.5", "E5:1 G5:1 E5:2", "F#5:1 A5:1 F#5:1.5 D5:0.5", "E5:4",
    "A5:1 G5:1 E5:1.5 C5:0.5", "E5:1 G5:1 C6:2", "B5:1 A5:1 F#5:1 D#5:1", "B4:2 r:0.5 B4:0.5 D#5:0.5 F#5:0.5"}
  local melC = {"E5:2 G5:1 B5:1", "A5:2 F#5:1 D5:1", "G5:2 E5:1 C5:1", "D#5:3 B4:1",
    "E5:2 G5:1 B5:1", "F#5:1 A5:1 C6:1 A5:1", "C6:1.5 B5:0.5 G5:1 E5:1", "F#5:2 D#5:1 B4:1"}
  local melD = {"E4:1 G4:0.5 A4:0.5 B4:2", "D5:1 B4:1 A4:1 G4:1", "E4:1 G4:0.5 A4:0.5 C5:2", "B4:1 A4:1 G4:1 E4:1",
    "A4:1 C5:0.5 D5:0.5 E5:2", "D5:1 C5:1 A4:1 G4:1", "F#4:2 A4:1 B4:1", "D#5:2 F#5:1 r:1"}
  make_song({
    tag = "dust", title = "Dust_Devil", bpm = 150,
    chords = {"Em", "Em", "G", "D", "Em", "Em", "C", "B", "Am", "C", "D", "Em", "Am", "C", "B", "B",
              "Em", "D", "C", "B", "Em", "D", "C", "B", "Em", "Em", "C", "C", "Am", "Am", "B", "B"},
    bars = bars,
    tracks = {"drums", "perc", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "brass", "choir", "str", "bells", "timp", "banjo", "twang", "whistle", "harmonica"},
    mel = {
      {key = "whistle", from = 1, bars = melA, vel = 100},
      {key = "twang", from = 1, bars = melA, tr = -24, vel = 104},
      {key = "lead", from = 9, bars = melB, vel = 108, legato = 1.0},
      {key = "lead", from = 17, bars = melC, vel = 112, legato = 1.0},
      {key = "trumpet", from = 17, bars = melC, vel = 110},
      {key = "harmonica", from = 25, bars = melD, vel = 100},
    },
  })
end

-- HIGH NOON (bosses 1 and 2), A minor, 172 bpm, 32 bars
do
  local bars = {}
  span(bars, 1, 8, {d = "drive", c = "sixteenths", k = "stabs", b = "eighths", ch = 0, br = "hits"})
  span(bars, 9, 16, {d = "rock", c = "gallop", k = "half", b = "gallop", ch = 70, st = "8"})
  span(bars, 17, 24, {d = "drive", c = "sixteenths", k = "whole", b = "eighths", ch = 110, bell = true, tp = "hit", st = "16", br = "stab"})
  span(bars, 25, 32, {d = "half", c = "off", k = "off", b = "half", ch = 0, bj = true})
  over(bars, 27, 28, {c = "eighths"})
  over(bars, 29, 30, {d = "rock", c = "gallop", b = "gallop", k = "whole", bj = false, st = "8"})
  over(bars, 31, 31, {d = "drive", c = "sixteenths", b = "eighths", k = "whole", bj = false, st = "16"})
  over(bars, 32, 32, {d = "fill", c = "sixteenths", b = "eighths", k = "whole", bj = false, tp = "roll", st = "16"})
  local melA = {"A4:0.5 C5:0.5 E5:0.5 A5:0.5 G5:1 E5:1", "A5:1 B5:0.5 C6:0.5 B5:1 A5:1",
    "F5:0.5 A5:0.5 C6:1 B5:0.5 A5:0.5 F5:1", "G#5:2 E5:1 B4:1",
    "A4:0.5 C5:0.5 E5:0.5 A5:0.5 G5:1 E5:1", "A5:1 B5:0.5 C6:0.5 B5:0.5 A5:0.5 G5:0.5 E5:0.5",
    "F5:1 A5:1 C6:1 A5:1", "B5:1.5 G#5:0.5 E5:2"}
  local melB = {"D5:1.5 F5:0.5 A5:2", "C5:1.5 E5:0.5 A5:2", "B4:1 G#4:1 B4:1 D5:1", "C5:3 r:1",
    "D5:1.5 F5:0.5 A5:1 C6:1", "B5:1 A5:1 E5:2", "F5:1 A5:1 C6:1 A5:1", "G#5:2 B5:2"}
  local melC = {"A5:2 C6:1 B5:1", "B5:2 G5:1 D5:1", "A5:2 C6:1 A5:1", "G#5:3 E5:1",
    "A5:2 C6:1 B5:1", "B5:1 C6:0.5 B5:0.5 G5:1 D5:1", "C6:1 A5:1 F5:1 A5:1", "B5:2 G#5:1 E5:1"}
  local riff = "A2:0.75 A2:0.25 C3:0.5 E3:0.5 G3:0.5 E3:0.5 D3:0.5 C3:0.5"
  local whis = {"E5:4", "D5:2 C5:2", "B4:2 C5:1 D5:1", "E5:4", "F5:3 E5:1", "C5:4", "B4:2 D5:2", "G#4:2 B4:1 r:1"}
  make_song({
    tag = "noon", title = "High_Noon", bpm = 172,
    chords = {"Am", "Am", "F", "E", "Am", "Am", "F", "E", "Dm", "Am", "E", "Am", "Dm", "Am", "F", "E",
              "Am", "G", "F", "E", "Am", "G", "F", "E", "Am", "Am", "Am", "Am", "F", "F", "E", "E"},
    bars = bars,
    tracks = {"drums", "chug", "chugR", "crunch", "bass", "lead", "trumpet", "brass", "choir", "str", "bells", "timp", "banjo", "twang", "whistle"},
    mel = {
      {key = "lead", from = 1, bars = melA, vel = 110, legato = 1.0},
      {key = "trumpet", from = 9, bars = melB, vel = 108},
      {key = "lead", from = 17, bars = melC, vel = 114, legato = 1.0},
      {key = "trumpet", from = 17, bars = melC, vel = 112},
      {key = "twang", from = 25, bars = {riff, riff, riff, riff}, vel = 106},
      {key = "twang", from = 29, bars = {riff, riff}, tr = -4, vel = 106},
      {key = "twang", from = 31, bars = {riff, riff}, tr = -5, vel = 106},
      {key = "whistle", from = 25, bars = whis, vel = 96},
    },
  })
end

-- GENERAL STORE (between stages), G major, 116 bpm, 16 bars: saloon piano, brushes, banjo and harmonica
do
  local bars = {}
  span(bars, 1, 8, {d = "brush", b = "walk", pno = "stride"})
  span(bars, 9, 16, {d = "brush", b = "walk", pno = "stride", bj = true})
  local mel = {"D5:1 B4:0.5 D5:0.5 G5:1 D5:1", "E5:0.5 D5:0.5 B4:1 G4:2", "E5:1 C5:0.5 E5:0.5 G5:1 E5:1", "D5:1 C5:1 A4:2",
    "B4:0.5 C5:0.5 D5:1 G5:1 F#5:0.5 E5:0.5", "D5:2 B4:2", "A4:1 B4:0.5 C5:0.5 D5:1 F#5:1", "A5:2 F#5:1 D5:1",
    "G5:1 D5:1 B4:1 D5:1", "G5:1.5 A5:0.5 B5:2", "C6:1 B5:1 A5:1 G5:1", "E5:2 C5:2",
    "D5:1 G5:1 B5:1 G5:1", "A5:1 F#5:1 D5:1 F#5:1", "G5:2 D5:1 B4:1", "G4:2 r:2"}
  make_song({
    tag = "store", title = "General_Store", bpm = 116, brush = true, ubass = true, room = 0.5,
    chords = {"G", "G", "C", "C", "G", "G", "D", "D", "G", "G", "C", "C", "G", "D", "G", "G"},
    bars = bars,
    tracks = {"drums", "bass", "pno", "banjo", "harmonica"},
    lv = {bass = -21},
    mel = {{key = "harmonica", from = 1, bars = mel, vel = 98}},
  })
end
