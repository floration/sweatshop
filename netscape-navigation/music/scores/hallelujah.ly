\version "2.19.15"

\header {

  title = "Hallelujah Chorus from Messiah"
  composer = "Handel"
  piece = "Allegro"
  opus = "HWV 56"
  mutopiacomposer = "HandelGF"
  mutopiainstrument = "Voice (SATB), Orchestra: Strings (Violins, Viola, Cello, Bass), Oboes, Bassoons, Trumpet, Timpani"
  date = "1741/Sep/06"
  source = "Unknown"
  style = "Baroque"
  license = "CC0-1.0"
  maintainer = "Joshua Koo"
  maintainerEmail = "joshuakoo@myrealbox.com"

  footer = "Mutopia-2015/01/17-459"
  copyright =  \markup { \override #'(baseline-skip . 0 ) \right-column { \sans \bold \with-url #"http://www.MutopiaProject.org" { \abs-fontsize #9  "Mutopia " \concat { \abs-fontsize #12 \with-color #white \char ##x01C0 \abs-fontsize #9 "Project " } } } \override #'(baseline-skip . 0 ) \center-column { \abs-fontsize #11.9 \with-color #grey \bold { \char ##x01C0 \char ##x01C0 } } \override #'(baseline-skip . 0 ) \column { \abs-fontsize #8 \sans \concat { " Typeset using " \with-url #"http://www.lilypond.org" "LilyPond" " by " \maintainer " " \char ##x2014 " " \footer } \concat { \concat { \abs-fontsize #8 \sans{ " Placed in the " \with-url #"http://creativecommons.org/licenses/publicdomain" "public domain" " by the typesetter " \char ##x2014 " free to distribute, modify, and perform" } } \abs-fontsize #13 \with-color #white \char ##x01C0 } } }
  tagline = ##f
}

\layout {
  %line-width = 160 \mm %I need to do something to fit the pages correctly...

}
%{
\header {
       title = "Hallelujah Chorus from Messiah"
       composer = "Handel"
       tagline = "2004 JSM Orchestra"
       meter = "Allegro"
       subtitle = "Arranged to play on JSM's 40th anniversary"
 }
%}
% functions
fb = \markup { \bracket { \dynamic "f" } }

%{
These files were done during the month of June, 2004.
The notes are input in other formats first then converted,
first from nwc to mid then to ly.
Then touch ups have to be added.
I did all these so they can be printed out nicely,
to be played during the 40th aniversary for my church I'm in, Jesus Saves Mission.
Like Bach said, "For the Greater Glory of God", I hope I give all glory to God too.
Thank God that I can play this great piece of music,
and for giving me this opporunity I can share with others what I have.

by Joshua Koo (joshuakoo@myrealbox.com)
%}
\version "2.19.15"

% Note - Character set converted to UTF-8 for source repository consistency
% For correct compilation with LilyPond 2.2 this change may need to be reverted

\include "header.ly"

SopNotes = \relative c {

  \autoBeamOff
  \key d \major
  \time 4/4

  %-\fb
  R1 |
  R1*2 |
  d''4. a8 b a r4 |
  % 5
  d4. a8 b a r8 d16 d |
  % 6
  d8 d r8 d16 d d8 d r8 d |
  % 7
  cis( d4) cis8 d4 r |
  % 8
  e4. a,8 fis' e r4 |
  % 9
  e4. a,8 fis' e r8 e16 e |
  % 10
  fis8 e r8 e16 e fis8 e r8 e |
  % 11
  fis[ e] d4 cis4 r |
  % 12
  a2 b4 cis4 |
  % 13
  d8 d, d'4. d8 cis4 |
  % 14
  b2 a4 r8 e'16 e |
  % 15
  d8 cis r8 e16 e d8 cis r8 e16 e |
  % 16
  fis8 e r8 e16 e fis8 e r4 | R1 | R1 | r2 r4 r8 d16 d |
  % 20
  d8 d r8 d16 d d8 d r8 d16 d |
  % 21
  d8 d r8 d16 d d8 d r4 |
  % 22
  d2 e4 fis4 |
  % 23
  g8 g, g'4. g8 fis4 |
  % 24
  e2 d4 r8 d16 d |
  % 25
  cis8 a r8 cis16 cis d8 d16 d e8 e |
  % 26
  a,4 r8 d16 cis b8 b r8 e |
  % 27
  d[ cis] d[ e16 d] cis8 cis16 cis e8 cis |
  % 28
  r8 a16 a d8 a r8 cis16 cis e8 cis |
  % 29
  r8 a16 a fis'8 d r8 cis16 cis d8 a |
  % 30
  r8 b16 b e8 e r8 cis16 cis d8 d16 d |
  % 31
  d4 cis4 d4 d4 |
  % 32
  d4 d4 d2 | r r4 a4 |
  % 34
  a4 g4 fis4 e8.[ d16] |
  % 35
  d1 | r2 fis4 e8.[ d16] |
  % 37
  d2. fis'4 |
  % 38
  e4 d4 d4 cis4 |
  % 39
  d4. cis8 d4 d4 |
  % 40
  cis4. a8 b4 cis4 |
  % 41
  d2 r |
  R1 * 6 |
  r2 r4 d4 |
  % 49
  a'4 cis,4 fis4 a,4 |
  % 50
  d4 cis8 b cis4( b8.[ a16]) |
  % 51
  a2 a4 a4 |
  % 52
  a1 ~| a  |r4 a4 a4 a4 |
  % 55
  a1 ~ | a |r 2 d4 d4 |
  % 58
  d1 ~ |d1 ~ |d4 d4 e4 e4 |
  % 61
  e1 ~ | e~ | e2 fis4 fis4 |
  % 64
  fis1 ~ | fis ~| fis4. fis8 g4 g4 |
  % 67
  g1 ~|  g4. g8 fis[ e] fis[ g] |
  % 69
  e2 r8 cis8 d e |
  % 70
  a,4 r4 r2 | r2 r4 a4 |
  % 72
  d4 fis,4 b4 d,4 |
  % 73
  g4 fis8 e fis4( e8.[ d16]) |
  % 74
  d2 r2 | r4 r8 d'8 g fis r8 d |
  % 76
  g fis r4 r2 | r4 r8 d16 d g8 fis r8 d16 d |
  % 78
  g8 fis r8 a, a4 d4 |
  % 79
  fis4 d4 d4 a8 a |
  % 80
  cis4 d8 d d4( cis4) |
  % 81
  d4 r a4 a4 |
  % 82
  d4 r8 a8 a4 a4 |
  % 83
  d4 r a4 a4 |
  % 84
  d4 r8 a8 a4 a4 |
  % 85
  d4 r4 r a4 |
  % 86
  d4 fis4 b,4 d4 |
  % 87
  g4 fis8 e e2 |
  % 88
  d4 r d4 d4 |
  % 89
  d4 r8 d8 d4 d4 |
  % 90
  d4 r8 d16 d d8 d r8 d16 d |
  % 91
  d8 d r8 d16 d d8 d r8 d16 d |
  % 92
  d8 d r2 d4 |
  % 93
  d2. d4 |
  % 94
  d1-\fermata \bar "|."
}

SopLyrics = \lyricmode {
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  The king -- dom of this world is be -- come
  the king -- dom of our Lord and of His Christ, and of His Christ.
  And He shall reign for -- ev -- er and ev -- er.
  King of Kings, __ and Lord of Lords. __
  King of Kings, __ and Lord of Lords. __
  King of Kings, __ and Lord of Lords, __ and Lord of Lords.
  And He shall reign,
  and He shall reign for -- ev -- er and ev -- er, for -- ev -- er and ev -- er.
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  And He shall reign for -- ev -- er, for -- ev -- er and ev -- er.
  King of Kings, and Lord of Lords.
  King of Kings, and Lord of Lords.
  And He shall reign for -- ev -- er and ev -- er.
  King of Kings, and Lord of Lords.
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!

}

SopGermanLyrics = \lyricmode {
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,

  %15
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  %20
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,


  %25
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja!

  %34
  Das Kö -- nig -- reich der Welt
  ist fort -- an
  das Kö -- nig -- reich des Herrn
  und sei -- nes Christ,
  und sei -- nes Christ,

  %49
  und er re -- giert auf im -- mer und e -- wig,

  Herr der Herrn, __
  der Wel -- ten Gott, __
  Herr der Herrn, __
  der Wel -- ten Gott, __
  Herr der Herrn, __
  der Wel -- ten Gott, __
  der Wel -- ten Gott,
  und er reg -- giert,

  %78
  und er re -- giert auf im -- mer und e -- wig,
  auf im -- mer und e -- wig,

  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  und er re -- giert
  auf e -- wig, auf im -- mer und e -- wig,


  %81
  Herr der Herrn,
  der Wel -- ten Gott,
  Herr der Herrn,
  der Wel -- ten Gott,

  %85
  und er re -- giert
  auf im -- mer und e -- wig,

  Herr der Herrn,
  der Wel -- ten Gott,
  %90
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja!

  %{
	Translate::
	Hal -- le -- lu -- jah! => Hal -- le -- lu -- ja,
	And Lord of Lords! => der Wel-ten Gott,
	King of Kings! => Herr der Herrn,
	For e -- ver and e -- ver! => auf im -- mer und e -- wig
	And He shall reign, => und er re -- giert
For the Lord God om -- ni -- po -- tent reign -- eth, => denn Gott der Herr re -- gie -- ret all -- mäch -- tig,
	The king -- dom of this -- earth, ==> Das Kö -- nig -- reich der Welt
	Is be -- come. ==> ist fort -- an das
	The king -- dom of our Lord,=> Kö -- nig -- reich des Herrn
	And of His Christ, and of His Christ! => und seines Christ, und seines Christ
  %}
}

Soprano = <<

  \context Voice = Sop \SopNotes
  \new Lyrics  \lyricsto Sop  {  \SopLyrics }
  \new Lyrics  \lyricsto Sop  { \SopGermanLyrics } %\set stanza = "German"
>>
\version "2.19.15"

% Note - Character set converted to UTF-8 for source repository consistency
% For correct compilation with LilyPond 2.2 this change may need to be reverted

\include "header.ly"


AltoNotes = \relative c'' {

  \autoBeamOff
  \key d \major

  \time 4/4


  R1*3 |
  a4. a8 g fis r4 |
  % 5
  a4. a8 g fis r8 a16 a |
  % 6
  b8 a r8 a16 a b8 a r8 a |
  % 7
  g([ fis] e) e fis4 r |
  % 8
  a4. a8 a a r4 |
  % 9
  a4. a8 a a r8 a16 a |
  % 10
  a8 a r8 a16 a a8 a r8 a |
  % 11
  a4. gis8 a4 r |
  % 12
  a2 b,4 cis4 |
  % 13
  d8 d d4. d8 cis4 |
  % 14
  b2 a4 r8 a'16 a |
  % 15
  a8 a r8 a16 a a8 a r8 a16 a |
  % 16
  a8 a r8 a16 a a8 a r4 |
  % 17
  d,2 e4 fis4 |
  % 18
  g8 g, g'4. g8 fis4 |
  % 19
  e2 d4 r8 a'16 a |
  % 20
  b8 a r8 a16 a b8 a r8 a16 a |
  % 21
  b8 a r8 a16 a b8 a r4 |
  r1 |
  r2 r4 r8 a16 a |
  % 24
  g8 e16 e a8 a a a16 a fis8 d |
  % 25
  r8 e16 d cis8 a r8 g'16[ fis] e8 a16 g |
  % 26
  fis4 r8 b16 a gis8 e a4 ~|
  % 27
  a4 gis4 a4 r8 e16 e |
  % 28
  a8 fis r8 fis16 fis e8 cis r4 |
  % 29
  d2 e4 fis4 |
  % 30
  g8 g, g'4. g8 fis4 |
  % 31
  e2 d8 a'16 a fis8 d |
  % 32
  r8 b' b b a2 |
  r2 r4 fis4 |
  % 34
  e4 d4 d4 cis4 |
  % 35
  d1 |
  r4 d2 cis4 |
  % 37
  d2. a'4 |
  % 38
  a4 d,4 fis4 e8.[ d16] |
  % 39
  d4. e8 fis4 gis4 |
  % 40
  a4. a8 g4 g4 |
  % 41
  a2 r |
  R1*4 |
  r4 a4 d4 fis,4 |
  % 47
  b4 d,4 g4 fis8 e |
  % 48
  fis4( e8.[ d16]) d8 a' fis d |
  % 49
  r8 e a e r4 r8 cis8 |
  % 50
  d[ b'] a2 gis4 |
  % 51
  a4 e4 a4 a4 |
  % 52
  a1 ~ |a  |
  r4 a4 a4 a4 |
  % 55
  a1 ~ | a~ | a2 r |
  r4 r8 a8 b a r8 a |
  % 59
  b a r8 a16 a b8 a r8 a16 a |
  % 60
  b8 a r4 r2 | r4 r8 e8 a gis r8 e |
  % 62
  a gis r8 e16 e a8 gis r8 e16 e |
  % 63
  a8 gis r4 r2 | r4 r8 fis8 b ais r8 fis |
  % 65
  b ais r8 fis16 fis b8 ais r8 fis16 fis |
  % 66
  b4 fis4 r2 |
  r2 b4 b4 |
  % 68
  a4. a8 a4 a4 |
  % 69
  a2 r |
  r r8 fis8 gis a |
  % 71
  d,([ cis] d[ e16 d] cis8) d a' g |
  % 72
  fis4.( e8 d4.) d8 |
  % 73
  d[ cis] d d d4( cis4) |
  % 74
  d2 d4 d4 |
  % 75
  d4 r8 a' b a r8 a |
  % 76
  b a r8 d, d4 d4 |
  % 77
  d4 r8 a'16 a b8 a r8 a16 a |
  % 78
  b8 a r4 r a4 |
  % 79
  d4 fis,4 b4 d,4 |
  % 80
  g4 fis8 e e2 |
  % 81
  fis4 r fis4 fis8.[ g16] |
  % 82
  a4 r8 fis8 fis4 fis8.[ g16] |
  % 83
  a4 r fis4 fis4 |
  % 84
  a4 r8 fis8 fis4 fis8.[ g16] |
  % 85
  a4 r r  fis4 |
  % 86
  fis4 fis4 d4 a'4 |
  % 87
  e4 a8 a a2 |
  % 88
  a4 r8 a b a r8 a |
  % 89
  b a r8 a b a r8 a |
  % 90
  b a r8 a16 a b8 a r8 a16 a |
  % 91
  b8 a r8 a16 a b8 a r8 a16 a |
  % 92
  b8 a r4 r4  fis4 |
  % 93
  g2. g4 |
  % 94
  fis1-\fermata \bar "|."
}


AltoLyrics = \lyricmode {

  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  The king -- dom of this world is be -- come
  the king -- dom of our Lord and of His Christ, and of His Christ.
  And He shall reign for -- ev -- er and ev -- er,
  for -- ev -- er and ev -- er, for -- ev -- er and ev -- er.
  Herr der Herrn, 	der Wel -- ten Gott,
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Herr der Herrn, 	der Wel -- ten Gott,
  And He shall reign,
  and He shall reign for -- ev -- er and ev -- er.
  King of Kings, for -- ev -- er and ev -- er, and Lord of Lords.
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  And He shall reign for -- ev -- er and ev -- er.
  Herr der Herrn, 	der Wel -- ten Gott,
  Herr der Herrn, 	der Wel -- ten Gott,
  And He shall reign for -- ev -- er and ev -- er, for -- ev -- er and ev -- er, for -- ev -- er and ev -- er.
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!

}


AltoGermanLyrics = \lyricmode {

  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Das Kö -- nig -- reich der Welt ist fort -- an
  das Kö -- nig -- reich des Herrn und sei -- nes Christ, und sei -- nes Christ,
  And He shall reign auf e -- wig und e -- wig,
  auf e -- wig und e -- wig, auf e -- wig und e -- wig,
  Herr der Herrn, der Wel -- ten Gott,
  auf e -- wig und e -- wig, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  auf e -- wig und e -- wig, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  auf e -- wig und e -- wig, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Herr der Herrn, der Wel -- ten Gott,
  und er re -- giert
  und er re -- giert auf im -- mer und e -- wig,
  Herr der Herrn, auf im -- mer und e -- wig, der Wel -- ten Gott,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  und er re -- giert auf im -- mer und e -- wig,
  Herr der Herrn, der Wel -- ten Gott,
  Herr der Herrn, der Wel -- ten __ Gott,
  und er re -- giert auf im -- mer und e -- wig, auf im -- mer und e -- wig, auf im -- mer and w -- eig
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!

}

Alto = <<

  \context Voice = Alto \AltoNotes
  \new Lyrics  \lyricsto Alto  {  \AltoLyrics } %\set stanza = "English"
  \new Lyrics  \lyricsto Alto  { \AltoGermanLyrics } %\set stanza = "German"
>>
\version "2.19.15"

% Note - Character set converted to UTF-8 for source repository consistency
% For correct compilation with LilyPond 2.2 this change may need to be reverted

\include "header.ly"

TenorNotes = \relative c {

  \clef "violin_8"
  \autoBeamOff
  \key d \major

  \time 4/4


  R1*3 |
  fis'4. d8 d d r4 |
  % 5
  fis4. d8 d d r8 d16 d |
  % 6
  g8 fis r8 d16 d g8 fis r8 d |
  % 7
  e( a,4) a8 a4 r |
  % 8
  cis4. e8 d cis r4 |
  % 9
  cis4. e8 d cis r8 e16 e |
  % 10
  d8 cis r8 e16 e d8 cis r8 e |
  % 11
  d([ e] fis) d e4 r |
  % 12
  a,2 b4 cis4 |
  % 13
  d8 d, d'4. d8 cis4 |
  % 14
  b2 a4 r8 a16 a |
  % 15
  fis'8 e r8 e16 e fis8 e r8 e16 e |
  % 16
  d8 cis r8 e16 e d8 cis r4 |
  % 17
  d2 e4 fis4 |
  % 18
  g8 g, g4. g8 fis4 |
  % 19
  e2 d4 r8 d'16 d |
  % 20
  g8 fis r8 d16 d g8 fis r8 d16 d |
  % 21
  g8 fis r8 d16 d g8 fis r4 |
  r4 r8 d16 d cis8 a r8 d16 d |
  % 23
  b8 b r8 e16 e cis8 a16 a d4~ |
  % 24
  d4 cis4 d8 fis16 fis a8 fis |
  % 25
  a,2 b4 cis4 |
  % 26
  d8 d, d'4. d8 cis4 |
  % 27
  b2 a8 e'16 e cis8 a |
  % 28
  r8 d16 d fis8 d r8 e16 e cis8 a |
  % 29
  d2 e4 fis4 |
  % 30
  g8 g, g'4. g8 fis4 |
  % 31
  e2 d4. fis8 |
  % 32
  g4. g8 fis2 |
  r2 r4 d |
  % 34
  a4 d,4 a'4. a8 |
  % 35
  a1 | r2 a4 g8.[ fis16] |
  % 37
  fis2. d'4 |
  % 38
  e4 g4 a,4. a8 |
  % 39
  a4. g8 a4 d4 |
  % 40
  e4. d8 d4 e4 |
  % 41
  fis2 r |
  r1  |
  r2 r4 d |
  % 44
  a'4 cis,4 fis4 a,4 |
  % 45
  d4 cis8 b cis4( b8.[ a16]) |
  % 46
  a4 r4 r8 a8 d d |
  % 47
  d4 r8 b8[ e] cis d d |
  % 48
  d4( cis4) d4 r |
  r2 r8 d8 cis a |
  % 50
  fis'( e4) fis8 e e r8 e |
  % 51
  e4 cis4 r2 |
  r4 r8 e8 fis e r8 e |
  % 53
  fis e r8 e16 e fis8 e r8 e16 e |
  % 54
  fis8 e r4 r2 | r4 r8 e8 fis e r8 e |
  % 56
  fis e r8 e16 e fis8 e r8 e16 e |
  % 57
  fis8 e r4 r2 | r4 r8 d8 g fis r8 d |
  % 59
  g fis r8 d16 d g8 fis r8 d16 d |
  % 60
  g8 fis r4 r2 | r4 r8 b,8 cis b r8 b |
  % 62
  cis b r8 b16 b cis8 b r8 b16 b |
  % 63
  cis8 b r4 r2 | r4 r8 cis8 d cis r8 cis |
  % 65
  d cis r8 cis16 cis d8 cis r8 cis16 cis |
  % 66
  d4 d4 r2 |
  r d4 d4 |
  % 68
  e4. e8 d[ cis] d[ e] |
  % 69
  cis2 r2 |
  r8 a b cis fis, a a4~ |
  a gis4 a4 r4 |
  r8 a8 d cis b4. a8 |
  % 73
  g4 a8 b a2 |
  % 74
  a2 d4 d4 |
  % 75
  d1 ~ |
  d4. d8 d4 d4 |
  % 77
  d1 ~ |
  d4 r8 fis fis4 d4 |
  % 79
  d4 d4 b4 a8 a |
  % 80
  g4 a8 a a2 |
  % 81
  a4 r d4 d8.[ e16] |
  % 82
  fis4 r8 d8 d4 d8.[ e16] |
  % 83
  fis4 r d4 d4 |
  % 84
  fis4 r8 d8 d4 d8.[ e16] |
  % 85
  fis4 r  r d4 |
  % 86
  d4 a4 b4 a4 |
  % 87
  cis4 d8 d d4( cis4) |
  % 88
  fis4 r8 d g fis r8 d |
  % 89
  g fis r8 d g fis r8 d |
  % 90
  g fis r8 d16 d g8 fis r8 d16 d |
  % 91
  g8 fis r8 d16 d g8 fis r8 d16 d |
  % 92
  g8 fis r4 r a,4 |
  % 93
  b2. b4 |
  % 94
  a1-\fermata \bar "|."
}

TenorLyrics = \lyricmode {
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah!
  The king -- dom of this world is be -- come
  the king -- dom of our Lord and of His Christ, and of His Christ.
  And He shall reign for -- ev -- er and ev -- er.
  And He shall reign for -- ev -- er and ev -- er.
  And He shall reign for -- ev -- er and ev -- er.
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  King of Kings, and Lord of Lords.
  And He shall reign,
  and He __ shall reign,
  and He shall reign for -- ev -- er and ev -- er.
  King of Kings, __ and Lord of Lords. __
  And He shall reign for -- ev -- er, for -- ev -- er and ev -- er.
  King of __ Kings, and Lord of __ Lords.
  King of Kings, and Lord of __ Lords.
  And He shall reign for -- ev -- er and ev -- er, for -- ev -- er and ev -- er, for -- ev -- er and ev -- er.
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!

}

TenorGermanLyrics = \lyricmode {
  %4
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja,

  %12
  denn Gott der Herr reg -- gie -- ret all --  mäch -- tig,

  %14
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  %17
  denn Gott der Herr reg -- gie -- ret all --  mäch -- tig,
  %20
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja,

  %21
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  %25
  denn Gott der Herr reg -- gie -- ret all --  mäch -- tig,
  %27
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,  Hal -- le -- lu -- ja,
  %30
  denn Gott der Herr reg -- gie -- ret all --  mäch -- tig,
  %32
  Hal -- le -- lu -- ja!

  %34
  Das Kö -- nig -- reich der Welt ist fort -- an das Kö -- nig -- reich des Herrn und sei -- nes Christ, und sei -- nes Christ,

  %43
  und er re -- giert auf im -- mer und e -- wig, und er re -- giert auf im -- mer und e -- wig,
  %49
  und er re -- giert auf im -- mer und e -- wig, auf im -- mer und e -- wig,
  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  %60
  auf im -- mer und e -- wig, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  auf im -- mer und e -- wig, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  auf im -- mer und e -- wig, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  %64
  auf im -- mer und e -- wig, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,

  %67
  Herr der Herrn, der Wel -- ten Gott,
  %70
  und er re -- giert, und er __ re -- giert, und er re -- giert, auf im -- mer und e -- wig,

  %74
  Herr der Herrn, __ der Wel -- ten Gott, __
  %79
  und er re -- giert auf e -- wig, auf im -- mer und e -- wig,

  Herr der __ Herrn,  der Wel -- ten __ Gott,
  Herr der __ Herrn,  der Wel -- ten __ Gott,

  %85
  und er re -- giert auf im -- mer und e -- wig,
  auf im -- mer und e -- wif, auf im -- mer und e -- wif,

  Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja, Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja!



}
Tenor = <<

  \context Voice = Tenor \TenorNotes
  \new Lyrics  \lyricsto Tenor  {  \TenorLyrics } %\set stanza = "English"
  \new Lyrics  \lyricsto Tenor  { \TenorGermanLyrics } %\set stanza = "German"
>>
\version "2.19.15"
% Note - Character set converted to UTF-8 for source repository consistency
% For correct compilation with LilyPond 2.2 this change may need to be reverted

\include "header.ly"


BassNotes = \relative c {

  \autoBeamOff
  \key d \major
  \time 4/4
  \clef bass

  R1*3 |
  d4. fis8 g d r4 |
  % 5
  d4. fis8 g d r8 fis16 fis |
  % 6
  g8 d r8 fis16 fis g8 d r8 fis |
  % 7
  e([ d] a') a d,4 r |
  % 8
  a'4. cis8 d a r4 |
  % 9
  a4. cis8 d a r8 cis16 cis |
  % 10
  d8 a r8 cis16 cis d8 a r8 cis |
  % 11
  d[ cis] b4 a4 r |
  % 12
  a2 b4 cis4 |
  % 13
  d8 d, d'4. d8 cis4 |
  % 14
  b2 a4 r8 cis16 cis |
  % 15
  d8 a r8 cis16 cis d8 a r8 cis16 cis |
  % 16
  d8 a r8 cis16 cis d8 a r4 |
  % 17
  d,2 e4 fis4 |
  % 18
  g8 g, g'4. g8 fis4 |
  % 19
  e2 d4 r8 fis16 fis |
  % 20
  g8 d r8 fis16 fis g8 d r8 fis16 fis |
  % 21
  g8 d r8 fis16 fis g8 d r4 |
  R1 * 2 | r4 r8 a'16 a fis8 d r4 |
  % 25
  a'2 b4 cis4 |
  % 26
  d8 d, d'4. d8 cis4 |
  % 27
  b2 a4 r8 a16 a |
  % 28
  fis8 d r8 d'16 d cis8 a r4 |
  r4 r8 d16 d cis8 a r8 d16 d |
  % 30
  b8 g r8 e16 e a8 a r8 b16 b |
  % 31
  g8 e16 e a8. g16 fis4 r8 d'16 d |
  % 32
  b8 g16 g b8 cis d2 |
  r2 r4 d,4 |
  % 34
  cis4 b4 a4 g'8.[ fis16] |
  % 35
  fis1 |
  r2 a,4. a8 |
  % 37
  d2. d'4 |
  % 38
  cis4 b4 a4 g8.[ fis16] |
  % 39
  fis4. e8 d4 b'4 |
  % 40
  a4. fis8 g4 e4 |
  % 41
  d4. a'8 d4 fis,4 |
  % 42
  b4 d,4 g4 fis8 e |
  % 43
  e2 d4 r |
  r4 r8 a'8 d d, r8 fis |
  % 45
  b[ gis] a4 r8 e8 d e |
  % 46
  cis a' g a fis4 r8 fis8 |
  % 47
  g d r4 r r8 g |
  % 48
  a a, r8 a' fis d r8 d' |
  % 49
  cis a r8 cis d d, r8 fis |
  % 50
  b[ gis] a d, e e r8 e |
  % 51
  cis4 a4 r2 |
  r4 r8 cis'8 d a r8 cis |
  % 53
  d a r8 cis16 cis d8 a r8 cis16 cis |
  % 54
  d8 a r4 r2 | r4 r8 cis8 d a r8 cis |
  % 56
  d a r8 cis16 cis d8 a r8 cis16 cis |
  % 57
  d8 a r4 r2 | r4 r8 fis8 g d r8 fis |
  % 59
  g d r8 fis16 fis g8 d r8 fis16 fis |
  % 60
  g8 d r4 r2 | r4 r8 gis8 a e r8 gis |
  % 62
  a e r8 gis16 gis a8 e r8 gis16 gis |
  % 63
  a8 e r4 r2 | r4 r8 ais8 b fis r8 ais |
  % 65
  b fis r8 ais16 ais b8 fis r8 ais16 ais |
  % 66
  b4 b, r2 |
  r2 b'4 b4 |
  % 68
  cis4. cis8 d4 d,4 |
  % 69
  a'4. a,8 a'4 cis,4 |
  % 70
  fis4 a,4 d4 cis8 cis |
  % 71
  b2 a4 r4 |
  r2 r8 d8 g fis |
  % 73
  e4 fis8[ g] a4 g8 a |
  % 74
  fis4 d4 d'4 d4 |
  % 75
  d4 r8 fis, g d r8 fis |
  % 76
  g d r8 d' d4 d4 |
  % 77
  d4 r8 fis,16 fis g8 d r8 fis16 fis |
  % 78
  g8 d r8 d d'4 fis,4 |
  % 79
  b4 d,4 g4 fis8 fis |
  % 80
  e4 d8 d a'2 |
  % 81
  d,4 r d4 d4 |
  % 82
  d'4 r8 d,8 d4 d4 |
  % 83
  d'4 r d,4 d4 |
  % 84
  d'4 r8 d,8 d4 d4 |
  % 85
  d'4 r8 d,8 d'4 fis,4 |
  % 86
  b4 d,4 g4 fis8 fis |
  % 87
  e4 d8 d a'2 |
  % 88
  d,4 r8 fis g d r8 fis |
  % 89
  g d r8 fis g d r8 fis |
  % 90
  g d r8 fis16 fis g8 d r8 fis16 fis |
  % 91
  g8 d r8 fis16 fis g8 d r8 fis16 fis |
  % 92
  g8 d r4 r d4 |
  % 93
  g2. g4 |
  % 94
  d1-\fermata \bar "|."
}

BassLyrics = \lyricmode {
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!
  For the Lord God Om -- ni -- po -- tent reign -- eth!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!
  The king -- dom of this world is be -- come
  the king -- dom of our Lord and of His Christ, and of His Christ.
  And He shall reign for -- ev -- er and ev -- er, for -- ev -- er and ev -- er.
  And He shall reign, and He shall reign for -- ev -- er, for -- ev -- er, for -- ev -- er,
  for -- ev -- er and ev -- er,
  for -- ev -- er, for -- ev -- er and ev -- er.
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  For -- ev -- er and ev -- er. Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  King of Kings, and Lord of Lords.
  And He shall reign for -- ev -- er and ev -- er.
  And He shall reign for -- ev -- er and ev -- er.
  King of Kings, for -- ev -- er and ev -- er, and Lord of Lords.
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  And He shall reign for -- ev -- er, for -- ev -- er and ev -- er.
  King of Kings, and Lord of Lords.
  King of Kings, and Lord of Lords.
  And He shall reign for -- ev -- er, for -- ev -- er and ev -- er,
  for -- ev -- er and ev -- er, for -- ev -- er and ev -- er.
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah! Hal -- le -- lu -- jah! Hal -- le -- lu -- jah!

}

BassGermanLyrics = \lyricmode {
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,


  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,

  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,


  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,

  Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah!

  %25
  denn Gott der Herr re -- gie -- ret all -- mäch -- tig,
  Hal -- le -- lu -- jah, hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah, hal -- le -- lu -- jah, hal -- le -- lu -- jah, hal -- le -- lu -- jah, hal -- le -- lu -- jah!
  Hal -- le -- lu -- jah, hal -- le -- lu -- jah!

  %33
  Das Kö -- nig -- reich der Welt
  ist fort -- an
  das Kö -- nig -- reich des Herrn
  und sei -- nes Christ,
  und sei -- nes Christ,
  und er re -- giert auf im -- mer und e -- wig,


  auf im -- mer und e -- wig,
  %45
  und er re -- giert, und er re -- giert
  auf e -- wig, auf im -- mer und e -- wig,
  auf im -- mer und e -- wig,
  auf e -- wig, auf im -- mer und e -- wig,

  auf e -- wig
  und e -- wig,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  %58
  auf e -- wig
  und e -- wig,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  %61
  auf e -- wig
  und e -- wig,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  %64
  auf e -- wig
  und e -- wig,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  auf e -- wig
  und e -- wig,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  Herr der Herrn,
  der Wel -- ten Gott,

  und er re -- giert
  auf im -- mer und e -- wig,


  und er re -- giert
  auf im -- mer und e -- wig,

  Herr der Herrn,
  auf e -- wig
  und e -- wig

  der Wel -- ten Gott,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,

  und er re -- giert auf e -- wig, auf im -- mer und e -- wig,

  Herr der Herrn,
  der Wel -- ten Gott,
  Herr der Herrn,
  der Wel -- ten Gott,

  und er re -- giert
  auf e -- wig,
  auf im -- mer und e -- wig,

  auf e -- wig
  und e -- wig
  auf e -- wig
  und e -- wig
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja,
  Hal -- le -- lu -- ja!
  Hal -- le -- lu -- ja!
}

Bass = <<

  \context Voice = Bass \BassNotes
  \new Lyrics  \lyricsto Bass  {  \BassLyrics } %\set stanza = "English"
  \new Lyrics  \lyricsto Bass  { \BassGermanLyrics } %\set stanza = "German"
>>
\version "2.19.15"
\include "header.ly"

oboeNotes =  \relative c'' {

  \key d \major
  \time 4/4

  %\markup { \huge { Allegro} }
  R1*3 |
  % 4
  d4. \f a8 b a r4|
  % 5
  d4. a8 b a r8 d16 d |
  % 6
  d8 d r d16 d d8 d r8 d |
  % 7
  cis d4 cis8 d4 r |
  % 8
  e4. a,8 fis' e r4 |
  % 9
  e4. a,8 fis' e r8 e16 e |
  % 10
  fis8 e r e16 e fis8 e r8 e |
  % 11
  fis e d4 cis4 r |
  % 12
  a2 b4 cis4|
  % 13
  d8 d, d'4. d8 cis4 |
  % 14
  b2 a4 r8 e'16 e |
  % 15
  d8 cis r e16 e d8 cis r8 e16 e |
  % 16
  fis8 e r8 e16 e fis8 e r4 |
  R1*2 |
  r2 r4 r8 d16 d |
  % 20
  d8 d r8 d16 d d8 d r8 d16 d |
  % 21
  d8 d r8 d16 d d8 d r4 |
  % 22
  d2 e4 fis4 |
  % 23
  g8 g, g'4. g8 fis4 |
  % 24
  e2 d4 r8 d16 d |
  % 25
  cis8 a r8 cis16 cis d8 d16 d e8 e |
  % 26
  a,4  r8 d16 cis b8 b r8 e |
  % 27 beaming
  d [cis] d [e16 d] cis8 cis16 cis e8 cis |
  % 28
  r8 a16 a d8 a r8 cis16 cis e8 cis |
  % 29
  r8 a16 a fis'8 d r8 cis16 cis d8 a |
  % 30
  r8 b16 b e8 e r8 cis16 cis d8 d |
  % 31
  d4 cis d d|
  % 32
  d d d2 |
  r2 r4 a |
  % 34
  a g fis e8. d16 |
  % 35
  d1 |
  r2 fis4 e8. d16 |
  % 37
  d2. fis'4 |
  % 38
  e d d cis|
  % 39
  d4. cis8 d4 d |
  % 40
  cis4. a8 b4 cis|
  % 41
  d2 r2 |
  R1 * 6 |
  r2 r4 d |
  % 49
  a'4 cis, fis a, |
  % 50
  d cis8 b cis4 b8. a16 |
  % 51
  a2 a4 a |
  % 52
  a1 ~ |
  a |r4 a a a |
  % 55
  a1 ~ | a | r2 d4 d |
  % 58
  d1~ | d ~| d4 d e e |
  % 61
  e1~ | e | e2 fis4 fis4 |
  % 64
  fis1 ~ |fis ~ | fis4. fis8 g4 g |
  % 67
  g1~ |
  g4. g8 fis e fis g |
  % 69
  e2 r8 cis d e |
  % 70
  a,4 r4 r2 |
  r2 r4 a|
  % 72
  d fis, b  d|
  % 73
  g fis8 e fis4 e8. d16 |
  % 74
  d2 r2 |
  r4 r8 d g fis r8 d |
  % 76
  g fis r4 r2 |
  r4 r8 d16 d g8 fis r8 d16 d |
  % 78
  g8 fis r8 a, a4 d |
  % 79
  fis d d a8 a |
  % 80
  cis4 d8 d d4 cis |
  % 81
  d r a a|
  % 82
  d r8 a a4 a |
  % 83
  d r a a |
  % 84
  d r8 a a4 a |
  % 85
  d r r  a |
  % 86
  d fis b, d |
  % 87
  g fis8 e e2 |
  % 88
  d4 r d d |
  % 89
  d4 r8 d d4 d |
  % 90
  d4 r8 d16 d d8 d r8 d16 d |
  % 91
  d8 d r8 d16 d d8 d r8 d16 d |
  % 92
  d8 d r4 r d |
  % 93
  d2. d4 |
  % 94
  d1 \bar "|."
}
\version "2.19.15"
\include "header.ly"

bassonoNotes =  \relative c {

  \clef bass
  \key d \major

  \time 4/4
  %\[f]
  d8-\fb e fis d g d fis a |
  % 2
  d, e fis d e d r8 fis |
  % 3
  e d a' a, d4 r |
  % 4
  d8 d e fis g d r4 |
  % 5
  d8 d e fis g d r8 fis16 fis |
  % 6
  g8 d r8 fis16 fis g8 d r8 fis |
  % 7
  e d a' a, d fis e d |
  % 8
  a'4. cis8 d a r4 |
  % 9
  a4. cis8 d a r8 cis16 cis |
  % 10
  d8 a r8 cis16 cis d8 a r8 cis |
  % 11
  d cis b4 a4 r |
  % 12
  a2 b4 cis4 |
  % 13
  d8 d, d'2 cis4 |
  % 14
  b2 a4 r8 cis16 cis |
  % 15
  d8 a r8 cis16 cis d8 a r8 cis16 cis |
  % 16
  d8 a r8 cis16 cis d8 a r4 |
  % 17
  d,2 e4 fis4 |
  % 18
  g8 g, g'2 fis4 |
  % 19
  e2 d4 r8 fis16 fis |
  % 20
  g8 d r8 fis16 fis g8 d r8 fis16 fis |
  % 21
  g8 fis r8 fis16 fis g8 d r4 |
  R1*2 |
  % 24
  r4 r8 a'16 a fis8 d d' d, |
  % 25
  a'2 b4 cis4 |
  % 26
  d8 d, d'2 cis4 |
  % 27
  b2 a4 r8 a16 a |
  % 28
  fis8 d r8 d'16 d cis8 a cis a |
  % 29
  d4. d16 d cis8 a r8 d16 d |
  % 30
  b8 g r8 e16 e a8 a r8 b16 b |
  % 31
  g8 e a8. g16 fis4 r8 d'16 d |
  % 32
  b8 g b cis d d,16 d d8 d |
  % 33
  b b16 b g8 g d'4 d4 |
  % 34
  cis4 b4 a4 g'4 |
  % 35
  fis2. d4 |
  % 36
  cis4 b4 a4. a8 |
  % 37
  d2. d'4 |
  % 38
  cis4 b4 a4 g4 |
  % 39
  fis4. e8 d4 b'4 |
  % 40
  a4. fis8 g4 e4 |
  % 41
  d4. a'8 d4 fis,4 |
  % 42
  b4 d,4 g4 fis8 e |
  % 43
  e2 d4 r|
  r r8 a'8 d d, r8 fis |
  % 45
  b gis a4 r8 e8 d e |
  % 46
  cis a' g! a fis4 r8 fis8 |
  % 47
  g d r8 b' e cis d g, |
  % 48
  a a, r8 a' fis d r8 d' |
  % 49
  cis a r8 cis d d, r8 fis |
  % 50
  b gis a d, e e, r8 e' |
  % 51
  cis4 a4 r2 |
  r4 r8 cis'8 d a r8 cis |
  % 53
  d a r8 cis16 cis d8 a r8 cis16 cis |
  % 54
  d8 a r4 r2 | r4 r8 cis8 d a r8 cis |
  % 56
  d a r8 cis16 cis d8 a r8 cis16 cis |
  % 57
  d8 a r4 r2 | r4 r8 fis8 g d r8 fis |
  % 59
  g d r8 fis16 fis g8 d r8 fis16 fis |
  % 60
  g8 d r4 r2 | r4 r8 gis8 a e r8 gis |
  % 62
  a e r8 gis16 gis a8 e r8 gis16 gis |
  % 63
  a8 e r4 r2 | r4 r8 ais8 b fis r8 ais |
  % 65
  b fis r8 ais16 ais b8 fis r8 ais16 ais |
  % 66
  b4 b,4 r2 |
  r b'4 b4 |
  % 68
  cis4. cis8 d4 d,4 |
  % 69
  a'4. a,8 a'4 cis,4 |
  % 70
  fis4 a,4 d4 cis4 |
  % 71
  b2 a4 r |
  %b2 a8 e'' a g |
  % 72
  r2 r8 d, g fis |
  %fis a, d cis b d, g fis |
  % 73
  e4 fis8 g' a4 g8 a |
  % 74
  fis4 d4 r2|
  r4 r8 fis8 g d r8 fis |
  % 76
  g d r4 r2 | r4 r8 fis16 fis g8 d r8 fis16 fis |
  % 78
  g8 d r8 d d'4 fis,4 |
  % 79
  b4 d,4 g4 fis8 fis |
  % 80
  e4 d8 d a'2 |
  % 81
  d,4 r d4 d4 |
  % 82
  d'4 r8 d,8 d4 d4 |
  % 83
  d'4 r d,4 d4 |
  % 84
  d'4 r8 d,8 d4 d4 |
  % 85
  d'4 r8 d,8 d'4 fis,4 |
  % 86
  b4 d,4 g4 fis8 fis |
  % 87
  e4 d8 d a'2 |
  % 88
  d,4 r8 fis8 g d r8 fis |
  % 89
  g d r8 fis g d r8 fis |
  % 90
  g d r8 fis16 fis g8 d r8 fis16 fis |
  % 91
  g8 d r8 fis16 fis g8 d r8 fis16 fis |
  % 92
  g8 d r4 r d4 |
  % 93
  g,2. g4 |
  % 94
  d1-\fermata \bar "|."
}
\version "2.19.15"
\include "header.ly"


trumpetI =

\relative c'' {
  \key d \major
  \time 4/4
  %
  \set Score.skipBars = ##t
  R1*13  |
  r2 r4 r8 e16 e |
  % 15
  fis8 e r8 e16 e fis8 e r8 a16 a |
  % 16
  a8 a16 a a8 e16 e fis8 e r4 |
  R1*2 | r2 r4 r8 a16 a |
  % 20
  b8 a r8 a16 a b8 a r8 d,16 d |
  % 21
  g8 fis16 fis fis8 d16 d d8 a16 a a8 a16 a |
  % 22
  fis4 r4 r2 |R1 * 2 | r8 e'16 e e8 fis16 e d8 g16 fis e8 a16 g |
  % 26
  fis4 r8 fis gis4 a~ | a8 a gis4 a r8 a16 a |
  % 28
  a8 fis r8 fis16 fis e8 e r4 |
  % 29
  %\-solo
  d2 e4 fis |
  % 30
  g g2 fis4 |
  % 31
  e2 d ~ | d r8 fis16 fis fis8 fis |
  % 33
  g d16 d d8 d a4 r |
  R1*3 |
  r2 r4 a'4 |
  % 38
  a g fis e8. d16 |
  % 39
  d4. e8 fis4 gis4 |
  % 40
  a4. a8 d,4 g!4 |
  % 41
  fis2 r2 |
  R1*10|
  r4 r8 e8 fis e r8 e |
  % 53
  fis e r8 e16 e fis8 e r8 e16 e |
  % 54
  fis8 e r4 r2 |
  r4 a a2~ |
  a1~ |
  a4 ~ a16 g16 fis e d4 d |
  % 58
  d1 ~ |
  d1 ~ |
  d4 d e e |
  % 61
  e1~|
  e ~|
  e2 fis4 fis |
  % 64
  fis1~ |
  fis~ |
  fis4. fis8 g4 g |
  % 67
  g1 ~ |
  g4. g8 fis e fis g |
  % 69
  e2 r |
  R1*4 |
  r2 d,4 d |
  % 75
  d1~ |
  d4. d8 d4 d4 |
  % 77
  d1~ |
  d8 d16 d fis8 a d4 a'4 |
  % 79
  d4 fis,4 b4 d,4 |
  % 80
  g4 fis8 e e4. d8 |
  % 81
  d4 r4  fis4 fis8. g16 |
  % 82
  a4 r8 a fis4 fis8. g16 |
  % 83
  a4  r fis4 fis8. g16 |
  % 84
  a4 r8 a8 fis4 fis8. g16 |
  % 85
  a4 r4 r a,4 |
  % 86
  d4 fis4 b4 d,4 |
  % 87
  g4 fis8 e e4. d8 |
  % 88
  d d,16 d fis8 a16 a d4 d4 |
  % 89
  d8 fis a fis d4 d4 |
  % 90
  d8 fis a fis d4 d4 |
  % 91
  d8 fis16 g a8 fis d fis16 g a8 fis16 fis |
  % 92
  d8 d r4 r4 fis4 |
  % 93
  d2. d4 |
  % 94
  d1 \bar "|."
}
\version "2.19.15"
\include "header.ly"

TrumpetIInotes = \relative c {

  \key d \major

  \time 4/4


  \stemDown

  R1 * 13|
  r2 r4 r8 a''16 a |
  % 15
  a8 a r8 a16 a a8 a r8 e'16 e |
  % 16
  fis8 e16 e e8 a,16 a a8 a r4 |
  R1 *2 |
  r2 r4 r8 d16 d |
  % 20
  g8 fis r8 d16 d g8 fis r8 fis,16 fis |
  % 21
  d8 d16 d a'8 fis16 fis d8 fis16 fis fis8 fis16 fis |
  % 22
  d4 r4 r2 |
  R1 * 2 |
  r8 a'16 a a8 a fis d16 d a'8 a16 a |
  % 26
  a4 r8 d8 e4. e8 |
  % 27
  d a d e16 d e4 r8 e16 e |
  % 28
  d8 a r8 fis16 fis a8 a r4 |
  R1 * 3 |
  r2 r8 a16 a a8 a |
  % 33
  d d,16 d d8 d fis4 r |
  R1*3 |
  r2 r4 fis'4 |
  % 38
  e4 d4 d4 a4 |
  % 39
  a4. a8 a4 d4 |
  % 40
  e4. fis8 d4 e4 |
  % 41
  a,2 r |
  R1 * 10 |
  r4 r8 a8 a a r8 a |
  % 53
  a a r8 a16 a a8 a r8 a16 a |
  % 54
  a8 a r4 r2 | r4 r8 e'8 fis e r8 e |
  % 56
  fis e r8 e16 e fis8 e r8 e16 e |
  % 57
  fis8 e r4 r2 |
  R1 * 9 |
  r2 d4 d4 |
  % 68
  e4. e8 d a a a |
  % 69
  a2 r |
  R1 * 4 |
  r2 d,4 d4 |
  % 75
  d1 ~ |
  d4. d8 d4 d4 |
  % 77
  d1 ~ |
  d8 d16 d d8 d fis4 d'4 |
  % 79
  fis4 d4 d4 d4 |
  % 80
  e4 d8 a a a16 a a8 a |
  % 81
  fis4 r d'4 d8. e16 |
  % 82
  fis4 r8 fis8 d4 d8. e16 |
  % 83
  fis4 r d4 d8. e16 |
  % 84
  fis4 r8 fis8 d4 d8. e16 |
  % 85
  fis4 r r fis,4 |
  % 86
  fis8 d a' fis d'4 a4 |
  % 87
  e'4 d8 a a a16 a a8 a |
  % 88
  fis4 r8 fis8 d d r8 a' |
  % 89
  d, d' fis d d,4 d4 |
  % 90
  d8 d' fis d d,4 d4 |
  % 91
  d8 d'16 e fis8 d d, d'16 e fis8 d16 d |
  % 92
  d,8 fis r4 r a4 |
  % 93
  d,2. d4 |
  % 94
  fis1-\fermata \bar "|."
}
\version "2.19.15"
\include "header.ly"

timpaniNotes =  \relative c {
  \set Score.skipBars = ##t
  \clef bass
  \key d \major

  \time 4/4

  R1*13|
  %14
  r2 r4 r8 a16 a |
  % 15
  d8 a r8 a16 a d8 a r8 a16 a |
  % 16
  d8 a16 a a8 a16 a d8 a r4 |
  R1*2 |
  r2 r4 r8 d16 d |
  % 20
  d8 d r8 d16 d d8 d r8 d16 d |
  % 21
  d8 d16 d d8 d16 d d8 d16 d d8 d16 d |
  % 22
  d4 r4 r2 |
  R1*2 |
  r8 a16 a a8 a d d16 d a8 a16 a |
  % 26
  d8 a d4. d8 a4 |
  r8 d8 d8. d16 a4 r8 a16 a |
  % 28
  d8 d r8 d16 d a8 a r4 |
  R1 * 3 |
  r2 r8 d16 d d8 d |
  % 33
  d d16 d d8 d d4 r |
  R1*3 |
  r2 r4 d |
  % 38
  a d a4. a8 |
  % 39
  d4. a8 d4 d4 |
  % 40
  a4. d8 d4 a4 |
  % 41
  d2 r |
  R1*10 | \break
  r4 r8 a8 d a r8 a |
  % 53
  d a r8 a16 a d8 a r8 a16 a |
  % 54
  d8 a r4 r2 |
  r4 r8 a8 d a r8 a |
  % 56
  d a r8 a16 a d8 a r8 a16 a |
  % 57
  d8 a r4 r2 |
  R1*9|
  r2 d4 d4 |
  % 68
  a4. a8 d d d d |
  % 69
  a2 r |
  R1 * 5 |
  r4 r8 d8 d d r8 d |
  % 76
  d d r4 r2 | r4 r8 d16 d d8 d r8 d16 d |
  % 78
  d8 d16 d d8 d d d d d |
  % 79
  d4 d8. d16 d8 d16 d d8 d |
  % 80
  a4 d4 a4. a8 |
  % 81
  d4 r d4 d8. d16 |
  % 82
  d4 r8 d8 d4 d8. d16 |
  % 83
  d4 r d4 d4 |
  % 84
  d4 r8 d8 d4 d8. d16 |
  % 85
  d4 r r d4 |
  % 86
  d4 d4 d4 d4 |
  % 87
  a4 d8 d a4. a8 |
  % 88
  d4 r8 d8 d d r8 d |
  % 89
  d4 r8 d8 d d r8 d |
  % 90
  d d r8 d16 d d8 d r8 d16 d |
  % 91
  d4 r8 d16 d d8 d16 d d8 d16 d |
  % 92
  d8 d r4 r d4 |
  % 93
  d2. d4 |
  % 94
  d1 |
  \bar "|."

}
\version "2.19.15"

\include "header.ly"

violinInotes = \relative c {
  \key d \major

  \time 4/4

  d''4.-\fb a'8 b a r4 |
  % 2
  d4. fis,8 g fis r8 a |
  % 3
  g fis e4 d8 a b cis |
  % 4
  d4 r d4. a8 |
  % 5
  fis d r4 d''4. a8 |
  % 6
  d, fis16 fis g8 fis r8 a16 a b8 a |
  % 7
  r4 r8 cis,8 fis a g fis |
  % 8
  e4 r a4. e8 |
  % 9
  cis4 r r8 e16 e fis8 e |
  % 10
  r8 cis'16 cis d8 cis r8 cis16 cis d8 cis |
  % 11
  fis, a4 gis8 a e16 e fis8 e |
  % 12
  a,2 b4 cis4 |
  % 13
  d8 d, d'2 cis4 |
  % 14
  b2 a4 r8 a'16 a |
  % 15
  d8 cis r8 a16 a d8 cis r8 a16 a |
  % 16
  d8 cis16 cis cis8 a16 a d8 cis r4 |
  % 17
  d,,2 e4 fis4 |
  % 18
  g8 g, g'2 fis4 |
  % 19
  e2 d4 r8 a''16 a |
  % 20
  b8 a r8 d16 a b8 a r8 d16 a |
  % 21
  b8 d16 d d8 d16 a b8 a r4 | %differ? d/a
  % 22
  d,2 e4 fis4 |
  % 23
  g8 g, g'2 fis4 |
  % 24
  e2 d4 r8 d'16 d |
  % 25
  cis8 a r8 fis16 e d8 g16 fis e8 a16 g |
  % 26
  fis4 r8 d'16 cis b8 gis16 fis e8 fis16 e |
  % 27
  d8[ cis] d[ e16 d] cis8 e16 e a8 cis, |
  % 28
  r8 a'16 a d8 a r8 a16 a a8 e |
  % 29
  r8 a,16[ a] fis'8[ d] r8 cis'16 cis d8 a |
  % 30
  d, b16 b e8 e r8 cis'16 cis d8 d |
  % 31
  d d cis8. cis16 d8 a16 a fis8 d |
  % 32
  r8 b' \noBeam b b a a16 a fis8 d |
  % 33
  g g16 g b8 b a4 a,4 |
  % 34
  a4 g4 fis4 e8. d16 |
  % 35
  d2. a'4 |
  % 36
  a4 g4 fis4 e8. d16 |
  % 37
  d2. a''4 |
  % 38
  a g fis e8. d16 |
  % 39
  d4. e8 fis4 gis |
  % 40
  a4. a8 b4 cis4 |
  % 41
  d2 r |
  R1 |
  r2 r4 d,,4 |
  % 44
  a'4 cis,4 fis4 a,4 |
  % 45
  d4 cis8 b cis4 b8. a16 |
  % 46
  a4 r4 r8 a8 d d |
  % 47
  d4 r8 b8 e cis d4 ~|
  % 48
  d4 cis4 d4 d'4 |
  % 49
  a'4 cis,4 fis4 a,4 |
  % 50
  d4 cis8 b cis4 b8. a16 |
  % 51
  a2 r |
  r4 r8  a'8 d cis r8 a |
  % 53
  d cis r8 a16 a d8 cis r8 a16 a |
  % 54
  d8 cis r4 r2 |
  r4 r8 a8 d cis r8 a |
  % 56
  d cis r8 a16 a d8 cis r8 a16 a |
  % 57
  d8 cis r4 r2 |
  r4 r8 a8 b a d a |
  % 59
  b a r8 a16 a b8 a r8 a16 a |
  % 60
  b8 a r4 r2 |
  r4 r8 b8 cis b e, b' |
  % 62
  cis[ b] e,[ b'16 b] cis8 b r8 b16 b |
  % 63
  cis8 b r4 r2 |
  r4 r8 cis8 d cis fis, cis' |
  % 65
  d[ cis] fis,[ cis'16 cis] d8 cis r8 cis16 cis |
  % 66
  d4 d,4 r2 |
  r2 d'4 d4 |
  % 68
  a8 e e g fis e fis g |
  % 69
  e2 r |
  R1 |
  r2 r4 a4 |
  % 72
  d4 fis,4 b4 d,4 |
  % 73
  g4 fis8 e fis4 e8. d16 |
  % 74
  d2 d,4 d4 |
  % 75
  d4 r8 a''8 b a r8 a |
  % 76
  b a r8 d,,-\staccatissimo d4-\staccatissimo d4-\staccatissimo |
  % 77
  d4 r8 a''16 a b8 a r8 a16 a |
  % 78
  b8 a r4 r a4 |
  % 79
  d4 fis,4 b4 d,4 |
  % 80
  g4 fis8 e e4.-\trill a8 |
  % 81
  fis16 e fis g a g fis e d8 d16 d fis8 fis16 g |
  % 82
  a8 fis16 g a8 b16 cis d8 d,16 e fis8 fis16 g |
  % 83
  a8 fis16 g a8 b16 cis d8 d,16 e fis8 fis16 g |
  % 84
  a8 fis16 g a8 b16 cis d8 d,16 e fis8 fis16 g |
  % 85
  a8 fis16 g a8 b16 cis d4 a4 |
  % 86
  d4 fis,4 b4 d,4 |
  % 87
  g4 fis8 e e4. d8 |
  % 88
  d4 r8 a'8 b a r8 a |
  % 89
  b a r8 a b a r8 a |
  % 90
  b a16 a d8 a16 a b8 a16 a d8 a16 a |
  % 91
  b8 a16 a d8 a16 a b8 a16 a d8 a16 a |
  % 92
  b8 a r4 r a4 |
  % 93
  b2. b4 |
  % 94
  a1-\fermata  \bar "|."
}
\version "2.19.15"

\include "header.ly"

violinIInotes = \relative c {

  \key d \major

  \time 4/4


  a''4.-\fb fis'8 g fis r4 |
  % 2
  fis4 a,8 d cis d r8 a |
  % 3
  cis d4 cis8 d fis, g e |
  % 4
  fis4 r d4. fis8 |
  % 5
  d a r4 d'4. d8 |
  % 6
  b a16 a b8 a r8 fis'16 fis g8 d |
  % 7
  r4 r8 cis8 d d cis d |
  % 8
  cis4 r a4. cis8 |
  % 9
  a4 r r8 cis16 cis d8 cis |
  % 10
  r8 e16 e fis8 e r8 e16 e fis8 e |
  % 11
  a, e' d4 cis8 cis16 cis d8 cis |
  % 12
  a2 b4 cis4 |
  % 13
  d8 d, d'2 cis4 |
  % 14
  b2 a4 r8 e'16 e |
  % 15
  fis8 e r8 e16 e fis8 e r8 e16 e |
  % 16
  fis8 e16 e e8 e16 e fis8 e r4 |
  % 17
  d,2 e4 fis4 |
  % 18
  g8 g, g'2 fis4 |
  % 19
  e2 d4 r8 d'16 d |
  % 20
  g8 fis r8 a16 d, g8 fis r8 a16 d, |
  % 21
  g8 fis16 fis fis8 a16 d, g8 fis r4|
  r2 r8 a,16 a fis8 d |
  % 23
  r8 d16 d b'8 b e, a r8 a16 a |
  % 24
  g8 e a a a a'16 a fis8 d |
  % 25
  r8 e16 e cis8 cis'16 cis d8 d,16 d a8 e'16 e |
  % 26
  a,8 a'16 g fis8 b16 a gis8 e a4~ | a gis4 a8 cis,16
  cis e8 cis |
  % 28
  r8 fis16 fis a8 fis r8 cis16 cis e8 cis |
  % 29
  r8 fis,16 fis a8 fis'16 fis a8 e16 e a,8 d16 d |
  % 30
  g8 d16 d b8 g16 g e8 e'16 e fis8 d16 d |
  % 31
  b'8 g e8. e16 a8 d,16 d a8 fis'16 fis |
  % 32
  g8 g g g fis fis16 fis d8 a |
  % 33
  d d16 d g8 g fis4 fis,4 |
  % 34
  e4 d2 cis4 |
  % 35
  d2. fis4 |
  % 36
  e4 d2 cis8. d16 |
  % 37
  a2. fis''4 |
  % 38
  e4 d4 d4 cis4 |
  % 39
  a4. cis8 d4 d4 |
  % 40
  cis4. d8 d4 g4 |
  % 41
  fis2 r |
  R1*4|
  r4 a,4 d4 fis,4 |
  % 47
  b4 d,4 g4 fis8 e |
  % 48
  fis4 e8. d16 d8 a' fis d |
  % 49
  r8 e a e r8 d cis a |
  % 50
  d b' a2 gis4 |
  % 51
  a4 e4 r2 |
  r4 r8 e'8 fis e r8 e |
  % 53
  fis e r8 e16 e fis8 e r8 e16 e |
  % 54
  fis8 e r4 r2 | r4 r8 e8 fis e r8 e |
  % 56
  fis e r8 e16 e fis8 e r8 e16 e |
  % 57
  fis8 e r4 r2 | r4 r8 d8 g fis a fis |
  % 59
  d fis r8 d16 d g8 fis r8 d16 d |
  % 60
  g8 fis r4 r2 | r4 r8 e8 a gis b, gis' |
  % 62
  a[ gis] e[ gis16 gis]  a8 gis r8 gis16 gis |
  % 63
  a8 gis r4 r2 | r4 r8 fis8 b ais cis, fis |
  % 65
  b[ ais] cis,[ fis16 fis] b8 ais r8 fis16 fis |
  % 66
  b4 fis4 r2 | r2 d4 d4 |
  % 68
  e8 a, a e' d cis d e |
  % 69
  cis2 r8 cis8 d e |
  % 70
  a,4 r r8 fis'8 gis a |
  % 71
  d,[ cis] d[ e16 d] cis8 e, a g |
  % 72
  fis4. e8 d4. d'8 |
  % 73
  d cis d d d4 cis4 |
  % 74
  d2 d,4-\staccatissimo d-\staccatissimo |
  % 75
  d4 r8 d'8 g fis r8 d |
  % 76
  g fis r8 d,-\staccatissimo d4-\staccatissimo d4-\staccatissimo |
  % 77
  d4 r8 d'16 d g8 fis r8 d16 d |
  % 78
  g8 fis r8 a fis16 e fis g a g fis e |
  % 79
  d cis d e d cis b a g a b g a8 a' |
  % 80
  cis4 d8 d d4 cis4 |
  % 81
  d8 d,16 e fis e d cis d8 a16 a d8 d16 e |
  % 82
  fis8 d16 e fis8 g16 e fis8 fis16 g a8 d,16 e |
  % 83
  fis8 d16 e fis8 g16 e fis8 fis16 g a8 d,16 e |
  % 84
  fis8 d16 e fis8 g16 e fis8 fis16 g a8 d,16 e |
  % 85
  fis8 d16 e fis8 g16 e fis8 fis16 g a g fis e |
  % 86
  d cis d e d cis b a g a b g a8 a' |
  % 87
  cis,4 d4 d4 cis4 |
  % 88
  d4 r8 d8 g fis r8 d |
  % 89
  g fis r8 d g fis r8 d |
  % 90
  g fis16 fis fis8 d16 d g8 fis16 fis fis8 d16 d |
  % 91
  g8 fis16 fis fis8 d16 d g8 fis16 fis fis8 d16 d |
  % 92
  g8 fis r4 r fis |
  % 93
  g2. g4 |
  % 94
  fis1-\fermata \bar "|."
}
\version "2.19.15"
\include "header.ly"

violaNotes =  \relative c' {
  %\tempo
  \clef alto
  \key d \major
  \time 4/4

  fis8-\fb g a d, d' d, r4 |
  % 2
  a'4. a8 g a r8 d, |
  % 3
  g a a e fis4 r |
  r2 d4. d8 |
  % 5
  a fis r4 d'4. d8 |
  % 6
  d d16 d d8 d r8 d16 d d8 d |
  % 7
  r4 r8 a'8 a a e a |
  % 8
  a4 r a4. a8 |
  % 9
  e4 r r8 a16 a a8 a |
  % 10
  r8 a16 a a8 a r8 a16 a a8 a |
  % 11
  d a b4 e,8 a16 a a8 a |
  % 12
  a2 b4 cis4 |
  % 13
  d8 d, d'2 cis4 |
  % 14
  b2 a4 r8 a16 a |
  % 15
  a8 a r8 a16 a a8 a r8 a16 a |
  % 16
  a8 a16 a a8 cis16 cis a8 a r4 |
  % 17
  d,2 e4 fis4 |
  % 18
  g8 g, g'2 fis4 |
  % 19
  e2 d4 r8 d16 d |
  % 20
  d'8 d r8 d,16 fis d'8 d r8 d,16 fis |
  % 21
  d'8 d16 a d,8 d16 d d'8 d r4 |
  r4 r8 d,16 d cis8 a r8 d16 d |
  % 23
  b8 b r8 e16 e cis8 a d4~|
  d cis4 d8 fis16 fis a8 fis |
  % 25
  r8 cis'16 cis a8 cis16 a fis8 d16 d cis'8 cis16 cis |
  % 26
  fis,8 fis16 e d8 fis b b cis cis |
  % 27
  fis, fis d d e a16 a cis8 a |
  % 28
  r8 a16 a fis8 d r8 e16 e cis8 a |
  % 29
  r8 d16 d d'8 a16 a e8 a16 a fis8 fis16 fis |
  % 30
  d8 d16 d g8 g16 g cis,8 a'16 a d8 fis,16 d |
  % 31
  e8 b' cis, a' a fis16 fis d8 a'16 a |
  % 32
  d,8 d16 d d8 e fis fis16 fis a8 fis |
  % 33
  g g16 g d8 d d4 d4 |
  % 34
  a4 d4 a4 cis4 |
  % 35
  a2. d4 |
  % 36
  a4 d,4 a'4 g8. fis16 |
  % 37
  fis2. d''4 |
  % 38
  a4 d,4 a'4 e4 |
  % 39
  fis4. g8 a4 b4 |
  % 40
  e,4. fis8 g4 g4 |
  % 41
  a2 r|
  R1 |
  r2 r4 d,4 |
  % 44
  a'4 cis,4 fis4 a,4 |
  % 45
  d4 cis8 b cis4 b8. a16 |
  % 46
  a4 a'4 d4 fis,4 |
  % 47
  b4 d,4 g4 fis8 e |
  % 48
  fis4 e8. d16 d4 r8 fis8 |
  % 49
  e cis r8 a' a d, r8 a' |
  % 50
  fis e e fis e4 e4 |
  % 51
  e4 cis r2|
  r4 r8 a'8 a a r a |
  % 53
  a a r8 a16 a a8 a r8 a16 a |
  % 54
  a8 a r4 r2 |
  r4 r8 a8 a a r8 a |
  % 56
  a a r8 a16 a a8 a r8 a16 a |
  % 57
  a8 a r4 r2 | r4 r8 d,8 d d fis d |
  % 59
  d d r8 d16 d d8 d r8 d16 d |
  % 60
  d8 d r4 r2 | r4 r8 e8 e e gis e |
  % 62
  e[ e] gis e16 e e8 e r8 e16 e |
  % 63
  e8 e r4 r2 | r4 r8 fis8 fis fis ais fis |
  % 65
  fis[ fis ] ais fis16 fis fis8 fis r8 fis16 fis |
  % 66
  fis4 fis4 r2 | r2 g4 g4 |
  % 68
  e4. a8 a a a a |
  % 69
  a2 r |
  r8 a8 b cis fis, a e a |
  % 71
  a4 gis4 a4 r |
  r8 a,8 d cis b4. a'8 |
  % 73
  g4 a8 b a2 |
  % 74
  a2 d,4-\staccatissimo d4-\staccatissimo |
  % 75
  d4 r8 d8 d' d r8 d, |
  % 76
  d' d r8 d,-\staccatissimo d4-\staccatissimo d4-\staccatissimo |
  % 77
  d4 r8 d16 d d8 d r8 d16 d |
  % 78
  d8 d r8 fis a4 d,4 |
  % 79
  fis4 fis4 d4 d4 |
  % 80
  e4 a4 a4 a4 |
  % 81
  a4 r fis8 fis16 fis a8 a16 a |
  % 82
  a4 r8 a8 a a16 a a8 a16 a |
  % 83
  d4 r a8 a16 a a8 a16 a |
  % 84
  d4 r8 a8 a a16 a a8 a16 a |
  % 85
  a4 r8 a8 a4 d,4 |
  % 86
  fis8 d a' fis d4 a'4 |
  % 87
  e4 a8 a a4 e4 |
  % 88
  fis4 r8 a8 d d, r8 d |
  % 89
  d' d, r8 d d' d, r8 d |
  % 90
  d' d,16 d a'8 fis16 fis d8 d16 d a'8 fis16 fis |
  % 91
  d8 d16 d a'8 fis16 fis d8 d16 d a'8 fis16 fis |
  % 92
  d8 d r4 r d4 |
  % 93
  d2. d4 |
  % 94
  d1-\fermata \bar "|."
}
\version "2.19.15"
\include "header.ly"

celloNotes = \relative c {

  \clef bass
  \key d \major

  \time 4/4
  %\[f]
  d8-\fb e fis d g d fis a |
  % 2
  d, e fis d e d r8 fis |
  % 3
  e d a' a, d4 r |
  % 4
  d8 d e fis g d r4 |
  % 5
  d8 d e fis g d r8 fis16 fis |
  % 6
  g8 d r8 fis16 fis g8 d r8 fis |
  % 7
  e d a' a, d fis e d |
  % 8
  a'4. cis8 d a r4 |
  % 9
  a4. cis8 d a r8 cis16 cis |
  % 10
  d8 a r8 cis16 cis d8 a r8 cis |
  % 11
  d cis b4 a4 r |
  % 12
  a2 b4 cis4 |
  % 13
  d8 d, d'2 cis4 |
  % 14
  b2 a4 r8 cis16 cis |
  % 15
  d8 a r8 cis16 cis d8 a r8 cis16 cis |
  % 16
  d8 a r8 cis16 cis d8 a r4 |
  % 17
  d,2 e4 fis4 |
  % 18
  g8 g, g'2 fis4 |
  % 19
  e2 d4 r8 fis16 fis |
  % 20
  g8 d r8 fis16 fis g8 d r8 fis16 fis |
  % 21
  g8 fis r8 fis16 fis g8 d r4 |
  r4 r8 d'16 d cis8 a r8 d16 d |
  % 23
  b8 b r8 e16 e cis8 a d4~ | d cis8 a16 a fis8 d d' d, |
  % 25
  a'2 b4 cis4 |
  % 26
  d8 d, d'2 cis4 |
  % 27
  b2 a4 r8 a16 a |
  % 28
  fis8 d r8 d'16 d cis8 a cis a |
  % 29
  d4. d16 d cis8 a r8 d16 d |
  % 30
  b8 g r8 e16 e a8 a r8 b16 b |
  % 31
  g8 e a8. g16 fis4 r8 d'16 d |
  % 32
  b8 g b cis d d,16 d d8 d |
  % 33
  b b16 b g8 g d'4 d4 |
  % 34
  cis4 b4 a4 g'4 |
  % 35
  fis2. d4 |
  % 36
  cis4 b4 a4. a8 |
  % 37
  d2. d'4 |
  % 38
  cis4 b4 a4 g4 |
  % 39
  fis4. e8 d4 b'4 |
  % 40
  a4. fis8 g4 e4 |
  % 41
  d4. a'8 d4 fis,4 |
  % 42
  b4 d,4 g4 fis8 e |
  % 43
  e2 d4 r|
  r r8 a'8 d d, r8 fis |
  % 45
  b gis a4 r8 e8 d e |
  % 46
  cis a' g! a fis4 r8 fis8 |
  % 47
  g d r8 b' e cis d g, |
  % 48
  a a, r8 a' fis d r8 d' |
  % 49
  cis a r8 cis d d, r8 fis |
  % 50
  b gis a d, e e, r8 e' |
  % 51
  cis4 a4 r2 |
  r4 r8 cis'8 d a r8 cis |
  % 53
  d a r8 cis16 cis d8 a r8 cis16 cis |
  % 54
  d8 a r4 r2 | r4 r8 cis8 d a r8 cis |
  % 56
  d a r8 cis16 cis d8 a r8 cis16 cis |
  % 57
  d8 a r4 r2 | r4 r8 fis8 g d r8 fis |
  % 59
  g d r8 fis16 fis g8 d r8 fis16 fis |
  % 60
  g8 d r4 r2 | r4 r8 gis8 a e r8 gis |
  % 62
  a e r8 gis16 gis a8 e r8 gis16 gis |
  % 63
  a8 e r4 r2 | r4 r8 ais8 b fis r8 ais |
  % 65
  b fis r8 ais16 ais b8 fis r8 ais16 ais |
  % 66
  b4 b,4 r2 |
  r b'4 b4 |
  % 68
  cis4. cis8 d4 d,4 |
  % 69
  a'4. a,8 a'4 cis,4 |
  % 70
  fis4 a,4 d4 cis4 |
  % 71
  % b2 a4 r | r8
  b2 a8 e'' a g |
  % 72
  fis a, d cis b d, g fis |
  % 73
  e4 fis8 g a4 g8 a |
  % 74
  fis4 d4 r2|
  r4 r8 fis8 g d r8 fis |
  % 76
  g d r4 r2 | r4 r8 fis16 fis g8 d r8 fis16 fis |
  % 78
  g8 d r8 d d'4 fis,4 |
  % 79
  b4 d,4 g4 fis8 fis |
  % 80
  e4 d8 d a'2 |
  % 81
  d,4 r d4 d4 |
  % 82
  d'4 r8 d,8 d4 d4 |
  % 83
  d'4 r d,4 d4 |
  % 84
  d'4 r8 d,8 d4 d4 |
  % 85
  d'4 r8 d,8 d'4 fis,4 |
  % 86
  b4 d,4 g4 fis8 fis |
  % 87
  e4 d8 d a'2 |
  % 88
  d,4 r8 fis8 g d r8 fis |
  % 89
  g d r8 fis g d r8 fis |
  % 90
  g d r8 fis16 fis g8 d r8 fis16 fis |
  % 91
  g8 d r8 fis16 fis g8 d r8 fis16 fis |
  % 92
  g8 d r4 r d4 |
  % 93
  g,2. g4 |
  % 94
  d1-\fermata \bar "|."
}
\version "2.19.15"
#(set-global-staff-size 15)

\include "oboe.ly"
\include "bassoon.ly"
\include "trumpet.ly"
\include "trumpet2.ly"

\include "timpani.ly"

\include "violin1.ly"
\include "violin2.ly"
\include "viola.ly"
\include "cello.ly"

\include "soprano.ly"
\include "alto.ly"
\include "tenor.ly"
\include "bass.ly"


\include "header.ly"


\score {
  \simultaneous
  {

    \new StaffGroup
    <<
      \context Staff = Oboes <<
        \set Staff.instrumentName = \markup { "2 Oboi" }
        \set Staff.midiInstrument = "oboe"
        \oboeNotes
      >>

      \context Staff = Bassoon <<
        \set Staff.instrumentName = \markup { "2 Fagotti" }
        \set Staff.midiInstrument = "bassoon"
        \bassonoNotes
      >>

      \context Staff = Trumpets <<
        \set Staff.instrumentName = \markup { "Trombe in C" }
        \set Staff.midiInstrument = "trumpet"
        {
          \partcombine
          \trumpetI
          \TrumpetIInotes
        }

      >>

      \context Staff = Timpani <<
        \set Staff.instrumentName = \markup { \center-column { "Timpani", "in A und D" }}
        \set Staff.midiInstrument = "timpani"
        \timpaniNotes
      >>
    >>

    \new StaffGroup
    <<
      \context Staff = ViolinI <<
        \set Staff.instrumentName = \markup { "Violino I" }
        \set Staff.midiInstrument = "violin"
        \violinInotes
      >>

      \context Staff = ViolinII <<
        \set Staff.instrumentName = \markup { "Violino II" }
        \set Staff.midiInstrument = "violin"
        \violinIInotes
      >>

      \context Staff = Viola <<
        \set Staff.instrumentName = \markup { "Viola" }
        \set Staff.midiInstrument = "viola"
        \violaNotes
      >>
      \context Staff = Cello <<
        \set Staff.instrumentName = \markup { "Violoncello" }
        \set Staff.midiInstrument = "cello"
        \celloNotes
      >>
    >>

    \new ChoirStaff <<
      %\set Staff.instrumentName = \markup \smaller "Coro"

      \new Staff <<
        \Soprano
        \set Staff.midiInstrument = #"flute"
        \set Staff.instrumentName = \markup \smaller "Soprano"
      >>

      \new Staff <<
        \Alto
        \set Staff.midiInstrument = #"oboe"
        \set Staff.instrumentName = \markup \smaller "Alto"
      >>

      \new Staff <<
        \Tenor
        \set Staff.midiInstrument = #"clarinet"
        \set Staff.instrumentName = \markup \smaller "Tenore"
      >>

      \new Staff <<
        \Bass
        \set Staff.midiInstrument = #"bassoon"
        \set Staff.instrumentName = \markup \smaller "Basso"
      >>

    >>

  }

  \midi {
    \tempo 4 = 120
  }


  \layout {}
  \header {}
}
