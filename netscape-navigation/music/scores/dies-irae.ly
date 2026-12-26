\version "2.18.0"
% Corni di Basetto(Basset Horns tuned in F)
corniDiBassettoA =  \relative c''' {
  \transposition f  % C is F
  \key c \major
  \time 4/4

  a2\f e |
  b'1 |
  b2 e, |
  c'2. a4 |
  gis a r a4 |
  % BAR 6
  b c a2 ~ |
  a4 c b a |
  a gis r2 |
  r2 g8 gis a b |
  c2. g4 |
  e c e g |
  % BAR 12
  bes2 a |
  d,2. a'4 |
  fis d fis a |
  c2 b |
  b1 ~ |
  b2 a2 ~ |
  % BAR 18
  a4 g fis2 |
  e4 r r2 |
  R1*2 |
  g2 g |
  % BAR 23
  a1 |
  a2 a |
  g1 |
  c4 b r b |
  a g r b |
  a g f e |
  % BAR 29
  e dis fis2 ~ |
  fis1 |
  g2 g |
  bes4 g d g |
  g( gis) gis2 |
  gis2 gis |
  % BAR 35
  b4 gis e gis |
  gis( a) a2 |
  bes2 g |
  f c' |
  bes a |
  a4 gis r2 |
  % BAR 41
  R1 |
  r2 e |
  dis4 e e2 |
  dis4 e r2 |
  R1 |
  % BAR 46
  r2 b'2 |
  c4 b b2 |
  c4 b r2 |
  R1 |
  r2 a2\sf |
  % BAR 51
  g8( a) g( a) g( a) g( a) |
  b4 gis r gis |
  a gis a gis |
  a gis r a |
  b a b a |
  b a r2 |
  % BAR 57
  r4 a2\sf a4 |
  c a r2 |
  r2 a4. a8 |
  gis4 a2\sf gis4 |
  a4 a2 a4 |
  % BAR 62
  c4 a r2 |
  r2 bes4. a8 |
  gis4 a2 gis4 |
  a r4 r2 |
  r2 r4 e8 gis |
  a4 a2 gis4 |
  a r4 r2 \bar "|."
}

corniDiBassettoB =  \relative c'' {
  \transposition f  % C is F
  \key c \major
  \time 4/4

  c2\f c |
  d1 |
  d2 d |
  c2. c4 |
  d e r c4 |
  % BAR 6
  b a r e' |
  d e f e |
  e e r2 |
  r2 g,8 c4 f8 |
  e1 |
  c4 g c e |
  % BAR 12
  g2 e |
  d1 ~ |
  d4 a d fis |
  a2 fis |
  e dis |
  e4 g2 fis8 e |
  % BAR 18
  dis4 e2 dis4 |
  e4 r r2 |
  R1*2 |
  e2 e |

  % BAR 23
  fis1 |
  fis2 fis |
  e1 |
  e4 g r g |
  dis e r g8 fis |
  e4 d c b |
  % BAR 29
  b b d2 |
  es2 d4 c |
  bes2 bes |
  d4 d d d |
  d2 d |
  d b |
  % BAR 35
  d4 d b e |
  e2 e |
  f e |
  d e |
  f fis |
  e r |
  % BAR 41
  R1 |
  r2 b |
  c4 b b2 |
  c4 b r2 |
  R1 |
  % BAR 46
  r2 e |
  dis4 e e2 |
  dis4 e r2 |
  R1 |
  r2 d\sf |
  % BAR 51
  e8( f) e( f) e( f) e( f) |
  e4 e r b |
  c b c b |
  c b r c |
  d c d c |
  d c r2 |
  % BAR 57
  r4 c2\sf c4 |
  e c r2 |
  r2 d4. d8 |
  d4 c b2 |
  a4 c2\sf c4 |
  % BAR 62
  a'4 f r2 |
  r2 d4. d8 |
  d4 c b2 |
  a4 r4 r2 |
  r2 r4 e'8 d |
  c e f d c4 b |
  a r r2 \bar "|."
}

corniDiBassettoStaff =
\context Staff = corniDiBassetto <<
  \clef treble
  \set Staff.instrumentName = \markup { \center-column { "Corni di" "Bassetto in F" } }
  \set Staff.shortInstrumentName = \markup { \center-column { "Cor." "F" } }
  \set Staff.midiInstrument = "clarinet"

  \context Voice = one_corniDiBassetto {
    \partcombine \corniDiBassettoA \corniDiBassettoB
  }
>>
\version "2.18.0"
% Fagotti (Bassoon)
fagottiA =  \relative c' {
  \key d \minor
  \time 4/4
  f2\f f |
  g1 |
  e2 e |
  f2. f4 |
  e d r a4 |
  % BAR 6
  e' d r f |
  g f cis d |
  f e r2 |
  r2 c8 cis d e |
  f1 ~ |
  f2. c4 |
  % BAR 12
  a fis a c |
  c2 b |
  g'2. d4 |
  b gis b d |
  c4. a8 d4. b8 |
  e4 a, r f' |
  % BAR 18
  e e e2 |
  e4 r4 r8 c b a |
  gis f' d c b a gis b |
  a c, d f e d e e, |
  a c e a a, c e a |
  % BAR 23
  a,4 d'2 d4 |
  gis,,8 b e gis gis, b e gis |
  a,4 e''2 e4 |
  d c r e |
  e e r8 a,, a' g |
  f f' e e, d d' a a, |
  % BAR 29
  e' e' e, e g2 |
  as g |
  c,8 es g c c, es g c |
  c,4 es' es es |
  es( e) e2 |
  e2. cis4 |
  % BAR 35
  cis4 e cis e |
  e( f) f2 |
  es es |
  d c |
  bes f' |
  f4 e a,4. a8 |
  % BAR 41
  gis8 a gis a gis a gis a |
  bes4 a \clef tenor cis2 |
  d4 cis cis2 |
  d4 cis \clef bass a4. a8 |
  gis a gis a gis a gis a |
  % BAR 46
  bes4 a \clef tenor cis2 |
  d4 cis cis2 |
  d4 cis \clef bass a4. a8 |
  gis a gis a gis a gis a |
  bes bes, bes' bes d2\sf |
  % BAR 51
  es8( d) es( d) es( d) es( d) |
  cis4 e r a,8 a |
  d d, a a' d d, a a' |
  d d, a'4 r d8 d, |
  cis cis' d d, cis cis' d d, |
  cis cis' d a-. f-. d-. f-. a-. |
  % BAR 57
  d, f a d d, f a d |
  f,4 d'2\sf d4 |
  f d bes2 |
  a,8 a' d, f a g a a, |
  d f a d d, f a d |
  % BAR 62
  bes,4 d'2\sf d4 |
  g es g,,8 bes es g |
  a, a' d, f a g a a, |
  d4 r8 a' d f e d |
  cis bes g f e d cis e |
  d f g bes a g a a, |
  d4 r4 r2 \bar "|."
}

fagottiB =  \relative c' {
  \key d \minor
  \time 4/4
  d2\f d |
  e1 |
  cis2 cis |
  d2. d,4 |
  e f r f4 |
  % BAR 6
  cis d r d'8 c |
  bes4 a g f |
  a a, r2 |
  r2 c'8 a bes g |
  f2. f4 |
  f f f f |
  % BAR 12
  fis2 fis |
  g2. g4 |
  g g g g |
  gis2 gis |
  a b |
  c d |
  % BAR 18
  e4 a, e2 |
  a4 r4 r8 c b a |
  gis f' d c b a gis b |
  a c, d f e d e e, |
  a c e a a, c e a |
  % BAR 23
  a,4 b'2 b4 |
  gis,8 b e gis gis, b e gis |
  a,4 c'2 c4 |
  d c r c |
  b a r8 a, a' g |
  f f' e e, d d' a a, |
  % BAR 29
  e' e' e, e e2 |
  f g |
  c,8 es g c c, es g c |
  c,4 c' c c |
  c( bes) bes2 |
  bes2. bes4 |
  % BAR 35
  bes4 a a g |
  g( f) f8 d a f |
  g bes es g a, c fis a |
  bes, d g bes a, c f a |
  g, bes es g gis, b d gis |
  a4 a, a'4. a8 |
  % BAR 41
  gis8 a gis a gis a gis a |
  bes4 a \clef tenor cis2 |
  d4 cis cis2 |
  d4 cis \clef bass a4. a8 |
  gis a gis a gis a gis a |
  % BAR 46
  bes4 a \clef tenor cis2 |
  d4 cis cis2 |
  d4 cis \clef bass a4. a8 |
  gis a gis a gis a gis a |
  bes bes, bes' bes bes2\sf |
  % BAR 51
  c8( bes) c( bes) c( bes) c( bes) |
  a4 a, r a'8 a |
  d d, a a' d d, a a' |
  d d, a'4 r d8 d, |
  cis cis' d d, cis cis' d d, |
  cis cis' d a-. f-. d-. f-. a-. |
  % BAR 57
  d, f a d d, f a d |
  f,4 f2\sf f4 |
  d'4 bes g e |
  a,8 a' d, f a g a a, |
  d f a d d, f a d |
  % BAR 62
  bes,4 bes'2\sf bes4 |
  bes g g,8 bes es g |
  a, a' d, f a g a a, |
  d4 r8 a' d f e d |
  cis bes g f e d cis e |
  d f g bes a g a a, |
  d4 r4 r2 \bar "|."
}

fagottiStaff =
\context Staff = "fagotti" <<
  \clef bass
  \set Staff.instrumentName = #"Fagotti"
  \set Staff.shortInstrumentName = #"Fag."
  \set Staff.midiInstrument = "bassoon"

  \context Voice = one_fagotti {
    \partcombine \fagottiA \fagottiB
  }
>>
\version "2.18.0"
% Trombe in D (Trumpet tuned in D)
trombeA =  \relative c'' {
  \transposition d
  \key c \major
  \time 4/4
  c4\f r c r |
  r g8 g g g g g |
  g4 r g r |
  r g8 g g g g g |
  r4 g8 g g4 r |
  % BAR 6
  r g8 g g4 r |
  c2 d4 c |
  g g8 g g g g g |
  g4 r4 r2 |
  R1*2 |
  % BAR 12
  r2 c8 c c c |
  c4 r r2 |
  R1 |
  r2 d8 d d d |
  d4 r d r |
  d r c r |
  % BAR 18
  d d d8 d d d |
  d4 r r2 |
  R1*2 |
  d4 r d r |
  % BAR 23
  d1 |
  d4 r d r |
  g,8 g16 g g8 g g g g g |
  g4 g8 g g4 r |
  r g8 g g4 r |
  R1*12|
  % BAR 29
  % BAR 35
  g8 g16 g g8 g g4 r4 |
  % BAR 41
  R1*3 |
  r2 g4\sf r4 |
  R1*3 |
  % BAR 46
  r2 g4\sf r4 |
  R1 |
  r2 c2 |
  % BAR 51
  R1 |
  g8 g16 g g8 g g g g g |
  g g g g g g g g |
  g4 g8 g g4 g8 g |
  g g g g g g g g |
  g4 g r2 |
  % BAR 57
  c4 r r2 |
  c4 r r2 |
  c4 r r2 |
  d4 c g2 |
  c4 r r2 |
  % BAR 62
  c4 r r2 |
  R1 |
  g4 g8 g g4 g8 g |
  g4 r r2 |
  R1 |
  c4 r g g8 g |
  g4 r r2 |
}

trombeB =  \relative c' {
  \transposition d
  \key c \major
  \time 4/4
  c4\f r c r |
  r c8 c c c c c |
  g4 r g r |
  r c8 c c c c c |
  r4 c8 c c4 r |
  % BAR 6
  r c8 c c4 r |
  c2 g'4 c, |
  g g8 g g' g g g |
  g,4 r4 r2 |
  R1*2 |
  % BAR 12
  r2 c8 c c c |
  c4 r r2 |
  R1 |
  r2 d'8 d d d |
  g,4 r c, r |
  g' r c, r |
  % BAR 18
  d' d d8 d d d |
  g,4 r r2 |
  R1*2 |
  g4 r g r |
  % BAR 23
  d'1 |
  d4 r d r |
  g,8 g16 g g8 g g g g g |
  c,4 g8 g g4 r |
  r g8 g g4 r |
  R1*12 |
  % BAR 29
  % BAR 35
  g8 g16 g g8 g g4 r |
  % BAR 41
  R1*3 |
  r2 g4\sf r |
  R1*3 |
  % BAR 46
  r2 g4\sf r |
  R1 |
  r2 c |
  % BAR 51
  R1 |
  g8 g16 g g8 g g g g g |
  c c g g c c g g |
  c4 g8 g g4 c8 c |
  g g c c g g c c |
  g4 c r2 |
  % BAR 57
  c4 r r2 |
  c4 r r2 |
  c4 r r2 |
  g'4 c, g2 |
  c4 r r2 |
  % BAR 62
  c4 r r2 |
  R1 |
  g4 c8 c g4 g8 g |
  c4 r r2 |
  R1 |
  c4 r g4 g8 g |
  c4 r r2 |
}

trombeStaff =
\context Staff = "trombe" <<
  \clef treble
  \set Staff.instrumentName = "Trombe in D"
  \set Staff.shortInstrumentName = \markup { \center-column { "Tro." "D" } }
  \set Staff.midiInstrument = "trumpet"

  \context Voice = one_trombe {
    \partcombine \trombeA \trombeB
  }
>>
\version "2.18.0"
% Timpani in D.A (timpani with D and A)
timpani =  \relative c {
  \key c \major
  \time 4/4

  d4\f r d r |
  r d8 d d d d d |
  a4 r a r |
  r d8 d d d d d |
  r4 d8 d d4 r |
  % BAR 6
  r d8 d d4 r |
  d8 d d d a4 d |
  a8 a16 a a8 a a a a a |
  a4 r4 r2 |
  R1*2 |
  % BAR 12
  r2 d8 d d d |
  d4 r r2 |
  R1*2 |
  a4 r d r |
  a r d r |
  % BAR 18
  R1 |
  a4 r r2 |
  R1*2 |
  a4 r a r |
  % BAR 23
  a8 a16 a a8 a a a a a |
  a4 r r2 |
  a8 a16 a a8 a a a a a |
  d4 a8 a a4 r |
  r a8 a a4 r |
  R1*12 |
  % BAR 29
  % BAR 35
  a8 a16 a a8 a a4 r |
  % BAR 41
  R1*3 |
  r2 a4\sf r |
  R1*3 |
  % BAR 46
  r2 a4\sf r |
  R1 |
  r2 d8 d16 d d8 d |
  % BAR 51
  R1 |
  a8 a16 a a8 a a a a a |
  d4 a d a |
  d a8 a a4 d |
  a d a d |
  a d r2 |
  % BAR 57
  d4 r r2 |
  d4 r r2 |
  d4 r r2 |
  a4 d8 d a4 a8 a |
  d4 r r2 |
  % BAR 62
  d4 r r2 |
  R1 |
  a4 d8 d a4 a8 a |
  d4 r r2 |
  R1 |
  d4 r a4 a8 a |
  d4 r r2 |
}

timpaniStaff =
\context Staff = "timpani" <<
  \set Staff.instrumentName = \markup { \center-column { "Timpani" "in D.A" } }
  \set Staff.shortInstrumentName = \markup { \center-column { "Tim." "D.A" } }
  \set Staff.midiInstrument = "timpani"
  \clef bass
  \context Voice = "timpani" {
    \timpani
  }
>>
\version "2.18.0"
violinoA =  \relative c'' {
  \key d \minor
  \time 4/4
  d16\f a a a a4:16 d16 a a a a4:16 |
  e'8 a,4 a a a8 |
  d16 a a a a4:16 d16 a a a a4:16 |
  f'8 a,4 a a8-. d-. d-. |
  cis4 d16 a d f a8 a4 a8 ~ |
  % BAR 6
  a4 f16 d f a d8 d4 d8 ~ |
  d8 g,16 g f f d' d e, e cis' cis d d f, f |
  f8.^\trill( e32) f e8 a a, a4 a8 ~ |
  a8 a16 a bes bes b b c c cis cis d d e e |
  f c c c c4:16 f16 c c c c4:16 |
  f:16 f,:16 a:16 c:16 |
  % BAR 12
  es16 c c c c4:16 d16 c c c c4:16 |
  g'16 d d d d4:16 g16 d d d d4:16 |
  b4:16 g:16 b:16 d:16 |
  f16 d d d d4:16 e16 d d d d4:16 |
  a'16 e e e e4:16 gis16 e e e e4:16 |
  a16 e e e e4:16 f16 d d d d4:16 |
  % BAR 18
  d16 d b b c c a' a b, b a' a b, b gis' gis |
  a, a c' c a a g g f f e e dis dis fis fis |
  e e d d b' b a a gis gis f f e e d d |
  c c a' a f f d d c c a' a b, b gis' gis |
  a c, c c c4:16 a'16 c, c c c4:16 |
  % BAR 23
  b'8 b,4 b b b8 |
  b'16 b, b b b4:16 b'16 b, b b b4:16 |
  c'8 c,4 c a8-. a-. a-. |
  <d, a' f'>4 e'16 a, c e a8 e4 e8 ~ |
  e4 a16 e a c e8 e4 e8 |
  d16 d d, d c c c' c bes bes bes, bes a a a' a |
  % BAR 29
  a8.^\trill( gis32) a gis8 e4 e, e'8 |
  f16 f as as f f d d b b g g f f d d |
  <g, es' c'> g' g g g4:16 c16 g g g g4:16 |
  es'16 c c c c4:16 g16 c c c c4:16 |
  c8-. c( cis) cis4 cis cis8 |
  cis16 g g g g4:16 cis16 g g g g4:16 |
  % BAR 35
  e'16 cis cis cis cis4:16 a16 cis cis cis cis4:16 |
  cis8 cis( d) d4 d d8 |
  es16 bes bes bes bes4:16 fis'16 c c c c4:16 |
  g'16 d d d d4:16 f16 c c c c4:16 |
  es16 bes bes bes bes4:16 d16 b b b b4:16 |
  d16 a a a cis a a a a,4. a8 |
  % BAR 41
  gis16 gis a a gis gis a a gis gis a a gis gis a a |
  bes4-. a-. e'16 e a a cis cis e e |
  f f gis, gis a a e' e e, e a a cis cis e e |
  f f gis, gis a a e' e a,,4. a8 |
  gis16 gis a a gis gis a a gis gis a a gis gis a a |
  % BAR 46
  bes4-. a-. a'16 a cis cis e e a a |
  gis gis b, b a a a' a a, a cis cis e e a a |
  gis gis b, b a a a' a a,,4. a8 |
  gis16 gis a a gis gis a a gis gis a a gis gis a a |
  bes8 g'16 g bes bes d d g8 g4 g8 |
  % BAR 51
  fis16 fis g g fis fis g g fis fis g g fis fis g g |
  g e g e cis a cis e a8 a4 a8 ~ |
  a a4 a a a8 ~ |
  a4 cis,16 a cis e a8 a4 a8 ~ |
  a8 a4 a a a8 ~ |
  a8 a4 a16 a f f d d f f a a |
  % BAR 57
  d d a a f f d d d' d a a f f d d |
  d' d a a f f d d d' d a a f f d d |
  d' d bes bes f f d d d' d bes bes g g e e |
  cis' cis g g f f d' d e, e d' d e, e cis' cis |
  d8:16 a:16 f:16 d:16 d':16 a:16 f:16 d:16 |
  % BAR 62
  d':16 bes:16 f:16 d:16 d':16 bes:16 f:16 d:16 |
  es':16 bes:16 g:16 es:16 bes':16 g:16 es:16 d:16 |
  cis:16 g':16 f:16 d':16 e,:16 d':16 a,:16 cis':16 |
  d8 f,16 f d8:16 c:16 bes:16 a:16 gis:16 b:16 |
  a:16 g':16 e:16 d:16 cis:16 bes':16 a:16 g:16 |
  f:16 d':16 bes:16 g:16 f:16 d':16 e,:16 cis':16 |
  d4 d,, r2 |
}

violinoAStaff =
\context Staff = violinoA <<
  \set Staff.instrumentName = #'"Violino I"
  \set Staff.shortInstrumentName = #'"Vo. I"
  \set Staff.midiInstrument = "violin"
  \clef treble
  \context Voice = violinoA {
    \violinoA
  }
>>
\version "2.18.0"
violinoB =  \relative c' {
  \key d \minor
  \time 4/4

  f2:16\f f2:16 |
  g8 g4 g g g8 |
  g2:16 g2:16 |
  f8 f4 f f f8 |
  g4 f8 f f f4 f8 |
  % BAR 6
  a a4 a a a8 |
  g4:16 a4:16 bes4:16 a16 a d d |
  d8.^\trill( cis32) d cis8 a a a4 a8 ~ |
  a8 a16 a bes bes b b c c cis cis d d bes bes |
  a2:16 a:16 |
  a4:16 c,:16 f:16 a:16 |
  % BAR 12
  c16 es, es es es4:16 c'16 d, d d d4:16 |
  d16 g g g g4:16 d16 g g g g4:16 |
  d2:16 g4:16 b:16 |
  d16 b b b b4:16 d16 b b b b4:16 |
  c2:16 d:16 |
  c:16 c4:16 b16 b a a |
  % BAR 18
  gis4:16 a:16 a16 a b b gis gis b b |
  a8 r c16 c b b a4:16 a16 a c c |
  b b a a f' f e e d d c c b b gis gis |
  a a e' e a, a d d a a c c gis gis b b |
  a2:16 a:16 |
  % BAR 23
  e8 e4 e e e8 |
  d2:16 d:16 |
  c8 e4 e e8-. e-. e-. |
  d4 e8 e e e4 e8( |
  gis4) a16 e a c e8 e4 e8 |
  f16 f a, a g g g' g f f f, f c' c a a |
  % BAR 29
  c8.^\trill( b32) c b8 gis g g4 g8 |
  as as as as d, b b b |
  c16 es es es es4:16 es2:16 |
  g:16 g:16 |
  g8 g4 g4 g4 g8 |
  e2:16 e:16 |
  % BAR 35
  e2:16 e:16 |
  a8 a4 a a a8 |
  g2:16 es:16 |
  d:16 c:16 |
  g':16 f:16 |
  f4:16 e:16 a,4. a8 |
  % BAR 41
  gis16 gis a a gis gis a a gis gis a a gis gis a a |
  bes4-. a-. a'4. a8 |
  gis4 a a4. a8 |
  gis4 a a,4. a8 |
  gis16 gis a a gis gis a a gis gis a a gis gis a a |
  % BAR 46
  bes4-. a-. e'4. e8 |
  f4 e e4. e8 |
  f4 e a,4. a8 |
  gis16 gis a a gis gis a a gis gis a a gis gis a a |
  bes8 g'16 g bes bes d d g8 g,4 g8 |
  % BAR 51
  a16 a bes bes a a bes bes a a bes bes a a bes bes |
  e, g e g e a cis e a8 cis,4 cis8 |
  d4:16 cis:16 d:16 cis:16 |
  d:16 cis16 a cis e a8 f4 f8 |
  g4:16 f:16 g:16 f:16 |
  g:16 f8 a16 a f f d d f f a a |
  % BAR 57
  d d a a f f d d d' d a a f f d d |
  d' d a a f f d d d' d a a f f d d |
  d' d bes bes f f d d d' d bes bes g g e e |
  cis' cis g g f f d' d e, e d' d e, e cis' cis |
  d8:16 a:16 f:16 d:16 d':16 a:16 f:16 d:16 |
  % BAR 62
  d':16 bes:16 f:16 d:16 d':16 bes:16 f:16 d:16 |
  es':16 bes:16 g:16 es:16 bes':16 g:16 es:16 d:16 |
  cis:16 g':16 f:16 d':16 e,:16 d':16 a,:16 cis':16 |
  d,8 r f,:16 e:16 d:16 d:16 e:16 f:16 |
  e:16 d:16 bes':16 a:16 g:16 f:16 e:16 cis':16 |
  d2:16 d8:16 f:16 cis:16 e:16 |
  d4 d, r2 |
}

violinoBStaff =
\context Staff = violinoB <<
  \set Staff.instrumentName = #'"Violino II"
  \set Staff.shortInstrumentName = #'"Vo. II"
  \set Staff.midiInstrument = "violin"
  \clef treble
  \context Voice = violinoB {
    \violinoB
  }
>>
\version "2.18.0"
viola =  \relative c' {
  \key d \minor
  \time 4/4
  a16\f d d d d4:16 a16 d d d d4:16 |
  a8 e'4 e e e8 |
  a,2:16 a2:16 |
  a8 d4 d d d8 |
  bes4 a8 a d d4 d8 |
  % BAR 6
  e4 f8 f f f4 f8 |
  d8 d d d cis e f a |
  a a, a a a a a a |
  a a bes b c f f g |
  c,16 f f f f4:16 c16 f f f f4:16 |
  f2:16 f4:16 c:16 |
  % BAR 12
  a:16 fis:16 a:16 c:16 |
  c2:16 b:16 |
  g'2.:16 d4:16 |
  b:16 gis:16 b:16 d:16 |
  c16 a' a a a4:16 d,16 gis gis gis gis4:16 |
  e16 a a a a4:16 d,16 f f f f4:16 |
  % BAR 18
  b,16 b d d c c e e e2:16 |
  a,4 r r8 e' fis dis |
  e f d a' b, f' gis, e' |
  e e f f e d e e, |
  c'16 e e e e4:16 c16 e e e e4:16 |
  % BAR 23
  d8 d4 d d d8 |
  gis,16 e' e e e4:16 gis,16 e' e e e4:16 |
  e8 a,4 a c8-. c-. c-. |
  d4 c8 c c c4 c8 |
  d4 c
  r8 c c b |
  a f' e e d d c c |
  % BAR 29
  e e e e e e e e |
  b b b b g g g g |
  g16 c c c c4:16 g16 c c c c4:16 |
  c16 es es es es4:16 c16 es es es es4:16 |
  es8-. es( e) e4 e e8 |
  g,16 cis cis cis cis4:16 g16 cis cis cis cis4:16 |
  % BAR 35
  cis16 g' g g g4:16 cis,16 g' g g a4:16 |
  e8-. e( f) f4 f f8 |
  bes,16 es es es es4:16 c16 fis fis fis fis4:16 |
  d16 g g g g4:16 c,16 f f f f4:16 |
  bes,16 es es es es4:16 b16 d d d d4:16 |
  a16 d d d a cis cis cis a4. a8 |
  % BAR 41
  gis8 a gis a gis a gis a |
  bes4-. a-. e'4. e8 |
  f4 e e4. e8 |
  f4 e a,4. a8 |
  gis8 a gis a gis a gis a |
  % BAR 46
  bes4-. a-. cis4. cis8 |
  d4 cis cis4. cis8 |
  d4 cis a4. a8 |
  gis8 a gis a gis a gis a |
  bes bes bes bes bes bes bes bes |
  % BAR 51
  es( d) es( d) es( d) es( d) |
  cis4-. e-. r e8 e |
  f4:16 e:16 f:16 e:16 |
  f:16 e r d8 d |
  e4:16 d:16 e:16 d:16 |
  e:16 d8 a' f d f a |
  % BAR 57
  d, f a d d, f a d |
  f,, a d f f, a d f |
  bes, d f bes e,, g bes e |
  a, a' d, f a g a a, |
  d f a d d, f a d |
  % BAR 62
  bes, d f bes bes, d f bes |
  g, bes es g g, bes es g |
  a, a' d, f a g a a, |
  d4 r8 a bes d b gis |
  a bes g' f e d cis a' |
  a4:16 bes:16 a8 g a a, |
  d4 d, r2 |
}

violaStaff =
\context Staff = "viola" <<
  \set Staff.instrumentName = "Viola"
  \set Staff.shortInstrumentName = "Va."
  \set Staff.midiInstrument = "viola"
  \clef alto
  \context Voice = "viola" {
    \viola
  }
>>
\version "2.18.0"
sopranoLyrics = \lyricmode {
  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus!

  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus!

  Die -- es i -- rae, di -- es il -- la,
  die -- es i -- rae, di -- es il -- la,
  quan -- tus tre -- mor est fu -- tu -- rus
  quand -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus,

  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus,
  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus!
}

sopranoVoice =  \relative c'' {
  \key d \minor
  \time 4/4

  d2\f a2 |
  e'4 a,4 r2 |
  e'2 a,2 |
  f'4 d4 r4 d8 d8 |
  cis4 d4 r4 d8 d8 |
  % BAR 6
  e4 f4 d4. d8 |
  g4 f4 e4 d4 |
  d4 cis4 r2 |
  R1 |
  f2. c4 |
  a4 f a c |
  % BAR 12
  es2 d |
  g2. d4 |
  b4 g b d |
  f2 e |
  e2 e |
  e d |
  % BAR 18
  d4 c b2 |
  a4 r4 r2 |
  R1*2 |
  e'2 e |
  % BAR 23
  e4 b r2 |
  e2 e |
  e4 c r a8 a |
  f'4 e r a,8 a |
  d4 c e4. e8 |
  d4 c bes a |
  % BAR 29
  a gis r2 |
  R1 |
  c2. g'4 |
  es c g c |
  c( cis) cis2 |
  cis2. g'4 |
  % BAR 35
  e cis a cis |
  cis( d) d2 |
  es2 fis |
  g f |
  es d |
  d4 cis r2 |
  % BAR 41
  R1 |
  r2 a4. a8 |
  gis4 a a4. a8 |
  gis4 a r2 |
  R1 |
  % BAR 46
  r2 e'4. e8 |
  f4 e e4. e8 |
  f4 e r2 |
  R1 |
  r2 g4. g8 |
  % BAR 51
  fis8( g) fis( g) fis( g) fis( g) |
  g4 cis, r4 cis8 cis |
  d4 cis d cis |
  d cis r d8 d |
  g4 f g f |
  g f r2 |
  % BAR 57
  r4 d2 d4 |
  f d r2 |
  r2 g4. g8 |
  g4 f e2 |
  d4 d2 d4 |
  % BAR 62
  f d r2 |
  r2 g4. g8 |
  g4 f e2 |
  d4 r4 r2 |
  R1*3 |
}

sopranoStaff =
\context Staff = "soprano" <<
  \clef treble
  \set Staff.instrumentName = #"Soprano"
  \set Staff.shortInstrumentName = #"S"
  \set Staff.midiInstrument = #"choir aahs"

  \new Voice = "soprano" { \sopranoVoice }
  \new Lyrics \lyricsto "soprano" { \sopranoLyrics }
>>
\version "2.18.0"
altoLyrics = \lyricmode {
  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su  -- rus!

  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus!

  Die -- es i -- rae, di -- es il -- la,
  die -- es i -- rae, di -- es il -- la,
  quan -- tus tre -- mor est fu -- tu -- rus,
  quand -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus,

  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus,
  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus!
}

altoVoice =  \relative c'' {
  \key d \minor
  \time 4/4

  a2\f a2 |
  a4 a4 r2 |
  a2 a2 |
  a4 a4 r4 a8 a8 |
  g4 a4 r4 a8 a8 |
  % BAR 6
  a4 a4 r4 a8 a8 |
  g4 a4 bes4 a4 |
  a4 a4 r2 |
  R1 |
  a2. a4 |
  f4 c f a |
  % BAR 12
  c2 a |
  d,2. g4 |
  d4 d g b |
  d2 b |
  a2 gis |
  a4( c2) b8( a) |
  % BAR 18
  gis4 a a( gis) |
  a r4 r2 |
  R1*2 |
  c2 c |
  % BAR 23
  b4 b r2 |
  b2 b2 |
  a4 a4 r a8 a |
  a4 a r a8 a |
  gis4 a r e8 e |
  a4 g f e |
  % BAR 29
  e e r2 |
  R1 |
  g2. g4 |
  g4 g g g |
  g2 g |
  g2. e4 |
  % BAR 35
  g4 g e a |
  a2 a |
  bes2 c4.( a8) |
  g2 a |
  bes b |
  a4 a r2 |
  % BAR 41
  R1 |
  r2 e4. e8 |
  f4 e e4. e8 |
  f4 e r2 |
  R1 |
  % BAR 46
  r2 a4. a8 |
  gis4 a a4. a8 |
  gis4 a r2 |
  R1 |
  r2 g4. g8 |
  % BAR 51
  a( bes) a( bes) a( bes) a( bes) |
  e,4 a r a8 a |
  a4 a a a |
  a a r a8 a |
  a4 a a a |
  a a r2 |
  % BAR 57
  r4 f2 f4 |
  a4 f r2 |
  r2 bes4. bes8 |
  a4 a a2 |
  a4 f2 f4 |
  % BAR 62
  d'4 bes r2 |
  r2 bes4. bes8 |
  a4 a a2 |
  a4 r4 r2 |
  R1*3 |
}

altoStaff =
\context Staff = "alto" <<
  \clef treble
  \set Staff.instrumentName = #"Alto"
  \set Staff.shortInstrumentName = #"A"
  \set Staff.midiInstrument = #"choir aahs"

  \new Voice = "alto" { \altoVoice }
  \new Lyrics \lyricsto "alto" { \altoLyrics }
>>
\version "2.18.0"
tenoreLyrics = \lyricmode {
  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus, quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus!

  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus!

  Die -- es i -- rae, di -- es il -- la,
  die -- es i -- rae, di -- es il -- la,
  quan -- tus tre -- mor est fu -- tu -- rus,
  quand -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus,

  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus,
  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus!
}

tenoreVoice =  \relative c' {
  \key d \minor
  \time 4/4

  f2\f f2 |
  g4 g4 r2 |
  g2 g2 |
  f4 f4 r4 f8 f8 |
  e4 d4 r4 a8 a8 |
  % BAR 6
  e'4 d4 r4 f8 f8 |
  d4 d4 cis4 f4 |
  f4 e4 r2 |
  R1 |
  c2. f,4 |
  f'2. c4 |
  % BAR 12
  a fis a c |
  c2 b |
  g'2. d4 |
  b gis b d |
  c4. a8 d4. b8 |
  e4 a, r4 f'8 f |
  % BAR 18
  e4 e e2 |
  e4 r4 r2 |
  R1*2 |
  e2 e |
  % BAR 23
  d4 d r2 |
  d2 d |
  c4 c r c8 c |
  d4 e r4 e8 e |
  e4 e r c8 b |
  a4 c d c |
  % BAR 29
  c b r2 |
  R1 |
  es2. es4 |
  es es es es |
  es( e) e2 |
  e2. cis4 |
  % BAR 35
  cis e cis e |
  e( f) f2 |
  es2 es |
  d c |
  bes f' |
  f4 e r2 |
  % BAR 41
  R1 |
  r2 cis4. cis8 |
  d4 cis cis4. cis8 |
  d4 cis r2 |
  R1 |
  % BAR 46
  r2 cis4. cis8 |
  d4 cis cis4. cis8 |
  d4 cis r2 |
  R1 |
  r2 d4. d8 |
  % BAR 51
  es( d) es( d) es( d) es( d) |
  cis4 e r e8 e |
  f4 e f e |
  f e r f8 f |
  e4 d e d |
  e d r2 |
  % BAR 57
  R1 |
  r4 d2 d4 |
  f d  d4.  d8 |
  cis4 d d( cis) |
  d r4 r2 |
  % BAR 62
  r4 d2 d4 |
  g es es4. d8 |
  cis4 d d( cis) |
  d r4 r2 |
  R1 * 3 |
}

tenoreStaff =
\context Staff = "tenore" <<
  \clef "G_8"
  \set Staff.instrumentName = #"Tenore"
  \set Staff.shortInstrumentName = #"T"
  \set Staff.midiInstrument = #"choir aahs"

  \new Voice = "tenore" { \tenoreVoice }
  \new Lyrics \lyricsto "tenore" { \tenoreLyrics }
>>
\version "2.18.0"
bassoLyrics = \lyricmode {
  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus!

  Di -- es i -- rae, di -- es il -- la,
  solv -- vet sae -- clum in fa -- vil -- la:
  te -- ste Da -- vid cum Si -- byl -- la.

  Quan -- tus tre -- mor est fu -- tu -- rus,
  quan -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus!

  Quan -- tus tre -- mor -- est fu -- tu rus,
  quan -- tus tre -- mor -- est fu -- tu rus,
  quan -- tus tre -- mor -- est fu -- tu rus,
  quan -- tus tre -- mor -- est fu -- tu rus,
  quand -- do ju -- dex est ven -- tu -- rus,
  cun -- cta stri -- cte dis -- cus -- su -- rus,

  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus,
  cun -- cta stri -- cte, stri -- cte dis -- cus -- su -- rus!
}

bassoVoice =  \relative c' {
  \key d \minor
  \time 4/4

  d2\f d2 |
  d4 d4 r2 |
  cis2 cis2 |
  d4 d4 r4 d,8 d8 |
  e4 f4 r4 f8 f8 |
  % BAR 6
  cis4 d4 r4 d'8 c8 |
  bes4 a4 g4 d4 |
  a'4 a4 r2 |
  R1 |
  f2. f4 |
  f f f f |
  % BAR 12
  fis2 fis |
  g2. g4 |
  g g g g |
  gis2 gis |
  a2 b |
  c d |
  % BAR 18
  e4 a, e2 |
  a4 r4 r2 |
  R1*2 |
  a2 a |
  % BAR 23
  a4 a r2 |
  gis2 gis |
  a4 a r a8 a |
  d4 c r c8 c |
  b4 a r a8 g |
  f4 e d a' |
  % BAR 29
  e e r2 |
  R1 |
  c'2. c4 |
  c c c c |
  c( bes) bes2 |
  bes2. bes4 |
  % BAS 35
  bes a a g |
  g( f) f2 |
  g2 a |
  bes a |
  g gis |
  a4 a a4. a8 |
  % BAR 41
  gis( a) gis( a) gis( a) gis( a) |
  bes4 a r2 |
  R1 |
  r2 a4. a8 |
  gis( a) gis( a) gis( a) gis( a) |
  % BAR 46
  bes4 a r2 |
  R1 |
  r2 a4. a8 |
  gis( a) gis( a) gis( a) gis( a) |
  bes4 bes, bes'4. bes8 |
  % BAR 51
  c8( bes) c( bes) c( bes) c( bes) |
  a4 a r a8 a |
  d4 a d a |
  d a r d8 d |
  cis4 d cis d |
  cis d r2 |
  % BAR 57
  R1 |
  r4 f,2 f4 |
  d' bes g e |
  a d, a'2 |
  d,4 r4 r2 |
  % BAR 62
  r4 bes'2 bes4 |
  bes g g g |
  a d a2  |
  d,4 r4 r2 |
  R1*3 |
}

bassoStaff =
\context Staff = "basso" <<
  \clef bass
  \set Staff.instrumentName = #"Basso"
  \set Staff.shortInstrumentName = #"B"
  \set Staff.midiInstrument = #"choir aahs"

  \new Voice = "basso" { \bassoVoice }
  \new Lyrics \lyricsto "basso" { \bassoLyrics }
>>
\version "2.18.0"
organo =  \relative c {
  \key d \minor
  \time 4/4
  d8\f f a d d, f a d |
  d, d'4 d d d8 |
  cis,8 e a cis cis, e a cis |
  d, d'4 d d d,8 |
  e4 f r f |
  % BAR 6
  cis d r8 d8 d' c |
  bes bes, a a' g g, d' d' |
  a a, a' a a a a a |
  a a bes b c a bes g |
  f f f f f f f f |
  f f f f f f f f |
  % BAR 12
  fis fis, a c fis c' a fis |
  g g g g g g g g |
  g g g g g g g g |
  gis gis, b d gis d' b g |
  a, c e a b, d gis b |
  c, e a c d, f b d |
  % BAR 18
  e e, a  c e e e, e |
  a4 r r8 c b a |
  gis f' d c b a gis b |
  a c, d f e d e e, |
  a c e a a, c e a |
  % BAR 23
  a,8 a'4 a a a8 |
  gis, b e gis gis, b e gis |
  a, a'4 a a a8 |
  d4 c r c |
  b a r8 a,8 a' g |
  f f' e e, d d' a a, |
  % BAR 29
  e' e' e, e e e e e |
  d d d d g g g g |
  c, es g c c, es g c |
  c, c' c c c c c c |
  c c bes bes bes bes g e |
  bes e g bes bes, e g bes |
  % BAR 35
  bes bes a a a a g g |
  g g f f f d a f |
  g bes es g a, c fis a |
  bes, d g bes a, c f a |
  g, bes es g gis, b d gis |
  a4 a, a'4. a8 |
  % BAR 41
  gis a gis a gis a gis a |
  bes4-. a-.
  \clef tenor cis4. cis8 |
  d4 cis cis4. cis8 |
  d4 cis
  \clef bass a4. a8 |
  gis a gis a gis a gis a |
  % BAR 46
  bes4-. a-.
  \clef tenor cis4. cis8 |
  d4 cis cis4. cis8 |
  d4 cis
  \clef bass a4. a8 |
  gis a gis a gis a gis a |
  bes bes, bes' bes bes bes bes bes |
  % BAR 51
  c bes c bes c bes c bes |
  a4 a, r a'8 a |
  d d, a a' d d, a a' |
  d d, a'4 r d8 d, |
  cis cis' d d, cis cis' d d, |
  cis cis' d a-. f-.  d-. f-. a-. |
  % BAR 57
  d, f a d d, f a d |
  f,, a d f f, a d f |
  bes, d f bes e,, g bes e |
  a, a' d, f a g a a, |
  d f a d d, f a d |
  % BAR 62
  bes, d f bes bes, d f bes |
  g, bes es g g, bes es g |
  a, a' d, f a g a a, |
  d4 r8 a' d f e d |
  cis bes g f e d cis e |
  d f g bes a g a a, |
  d4 r r2 |
}

organoStaff =
\context Staff = "organo" <<
  \set Staff.instrumentName = "Organo"
  \set Staff.shortInstrumentName = "Org."
  \set Staff.midiInstrument = "church organ"
  \clef bass
  \context Voice = "organ" {
    \organo
  }
>>
\version "2.18.0"
\include "soprano.ily"
\include "alto.ily"
\include "tenore.ily"
\include "basso.ily"

choirInstrument = \set Staff.midiInstrument = "choir aahs"

choirStaff = \context ChoirStaff <<
  \sopranoStaff
  \altoStaff
  \tenoreStaff
  \bassoStaff
>>
\version "2.18.0"
#(set-global-staff-size 13)

\include "corni_di_bassetto.ily"
\include "fagotti.ily"
\include "trombe.ily"
\include "timpani.ily"
\include "violino-1.ily"
\include "violino-2.ily"
\include "viola.ily"
\include "choir.ily"
\include "organo.ily"

\header {
  title = "2. Dies Irae"
  opus = "K 626"
  composer = "W. A. Mozart (1756-1791)"

  mutopiatitle = "Dies Irae"
  mutopiacomposer = "MozartWA"
  mutopiaopus = "KV 626"
  mutopiainstrument = "Voice (SATB), Orchestra: Basset Horns in F, Bassoon, Trumpet in D, Timpani, Violins, Viola, Cello, Organ/Bass"
  date = "1791"
  source = "Breitkopf & Haertel, 1877"
  style = "Classical"
  license = "CC0-1.0"
  maintainer = "Martin Norbäck"
  % updated by Francisco Vila <paconet.org@gmail.com>, 2014
  maintainerEmail = "d95mback@dtek.chalmers.se"
  maintainerWeb = "http://norpan.org/cvs/K626/"
  lastupdated = "2014-02-22"

  moreInfo = "<p>The Breitkopf &amp; Haertel edition used as the source was published in 1877, edited by Johannes Brahms (1833-1897).</p><p>It is also called the &quot;Süssmayr&quot; version, because Franz Xaver Süssmayr (1766-1803) took credit for completing the Requiem after Mozart's death. There is much rumor as to who else was involved.</p>"

  footer = "Mutopia-2014/03/24-364"
  copyright =  \markup { \override #'(baseline-skip . 0 ) \right-column { \sans \bold \with-url #"http://www.MutopiaProject.org" { \abs-fontsize #9  "Mutopia " \concat { \abs-fontsize #12 \with-color #white \char ##x01C0 \abs-fontsize #9 "Project " } } } \override #'(baseline-skip . 0 ) \center-column { \abs-fontsize #12 \with-color #grey \bold { \char ##x01C0 \char ##x01C0 } } \override #'(baseline-skip . 0 ) \column { \abs-fontsize #8 \sans \concat { " Typeset using " \with-url #"http://www.lilypond.org" "LilyPond" " by " \maintainer " " \char ##x2014 " " \footer } \concat { \concat { \abs-fontsize #8 \sans{ " Placed in the " \with-url #"http://creativecommons.org/licenses/publicdomain" "public domain" " by the typesetter " \char ##x2014 " free to distribute, modify, and perform" } } \abs-fontsize #13 \with-color #white \char ##x01C0 } } }
  tagline = ##f
}

\score {
  <<
    \context StaffGroup = "all" <<
      \corniDiBassettoStaff
      \fagottiStaff
      \trombeStaff
      \timpaniStaff
      \violinoAStaff
      \violinoBStaff
      \violaStaff
    >>
    \choirStaff
    \organoStaff
  >>

  \midi {
    \tempo 2 = 90
  }


  \layout {  }
}

\paper{
  indent = 2\cm
  short-indent = 1\cm

}
