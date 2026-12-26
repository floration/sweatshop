\version "2.18.0"

\header {
  mutopiatitle = "Anitra's Dance (Tanz) from Peer Gynt Suite I"
  mutopiacomposer = "GriegE"
  mutopiapoet = "Henrik Ibsen"
  mutopiaopus = "O 46, No. 3"
  mutopiainstrument = "String Ensemble: Violins, Violas, Cello, Double Bass, Triangle"
  date = "1874-76 - rescored by Grieg 1886"

  title = "Anitra's Dance (Tanz)"
  subtitle = "La Danse D'Anitra"
  composer = "Edvard Grieg (1843 - 1907)"
  meter = "Tempo di Mazurka"
  opus = "Op. 46 No. 3 - from Peer Gynt Suite I"
  license = "CC0-1.0"
  source = "Kunkel Brothers 1891, 1893, Best National Music Co. 188?"
  style = "Romantic"
  filename = "anitrasdance.ly"
  maintainer = "Deborah Lowrey"
  maintainerEmail = "drlowrey@karmaresources.com"
  maintainerWeb = "http://www.karmaresources.com/"
  lastupdated = "2014-01-15" %By Francisco Vila, paconet.org@gmail.com

  footer = "Mutopia-2014/02/25-281"
  copyright =  \markup { \override #'(baseline-skip . 0 ) \right-column { \sans \bold \with-url #"http://www.MutopiaProject.org" { \abs-fontsize #9  "Mutopia " \concat { \abs-fontsize #12 \with-color #white \char ##x01C0 \abs-fontsize #9 "Project " } } } \override #'(baseline-skip . 0 ) \center-column { \abs-fontsize #12 \with-color #grey \bold { \char ##x01C0 \char ##x01C0 } } \override #'(baseline-skip . 0 ) \column { \abs-fontsize #8 \sans \concat { " Typeset using " \with-url #"http://www.lilypond.org" "LilyPond" " by " \maintainer " " \char ##x2014 " " \footer } \concat { \concat { \abs-fontsize #8 \sans{ " Placed in the " \with-url #"http://creativecommons.org/licenses/publicdomain" "public domain" " by the typesetter " \char ##x2014 " free to distribute, modify, and perform" } } \abs-fontsize #13 \with-color #white \char ##x01C0 } } }
  tagline = ##f
}


crM = _\markup{\italic "cresc."}
wcrM = _\markup{\whiteout\italic "cresc."}
piucM = _\markup{\italic "più cresc."}
diM = _\markup{\italic "dim."}
wdiM = _\markup{\whiteout\italic "dim."}
\version "2.18.0"

violiniOneStaffSettings = \with {
  midiInstrument ="violin"
  instrumentName = \markup{\center-column {"Violini I" "(con sordini)"}}
  shortInstrumentName ="Vl.I"
}

taggedVioliniOne = \relative c''' {
  \time 3/4
  \key c\major
  \once \override Script #'outside-staff-priority = #100
  \once \override TextScript #'outside-staff-priority = #500

  \tag #'violinioneI {
    e2. \pp\fermata^"divisi"~
    e4
  }

  \tag #'violinioneII {
    gis,2. ~
    gis4
  }

  r\fermata r
  R2.*3
  r4 r e,\p
  % volta (1)
  \repeat volta 2 {
    \acciaccatura { a16 b }
    a8-. gis-. a-. b-.( c-.  d)-.
    e8(  a) e4\tenuto( d16 e d e)
    c8( a'  c,4) b16^\upbow( c b c
    a2) r4
    a8\tenuto\crM ( \( c a4 ) g16 a g a \)
    fis8 \( (  c')  fis,2 \) \tenuto
    f!8\diM\( ( c'  f,4)\tenuto e16 f e f\)
    dis8(  b') dis,2
    b'8-.\pp ais-. fis-. b-. a-. f-.
    b-.\< gis-. e-. b'-. g-. dis-.\!
    b'-.\> fis-. d-. b'-. f-. des-.\!
    b'-. e,-. c-. b'-. dis,-. b-.
    % 2
    \acciaccatura { e16 fis } e4-. r r
    R2.
    e8\<^"pizz."fis g a\! b4^\accent\f
  }
  \alternative {
    { e4^\accent r e,^"arco"\p} { e'4^\accent r r }
  }
  \repeat volta 2 {
    \tag #'violinioneI {
      f!4.\p^"divisi"^"arco"\( (  e8) e(  d)\)
      d4.\( ( e8)\< e(  f)\)\!
      f2.(
      e4) r r
    }

    \tag #'violinioneII {
      d4.\p \( (  c8) c(  b)\)
      b4.\( (  c8)\< c(  d)\)\!
      \override Hairpin.to-barline=##f
      d2.\> ~
      d4\! r r
    }

    r r r8 f8^\accent\downbow(

    d)-. c-.(  b)-. r r4
    r8 d-.^\downbow(  b)-. a-.(  gis)-. r
    R2.

    \tag #'violinioneI {
      bes'4._"divisi"\( (  a8) a(  g)\)
      g4.\<\( (  a8) a(  bes)\)\!
      bes2.(
      a4) r r
    }

    \tag #'violinioneII {
      g4.\( (  f8) f(  e)\)
      e4.\<\( (  f8) f(  g)\)\!
      \override Hairpin.to-barline=##f
      g2. \> ~
      g4\! r r
    }

    r r r8 bes^\accent^\downbow(
    g)-. f-.(  e)-. r r4
    % 3
    r8 g-.^\accent\downbow(  e)-. d-.(  cis)-. r
    R2.*3
    r4 r a\mp
    \acciaccatura { d16 e } d8-. cis-. d-. e-.( fis-.  g)-.
    a\( ( d a4) g16 a g a\)
    fis8( d'  fis,4) e16( fis e fis
    d2) r4

    R2.*2
    r4 r a\pp
    \acciaccatura { d16 e }  d8-. cis-. d-. e-.( f-.  g)-.
    a\( ( d a4) g16 a g a\)
    f8( d'  f,4) e16( f e f
    d2) r4
    r r r8 c\upbow
    \acciaccatura { f16 g }
    f8-. e-. f-. g-.( a-.  bes)-.
    % 4
    c8\( ( f)  c2\)\tenuto
    R2.
    r4 r r8 e,\wcrM
    \acciaccatura { a16 b }
    a8-. gis-. a-. b-.( c-.  d)-.
    e\( (  a)  e2\)\tenuto
    R2.
    r4 r r8 b,\ff
    \acciaccatura { fis'16 g }
    fis8 eis\< fis g a b\!

    c\> \( (  c,)  fis2\)\tenuto\!
    R2.
    r4 r r8 e,8\wdiM
    \acciaccatura { b'16 c }
    b8 ais b c d e
    f^"poco rit."\( (  f,)  b2\)\tenuto

    \tag #'violinioneI {
      r4 r e4\p^\upbow
      \acciaccatura { a16^"a tempo"b }
      a8-. gis-. a-. b-.( c-.  d)-.
      e(  a) e4\tenuto( d16 e d e)
      c8(  e) c4\upbow b16( c b c
      % 5
      a2) r4
    }

    \tag #'violinioneII {
      r4 r e,4\p^\upbow^"divisi"
      \acciaccatura { a16 b } a8-. gis-. a-. b-.( c-.  d)-.
      e(  a) e4\tenuto( d16 e d e)
      c8(  e) c4\upbow b16( c b c
      % 5
      a2) r4
    }

    a'8\downbow^\accent\crM( c a4\tenuto g16 a g a)
    fis8\( (  c')  fis,2\)\tenuto
    f!8^\accent\diM\( (  c') f,4\tenuto( e16 f e f)\)
    dis8\( (  b')  dis,2\)\tenuto
    d!8^\accent\crM\( (  f) d4\tenuto( c16 d c d)\)
    b8\( (  f')  b,2\)\tenuto
    bes8^\accent\diM\( (  f') bes,4\tenuto( a16 bes a bes)\)
    gis8\( (  e')  gis,2\)\tenuto
    e'8-.\pp dis-. b-. e-. d-. bes-.

    e-. cis-. a-. e'-.\< c-. gis-.\!
    e'-.\> b-. g-. e'-.\! ais,-. fis-.
    e'-. a,-. f-. e'-. gis,-. e-.
    \acciaccatura { a16 b }
    a4-. r r
    R2.
    a8\<^"pizz."b c d\! e4\f^\accent
  }
  \alternative {
    {a4^\accent r r}
    {
      a4^\accent r r
      R2.
      % should say "arco" here.
      \tag #'violinioneI {
        \once \override Script #'outside-staff-priority = #100
        \once \override TextScript #'outside-staff-priority = #500
        a2.^"divisi"\pp\fermata ~ a4 r r
      }
      \tag #'violinioneII { c,2. ~ c4 r r }
    }
  }
}



violinioneI =  \keepWithTag #'violinioneI \taggedVioliniOne

violinioneII =  \keepWithTag #'violinioneII \taggedVioliniOne
\version "2.18.0"

violiniTwoStaffSettings = \with {
  midiInstrument = "violin"
  instrumentName = \markup{\center-column {"Violini II" "(con sordini)"}}
  shortInstrumentName = "Vl.II"
}

taggedViolinitwo =  \relative c''' {
  \time 3/4
  \key c\major
  \once \override Script #'outside-staff-priority = #100
  \once \override TextScript #'outside-staff-priority = #500

  \tag #'violinitwoI {
    b2.\pp\fermata^"divisi" ~
    b4
  }

  \tag #'violinitwoII {
    e,2. ~
    e4
  }

  r\fermata r


  \tag #'violinitwoI {
    r c,\p^"pizz." d
    r e f
    r e d
    r c b
  }

  \tag #'violinitwoII {
    r a b
    r c d
    r c b
    r a gis
  }


  % volta (1)
  \repeat volta 2 {
    \grace {s16 s} % to match acciaccatura in violiniI

    \tag #'violinitwoI {

      r4 c d
      r e f
      r e d

      r c e
      r f\crM e
      r dis dis
      r f\diM e
      r dis dis
      b' r b'
      b,\< r b'\!
      b,\> r b'\!
      b, r b'
    }

    \tag #'violinitwoII {
      r4 a,, b
      r c d
      r c b

      r a c
      r c c
      r c c
      r c c
      r b b
      b r b'
      b,\< r b'\!
      b,\> r b'\!
      b, r b'
    }

    % 2
    e,8 dis e\<  fis g a\!
    b\> e b a\! g fis
    e\< fis g a b4^\accent\f
  }

  \alternative {
    { e^\accent r r } { e^\accent r r }
  }

  \repeat volta 2 {
    \override Hairpin.to-barline=##f
    gis,2\p^"arco" ~ gis4-.
    gis2\< ~ gis4-.\!
    gis2.\> ~
    gis4\! r r
    r8 f'8_"pizz." d c b r

    r4 r8 d b a
    gis r r4 r8 b
    gis f e r r4
    cis'2^"arco" ~ cis4-.
    cis2\< ~ cis4-.\!
    cis2.\> ~
    cis4\! r r
    r8 bes'^"pizz." g f e r
    r4 r8 g e d
    % 3
    cis8 r r4 r8 e
    cis bes a r r4

    \tag #'violinitwoI {
      r fis\mp^"divisi" g
      r a b
      r a g
      r fis e
      r fis g
      r a b
      r a g

      r f\pp g
      r a bes
      r a g
      r f e
      r f g
      r a bes
      r a g
      r f f
      r f f
      % 4
      r f f
      r f f
      r a\crM a
      r a a
      r a\piucM a
      r a a
      r a\ff a
      r a a

      r a a
      r a a
      r d,\diM d
      r d d
      r^"poco rit." d d
      r d d
      r^"a tempo" c\p d
      r e f
      r e d
      % 5
      r c c
      r f^\accent\crM e
      r dis dis
      r f\diM e
      r dis dis
      r bes'^\accent\crM a
      r g g
      r bes\diM a
      r gis gis
      e'4 r e'

      e,\< r e'\!
      e,\> r e'\!
      e, r e'
    }

    \tag #'violinitwoII {
      r d,, e
      r fis g
      r fis e
      r d cis
      r d e
      r fis g
      r fis e

      r d e
      r f g
      r f e
      r d cis
      r d e
      r f g
      r f e
      r c c
      r c c
      % 4
      r c c
      r c c
      r e e
      r e e
      r e e
      r e e
      r fis fis
      r fis fis

      r fis fis
      r fis fis
      r b, b
      r b b
      r^"poco rit." b b
      r b b
      r^"a tempo" a b
      r c d
      r c b
      % 5
      r a a
      r c^\accent c
      r c c
      r c c
      r b b
      r f'^\accent f
      r f f
      r f f
      r e e
      e4 r e'

      e,\< r e'\!
      e,\> r e'\!
      e, r e'
    }

    a,8 gis\< a b c d\!
    e\> a e d\! c b
    a\< b c d\! e4\f^\accent
  }
  \alternative {
    { a4^\accent r r }
    {
      a4^\accent r r R2.

      % should say "arco" here.

      \tag #'violinitwoI
      {
        \once \override Script #'outside-staff-priority = #100
        \once \override TextScript #'outside-staff-priority = #500
        %\override TextScript.extra-offset = #'(-10 . -5)
        e2.\pp\fermata
        ^"divisi"
        ~ e4 r r
      }

      \tag #'violinitwoII
      { a,2. ~ a4 r r }

    }
  }
}

