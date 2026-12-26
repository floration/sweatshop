\version "2.10.0"
mutopiatitle = "Eine kleine Nachtmusik (1st movement)"
mutopiacomposer = "MozartWA"
mutopiaopus = "KV 525"
mutopiainstrument = "Violin, Viola, Cello, Double Bass"
date = "1787"
source = "http://www.imslp.org/"
style = "Classical"
license = "CC0-1.0"
maintainer = "Anonymous"
maintainerEmail = "gnomino@hotmail.com"
lastupdated = "2006-12-31"
footer = "Mutopia-2007/01/01-900"
tagline = \markup { \override #'(box-padding . 1.0) \override #'(baseline-skip . 2.7) \box \center-align { \small \line { Sheet music from \with-url #"http://www.MutopiaProject.org" \line { \teeny www. \hspace #-1.0 MutopiaProject \hspace #-1.0 \teeny .org \hspace #0.5 } • \hspace #0.5 \italic Free to download, with the \italic freedom to distribute, modify and perform. } \line { \small \line { Typeset using \with-url #"http://www.LilyPond.org" \line { \teeny www. \hspace #-1.0 LilyPond \hspace #-1.0 \teeny .org } by \maintainer \hspace #-1.0 . \hspace #0.5 Reference: \footer } } \line { \teeny \line { This sheet music has been placed in the public domain by the typesetter, for details see: \hspace #-0.5 \with-url #"http://creativecommons.org/licenses/publicdomain" http://creativecommons.org/licenses/publicdomain } } } }
\version "2.10.0"

\include "functions.ly"

violinOne = \new Voice {
  \set Staff.midiInstrument = "violin"
  \set Score.markFormatter = #format-mark-box-barnumbers
  \override MultiMeasureRest #'expand-limit = 1

  \clef treble
  \key g \major
  \time 4/4

  \relative g'' {
    \repeat volta 2 {

      %% primary theme

      <g b, d,>4\f r8 d g4 r8 d
      g d g b d4 r
      c4 r8 a c4 r8 a
      c a fis a d,4 r
      <g b, d,>8 r g4. b8( a) g-. %% "rocket theme"
      \ifemidi { g\trill( } { a32( g a g } fis8) fis4. a8( c) fis,-.
      a( g) g4. b8( a) g-.
      \ifemidi { g\trill( } { a32( g a g } fis8) fis4. a8( c) fis,-.
      g-. g-. \appoggiatura g16 fis8( e16 fis) g8-. g-. \appoggiatura b16 a8( g16 a)
      b8-. b-. \appoggiatura d16 c8( b16 c) d4 r
      d,2\p( e) %% piano
      \acciaccatura d8 c4 c \acciaccatura c8 b4 b
      \acciaccatura b8 a4 a g8( fis) e-. fis-.
      g8 r a r b r r4
      d2( e)
      d8( c) c-. c-. c( b) b-. b-.
      b( a) a-. a-. g( fis e fis)
      <g g,>2~\sf <g g,>8 \ifemidi { g16\p\trill( } { a32\p( g } fis32 g a8 fis) %% sforzando
      b2~\sf b8 \ifemidi { b16\p\trill( } { c32\p( b } a32 b c8 a)
      \repeat tremolo 8 d16 \cresc \repeat tremolo 4 e \repeat tremolo 4 fis
      \repeat tremolo 4 g \repeat tremolo 4 a \repeat tremolo 4 b \repeat tremolo 4 cis
      \endcresc d4.\f a8 cis8.( a16) cis8.( a16) %% \forte
      d4.( a8) cis8.( a16) cis8.( a16)
      d8 <d fis,>4 <d fis,> <d fis,> <<
        { d8~ d }
        { fis,_( e_) }
      >> <d' e,>4 <d e,> <d e,> <d e,>8
      <cis e,>8 a d a cis a d a
      cis a, a a a4 r

      %% secondary theme

      \break \mark \default
      a'4.\p( \times 2/3 { g16 fis e } d8) r b' r
      g r e r a r r4
      fis4.( \times 2/3 { e16 d cis } b8)  r g' r
      fis2( e4) r
      r8 a-. a-. a-. a-. a-. a-. a-.
      a-. a-. a-. a-. a-. a-. b-. cis-.
      cis( d) r b b( a) r cis,
      d4 r8 a'-. d( cis b a)
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r a-. a-. a-. a-. a-.
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r a d( cis b a)
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r a-. a-. a-. a-. a-.
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r4 <b b,>4.\f \times 2/3 { a16( g fis }
      g4) r <a a,>4. \times 2/3 { g16( fis e }
      fis4) r b8( cis16 d cis8) b-.
      b( a) fis-. a-. a( g) fis-. e-.
      d4 r8 a'\p d( cis b a)
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r a-. a-. a-. a-. a-.
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r a d( cis b a)
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r a-. a-. a-. a-. a-.
      \ifemidi { \pitchedTrill b\trill( cis } \times 2/3 { b16 cis b } a8) r4 <b b,>4.\f \times 2/3 { a16( g fis }
      g4) r <a a,>4. \times 2/3 { g16( fis e }
      fis4) r b8( cis16 d cis8) b-.
      b( a) fis-. a-. a( g) fis-. e-.
      d a b cis d-. d-. \ifemidi { e\trill( } \times 2/3 { e16 fis e } d16 e %% tutti
      fis8) cis d e fis fis \ifemidi { g\trill( } \times 2/3 { g16 a g } fis16 g
      a8) a \ifemidi { ais\trill( } \times 2/3 { ais16 b ais } gis16 ais b4) r
      b,4.\p( e8) d( cis b a)
      d r fis r d r r4

    }

    %% development

    \break \mark \default
    <d d,>4\f r8 a d4 r8 a
    d a d fis a4 r
    a4 r8 fis a4 r8 fis
    a fis dis fis b,4 r

    r r8 g'8\p c( b a g)
    \ifemidi { a\trill( } \times 2/3 { a16 b a } g8) r g-. g-. g-. g-. g-.
    \ifemidi { a\trill( } \times 2/3 { a16 b a } g8) r g c( b a g)
    \ifemidi { a\trill( } \times 2/3 { a16 b a } g8) r g g g g g
    \ifemidi { a\trill( } \times 2/3 { a16 b a } g8) r g c( b a g)
    \ifemidi { a\trill( } \times 2/3 { a16 b a } gis8) r gis gis gis gis gis
    \ifemidi { b\trill( } \times 2/3 { b16 c b } a8) r a c( bes a g)
    \ifemidi { g\trill( } \times 2/3 { g16 a g } fis8) r fis fis fis fis fis
    \ifemidi { a\trill( } \times 2/3 { a16 b a } g8) r es g( f es d)
    \ifemidi { d\trill( } \times 2/3 { d16 e d } cis8) r cis cis cis cis cis
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r d,\f( e fis g a %% forte
    c bes) r fis( g a bes cis
    e d) r d\p( e fis g a
    bes4 b c cis)
    d1(
    d2) \ifemidi { fis,4.\trill( } \repeat unfold 6 { g32 fis } e16 fis)

    %% recapulation
    %% primary theme

    \mark \default %% no break (no rest)
    g4\f r8 d g4 r8 d
    g d g b d4 r
    c4 r8 a c4 r8 a
    c a fis a d,4 r
    <g b, d,>8 r g4. b8( a) g-. %% "rocket theme"
    \ifemidi { g\trill( } { a32( g a g } fis8) fis4. a8( c) fis,-.
    a( g) g4. b8( a) g-.
    \ifemidi { g\trill( } { a32( g a g } fis8) fis4. a8( c) fis,-.
    g-. g-. \appoggiatura g16 fis8( e16 fis) g8-. g-. \appoggiatura b16 a8( g16 a)
    b8-. b-. \appoggiatura d16 c8( b16 c) d4 r
    d,2\p( e) %% piano
    \acciaccatura d8 c4 c \acciaccatura c8 b4 b
    \acciaccatura b8 a4 a g8( fis) e-. fis-.
    g8 r a r b r r4
    d2( e)
    d8( c) c-. c-. c( b) b-. b-.
    b( a) a-. a-. g( fis e fis)
    <g g,>2~\sf <g g,>8 \ifemidi { g16\p\trill( } { a32\p( g } fis32 g a8 fis) %% sforzando
    b2~\sf b8 \ifemidi { b16\p\trill( } { c32\p( b } a32 b c8 a)
    \repeat tremolo 8 d16 \cresc \repeat tremolo 4 e \repeat tremolo 4 fis
    \repeat tremolo 4 g \repeat tremolo 4 a \repeat tremolo 4 b \repeat tremolo 4 cis
    \endcresc d4.\f a8 cis8.( a16) cis8.( a16) %% \forte
    d4.( a8) cis8.( a16) cis8.( a16)
    d8-. a-. cis-. a-. d-. a-. cis-. a-.
    d d,, d d d4 r

    %% secondary theme

    \break \mark \default
    d'4.\p( \times 2/3 { c16 b a } g8) r e' r
    c r a r d r r4
    b'4.( \times 2/3 { a16 g fis } e8)  r c' r
    b2( a4) r
    r8 d-. d-. d-. d-. d-. d-. d-.
    d-. d-. d-. d-. d( c a fis)
    fis( g) r e e( d) r fis,
    g4 r8 d'-. g( fis e d)
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r d-. d-. d-. d-. d-.
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r d g( fis e d)
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r d-. d-. d-. d-. d-.
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r4 <e e,>4.\f \times 2/3 { d16( c b }
    c4) r <d d,>4. \times 2/3 { c16( b a }
    b4) r e8( fis16 g fis8) e-.
    e( d) b-. d-. d( c) b-. a-.
    g4 r8 d'-. g( fis e d)
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r d-. d-. d-. d-. d-.
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r d g( fis e d)
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r d-. d-. d-. d-. d-.
    \ifemidi { e\trill( } \times 2/3 { e16 fis e } d8) r4 e'4.\f \times 2/3 { d16( c b }
    c4) r <d d,>4. \times 2/3 { c16( b a }
    b4) r e,8( fis16 g fis8) e-.
    d-. g-. b-. d-. d( c) b-. a-.
    g d, e fis g g \ifemidi { a\trill( } \times 2/3 { a16 b a } g16 a %% tutti
    b8) fis g a b b \ifemidi { c\trill( } \times 2/3 { c16 d c } b16 c
    d8) d \ifemidi { dis\trill( } \times 2/3 { dis16 e dis } cis16 dis e4) r
    e,4.\p( a8) g( fis e d)
    d'( cis c b d cis c b)
    e,4.( a8) g( fis e d)
    d'( e fis g d e fis g)
    a4 r <d d,>\f r %% forte
    \break \mark \default
    <g, b, d,> r8 d b g b d %% coda theme
    g d g b d4 <fis, a, d,>
    <g b, d,> r8 d b g b d
    g d g b d4 <fis, a, d,>
    <g b, d,> r <g b, d,> r
    <g b, d,> <g, g,>8. <g g,>16 <g g,>4 r

    \bar "|."
  }
}

\book {
  \header {
    \include "headers.ly"
    instrument = "Violin 1"
  }
  \score {
    \iftop {
      \set Score.skipBars = ##t
      \new Staff \nomidi \violinOne
    }
    \layout {}
  }
  \paper {
    #(layout-set-staff-size (* 6 mm))
    ragged-bottom = ##f
    ragged-last-bottom = ##f
  }
}
\version "2.10.0"

\include "functions.ly"

violinTwo = \new Voice {
  \set Staff.midiInstrument = "violin"
  \set Score.markFormatter = #format-mark-box-barnumbers
  \override MultiMeasureRest #'expand-limit = 1

  \clef treble
  \key g \major
  \time 4/4

  \relative g'' {
    \repeat volta 2 {

      %% primary theme

      <g b, d,>4\f r8 d g4 r8 d
      g d g b d4 r
      c4 r8 a c4 r8 a
      c a fis a d,4 r
      \repeat tremolo 8 <d, b>16 \repeat tremolo 8 <d b>16 %% "rocket theme"
      \repeat tremolo 8 <d c>16 \repeat tremolo 8 <d c>16
      \repeat tremolo 8 <d b>16 \repeat tremolo 8 <d b>16
      \repeat tremolo 8 <d c>16 \repeat tremolo 8 <d c>16
      <d b>4 c'8 c d d c( b16 a)
      g8 g fis fis g4 r
      b2\p( c) %% piano
      \acciaccatura b8 a4 a \acciaccatura a8 g4 g
      e4 e c a
      d8 r fis r g r r4
      b2( c)
      b8( a) a-. a-. a( g) g-. g-.
      e4 e8 e c4 c8 c
      b2~\sf b8 \ifemidi { b16\p\trill( } { c32\p b } a32 b c8 a) %% sforzando
      g'2~\sf g8 \ifemidi { g16\p\trill( } { a32\p g } fis32 g a8 fis)
      \repeat tremolo 8 b16 \cresc \repeat tremolo 8 c
      \repeat tremolo 4 b \repeat tremolo 8 d \repeat tremolo 4 g
      \endcresc \repeat tremolo 8 fis\f \repeat tremolo 8 g %% forte
      \repeat tremolo 8 fis \repeat tremolo 8 g
      <fis d>8 <fis d>4 <fis d> <fis d> <fis d>8~(
      <e d>) <e d>4 <e d> <e d> <e d>8
      \repeat tremolo 4 <e cis>16 \repeat tremolo 4 <fis d> \repeat tremolo 4 <e cis> \repeat tremolo 4 <fis d>
      <e cis>8 a, a a a4 r

      %% secondary theme

      \break \mark \default
      a4.\p( \times 2/3 { g16 fis e } d8) r b' r
      g r e r a r r4
      fis4.( \times 2/3 { e16 d cis } b8)  r g' r
      fis2( e4) r
      a4.( \times 2/3 { g16 fis e } d8) r b' r
      g r e r a r g r
      g( fis) r g' g( fis) r g,
      fis fis g g a a fis fis
      e e fis fis g g e e
      fis fis g g a a fis fis
      e e fis fis g g e e
      fis4 r <fis' b,>2\f(
      e4) r <e a,>2(
      d8) fis-. g-. a-. g( a16 b a8) g-.
      g( fis) d-. fis-. fis( e) d-. cis-.
      d fis,\p g g a a fis fis
      e e fis fis g g e e
      fis fis g g a a fis fis
      e e fis fis g g e e
      fis4 r <fis' b,>2\f(
      e4) r <e a,>2(
      d8) fis-. g-. a-. g( a16 b a8) g-.
      g( fis) d-. fis-. fis( e) d-. cis-.
      d a b cis d-. d-. \ifemidi { e\trill( } \times 2/3 { e16 fis e } d16 e %% tutti
      fis8) cis d e fis fis \ifemidi { g\trill( } \times 2/3 { g16 a g } fis16 g
      a8) a \ifemidi { ais\trill( } \times 2/3 { ais16 b ais } gis16 ais b4) r
      g,1\p(
      fis8) r a r fis r r4

    }

    %% development

    \break \mark \default
    <d' d,>4\f r8 a d4 r8 a
    d a d fis a4 r
    a4 r8 fis a4 r8 fis
    a fis dis fis b,4 r

    e,8\p e f f g g e e
    d d e e f f d d
    e e f f g g e e
    d d e e f f d d
    e e f f g g e e
    d d e e f f d d
    c c d d e e c c
    c c d d es es c c
    bes bes a a bes bes a' a
    bes bes a a bes bes a g
    fis4 r8 d\f( e fis g a %% forte
    c bes) r fis( g a bes cis
    e d) r d,\p( e fis g a
    bes4 b c cis)
    d8-. d-. d( e) c-. c-. c( d)
    b-. b-. b( d) d( c) b-. a-.

    %% recapulation
    %% primary theme

    \mark \default
    g4\f r8 d' g4 r8 d
    g d g b d4 r
    c4 r8 a c4 r8 a
    c a fis a d,4 r
    \repeat tremolo 8 <d, b>16 \repeat tremolo 8 <d b>16 %% "rocket theme"
    \repeat tremolo 8 <d c>16 \repeat tremolo 8 <d c>16
    \repeat tremolo 8 <d b>16 \repeat tremolo 8 <d b>16
    \repeat tremolo 8 <d c>16 \repeat tremolo 8 <d c>16
    <d b>4 c'8 c d d c( b16 a)
    g8 g fis fis g4 r
    b2\p( c) %% piano
    \acciaccatura b8 a4 a \acciaccatura a8 g4 g
    e4 e c a
    d8 r fis r g r r4
    b2( c)
    b8( a) a-. a-. a( g) g-. g-.
    e4 e8 e c4 c8 c
    b2~\sf b8 \ifemidi { b16\p\trill( } { c32\p b } a32 b c8 a) %% sforzando
    g'2~\sf g8 \ifemidi { g16\p\trill( } { a32\p g } fis32 g a8 fis)
    \repeat tremolo 8 b16 \cresc \repeat tremolo 8 c
    \repeat tremolo 4 b \repeat tremolo 8 d \repeat tremolo 4 g
    \endcresc \repeat tremolo 8 fis\f \repeat tremolo 8 g %% forte
    \repeat tremolo 8 fis \repeat tremolo 8 g
    \repeat tremolo 4 fis \repeat tremolo 4 g \repeat tremolo 4 fis \repeat tremolo 4 g
    fis8 d, d d d4 r

    %% secondary theme

    \break \mark \default
    d4.\p( \times 2/3 { c16 b a } g8) r e' r
    c r a r d r r4
    b'4.( \times 2/3 { a16 g fis } e8)  r c' r
    b2( a4) r
    d4.( \times 2/3 { c16 b a } g8) r e' r
    c r a r d r c r
    c( b) r c c( b) r c,
    b b c c d d b b
    a a b b c c a a
    b b c c d d b b
    a a b b c c a a
    b4 r <b' e,>2\f(
    a4) r <a d,>2(
    g8) b-. c-. d-. c( d16 a d8) c-.
    c( b) g-. b-. b( a) g-. fis-.
    g b,\p c c d d b b
    a a b b c c a a
    b b' c c d d b b
    a a b b c c a a
    b4 r b'2\f(
    a4) r  a2(
    g8) b,-. c-. d-. c( d16 e d8) c-.
    b-. d-. g-. b-. b( a) g-. fis-.
    g d, e fis g g \ifemidi { a\trill( } \times 2/3 { a16 b a } g16 a %% tutti
    b8) fis g a b b \ifemidi { c\trill( } \times 2/3 { c16 d c } b16 c
    d8) d \ifemidi { dis\trill( } \times 2/3 { dis16 e dis } cis16 dis e4) r
    c,1\p(
    b4) r r2
    c1(
    b4) r b' r
    e r <fis c>\f r %% forte
    \break \mark \default
    \repeat tremolo 8 <d, b>16 \repeat tremolo 8 <d b> %% coda theme
    \repeat tremolo 8 <d b> \repeat tremolo 4 <d b> \repeat tremolo 4 <d c>
    \repeat tremolo 8 <d b> \repeat tremolo 8 <d b>
    \repeat tremolo 8 <d b> \repeat tremolo 4 <d b> \repeat tremolo 4 <d c>
    <d b>4 r <g' b, d,> r
    <g b, d,> <g, g,>8. <g g,>16 <g g,>4 r

    \bar "|."
  }
}

\book {
  \header {
    \include "headers.ly"
    instrument = "Violin 2"
  }
  \score {
    \iftop {
      \set Score.skipBars = ##t
      \new Staff \nomidi \violinTwo
    }
    \layout {}
  }
  \paper {
    #(layout-set-staff-size (* 6 mm))
    ragged-bottom = ##f
    ragged-last-bottom = ##f
  }
}
\version "2.10.0"

\include "functions.ly"

viola = \new Voice {
  \set Staff.midiInstrument = "viola"
  \set Score.markFormatter = #format-mark-box-barnumbers
  \override MultiMeasureRest #'expand-limit = 1

  \clef alto
  \key g \major
  \time 4/4

  \relative g' {
    \repeat volta 2 {

      %% primary theme

      g4\f r8 d g4 r8 d
      g d g b d4 r
      c4 r8 a c4 r8 a
      c a fis a d,4 r
      g8 g g g g g g g %% "rocket theme"
      a a a a a( c) fis,( a)
      g g g g g g g g
      a a a a a( c) fis,( a)
      \repeat tremolo 8 d,16 \repeat tremolo 8 d
      \repeat tremolo 8 d d4 r
      R1 %% piano
      fis,2\p( g)
      c4 c a d,
      d8 r d' r d4 r
      R1
      fis2( g)
      c,4 c8 c a4 a8 a
      g\sf g g g g\p g g g %% sforzando
      g\sf g g g g\p g g g
      g g' g g \cresc g g a a
      g g fis fis g g e e
      \endcresc \repeat tremolo 8 <a d,>16\f \repeat tremolo 8 <a e> %% forte
      \repeat tremolo 8 <a d,> \repeat tremolo 8 <a e>
      fis8 g a g fis g a fis
      b a g a b a gis b
      a a a a a a a a
      a a, a a a4 r

      %% secondary theme

      \break \mark \default
      r2 r4 fis'8\p r
      b, r g' r e r cis r
      r4 e( d8)  r e r
      d2( cis4) r
      r cis( d8) r fis r
      b, r g r e r e' r
      e( d) r4 r2
      d8 d e e fis fis d d
      cis cis d d e e cis cis
      d d e e fis fis d d
      cis cis d d e e cis cis
      d d\f fis e dis b cis dis
      e g e d cis a b cis
      d d' d d d d d d
      d( a) a-. a-. a a a g
      fis d\p e e fis fis d d
      cis cis d d e e cis cis
      d d e e fis fis d d
      cis cis d d e e cis cis
      d d\f fis e dis b cis dis
      e g e d cis a b cis
      d d' d d d d d d
      d( a) a-. a-. a a a g
      fis a, b cis d d e e %% tutti
      fis cis d e fis fis g g
      a a ais ais b4 r
      e,2.\p( d8 cis)
      d r d r d r r4

    }

    %% development

    \break \mark \default
    d4\f r8 a d4 r8 a
    d a d fis a4 r
    a4 r8 fis a4 r8 fis
    a fis dis fis b,4 r

    c8\p c d d e e c c
    b b c c d d b b
    c c d d e e c c
    b b c c d d b b
    c c d d e e c c
    b b c c d d b b
    a a b b c c a a
    a a bes bes c c a a
    g g fis fis g g fis' fis
    g g fis fis g g, fis g
    a4 r8 d,\f( e fis g a %% forte
    c bes) r fis( g a bes cis
    e d) r4 r2
    R1
    b'8\p-. b-. b( c) a-. a-. a( b)
    g-. g-. g( b) b( a) g-. d-.

    %% recapulation
    %% primary theme

    \mark \default
    b4\f r8 d g4 r8 d
    g d g b d4 r
    c4 r8 a c4 r8 a
    c a fis a d,4 r
    g8 g g g g g g g %% "rocket theme"
    a a a a a( c) fis,( a)
    g g g g g g g g
    a a a a a( c) fis,( a)
    \repeat tremolo 8 d,16 \repeat tremolo 8 d
    \repeat tremolo 8 d d4 r
    R1 %% piano
    fis,2\p( g)
    c4 c a d,
    d8 r d' r d4 r
    R1
    fis2( g)
    c,4 c8 c a4 a8 a
    g\sf g g g g\p g g g %% sforzando
    g\sf g g g g\p g g g
    g g' g g \cresc g g a a
    g g fis fis g g e e
    \endcresc \repeat tremolo 8 <a d,>16\f \repeat tremolo 8 <a e> %% forte
    \repeat tremolo 8 <a d,> \repeat tremolo 8 <a e>
    \repeat tremolo 4 <a d,> \repeat tremolo 4 <a e> \repeat tremolo 4 <a d,> \repeat tremolo 4 <a e>
    <a d,>8 d,, d d d4 r

    %% secondary theme

    \break \mark \default
    r2 r4 b'8\p r
    e, r c' r a r fis r
    r4 a'( g8)  r a r
    g2( fis4) r
    r fis( g8) r b r
    e, r c r a r a' r
    a( g) r4 r2
    g,8 g a a b b g g
    fis fis g g a a fis fis
    g g a a b b g g
    fis fis g g a a fis fis
    g g'\f b a gis e fis gis
    a c a g fis d e fis
    g g g g g g g g
    g( d) d-. d-. d d d c
    b g\p a a b b g g
    fis fis g g a a fis fis
    g g' a a b b g g
    fis fis g g a a fis fis
    g g\f b a gis e fis gis
    a c a g fis d e fis
    g g g g g g g g
    g b d d d d d c
    b d, e fis g g a a %% tutti
    b fis, g a b b c c
    d d dis dis e4 r
    a,2.\p( g8 fis)
    g4 r r2
    a2.( g8 fis)
    g4 r g' r
    e r <d a'>\f r %% forte
    \break \mark \default
    \repeat tremolo 8 g,16 \repeat tremolo 8 g %% coda theme
    \repeat tremolo 8 g \repeat tremolo 4 g \repeat tremolo 4 a
    \repeat tremolo 8 g \repeat tremolo 8 g
    \repeat tremolo 8 g \repeat tremolo 4 g \repeat tremolo 4 a
    g8 b d g b g d' b
    g4 g,8. g16 g4 r

    \bar "|."
  }
}

\book {
  \header {
    \include "headers.ly"
    instrument = "Viola"
  }
  \score {
    \iftop {
      \set Score.skipBars = ##t
      \new Staff \nomidi \viola
    }
    \layout {}
  }
  \paper {
    #(layout-set-staff-size (* 6 mm))
    ragged-bottom = ##f
    ragged-last-bottom = ##f
  }
}
\version "2.10.0"

\include "functions.ly"

cello = \new Voice {
  \set Staff.midiInstrument = "cello"
  \set Score.markFormatter = #format-mark-box-barnumbers
  \override MultiMeasureRest #'expand-limit = 1

  \clef bass
  \key g \major
  \time 4/4

  \relative g {
    \repeat volta 2 {

      %% primary theme

      g4\f r8 d g4 r8 d
      g d g b d4 r
      c4 r8 a c4 r8 a
      c a fis a d,4 r
      g8 g g g g g g g %% "rocket theme"
      g g g g g g g g
      g g g g g g g g
      g g g g g g g g
      g g a a b b fis fis
      g g a a b4 r
      R1 %% piano
      d,2\p( e)
      c4 c d d
      b8 r d r g4 r
      R1
      d2( e)
      c4 c d d
      g8\sf g g g g\p g g g %% sforzando
      g\sf g g g g\p g g g
      g g g g \cresc g g g g
      g g fis fis g g e e
      \endcresc d1\f
      d
      d8 e fis e d e fis d
      g a b a g a b gis
      a a a a a a a a
      a a, a a a4 r

      %% secondary theme

      \break \mark \default
      r2 r4 dis8\p r
      e r d r cis r a r
      r4 ais( b8)  r g r
      a4 a'4.( gis8 g e)
      d r e r fis r dis r
      e r d r cis r a r
      b r g' r a r a, r
      d4 r r2
      a4 r r2
      d4 r r2
      a4 r r2
      r8 d\f fis e dis b cis dis
      e g e d cis a b cis
      d d e fis g g g g
      a a a a a, a a a
      d4 r r2
      a4\p r r2
      d4 r r2
      a4 r r2
      r8 d\f fis e dis b cis dis
      e g e d cis a b cis
      d d e fis g g g g
      a a a a a, a a a
      d a b cis d d e e %% tutti
      fis8 cis d e fis fis g g
      a a ais ais b4 r
      g2\p( a)
      d,8 r d r d r r4

    }

    %% development

    \break \mark \default
    d4\f r8 a d4 r8 a
    d a d fis a4 r
    a4 r8 fis a4 r8 fis
    a fis dis fis b,4 r

    c4\p r r2
    g4 r r2
    c4 r r2
    g4 r r2
    c4 r r2
    e4 r r2
    a,4 r r2
    d4 r r2
    es1~
    es
    d4 r8 d\f( e fis g a %% forte
    c bes) r fis( g a bes cis
    e d) r4 r2
    R1*2
    d,1\p

    %% recapulation
    %% primary theme

    \mark \default
    g4\f r8 d g4 r8 d
    g d g b d4 r
    c4 r8 a c4 r8 a
    c a fis a d,4 r
    g8 g g g g g g g %% "rocket theme"
    g g g g g g g g
    g g g g g g g g
    g g g g g g g g
    g g a a b b fis fis
    g g a a b4 r
    R1 %% piano
    d,2\p( e)
    c4 c d d
    b8 r d r g4 r
    R1
    d2( e)
    c4 c d d
    g8\sf g g g g\p g g g %% sforzando
    g\sf g g g g\p g g g
    g g g g \cresc g g g g
    g g fis fis g g e e
    \endcresc d1\f
    d
    d8 d d d d d d d
    d d d d d4 r

    %% secondary theme

    \break \mark \default
    r2 r4 gis8\p r
    a r g r fis r d r
    r4 dis( e8)  r c r
    d4 d'4.( cis8 c a)
    g r a r b r gis r
    a r g r fis r d r
    e r c r d r d r
    g,4 r r2
    d'4 r r2
    g,4 r r2
    d'4 r r2
    r8 g\f b a gis e fis gis
    a c a g fis d e fis
    g-. g-. a-. b-. c c c c
    d d d d d, d d d
    g4 r r2
    d4\p r r2
    g4 r r2
    d4 r r2
    r8 g\f b a gis e fis gis
    a c a g fis d e fis
    g-. g-. a-. b-. c c c c
    d d d d d, d d d
    g d e fis g g a a %% tutti
    b fis g a b b c c
    d d dis dis e4 r
    c,2(\p d)
    g,4 r r2
    c( d)
    g,4 r r2
    c4 r d\f r %% forte
    \break \mark \default
    g,8 g g g g g g g %% coda theme
    g g g g g g g g
    g g g g g g g g
    g g g g g g g g
    g b d g b g d' b
    g4 g,8. g16 g4 r

    \bar "|."
  }
}

\book {
  \header {
    \include "headers.ly"
    instrument = "Cello & Double Bass"
  }
  \score {
    \iftop {
      \set Score.skipBars = ##t
      \new Staff \nomidi \cello
    }
    \layout {}
  }
  \paper {
    #(layout-set-staff-size (* 6 mm))
    ragged-bottom = ##f
    ragged-last-bottom = ##f
  }
}
