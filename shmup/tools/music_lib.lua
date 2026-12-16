-- DEVIL'S GULCH soundtrack engine (REAPER, via usbTypeF's claude_bridge.lua). Kept here as the source of the music;
-- tools\music_*.lua = this file + one batch of songs, dropped into the bridge inbox. Every song is levelled stem by
-- stem, rendered twice through at 44.1 kHz (the loop is cut from the second pass by tools\bake_music.ps1) and saved
-- as Shmup_<Title>.rpp next to the bridge.
local LIB = "I:/AI LAB/Studio/lib/templates/"
local BRIDGE = RENDER_DIR:gsub("/renders$", "")
local U = tostring(math.floor(reaper.time_precise() * 1000) % 10000000)

local PC = {C = 0, D = 2, E = 4, F = 5, G = 7, A = 9, B = 11}
local function nn(s)
  local l, sh, o = s:match("^([A-G])(#?)(%-?%d)$")
  assert(l, "bad note " .. tostring(s))
  return (tonumber(o) + 1) * 12 + PC[l] + (sh == "#" and 1 or 0)
end
local function chord(name)
  local l, sh, m = name:match("^([A-G])(#?)(m?)$")
  assert(l, "bad chord " .. tostring(name))
  local r = PC[l] + (sh == "#" and 1 or 0)
  if m == "m" then return r, {r, (r + 3) % 12, (r + 7) % 12} end
  return r, {r, (r + 4) % 12, (r + 7) % 12}
end
local function above(pc, lo) return lo + ((pc - lo) % 12) end
local function db2a(d) return 10 ^ (d / 20) end
local function a2db(a) if not a or a <= 0 then return -150 end return 20 * math.log(a, 10) end

local function insert_template(name)
  reaper.Main_OnCommand(40297, 0)
  reaper.Main_openProject(LIB .. name .. ".RTrackTemplate")
  local tr = reaper.GetSelectedTrack(0, 0)
  if not tr then tr = reaper.GetTrack(0, reaper.CountTracks(0) - 1) end
  return tr
end
local function fxparam(tr, fx, pat)
  for i = 0, reaper.TrackFX_GetNumParams(tr, fx) - 1 do
    local _, nm = reaper.TrackFX_GetParamName(tr, fx, i, "")
    if nm:lower():find(pat) then return i end
  end
end
local function set_db(tr, fx, pat, db)
  local i = fxparam(tr, fx, pat)
  if not i then return end
  local lo, hi = 0, 1
  for k = 1, 30 do
    local mid = (lo + hi) / 2
    reaper.TrackFX_SetParamNormalized(tr, fx, i, mid)
    local _, s = reaper.TrackFX_GetFormattedParamValue(tr, fx, i, "")
    local v = tonumber(s:match("%-?[%d%.]+"))
    if s:lower():find("inf") then v = -200 end
    if not v then break end
    if v < db then lo = mid else hi = mid end
  end
end
local function set_norm(tr, fx, pat, v)
  local i = fxparam(tr, fx, pat)
  if i then reaper.TrackFX_SetParamNormalized(tr, fx, i, v) end
end
local function render(name, t0, t1)
  reaper.GetSetProjectInfo_String(0, "RENDER_FILE", RENDER_DIR, true)
  reaper.GetSetProjectInfo_String(0, "RENDER_PATTERN", name, true)
  reaper.GetSetProjectInfo_String(0, "RENDER_FORMAT", "evaw", true)
  reaper.GetSetProjectInfo(0, "RENDER_SETTINGS", 0, true)
  reaper.GetSetProjectInfo(0, "RENDER_CHANNELS", 2, true)
  reaper.GetSetProjectInfo(0, "RENDER_SRATE", 44100, true)
  reaper.GetSetProjectInfo(0, "RENDER_ADDTOPROJ", 0, true)
  reaper.GetSetProjectInfo(0, "RENDER_BOUNDSFLAG", 0, true)
  reaper.GetSetProjectInfo(0, "RENDER_STARTPOS", t0, true)
  reaper.GetSetProjectInfo(0, "RENDER_ENDPOS", t1, true)
  reaper.Main_OnCommand(42230, 0)
  return RENDER_DIR .. "/" .. name .. ".wav"