violinitwoI = \keepWithTag #'violinitwoI \taggedViolinitwo
violinitwoII = \keepWithTag #'violinitwoII \taggedViolinitwo
\version "2.18.0"

violaOneStaffSettings = \with {
  midiInstrument = "pizzicato strings"
  instrumentName = \markup{\center-column{"Viole I" "(senza sordini)"}}
  shortInstrumentName = "Vla.I"
}

violaTwoStaffSettings = \with {
  midiInstrument = "pizzicato strings"
  instrumentName = \markup{\center-column{"Viole II" "(senza sordini)"}}
  shortInstrumentName = "Vla.II"
}

violeI =  \relative c'' {
  \time 3/4
  \key c\major
  \clef "alto"
  b2.\pp\fermata ~
  b4 r\fermata r
  r e,,\p^"pizz." e
  r e e
  r e e
  r e e
  % volta (1)
  \repeat volta 2 {
    \grace {s16 s} % to match acciaccatura in violiniI
    r4 e e
    r e e
    r e e

    r e a
    r a\crM g
    r fis fis
    r a\diM g
    r fis fis
    b r a'
    gis\< r g\!
    fis\> r f\!
    e r dis
    % 2
    e,8 dis e\< fis g a\!
    b\> e b a\! g fis
    e\< fis g a b4^\accent\f
  }

  \alternative {
    { e^\accent r r } { e^\accent r r }
  }

  \repeat volta 2 {
    r4 d\p e
    r d\< e\!
    r d e
    r d\> e\!
    r8 f d c b r

    r4 r8 d b a
    gis r r4 r8 b
    gis f e r r4
    r g' a
    r g\< a\!
    r g a
    r g\> a\!
    r8 bes g f e r
    r4 r8 g e d
    % 3
    cis8 r r4 r8 e
    cis bes a r r4
    r a\mp a
    r a a
    r a a
    r a a
    r a a
    r a a
    r a a

    r a\pp a
    r a a
    r a a
    r a a
    r a a
    r a a
    r a a
    r a a
    r r r8 c8\upbow^"arco"
    % 4
    \acciaccatura { f16 g } f8 e f g a bes
    c8( f c2)
    R2.
    r4 r r8 e,\wcrM
    \acciaccatura { a16 b } a8 gis a b c d
    e8( a e2)
    R2.
    r4 r r8 b,\upbow\ff

    \acciaccatura { fis'16 g } fis8 eis\< fis g a b\!
    c8\> ( c,\!  fis2)
    R2.
    r4 r r8 e,\wdiM
    \acciaccatura { b'16^"poco rit." c } b8 ais b\< c d e\!
    f\>( f,  b2)\!
    r4^"a tempo" e,\p e
    r e e
    r e e
    % 5
    r e e
    r a^\accent\crM g
    r fis fis
    r a\diM g
    r fis fis
    r d'^\accent\crM c
    r b b
    r d\diM c
    r b b
    e r d'

    cis r\< c\!
    b\> r\! ais
    a r gis
    a,8 gis a\< b c d\!
    e\> a e d c\! b
    a\< b c d\! e4\f^\accent
  }
  \alternative {
    {a4^\accent r r }
    {
      a4^\accent r r R2.
      % should say "arco" here.
      e2.\pp\fermata ~ e4 r r
    }
  }
}



violeII =  \relative c' {
  \time 3/4
  \key c\major
  \clef "alto"
  e2.\pp\fermata ~
  e4 r\fermata r
  r e,^"pizz." e
  r e e
  r e e
  r e e
  % volta (1)
  \repeat volta 2 {
    \grace {s16 s} % to match acciaccatura in violiniI
    r4 e e
    r e e
    r e e

    r e a
    r a\crM g
    r fis fis
    r a\diM g
    r fis fis
    b r f'
    e\< r dis\!
    d\> r cis\!
    c r b
    % 2
    e,8 dis e\< fis g a\!
    b\> e b a\! g fis
    e\< fis g a b4^\accent\f
  }

  \alternative {
    { e^\accent r r } { e^\accent r r }
  }

  \repeat volta 2 {
    r4 gis,\p d'
    r gis,\< d'\!
    r gis, d'
    r gis,\> d'\!
    r8 f d c b r

    r4 r8 d b a
    gis r r4 r8 b
    gis f e r r4
    r cis' g'
    r cis,\< g'\!
    r cis, g'
    r cis,\> g'\!
    r8 bes g f e r
    r4 r8 g e d
    % 3
    cis8 r r4 r8 e
    cis bes a r r4
    r a\mp a
    r a a
    r a a
    r a a
    r a a
    r a a
    r a a

    r a\pp a
    r a a
    r a a
    r a a
    r a a
    r a a
    r a a
    r a a
    r a a
    % 4
    r a a
    r a a
    r c\crM c
    r c c
    r c\piucM c
    r c c
    r e\ff dis
    r e dis

    r e dis
    r e dis
    r a\diM gis
    r a gis
    r^"poco rit." a gis
    r a gis
    r^"a tempo" e\p e
    r e e
    r e e
    % 5
    r e e
    r a^\accent\crM g
    r fis fis
    r a\diM g
    r fis fis
    r d'^\accent\crM c
    r b b
    r d\diM c
    r b b
    e r bes'

    a r\< gis\!
    g\> r\! fis
    f r e
    a,8 gis\< a b c d\!
    e\> a e d\! c b
    a\< b c d\! e4^\accent\f
  }
  \alternative {
    {a4^\accent r r }
    {
      a4^\accent r r R2.
      % should say "arco" here.
      a,2.\pp\fermata ~ a4 r r
    }
  }
}
\version "2.18.0"

violoncelliOneStaffSettings = \with {
  midiInstrument = "pizzicato strings"
  instrumentName = \markup{\center-column{"Violoncelli I" "(senza sordini)"}}
  shortInstrumentName = "Vc. I"
}

violoncelliTwoStaffSettings = \with {
  midiInstrument = "pizzicato strings"
  instrumentName = \markup{\center-column{"Violoncelli II" "(senza sordini)"}}
  shortInstrumentName = "Vc. II"
}

violoncelliI =  \relative c {
  \time 3/4
  \key c\major
  \clef "bass"
  R2.\fermataMarkup
  r4 r\fermata r
  a\p^"pizz." r e'8 e
  a,4 r e'8 e
  a,4 r e'8 e
  a,4 r e'8 e
  % volta (1)
  \repeat volta 2 {
    \grace {s16 s} % to match acciaccatura in violiniI
    a,4 r e'8 e
    a,4 r e'8 e
    a,4 r e'8 e

    a,4 r e'8 e
    a,4\crM r e'8 e
    a,4 r e'8 e
    a,4\diM r e'8 e
    b4 r r
    b'8[-.^"arco"\pp ais-. fis-. b-. a-. f-.]
    b[-.\< gis-. e-. b'-. g-. dis-.\!]
    b'[-.\> fis-. d-. b'-. f-. des-.\!]
    b'[-. e,-. c-. b'-. dis,-. b-.]
    % 2
    \acciaccatura { e16 fis }
    e4-. r r
    R2.
    r4 r4 b'4^\accent\f^\markup{\whiteout "pizz."}
  }

  \alternative {
    { e^\accent r r } { e^\accent r r }
  }

  \repeat volta 2 {
    r4 e,\p gis
    r e\< gis\!
    r e gis
    r e\> gis\!
    r r r8 f'8\downbow^\accent_"arco"(

    d8)-. c-.(  b) r r4
    r8 d8-.^\downbow(  b)-. a-.(  gis) r
    r4 e8^"pizz." d c b
    a4 a' cis
    r a\< cis\!
    r a cis
    r a\> cis\!
    r r r8 bes'^\accent\downbow_"arco" (
    g)-. f-.(  e)-. r r4
    % 3
    r8 g-.^\accent\downbow(  e)-. d-.(  cis) r
    r4 a8^"pizz."\< g f e\!
    d4\mp r a8 a
    d4 r a8 a
    d4 r a8 a
    d4 r r
    d r r
    d r r
    d r r

    d\pp r a8 a
    d4 r a8 a
    d4 r a8 a
    d4 r r
    d r r
    d r r
    d r r
    ees2.^"arco" ~
    ees ~
    % 4
    ees ~
    ees
    fis\crM ~
    fis ~
    fis\piucM ~
    fis
    c'2\ff\>(  b4)\!
    c2\>(  b4)\!

    c2\>(  b4)\!
    c2\>(  b4)\!
    f2\> (  e4)\!
    f2\>(  e4)\!
    f2\>^"poco rit."(  e4)\!
    f2\>(  e4)\!
    r^"a tempo" r e\p
    \acciaccatura { a16 b }
    a8 gis\< a b c d\!
    e\> ( a e4  d)\!
    % 5
    c8( e c2)
    f2^\accent(  e4)
    dis2.\crM
    a'2^\accent\diM(  g4)
    fis2 r4
    bes,2^\accent(  a4)
    gis2.\crM
    d'2^\accent\diM(  c4)
    b2 r4
    e8-.\pp dis-. b-. e-. d-. bes-.

    e-. cis-. a-.\< e'-. c-. gis-.\!
    e'-.\> b-. g-. e'-.\! ais,-. fis-.
    e'-. a,-. f-. e'-. gis,-. e-.
    \acciaccatura { a16  b }
    a4-. r r
    R2.
    r4 r e'4^\accent\f^\markup{\whiteout "pizz."}
  }
  \alternative {
    {a4^\accent r r } {a4^\accent r e,\pp a, r r R2.\fermataMarkup R }
  }
}



