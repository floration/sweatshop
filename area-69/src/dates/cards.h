// Every card. {name, kind, the text on it, {what it does, and a second thing}, whom it may be pointed at, wall?}
// An ability reads: when, what, to whom, by how much, and the number if that is FLAT. The number on a card itself is set by
// each puzzle. A new card is one name here and one line below; if the text is too long for a card the self test complains.
#pragma once
enum { C_FOLLOW, C_STORY, C_COMPLIMENT, C_HOTTAKE, C_RANT, C_NAMEDROP, C_OVERSHARE, C_HONEST, C_WARMUP, C_GOSSIP,
       C_ACTUALLY, C_AGREE, C_CLOSING, C_DAD, C_PUNCHLINE, C_CHANGE, C_CALLBACK,
       C_WEATHER, C_BAGGAGE, C_EX, C_PHONE, C_SILENCE, C_WALLS, C_LOADED, C_BILL, C_NEEDY, C_DOG, C_COUNT };
static const Def CARD[C_COUNT] = {
  {"Follow-Up", TALK, "Deploy: damage an enemy by the number of cards in this row.", {{DEPLOY, HIT, PICK, INROW}}},
  {"Childhood Story", TALK, "Round end: boost the cards next to it by 1.", {{END, LIFT, NEXTTO, FLAT, 1}}},
  {"Compliment", TALK, "Deploy: boost any card by 2.", {{DEPLOY, LIFT, PICK, FLAT, 2}}, ANY},
  {"Hot Take", TALK, "Death: damage all cards in the opposite row by 3.", {{DEATH, HIT, FACING, FLAT, 3}}},
  {"Long Rant", TALK, "Round end: damage all cards in the opposite row by 1.", {{END, HIT, FACING, FLAT, 1}}},
  {"Name Drop", TALK, "Deploy: damage their strongest card by 2.", {{DEPLOY, HIT, TOPFOE, FLAT, 2}}},
  {"Overshare", TALK, "Deploy: damage the cards next to it by 2.", {{DEPLOY, HIT, NEXTTO, FLAT, 2}}},
  {"Honest Opinion", TALK, "Deploy: damage an enemy by this card's number.", {{DEPLOY, HIT, PICK, POWER}}},
  {"Warm-Up", TALK, "Round end: boost all cards in your hand by 1.", {{END, LIFT, HAND, FLAT, 1}}},
  {"Gossip", TALK, "Whenever another card dies: boost itself by 2.", {{WITNESS, LIFT, SELF, FLAT, 2}}},
  {"Well, Actually", ARG, "Damage any card by this card's number.", {{DEPLOY, HIT, PICK, POWER}}, ANY},
  {"Agree to Disagree", ARG, "Damage any card and those next to it by this card's number.", {{DEPLOY, HIT, PICKNEXT, POWER}}, ANY},
  {"Closing Argument", ARG, "Damage an enemy by this number, +1 for every card that died.", {{DEPLOY, HIT, PICK, GONE}}},
  {"Dad Joke", JOKE, "Damage all cards in any row by this card's number.", {{DEPLOY, HIT, PICKROW, POWER}}, ANY},
  {"Punchline", JOKE, "Your card hits their strongest for its number, then dies.", {{DEPLOY, HIT, TOPFOE, PICKED}, {DEPLOY, KILL, PICK}}, OWN},
  {"Change of Subject", JOKE, "Move any card to the other row on its side.", {{DEPLOY, MOVE, PICK}}, ANY},
  {"Callback", JOKE, "Trigger any card's Death effect without it dying.", {{DEPLOY, REPLAY, PICK}}, ANY},
  {"The Weather", TALK, "", {}},
  {"Emotional Baggage", TALK, "Death: damage all cards in this row by 2.", {{DEATH, HIT, ROWMATES, FLAT, 2}}},
  {"My Ex", TALK, "Death: boost all cards in this row by 2.", {{DEATH, LIFT, ROWMATES, FLAT, 2}}},
  {"Checks Phone", TALK, "Round end: boost itself by 2.", {{END, LIFT, SELF, FLAT, 2}}},
  {"Awkward Silence", TALK, "Round end: damage all cards in the opposite row by 1.", {{END, HIT, FACING, FLAT, 1}}},
  {"Walls Up", TALK, "Other cards in this row can't be picked.", {}, FOE, true},
  {"Loaded Question", TALK, "Death: damage all cards in the opposite row by 3.", {{DEATH, HIT, FACING, FLAT, 3}}},
  {"The Bill", TALK, "Round start: damage your strongest card by 2.", {{START, HIT, TOPFOE, FLAT, 2}}},
  {"Needs Attention", TALK, "Whenever another card dies: boost itself by 1.", {{WITNESS, LIFT, SELF, FLAT, 1}}},
  {"Late Dog", TALK, "They loved that dog. Don't let it die.", {}},
};