end
local function measure(path)
  local src = reaper.PCM_Source_CreateFromFile(path)
  if not src then return -150, -150 end
  local g = reaper.CalculateNormalization(src, 0, -23, 0, 0)
  local gp = reaper.CalculateNormalization(src, 2, 0, 0, 0)
  reaper.PCM_Source_Destroy(src)
  local lufs, peak = -23 - a2db(g), -a2db(gp)
  if lufs ~= lufs or lufs > 50 then lufs = -150 end
  return lufs, peak
end
local function span(t, a, b, st)
  for i = a, b do
    local c = {}
    for k, v in pairs(st) do c[k] = v end
    c.rel = i - a
    t[i] = c
  end
end
local function over(t, a, b, st) for i = a, b do for k, v in pairs(st) do t[i][k] = v end end end

-- instrument presets: template, stem loudness target (LUFS), pan, reverb send (dB)
local INST = {
  drums = {"Drums - Acoustic drum kit", -16},
  brush = {"Drums - Brush jazz kit", -19},
  perc = {"Drums - Percussion (hand drums bells gong)", -22, 0.15, -14},
  chug = {"Electric - Guitar palm mute (chug)", -21, -0.7},
  chugR = {"Electric - Guitar palm mute (chug)", -21, 0.7},
  crunch = {"Electric - Guitar crunch (overdrive)", -22, 0.25},
  bass = {"Electric - Bass pick (bright rock)", -20},
  ubass = {"Plucked - Upright bass (plucked)", -20, 0, -18},
  lead = {"Electric - Guitar singing lead (high gain vibrato)", -18, -0.1, -12},
  trumpet = {"Brass - Trumpet", -20, 0.2, -10},
  brass = {"Brass - Brass section", -21, -0.2, -10},
  horn = {"Brass - French horn", -21, 0.3, -8},
  choir = {"Voices - Choir (aah)", -24, 0, -8},
  ooh = {"Voices - Choir (ooh)", -24, 0, -7},
  bells = {"Mallets - Tubular bells", -25, 0.3, -8},
  timp = {"Percussion - Timpani", -23, 0, -12},
  banjo = {"Plucked - Banjo", -22, 0.35, -16},
  twang = {"Electric - Guitar bridge twang", -19, -0.25, -10},
  whistle = {"Synth lead - Theremin-style sine lead", -21, 0.1, -9},
  harmonica = {"VCSL Harmonica-Hohner-Super64 - Vib", -20, -0.15, -12},
  str = {"VSCO Violin section (spiccato)", -22, 0.35, -12},
  pad = {"Strings - String ensemble", -25, 0, -8},
  trem = {"Strings - String ensemble (tremolo)", -24, -0.1, -8},
  org = {"Keys - Pipe organ", -23, 0, -6},
  mb = {"Keys - Celesta", -24, 0.4, -6},
  xylo = {"Mallets - Xylophone", -21, -0.3, -10},
  hpsi = {"Keys - Harpsichord", -21, -0.2, -10},
  pno = {"VSCO Upright piano No 1", -20, 0.1, -14},
  ag = {"Plucked - Steel-string acoustic guitar", -20, -0.2, -12},
}