violoncelliII =  \relative c {
  \time 3/4
  \key c\major
  \clef "bass"
  R2.\fermataMarkup
  r4 r\fermata r
  a\p^"pizz." r r
  a r r
  a r r
  a r r
  % volta (1)
  \repeat volta 2 {
    \grace {s16 s} % to match acciaccatura in violiniI
    a4 r r
    a r r
    a r r

    a r r
    a\crM r r
    a r r
    a\diM r r
    b r r
    b r b'
    b,\< r b'\!
    b,\> r b'\!
    b, r b'
    % 2
    e,4 r r
    R2.
    r4 r4 b'4\f^\accent
  }

  \alternative {
    { e^\accent r r } { e^\accent r r }
  }

  \repeat volta 2 {
    e,,4\p r b'8 b
    e,4\< r b'8 b\!
    e,4 r b'8 b
    e,4\> r b'8 b\!
    e,4 r r8 f''8^\downbow\accent_"arco"(

    d8)-. c-.(  b) r r4
    r8 d8-.^\downbow(  b)-. a-.(  gis) r
    r4 e8^"pizz." d c b
    a4 a' cis
    r a\< cis\!
    r a cis
    r a\> cis\!
    r r r8 bes'^\accent\downbow_"arco" (
    g-.) f-. (  e)-. r r4
    % 3
    r8 g^\accent\downbow(  e) d(  cis) r
    r4 a8^"pizz."\< g f e\!
    d4\mp r r
    d r r
    d r r
    d r r
    d r r
    d r r
    d r r

    d\pp r r
    d r r
    d r r
    d r r
    d r r
    d r r
    d r r
    ees r r
    ees r r
    % 4
    ees r r
    ees r r
    fis\crM r r
    fis r r
    fis\piucM r r
    fis r r
    b,\ff r fis'8 fis
    b,4 r fis'8 fis

    b,4 r fis'8 fis
    b,4 r b8 b
    e,4\diM r b'8 b
    e,4 r b'8 b
    e,4^"poco rit." r e'8\p e
    e,4 r e'8\p e
    a,4^"a tempo" r e'8 e
    a,4 r e'8 e
    a,4 r e'8 e
    % 5
    a,4 r e'8 e
    a,4\crM r r
    a r r
    a\diM r r
    b r r
    d\crM r r
    d r r
    d\diM r r
    e r r
    e r e'

    e, r\< e'\!
    e,\> r\! e'
    e, r e'
    a, r r
    R2.
    r4 r e\f^\accent
  }
  \alternative {
    {a4^\accent r r } { a4^\accent r e\pp a, r r R2.\fermataMarkup R }
  }
}
\version "2.18.0"

