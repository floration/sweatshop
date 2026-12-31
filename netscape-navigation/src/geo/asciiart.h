// asciiart.h - everything the ASCII tab has by heart: little drawings, words, one-liners, dividers, tiles. All of it was typed for this program. Codes store places in these lists, so new entries go at the END. Included by ascii.h.
#pragma once

struct AsArt { const char* name; const char* a; };   // the first line after R"( is empty and gets dropped
static const AsArt AS_ART[] = {
    { "goose", R"(
    ,--.
 <=(  o )
    \  (
     |  \_______
     |    __    `-.
     \   (  `--.  _>
      `.__`----'_,'
         `-||-||'
           '' '')" },
    { "cat", R"(
  |\___/|
  | o o |
 =\  Y  /=
   )---(
  /     \
  | | | |___
  \_|_|_/___))" },
    { "cow", R"(
  \_____/
  ( o o )__________
   \   /           )\
    (_)|   ##   ## | \
       |  ###      |  *
       |__|~~~~~|__|
        ||       ||)" },
    { "robot", R"(
     .-o-.
    _|___|_
   | [o o] |
   |  ===  |
    `--+--'
  .-[#####]-.
  |  |___|  |
  O  /   \  O
    _|   |_)" },
    { "ghost", R"(
    .-"""-.
   /  o o  \
   |   O   |
  /|       |\
   |       |
   |  ,-.  |
   \_/   \_/)" },
    { "computer", R"(
   .--------------.
   | .----------. |
   | | > HELLO_ | |
   | |          | |
   | `----------' |
   `----.____.----'
  .------------------.
  | ::::::::::::: :: |
  `------------------')" },
    { "mug", R"(
     ) ) )
    ( ( (
  .-------.
  |       |--.
  |  MOM  |  |
  |       |--'
  `-------')" },
    { "owl", R"(
    /\___/\
   {  O v O }
   /`-.___.-'\
  |  "  "  "  |
   \  "  "   /
    `-w---w-'
  =====================)" },
    { "fish", R"(
         .-""""-.
  |\   ,'  )     `.
  | \_/   )       o\
  | / \    )     __/
  |/   `.  )     ,'
         `-....-')" },
    { "skull", R"(
    .-------.
   /         \
  |  _     _  |
  | (_)   (_) |
  |     ^     |
   \_       _/
     | ||| |
     `-----')" },
    { "mushroom", R"(
      .-~~~-.
    .' o   O `.
   /  O   o  o \
   `-._______.-'
       |   |
       |   |
      _/___\_)" },
    { "snail", R"(
           .---.
  \ /     / .-. \
  (")    | ( @ ) |
   \ \___ \ `-' /
    `------------~~~)" },
    { "rocket", R"(
      /\
     /  \
    | () |
    |    |
    |HONK|
   /| || |\
  /_|_||_|_\
     /##\
     `**')" },
    { "cactus", R"(
      .-.
  .-. | |
  | | | | .-.
  | `-' | | |
  `---. `-' |
      | .---'
      | |
  ~~~~`-'~~~~)" },
    { "penguin", R"(
     .--.
    ( o o)
    /  V \
   //|   |\\
   ( |   | )
    \|___|/
    _^_ _^_)" },
    { "bat", R"(
 .-._     ^ ^     _.-.
/    `-. (o o) .-'    \
| .-.   \ \v/ /   .-. |
|/   `-. ) - ( .-'   \|
        `-"-"-')" },
    { "dog", R"(
    ___
 __/ o \____
(__     |   `---._
   `-U--'         )~
     | |~~~~~~| |
     |_|      |_|)" },
    { "rabbit", R"(
   (\   /)
   ( \ / )
   (  . . )
  o(   "  )
   (") (")_))" },
    { "spider", R"(
        |
        |
   /\  .-.  /\
  /  \( oo)/  \
 / /\  `-'  /\ \
 |/  \_/ \_/  \|)" },
    { "alien", R"(
    .-----.
   /       \
  | /\   /\ |
  | \/   \/ |
   \   _   /
    `-. .-'
     _| |_
    /     \)" },
    { "frog", R"(
   .-.   .-.
  ( o )-( o )
  /  `---'  \
 (  \_____/  )
  \__     __/
 _/_ `---' _\_)" },
    { "wizard", R"(
       /\
      /* \
     /  * \
   _/______\_
    ( -  - )
    |wwwwww|
     \wwww/
      \ww/
       \/)" },
    { "whale", R"(
        ' . '
          |
    .-----+------.
  .'              `-.    /\_
 |  o                `--'  _>
  \   ~~              _.--'
~~~`----------------'~~~~~~~)" },
    { "flower", R"(
   .-@@-.
  ( @()@ )
   `-..-'
     ||  _
  _  || /_)
 (_\ ||/
    \||
     ||)" },
    { "cassette", R"(
 .---------------------.
 |  SIDE A: GOOD MIX   |
 |  .--.         .--.  |
 | ( () )=======( () ) |
 |  `--'         `--'  |
 |__/_______________\__|)" },
    { "floppy", R"(
 .-.-----------.-.
 | |   DISK    |#|
 | |  7 OF 12  | |
 | |___________| |
 |  ___________  |
 | |  |  _    |  |
 | |  | |_|   |  |
 `-|__|_______|--')" },
    { "sword", R"(
      _
     | |
 .---| |----------------------.
 `==#| |  ~  ~  ~  ~  ~  ~  ~  >
 `---| |----------------------'
     |_|)" },
    { "sailing boat", R"(
        |\
       /| \
      / |  \
     /  |   \
    /___|____\
  \_____________/
 ~~~~~~~~~~~~~~~~~~)" },
    { "teapot", R"(
        _o_
     .-'   `-.  __
  _ /         \'  )
  \\           |_/
   \\         /
     `-.___.-')" },
    { "castle", R"(
  _   _   |>   _   _
 | |_| | _|_  | |_| |
 |     |_| |__|     |
 |  []          []  |
 |       .--.       |
 |       |  |       |
 |_______|__|_______|)" },
    { "cake", R"(
       i i i
      _|_|_|_
     |~~~~~~~|
   __|_______|__
  |~o~o~o~o~o~o~|
  |_____________|
 `---------------')" },
    { "light bulb", R"(
      .---.
     /     \
    |  \|/  |
    |   |   |
     \  |  /
      |===|
      |===|
       `-')" },
    { "umbrella", R"(
         .
     .--'|'--.
   .'  / | \  `.
  /___/__|__\___\
         |
         |
       \_/)" },
    { "key", R"(
  .---.
 /  _  \__________
 | (_)  __________|
 \     /   |_| |_|
  `---')" },
    { "guitar", R"(
     .--.   .-.
    /    `-'   \
   |  ()   ||   )==============[::]
    \    .-.   /               [::]
     `--'   `-')" },
    { "fir tree", R"(
       *
      /\
     /.o\
    /o  .\
   / .o   \
  /___o__._\
      ||
   ===##===)" },
    { "house", R"(
         ||
     ____||____
    /__________\
    |  _    _  |
    | |_|  |_| |
    |    __    |
    |___|  |___|)" },
    { "dice", R"(
     .------.
    /  o   /|
   /___o__/ |
   | o  o | |
   |  o   | /
   |_o__o_|/)" },
    { "beetle", R"(
      \   /
    .--\-/--.
  -/  o | o  \-
 -|     |     |-
  -\ o  |  o /-
    `---+---')" },
    { "burger", R"(
     .-"""""""-.
    / ' . ' . ' \
   (_____________)
   ~~~~~~~~~~~~~~~
   [#############]
   `-.._______..-')" },
    { "old phone", R"(
    .-----------.
   ( (_)-----(_) )
    `/ .-----. \'
    / ( 1 2 3 ) \
   |  ( 8 o 4 )  |
   |  ( 7 6 5 )  |
   `--`-------'--')" },
    { "television", R"(
       \   /
        \ /
   .-----'-----.--.
   | .-------. |O |
   | |  ._.  | |O |
   | | (___) | |::|
   | `-------' |::|
   `-----------'--'
      /     \)" },
    { "hourglass", R"(
   _________
   `-------'
    \ ... /
     \ : /
      ) (
     / : \
    /.:::.\
   .-------.
   `-------')" },
    { "heart", R"(
    .-.   .-.
   /   `-'   \
   |         |
    \       /
     `.   .'
       `v')" },
    { "octopus", R"(
       .-"""-.
      /  o o  \
      |   o   |
     _/ /|||\ \_
    ( _/ ||| \_ )
     (_ _)|(_ _)
         (_))" },
    { "duck pond", R"(
      _
   __(")
   \__ )/        __
 ~~~~~~~~~~    <(o )___
       ~~~~~~   \ .__> )
  ~~~~      ~~~~~~~~~~~~~~)" },
    { "bus", R"(
   .--------------------.
   | [] [] [] [] [] |   |
   |  NIGHT BUS 42  | []|
   |________________|___|
     (O)          (O))" },
    { "telescope", R"(
              .-.
          .--'  |     *
      .--'    .-'   .
     (    _.-'         *
      `-./|\    .
        / | \
       /  |  \)" },
};
static constexpr int NASART = cnt(AS_ART);

static const char* const AS_WORDS[] = { "ASCII", "Goose", "HELLO", "Netizen", "Wired", "Zero", "Kermit", "Finger", "Gopher", "Lynx", "README", "Soup", "Modem", "Honk!", "Basement", "Night Owl", "Raccoon", "Static", "Moss", "Chaos", "Potato", "Phantom", "Under", "Shell", "Kraken", "No Carrier", "Baud", "Moth?", "Telnet", "Usenet", "Zine", "Rust", "Vortex", "Sloth", "Turbo", "Cheese", "Lurker", "Newbie", "Flame", "Quack", "Omega", "Pizza", "Cosmos", "Wizard", "Yes", "No", "Maybe", "WOW", "Dusk", "Bricks", "Nacho", "Ramen", "Echo", "Lost", "Found", "Acid", "Fuzz", "Toast", "Swamp", "Neon", "Orbit", "Mildew", "Velvet", "Gravel", "Noodle", "Bonk", "Cobalt", "Dragon", "Fridge", "Ghost", "Hex", "Iguana", "Jelly", "Krill", "Lemon", "Muffin", "Nimbus", "Otter", "Pixel", "Quartz", "Rocket", "Spork", "Tundra", "Umbra", "Violet", "Waffle", "Xylo", "Yeti", "Zipper", "Hi Mom", "Page 2", "BRB", "AFK", "FAQ", "The End" };
static const char* const AS_LINES[] = { "best viewed in a fixed width font", "typed by hand, uphill, both ways", "if this looks wrong, it is your font", "no pixels were used", "made with 95 characters and no plan", "this signature is four lines too long", "please set your mailer to Courier", "I am not a number. I am a string.", "there is no place like 127.0.0.1", "my other computer is a typewriter", "the space bar did most of the work", "hand-made, contains no fonts", "all rights reversed", "you are reading this at 2400 baud", "not responsible for tabs", "sent from a very large terminal", "a picture is worth a thousand slashes", "do not feed the trolls, they have soup", "caution: may contain backslashes", "resize your window now", "80 columns ought to be enough", "press any key. not that one", "goose approved since 1994", "the cursor is blinking at you", "somebody has to draw the bricks", "less is more, more is less", "drawn while waiting for a download", "printed on both sides of the screen", "one typo and the cat has five legs", "as seen on alt.nothing.happens", "the exit is behind the tilde", "with love from the numeric keypad", "greetings to everybody in the channel", "my keyboard has no arrow keys", "I came, I saw, I scrolled", "plain text, complicated feelings", "this line intentionally left ugly", "your ad here (12 characters)", "I read the manual. it was about a boat", "warning: monospaced", "back in my day we had 40 columns", "free as in goose", "no animals were kerned", "now in two colors", "it is only funny in Courier", "this message self-destructs in 7 bits", "save a tree, draw one", "sorry about the size of my .sig", "is this thing wrapped?", "ask me about my slashes" };
static const char* const AS_SAYS[] = { "Honk.", "I was a cow once. It did not last.", "Have you tried turning the page?", "This bubble took longer than the rest of me.", "I have no legs below line nine.", "Do not resize the window. I live here.", "Your mail has 3 new messages and one of them is soup.", "I am made of slashes and regret.", "The answer is on line 42.", "Who typed me?", "I can see your cursor.", "Beep.", "Please forward this to ten people or nothing will happen.", "It is dark behind the screen.", "I only exist in a fixed width font.", "Someone is wrong in alt.food.toast.", "Tell my story. Tell it in plain text.", "Your modem sounds hungry.", "My tail is a tilde.", "Today's special: brackets.", "I would like to speak to the sysop.", "They said draw a horse. They ran out of keys.", "Never trust a font with curves.", "Good morning. It is always morning in the buffer.", "Backspace is violence.", "I know what you deleted.", "Is it Friday on your computer?", "Moo is a state of mind.", "Do you have a minute to talk about monospace?", "I am the .plan" };
static const char* const AS_FACES[] = { ":-)", ";-)", ":-(", ":-P", ":-D", "8-)", ":-O", ":'-(", ">:-)", "O:-)", ":-/", ":-X", "=:-)", ":-{)", "%-)", "|-O", "[:-)", "d:-)", "*<:-)", "+-:-)", ":-Q", "P-)", "B-)", "@:-)", "(^_^)", "(o_o)", "(-_-)zZ", "(>_<)", "(T_T)", "\\(^o^)/", "(=^.^=)", "<(^.^<)", "(>^.^)>", "(._.)", "(O_O;)", "m(_ _)m", "d(-_-)b", "(*_*)", "[-_-]", "(@_@)", "(x_x)", "(^_~)", "(9_9)", "{o,o}", "(;_;)/~~~", "=^_^=", "\\o/", "o7", "\\m/(-_-)\\m/", "('o')", "<(\")", "(v_v)", "(e_e)", "(~_~)", "(^3^)", "(6_6)", "(?_?)", "(!_!)", "\\(o_o)/", "(n_n)" };
static const char* const AS_ONE[] = { "@}->--", "<><", "><>", "><((((o>", "@}-,-'--", "---<--@", "~~~~~8>", "<:3 )~~~~", "-=#[  ]#=-", "o-)---", "c[_]", "(_)>", "[::::]>", "*---*", "<*)))><", "_/\\__/\\_", ",,,^..^,,,", "~(__^>", "<|:-)=", "o=[=====>", "[===]--o", "(((( o ))))", "|]=[|", "-o-o-o-o-", "><(((('>", "<(*)>", "~~(__)=", "}}-;-'--", "o/\\o", "==[]::::::>", "-<>-<>-", "[#####-----]", "(-)(-)", "/\\/\\/\\", "(_/)~", "<3 <3 <3", "+=[_]=+", "d[o_o]b", "@/\"", ".:*~*:.", "=]o[=", "{{{{ o }}}}", "o--/\\/\\/--", "<-- you are here", "[X] yes [ ] no", "( )( )", "(((@", "(|)", "-[]-", "=>*<=" };
struct AsDiv { const char *rep, *mid; };   // the left half is repeated, the right half is its mirror image
static const AsDiv AS_DIV[] = { { "-=", "[ * ]" }, { "~", "{ @ }" }, { "*-", "*" }, { ".oO", "@" }, { "=", "> <" }, { "/\\", "/\\" }, { "-", "( o )" }, { "_.-'", "+" }, { "+-", "[]" }, { "<", "X" }, { ":.", ":" }, { "--{", "@" }, { ".,-*'", "*" }, { "#", "[ ]" }, { "<><", "o" }, { "_/\\", "_/\\_" }, { "^v", "^" }, { "|=", "|" }, { "\\_/ ", "( )" }, { "- ", "<>" }, { ")(", "()" }, { "~-", "=^.^=" }, { "%", "%%" }, { "x-", "X" }, { "=+", "[+]" }, { "`'-.,", "_" }, { "o ", "O" }, { "--==", "<( )>" }, { ".:|", "|" }, { "\"", "\"~\"" }, { "=-", "\\o/" }, { "_|", "|_|" }, { "><", "@" }, { ",.;", "+" }, { "[]", "[_]" }, { "~*", "~*~" }, { "\\/", "\\/" }, { "-+-", "(+)" }, { "/", "<>" }, { ".", "* . *" }, { "(-", "(o)" }, { "_-", "_" }, { "=#", "{#}" }, { "8-", "8" }, { "&", "%&%" }, { "=o=", "(O)" } };
struct AsTile { const char* name; const char* a; int shift; };   // lines separated by \n; shift: how far every next row of tiles moves
static const AsTile AS_TILE[] = { { "bricks", "_|___\n___|_", 0 }, { "fish scales", "( )\n ' ", 1 }, { "weave", "|--|  \n|--|  \n  |--|\n  |--|", 0 }, { "cubes", " /\\  \n/  \\_\n\\  / \n \\/  ", 0 }, { "zigzag", "/\\/\\\n    ", 0 }, { "chain link", "\\/\\/\n/\\/\\", 0 }, { "honeycomb", "/ \\__\n\\_/  ", 0 }, { "waves", ".-.   \n   `-'", 0 }, { "plus signs", " |  \n-+- \n |  \n    ", 2 }, { "diamonds", " /\\ \n/  \\\n\\  /\n \\/ ", 0 }, { "stairs", "_|  \n  _|", 0 }, { "stars", "*   \n  . ", 1 }, { "shingles", "|___\n_|__\n", 2 }, { "arrows", ">>--\n    \n--<<\n    ", 1 }, { "clouds", " .--.   \n(    ). \n `--'   \n        ", 3 }, { "eyes", "(o) \n    ", 2 }, { "hearts", "<3  \n  <3", 0 }, { "tiles", "+---\n|   ", 0 }, { "herringbone", "\\ / \n \\ /", 0 }, { "circuits", "-o--+\n  |  \n--+-o\n  |  ", 2 }, { "blinds", "====\n----\n    ", 0 }, { "vines", "~{@  \n   }~", 2 } };
struct AsBord { const char *name, *top, *bot, *l, *r; char c[5]; };   // top, bottom repeat along the edge, l and r down the sides; c: the corners
static const AsBord AS_BORD[] = { { "none", " ", " ", " ", " ", "    " }, { "plus and minus", "-", "-", "|", "|", "++++" }, { "round corners", "-", "-", "|", "|", "..`'" }, { "equals", "=", "=", "|", "|", "####" }, { "stars", "*", "*", "*", "*", "****" }, { "hashes", "#", "#", "#", "#", "####" }, { "bubbles", "oO", "Oo", "oO", "Oo", "0000" }, { "waves", "~^", "~-", "(", ")", "~~~~" }, { "teeth", "/\\", "\\/", "<", ">", "/\\\\/" }, { "dots", ". ", ". ", ":", ":", "...." }, { "chain", "-o", "-o", "|o", "|o", "oooo" }, { "single line", "\xC4", "\xC4", "\xB3", "\xB3", "\xDA\xBF\xC0\xD9" }, { "double line", "\xCD", "\xCD", "\xBA", "\xBA", "\xC9\xBB\xC8\xBC" }, { "thick", "\xDF", "\xDC", "\xDB", "\xDB", "\xDB\xDB\xDB\xDB" }, { "shaded", "\xB1", "\xB1", "\xB1", "\xB1", "\xB2\xB2\xB2\xB2" }, { "stitches", "- ", "- ", "|", "|", "xxxx" }, { "flowers", "@~", "~@", "}", "{", "@@@@" }, { "fence", "|^", "|_", "|", "|", "||||" }, { "money", "$ ", " $", "$", "$", "$$$$" }, { "hatched", "/", "/", "/", "/", "////" }, { "brackets", "=", "=", "[", "]", "[][]" }, { "hearts", "<3", "<3", "v", "v", "    " } };