local function make_song(S)
  reaper.Main_OnCommand(40859, 0)
  reaper.SetCurrentBPM(0, S.bpm, false)
  local spb = 60 / S.bpm
  local nb = #S.chords
  local PASS = nb * 4 * spb
  local TOTAL = PASS * 2 + 5
  local tracks, order = {}, {}
  for _, key in ipairs(S.tracks) do
    local name = key
    if key == "drums" and S.brush then name = "brush" end
    if key == "bass" and S.ubass then name = "ubass" end
    local d = INST[name]
    assert(d, "no instrument " .. key)
    local tr = insert_template(d[1])
    reaper.GetSetMediaTrackInfo_String(tr, "P_NAME", key, true)
    reaper.SetMediaTrackInfo_Value(tr, "D_PAN", d[3] or 0)
    local item = reaper.CreateNewMIDIItemInProj(tr, 0, TOTAL, false)
    tracks[key] = {tr = tr, take = reaper.GetActiveTake(item), target = (S.lv and S.lv[key]) or d[2], send = d[4], notes = {}}
    order[#order + 1] = key
  end
  local function N(key, bar, beat, len, pitch, vel, human)
    local t = tracks[key]
    if not t then return end
    if human ~= false then vel = vel + math.random(-5, 5) end
    if vel < 1 then vel = 1 end
    if vel > 127 then vel = 127 end
    t.notes[#t.notes + 1] = {((bar - 1) * 4 + beat) * spb, len * spb, pitch, vel}
  end
  local function hit(b, beat, note, v) N("drums", b, beat, 0.25, note, v) end
  local function ph(b, beat, note, v) N("perc", b, beat, 0.3, note, v) end

  for i = 1, nb do
    local st = S.bars[i]
    local rpc, tri = chord(S.chords[i])
    local d = st.d
    if d == "train" then
      for e = 0, 7 do hit(i, e * 0.5, 42, (e % 2 == 0) and 92 or 66) end
      hit(i, 0, 36, 115) hit(i, 2, 36, 105) hit(i, 2.5, 36, 88)
      hit(i, 1, 38, 115) hit(i, 3, 38, 118) hit(i, 0.75, 38, 36) hit(i, 2.75, 38, 36) hit(i, 3.5, 38, 46)
      hit(i, 1, 54, 72) hit(i, 3, 54, 72)
    elseif d == "rock" then
      for e = 0, 7 do hit(i, e * 0.5, 51, (e % 2 == 0) and 88 or 70) end
      hit(i, 0, 36, 115) hit(i, 1.5, 36, 96) hit(i, 2, 36, 108)
      hit(i, 1, 38, 120) hit(i, 3, 38, 122)
    elseif d == "drive" then
      for e = 0, 7 do hit(i, e * 0.5, 51, (e % 2 == 0) and 92 or 74) hit(i, e * 0.5, 36, (e % 2 == 0) and 114 or 94) end
      hit(i, 1, 38, 124) hit(i, 3, 38, 126)
      if st.rel % 2 == 1 then hit(i, 3.5, 52, 100) end
    elseif d == "blast" then
      for k = 0, 15 do hit(i, k * 0.25, 36, (k % 2 == 0) and 118 or 98) end
      for e = 0, 7 do hit(i, e * 0.5, 51, (e % 2 == 0) and 96 or 78) end
      hit(i, 1, 38, 124) hit(i, 3, 38, 126) hit(i, 2.5, 38, 84)
    elseif d == "shuffle" then
      for b = 0, 3 do hit(i, b, 42, 84) hit(i, b + 2 / 3, 42, 60) end
      hit(i, 0, 36, 112) hit(i, 2, 36, 102) hit(i, 2 + 2 / 3, 36, 84)
      hit(i, 1, 38, 112) hit(i, 3, 38, 116) hit(i, 3 + 2 / 3, 38, 50)
    elseif d == "toms" then
      for k = 0, 7 do hit(i, k * 0.5, (k % 2 == 0) and 41 or 43, (k % 4 == 0) and 120 or 94) end
      hit(i, 0, 36, 118) hit(i, 2, 36, 110) hit(i, 1, 38, 96) hit(i, 3, 38, 112) hit(i, 3.5, 45, 100) hit(i, 3.75, 47, 106)
    elseif d == "half" then
      for e = 0, 7 do hit(i, e * 0.5, 42, (e % 2 == 0) and 64 or 46) end
      hit(i, 0, 36, 104) hit(i, 2.5, 36, 86) hit(i, 2, 38, 104)
    elseif d == "brush" then
      for b = 0, 3 do hit(i, b, 51, 70) hit(i, b + 2 / 3, 51, 50) end
      hit(i, 0, 36, 90) hit(i, 2, 36, 82) hit(i, 1, 38, 84) hit(i, 3, 38, 88) hit(i, 1, 44, 60) hit(i, 3, 44, 60)
    elseif d == "fill" then
      for k = 0, 3 do hit(i, k, 36, 112) end
      for k = 0, 7 do hit(i, k * 0.25, 38, 60 + k * 7) end
      local toms = {50, 48, 47, 45, 43, 41, 43, 41}
      for k = 0, 7 do hit(i, 2 + k * 0.25, toms[k + 1], 96 + k * 3) end
    end
    if d and d ~= "brush" and d ~= "half" and d ~= "toms" and ((st.rel == 0) or (d == "drive" and st.rel % 2 == 0) or (d == "blast" and st.rel % 2 == 0)) then hit(i, 0, 49, 118) end

    -- percussion kit
    if st.pc == "clop" then
      for b = 0, 3 do ph(i, b, 77, 92) ph(i, b + 0.25, 76, 66) ph(i, b + 0.5, 76, 78) end
    elseif st.pc == "taiko" then
      ph(i, 0, 41, 124) ph(i, 0.75, 41, 90) ph(i, 2, 41, 116) ph(i, 3.5, 41, 104) ph(i, 1.5, 43, 84) ph(i, 3, 43, 90)
    elseif st.pc == "gong" then
      if st.rel % 4 == 0 then ph(i, 0, 52, 110) end
    elseif st.pc == "mine" then
      for e = 0, 7 do ph(i, e * 0.5, 80, (e % 2 == 0) and 80 or 56) end
      ph(i, 1.5, 76, 90) ph(i, 3.5, 76, 96)
    end

    -- palm-mute rhythm guitar, double tracked left and right
    local gr = above(rpc, 40)
    local function P(beat, len, v)
      for _, p in ipairs({gr, gr + 7}) do
        N("chug", i, beat, len, p, v)
        N("chugR", i, beat + 0.015 + math.random() * 0.02, len, p, v - 4)
      end
    end
    local function rhythm(style, f)
      if style == "gallop" then
        for b = 0, 3 do f(b, 0.45, 104) f(b + 0.5, 0.22, 82) f(b + 0.75, 0.22, 90) end
      elseif style == "sixteenths" then
        for k = 0, 15 do f(k * 0.25, 0.22, (k % 4 == 0) and 112 or 84) end
      elseif style == "eighths" then
        for k = 0, 7 do f(k * 0.5, 0.45, (k % 2 == 0) and 106 or 86) end
      elseif style == "half" then
        f(0, 1.9, 100) f(2, 1.9, 92)
      elseif style == "whole" then
        f(0, 3.9, 100)
      end
    end
    rhythm(st.c, P)
    -- bass
    local br = above(rpc, 28)
    if st.b == "walk" then
      local w = {br, above(tri[2], 28), above(tri[3], 28), above(tri[2], 28)}
      for b = 0, 3 do N("bass", i, b, 0.9, w[b + 1], (b % 2 == 0) and 100 or 86) end
    else
      rhythm(st.b, function(beat, len, v) N("bass", i, beat, len, br, v) end)
    end
    -- crunch power chords
    local function K(beat, len, v) for _, p in ipairs({gr, gr + 7, gr + 12}) do N("crunch", i, beat, len, p, v) end end
    if st.k == "whole" then K(0, 3.9, 108)
    elseif st.k == "half" then K(0, 1.9, 104) K(2, 1.9, 98)
    elseif st.k == "stabs" then K(0, 0.4, 112) K(1.5, 0.4, 104) K(3, 0.9, 110)
    elseif st.k == "late" then if st.rel % 4 >= 2 then K(0, 3.9, 100) end end
    -- choirs, pads and the organ
    if (st.ch or 0) > 0 then
      N("choir", i, 0, 3.95, above(rpc, 48), st.ch)
      for _, pc in ipairs(tri) do N("choir", i, 0, 3.95, above(pc, 57), st.ch) end
    end
    if (st.oo or 0) > 0 then for _, pc in ipairs(tri) do N("ooh", i, 0, 3.95, above(pc, 55), st.oo) end end
    if (st.pad or 0) > 0 then for _, pc in ipairs(tri) do N("pad", i, 0, 3.95, above(pc, 57), st.pad) end N("pad", i, 0, 3.95, above(rpc, 45), st.pad) end
    if (st.trem or 0) > 0 then for _, pc in ipairs(tri) do N("trem", i, 0, 3.95, above(pc, 55), st.trem) end N("trem", i, 0, 3.95, above(rpc, 43), st.trem) end
    if (st.org or 0) > 0 then for _, pc in ipairs(tri) do N("org", i, 0, 3.95, above(pc, 60), st.org) end N("org", i, 0, 3.95, above(rpc, 36), st.org) end
    -- string ostinato
    local lad = {above(tri[1], 62), above(tri[2], 62), above(tri[3], 62), above(tri[1], 62) + 12}
    if st.st == "8" then
      local seq = {1, 2, 3, 4, 3, 2, 3, 2}
      for k = 0, 7 do N("str", i, k * 0.5, 0.4, lad[seq[k + 1]], (k % 2 == 0) and 96 or 76) end
    elseif st.st == "16" then
      local seq = {1, 2, 3, 2, 4, 3, 2, 3, 1, 2, 3, 2, 4, 3, 4, 3}
      for k = 0, 15 do N("str", i, k * 0.25, 0.22, lad[seq[k + 1]], (k % 4 == 0) and 102 or 78) end
    end
    if st.mb then
      local hi = {above(tri[1], 72), above(tri[2], 72), above(tri[3], 72), above(tri[1], 72) + 12}
      local seq = {1, 3, 2, 4, 3, 2, 4, 3}
      for k = 0, 7 do N("mb", i, k * 0.5, 0.45, hi[seq[k + 1]], (k % 2 == 0) and 84 or 66) end
    end
    -- brass section
    local function B(beat, len, v) N("brass", i, beat, len, above(rpc, 46), v) for _, pc in ipairs(tri) do N("brass", i, beat, len, above(pc, 58), v) end end
    if st.br == "stab" then B(0, 0.4, 114) B(1.5, 0.4, 104) B(3, 0.9, 110)
    elseif st.br == "swell" then B(0, 3.9, 96)
    elseif st.br == "hits" then B(0, 0.6, 116) B(2.5, 0.6, 108) end
    -- saloon piano
    if st.pno == "stride" then
      N("pno", i, 0, 0.9, above(rpc, 36), 96) N("pno", i, 2, 0.9, above(tri[3], 36), 90)
      for _, b in ipairs({1, 3}) do for _, pc in ipairs(tri) do N("pno", i, b, 0.45, above(pc, 60), 78) end end
      for _, pc in ipairs(tri) do N("pno", i, 3.5, 0.3, above(pc, 60), 64) end
    end
    -- acoustic guitar, travis picking
    if st.ag then
      local bs = {above(rpc, 40), above(tri[3], 45), above(rpc, 40), above(tri[3], 45)}
      local tr2 = {above(tri[2], 59), above(tri[3], 59), above(tri[1], 59) + 12, above(tri[3], 59)}
      for b = 0, 3 do N("ag", i, b, 0.9, bs[b + 1], 92) N("ag", i, b + 0.5, 0.6, tr2[b + 1], 74) end
    end
    if st.bell and st.rel % 2 == 0 then N("bells", i, 0, 3, above(rpc, 60), 104) end
    if st.tp == "hit" then
      N("timp", i, 0, 1, above(rpc, 38), 112) N("timp", i, 2, 1, above(rpc, 38), 88)
    elseif st.tp == "roll" then
      for k = 0, 15 do N("timp", i, k * 0.25, 0.25, above(rpc, 38), 50 + k * 4.5, false) end
    end
    if st.bj then
      local tones = {above(tri[1], 55), above(tri[2], 55), above(tri[3], 55), above(tri[1], 55) + 12}
      local seq = {1, 3, 4, 1, 3, 4, 1, 4, 2, 3, 4, 2, 3, 4, 2, 4}
      for k = 0, 15 do N("banjo", i, k * 0.25, 0.3, tones[seq[k + 1]], (k % 4 == 0) and 96 or 74) end
    end
  end

  -- melodies ("trem" splits every note into picked sixteenths, surf style)
  for _, m in ipairs(S.mel) do
    for j, line in ipairs(m.bars) do
      local beat = 0
      for tok in line:gmatch("%S+") do
        local nm, dur = tok:match("^([^:]+):([%d%.]+)$")
        assert(nm, "bad token " .. tok)
        dur = tonumber(dur)
        if nm ~= "r" then
          if m.trem then
            local k = 0
            while k < dur - 0.01 do N(m.key, m.from + j - 1, beat + k, 0.22, nn(nm) + (m.tr or 0), (m.vel or 100) - ((k % 1 == 0) and 0 or 14)) k = k + 0.25 end
          else
            N(m.key, m.from + j - 1, beat, dur * (m.legato or 0.95), nn(nm) + (m.tr or 0), m.vel or 100)
          end
        end
        beat = beat + dur
      end
    end
  end

  local count = 0
  for _, key in ipairs(order) do
    local t = tracks[key]
    for p = 0, 1 do
      for _, n in ipairs(t.notes) do
        local a = n[1] + p * PASS
        local s = reaper.MIDI_GetPPQPosFromProjTime(t.take, a)
        local e = reaper.MIDI_GetPPQPosFromProjTime(t.take, a + n[2])
        reaper.MIDI_InsertNote(t.take, false, false, s, e, 0, n[3], math.floor(n[4]), true)
        count = count + 1
      end
    end
    reaper.MIDI_Sort(t.take)
  end

  local vi = reaper.CountTracks(0)
  reaper.InsertTrackAtIndex(vi, false)
  local verb = reaper.GetTrack(0, vi)
  reaper.GetSetMediaTrackInfo_String(verb, "P_NAME", "verb", true)
  local fx = reaper.TrackFX_AddByName(verb, "ReaVerbate", false, -1)
  if fx >= 0 then
    set_norm(verb, fx, "room", S.room or 0.78) set_norm(verb, fx, "damp", 0.45)
    set_db(verb, fx, "dry", -120) set_db(verb, fx, "wet", 0)
  end
  for _, key in ipairs(order) do
    local t = tracks[key]
    if t.send then
      local si = reaper.CreateTrackSend(t.tr, verb)
      reaper.SetTrackSendInfo_Value(t.tr, 0, si, "D_VOL", db2a(t.send))
    end
  end

  for _, key in ipairs(order) do
    for _, k2 in ipairs(order) do reaper.SetMediaTrackInfo_Value(tracks[k2].tr, "I_SOLO", 0) end
    local t = tracks[key]
    reaper.SetMediaTrackInfo_Value(t.tr, "I_SOLO", 2)
    local lufs = measure(render("shmup2_lv_" .. S.tag .. "_" .. key .. "_" .. U, 0, PASS))
    local cur = reaper.GetMediaTrackInfo_Value(t.tr, "D_VOL")
    if lufs > -90 then
      local g = t.target - lufs
      if g > 24 then g = 24 end
      reaper.SetMediaTrackInfo_Value(t.tr, "D_VOL", cur * db2a(g))
      out(string.format("LVL %-9s %6.1f LUFS -> %+5.1f dB", key, lufs, a2db(cur * db2a(g))))
    else
      out("LVL " .. key .. " SILENT (out of range?)")
    end
  end
  for _, k2 in ipairs(order) do reaper.SetMediaTrackInfo_Value(tracks[k2].tr, "I_SOLO", 0) end

  local master = reaper.GetMasterTrack(0)
  local lufs, peak = measure(render("shmup2_" .. S.tag .. "_pre_" .. U, 0, TOTAL))
  local g = math.min(-14 - lufs, -1.5 - peak)
  reaper.SetMediaTrackInfo_Value(master, "D_VOL", db2a(g))
  local name = "shmup2_" .. S.tag .. "_" .. U
  local l2, p2 = measure(render(name, 0, TOTAL))
  out(string.format("SONG %s final %.1f LUFS, peak %.1f dB", S.tag, l2, p2))
  out("PASS", S.tag, PASS, "render", name .. ".wav", "notes", count)
  reaper.Main_SaveProjectEx(0, BRIDGE .. "/Shmup_" .. S.title .. ".rpp", 0)
end
