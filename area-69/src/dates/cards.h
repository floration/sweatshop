// Every card. {name, kind, topic, the text on it, {what it does, and a second thing}, whom it may be pointed at, wall?, clock}
// An ability reads: when, what, to whom, by how much, the number if that is FLAT, and then the topics it hits twice, half, or
// boosts instead. A clock reads: rounds until ZERO, the tally it starts with, what changes the tally, and by how much.
// MATH takes the number in small talk, then after the topics the one in deep talk, and true if the row of the one who gets it counts.
// The number on a card itself is set by each puzzle. A new card is one name here, one line below and a sculpture in tools/props.py; if a text
// is too long for its slab the self test complains.
#pragma once
enum { C_FOLLOW, C_STORY, C_COMPLIMENT, C_HOTTAKE, C_RANT, C_NAMEDROP, C_OVERSHARE, C_HONEST, C_WARMUP, C_GOSSIP,
       C_ACTUALLY, C_AGREE, C_CLOSING, C_DAD, C_PUNCHLINE, C_CHANGE, C_CALLBACK,
       C_WEATHER, C_BAGGAGE, C_EX, C_PHONE, C_SILENCE, C_WALLS, C_LOADED, C_BILL, C_NEEDY, C_DOG,
       C_EXCUSE, C_ELEPHANT, C_SWEEPING, C_SLOWBURN, C_SAVEDATE, C_CUT, C_HOLD, C_SCORE, C_BUTTERFLIES, C_WHITELIE, C_COLDFEET,
       C_CHEMISTRY, C_INSYNC, C_WINGMAN, C_TRIANGLE, C_PEEVE, C_THERAPY, C_CHEESY,
       C_CRUSH, C_GRUDGE, C_INSIDE, C_LONGGAME,
       C_SPEAKING, C_RECEIPTS, C_FUNNY, C_CHEAT, C_AFTER,
       C_ICE, C_EYES, C_MIXED, C_BIGQ, C_HUMBLE, C_CENTS, C_LOWBLOW, C_LIGHT, C_REAL, C_BACKHAND, C_COUNT };