contrabassiStaffSettings = \with {
  midiInstrument = "pizzicato strings"
  instrumentName = "Contrabassi"
  shortInstrumentName = "Cb."
}

contrabassi =  \relative c {
  \time 3/4
  \key c\major
  \clef "bass"
  R2.\fermataMarkup
  r4 r\fermata r
  a\p^"pizz." r r
  a r r
  a r r
  a r r
  % volta (1)
  \repeat volta 2 {
    \grace {s16 s} % to match acciaccatura in violiniI
    a4 r r
    a r r
    a r r

    a r r
    a\crM r r
    a r r
    a\diM r r
    b r r
    b r r
    b\< r r\!
    b\> r r\!
    b r r
    % 2
    e4 r r
    R2.
    r4 r4 b'4^\accent\f
  }

  \alternative {
    { e^\accent r r } { e^\accent r r }
  }

  \repeat volta 2 {
    e,4\p r r
    e\< r r\!
    e r r
    e\> r r\!
    e r r

    R2.*3
    a4 r r
    a\< r r\!
    a r r
    a\> r r\!
    a r r
    R2.*3
    d,4\mp r r
    R2.*2
    d4 r r
    R2.*3

    d4\pp r r
    R2.*2
    d4 r r
    R2.*3
    ees4 r r
    ees r r
    % 4
    ees r r
    ees r r
    fis\crM r r
    fis r r
    fis\piucM r r
    fis r r
    b,\ff r r
    b r r

    b r r
    b r r
    e,\diM r r
    e r r
    e^"poco rit." r r
    e r r
    a\p^"a tempo" r r
    a r r
    a r r
    % 5
    a r r
    a\crM r r
    a r r
    a\diM r r
    b r r
    d\crM r r
    d r r
    d\diM r r
    e r r
    e r r

    e\< r r\!
    e\> r r\!
    e r r
    a r r
    R2.*2
  }
  \alternative {
    {R2. } {r4 r e\pp a, r r R2.\fermataMarkup R }
  }
}
\version "2.18.0"