static const Def CARD[C_COUNT] = {
  {"Follow-Up", TALK, SWEET, "Deploy: damage an enemy by the number of cards in this row.", {{DEPLOY, HIT, PICK, INROW}}},
  {"Childhood Story", TALK, PERSONAL, "Round end: boost the cards next to it by 1.", {{END, LIFT, NEXTTO, FLAT, 1}}},
  {"Compliment", TALK, SWEET, "Deploy: boost any card by 2.", {{DEPLOY, LIFT, PICK, FLAT, 2}}, ANY},
  {"Hot Take", TALK, HEATED, "Death: damage the whole opposite row by 3.", {{DEATH, HIT, FACING, FLAT, 3}}},
  {"Long Rant", TALK, HEATED, "Round end: damage the whole opposite row by 1.", {{END, HIT, FACING, FLAT, 1}}},
  {"Name Drop", TALK, DULL, "Deploy: damage their strongest card by 2.", {{DEPLOY, HIT, TOPFOE, FLAT, 2}}},
  {"Overshare", TALK, PERSONAL, "Deploy: damage the cards next to it by 2.", {{DEPLOY, HIT, NEXTTO, FLAT, 2}}},
  {"Honest Opinion", TALK, PERSONAL, "Deploy: damage an enemy by this card's number.", {{DEPLOY, HIT, PICK, POWER}}},
  {"Warm-Up", TALK, SWEET, "Round end: boost all cards in your hand by 1.", {{END, LIFT, HAND, FLAT, 1}}},
  {"Gossip", TALK, HEATED, "Whenever another card dies: boost itself by 2.", {{WITNESS, LIFT, SELF, FLAT, 2}}},
  {"Well, Actually", ARG, NONE, "Damage any card by this card's number.", {{DEPLOY, HIT, PICK, POWER}}, ANY},
  {"Agree to Disagree", ARG, NONE, "Damage any card and those next to it by this card's number.", {{DEPLOY, HIT, PICKNEXT, POWER}}, ANY},
  {"Closing Argument", ARG, NONE, "Damage an enemy by this number, +1 for every card that died.", {{DEPLOY, HIT, PICK, GONE}}},
  {"Dad Joke", JOKE, NONE, "Damage all cards in any row by this card's number.", {{DEPLOY, HIT, PICKROW, POWER}}, ANY},
  {"Punchline", JOKE, NONE, "Your card hits their strongest for its number, then dies.", {{DEPLOY, HIT, TOPFOE, PICKED}, {DEPLOY, KILL, PICK}}, OWN},
  {"Change of Subject", JOKE, NONE, "Move any card to the other row on its side.", {{DEPLOY, MOVE, PICK}}, ANY},
  {"Callback", JOKE, NONE, "Trigger any card's Death effect without it dying.", {{DEPLOY, REPLAY, PICK}}, ANY},
  {"The Weather", TALK, DULL, "", {}},
  {"Emotional Baggage", TALK, PERSONAL, "Death: damage all cards in this row by 2.", {{DEATH, HIT, ROWMATES, FLAT, 2}}},
  {"My Ex", TALK, PERSONAL, "Death: boost all cards in this row by 2.", {{DEATH, LIFT, ROWMATES, FLAT, 2}}},
  {"Checks Phone", TALK, DULL, "Round end: boost itself by 2.", {{END, LIFT, SELF, FLAT, 2}}},
  {"Awkward Silence", TALK, DULL, "Round end: damage the whole opposite row by 1.", {{END, HIT, FACING, FLAT, 1}}},
  {"Walls Up", TALK, PERSONAL, "Other cards in this row can't be picked.", {}, FOE, true},
  {"Loaded Question", TALK, HEATED, "Death: damage the whole opposite row by 3.", {{DEATH, HIT, FACING, FLAT, 3}}},
  {"The Bill", TALK, DULL, "Round start: damage your strongest card by 2.", {{START, HIT, TOPFOE, FLAT, 2}}},
  {"Needs Attention", TALK, HEATED, "Whenever another card dies: boost itself by 1.", {{WITNESS, LIFT, SELF, FLAT, 1}}},
  {"Late Dog", TALK, SWEET, "They loved that dog. Don't let it die.", {}},
  // past each other
  {"Excuse Me", JOKE, NONE, "Squeeze any card to the left end of its row. Every card it passes takes 1 damage per card passed.", {{DEPLOY, SLIDE, PICK, FLAT, -1}, {DEPLOY, HIT, PASSEDBY, PASSED}}, ANY},
  {"Elephant in the Room", TALK, PERSONAL, "Round end: walk to the far end of its row. Every card it passes takes 1 damage per card passed.", {{END, SLIDE, SELF, FLAT, 0}, {END, HIT, PASSEDBY, PASSED}}},
  {"Sweeping Statement", ARG, NONE, "Sweep any card to the right end of its row. Damage it by this number, +1 for every card it passed.", {{DEPLOY, SLIDE, PICK, FLAT, 1}, {DEPLOY, HIT, PICK, POWERPASSED}}, ANY},
  // later
  {"Slow Burn", TALK, HEATED, "Countdown 2: damage the whole opposite row by 4.", {{ZERO, HIT, FACING, FLAT, 4}}, FOE, false, {2}},
  {"Save the Date", TALK, SWEET, "Countdown 2: boost all other cards in this row by 3.", {{ZERO, LIFT, ROWMATES, FLAT, 3}}, FOE, false, {2}},
  {"Cut to the Chase", JOKE, NONE, "Take 1 round off any countdown. At 0 it goes off right away.", {{DEPLOY, WIND, PICK, FLAT, -1}}, ANY},
  {"Hold That Thought", JOKE, NONE, "Add 1 round to any countdown.", {{DEPLOY, WIND, PICK, FLAT, 1}}, ANY},
  // later, and it depends
  {"Keeping Score", TALK, HEATED, "Countdown 2: damage their strongest card by the tally. The tally gets +1 for every other card that takes damage.", {{ZERO, HIT, TOPFOE, TALLY}}, FOE, false, {2, 0, HURT, 1}},
  {"Butterflies", TALK, SWEET, "Countdown 2: boost all other cards in this row by the tally. The tally gets -1 for every other card that dies.", {{ZERO, LIFT, ROWMATES, TALLY}}, FOE, false, {2, 5, WITNESS, -1}},
  {"White Lie", TALK, PERSONAL, "Countdown 3: damage the whole opposite row by the tally. The tally doubles whenever you play another card.", {{ZERO, HIT, FACING, TALLY}}, FOE, false, {3, 1, PLAYED, TWOFOLD}},
  {"Cold Feet", TALK, PERSONAL, "Countdown 2: damage the whole opposite row by the tally. The tally gets -2 for every other card that is boosted.", {{ZERO, HIT, FACING, TALLY}}, FOE, false, {2, 6, RAISED, -2}},
  // together
  {"Chemistry", TALK, SWEET, "Deploy: boost the cards next to it by 2, Sweet ones by 4.", {{DEPLOY, LIFT, NEXTTO, FLAT, 2, SWEET}}},
  {"In Sync", TALK, SWEET, "Whenever a card next to it is boosted: boost itself by as much.", {{ECHO_, LIFT, SELF}}},
  {"Wingman", TALK, SWEET, "The cards next to it take 1 less from every hit.", {}, FOE, false, {}, 1},
  {"Love Triangle", TALK, HEATED, "Deploy: damage an enemy by the numbers of the cards next to this one, added up.", {{DEPLOY, HIT, PICK, NEXTSUM}}},
  // it matters who
  {"Pet Peeve", TALK, HEATED, "Deploy: damage an enemy by 2, a Dull one by 4.", {{DEPLOY, HIT, PICK, FLAT, 2, DULL}}},
  {"Therapy Speak", ARG, NONE, "Damage any card by this card's number. Personal cards take double, Heated ones only half.", {{DEPLOY, HIT, PICK, POWER, 0, PERSONAL, HEATED}}, ANY},
  {"Cheesy Line", JOKE, NONE, "Damage all cards in any row by this card's number. Sweet ones are boosted by it instead.", {{DEPLOY, HIT, PICKROW, POWER, 0, NONE, NONE, SWEET}}, ANY},
  // it grows on you
  {"Little Crush", TALK, SWEET, "Round end: its number doubles.", {{END, LIFT, SELF, POWER}}},
  {"Old Grudge", TALK, HEATED, "Round end: damage their strongest card by this card's number, then boost itself by 1.", {{END, HIT, TOPFOE, POWER}, {END, LIFT, SELF, FLAT, 1}}},
  {"Inside Joke", JOKE, NONE, "Double the number on any card.", {{DEPLOY, LIFT, PICK, PICKED}}, ANY},
  {"The Long Game", TALK, PERSONAL, "Countdown 3: damage the whole opposite row by this card's number.", {{ZERO, HIT, FACING, POWER}}, FOE, false, {3}},
  // out of the draw pile
  {"Speaking Of", JOKE, NONE, "Pull the next talking point out of the draw pile and boost it by 2.", {{DEPLOY, PULL, NEXTTALK, FLAT, 2}}},
  {"Receipts", TALK, HEATED, "Deploy: pull the next argument out of the draw pile.", {{DEPLOY, PULL, NEXTARG}}},
  {"Funny Story", TALK, SWEET, "Deploy: pull the next joke out of the draw pile.", {{DEPLOY, PULL, NEXTJOKE}}},
  {"Cheat Sheet", JOKE, NONE, "Pull any card you like out of the draw pile.", {{DEPLOY, PULL, ANYPILE}}},
  {"Afterthought", TALK, PERSONAL, "Countdown 2: pull the last card out of the draw pile and boost it by 3.", {{ZERO, PULL, BOTTOM, FLAT, 3}}, FOE, false, {2}},
  // plus and minus, and it depends on the row
  {"Icebreaker", TALK, SWEET, "Deploy, any card: +2 if this is in small talk, -1 if this is in deep talk.", {{DEPLOY, MATH, PICK, FLAT, 2, NONE, NONE, NONE, -1}}, ANY},
  {"Eye Contact", TALK, SWEET, "Round end, itself: -1 in small talk, +2 in deep talk.", {{END, MATH, SELF, FLAT, -1, NONE, NONE, NONE, 2}}},
  {"Mixed Signals", TALK, HEATED, "Round end, the cards next to it: +1 in small talk, -1 in deep talk.", {{END, MATH, NEXTTO, FLAT, 1, NONE, NONE, NONE, -1}}},
  {"The Big Question", TALK, PERSONAL, "Deploy, the whole opposite row: -1 in small talk, -2 in deep talk.", {{DEPLOY, MATH, FACING, FLAT, -1, NONE, NONE, NONE, -2}}},
  {"Humblebrag", TALK, DULL, "Round end: +1 to itself in small talk, -1 to their strongest card in deep talk.", {{END, MATH, SELF, FLAT, 1}, {END, MATH, TOPFOE, FLAT, 0, NONE, NONE, NONE, -1}}},
  {"My Two Cents", ARG, NONE, "Any card: -1 if it is in small talk, -2 if it is in deep talk.", {{DEPLOY, MATH, PICK, FLAT, -1, NONE, NONE, NONE, -2, true}}, ANY},
  {"Low Blow", ARG, NONE, "Any card and those next to it: -2 in small talk, +1 in deep talk.", {{DEPLOY, MATH, PICKNEXT, FLAT, -2, NONE, NONE, NONE, 1, true}}, ANY},
  {"Keep It Light", JOKE, NONE, "Every card on the table: +1 in small talk, -1 in deep talk.", {{DEPLOY, MATH, EVERYONE, FLAT, 1, NONE, NONE, NONE, -1, true}}},
  {"Get Real", JOKE, NONE, "Every card on the table: -1 in small talk, +1 in deep talk.", {{DEPLOY, MATH, EVERYONE, FLAT, -1, NONE, NONE, NONE, 1, true}}},
  {"Backhanded Compliment", JOKE, NONE, "Any card: +2 if it is in small talk, -2 if it is in deep talk.", {{DEPLOY, MATH, PICK, FLAT, 2, NONE, NONE, NONE, -2, true}}, ANY},
};