triangoloStaffSettings = \with {
  midiInstrument = "tinkle bell"
  instrumentName = "Triangolo"
  shortInstrumentName = "Tr."
}

triangolo =  \relative c'' {
  \time 3/4
  \key c\major
  \compressFullBarRests
  c2.:16\p\fermata
  c4 r\fermata r
  R2.*4
  % volta (1)
  \repeat volta 2 {
    \grace {s16 s} % to match acciaccatura in violiniI
    c4\p r r
    R2.
    c4 r r

    R2.
    c4 r r
    R2.
    c4 r r
    R2.
    c4 r r
    c4 r r
    c4 r r
    c4 r r
    % 2
    c4 r r
    R2.*2
  }
  \alternative { {R2.}{R2.} }
  \repeat volta 2 {
    c4 r r
    R2.
    c4 r r
    R2.*5
    c4 r r
    R2.
    c4 r r
    R2.*8
    c4 r r
    R2.
    c4 r r
    R2.*4
    c4 r r
    R2.
    c4 r r
    R2.*15
    R2.^"poco rit." R
    c4\p^"a tempo" r r
    R2.
    c4 r r
    % 5
    R2.
    c4 r r
    R2.
    c4 r r
    R2.
    c4 r r
    R2.
    c4 r r
    R2.
    c4 r r

    c r r
    c r r
    c r r
    c r r
    R2.*2
  }
  \alternative {
    {R2.}
    {
      R2.*2
      c2.:16\fermata c4 r r
    }
  }
}
\version "2.18.0"

#(set-global-staff-size 16)
\include "header.ly"
\include "violiniI.ly"
\include "violiniII.ly"
\include "viole.ly"
\include "violoncelli.ly"
\include "contrabassi.ly"
\include "triangolo.ly"

\score {

  \new StaffGroup <<
    \new Staff \with \violiniOneStaffSettings
    {
      \partcombine \violinioneI \violinioneII
      \bar "|."
    }

    \new Staff \with \violiniTwoStaffSettings
    { \partcombine \violinitwoI \violinitwoII }

    \new Staff \with \violaOneStaffSettings
    { \violeI }

    \new Staff \with \violaTwoStaffSettings
    { \violeII }

    \new Staff \with \violoncelliOneStaffSettings
    { \violoncelliI }

    \new Staff \with \violoncelliTwoStaffSettings
    { \violoncelliII }

    \new Staff \with \contrabassiStaffSettings
    {
      \transposition c
      \contrabassi
    }

    \new Staff \with \triangoloStaffSettings
    { \triangolo }
  >>

  \layout {

    indent = 3 \cm
    short-indent = 1.5 \cm
    \context {
      \Score
      soloText = "I."
      soloIIText = "II."
    }
  }

  \midi {
    \tempo 4 = 160
  }
}
