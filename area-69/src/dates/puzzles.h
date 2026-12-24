// The dates. {who, title, a line about it, rounds, cards you may play per round, cards drawn at the start of a round,
//   {cards on the table: card, number, row}, {hand: card, number, 0}, {draw pile, top first}, {goals}}
// The self test solves every one of them and complains unless exactly one order of cards wins. To find good numbers for a new
// one, put rough numbers here and let the tuner look around them (obj\tune, see README.txt).
#pragma once
static const std::vector<Puzzle> PUZZLES = {
  {"GLORB", "Icebreaker", "Glorb has three things to say about the weather.", 3, 1, 0,
    {{C_WEATHER, 3, SMALL_T}, {C_WEATHER, 1, SMALL_T}, {C_WEATHER, 2, DEEP_T}},
    {{C_FOLLOW, 2, 0}, {C_FOLLOW, 2, 0}, {C_FOLLOW, 2, 0}}, {}, {{G_CLEAR, 0, 0}}},
  {"VESPER", "Baggage Claim", "Drop the right thing at the right time and the rest goes with it.", 3, 1, 0,
    {{C_EX, 4, SMALL_T}, {C_BAGGAGE, 2, SMALL_T}, {C_WEATHER, 2, SMALL_T}, {C_PHONE, 5, DEEP_T}},
    {{C_FOLLOW, 3, 0}, {C_NAMEDROP, 5, 0}, {C_ACTUALLY, 7, 0}}, {}, {{G_CLEAR, 0, 0}}},
  {"MORTIVANE", "Good Boy", "Everything on that side may go. Except one.", 3, 1, 0,
    {{C_DOG, 6, SMALL_T}, {C_BAGGAGE, 2, SMALL_T}, {C_WALLS, 6, SMALL_T}, {C_EX, 5, DEEP_T}},
    {{C_CHANGE, 1, 0}, {C_AGREE, 2, 0}, {C_DAD, 3, 0}, {C_NAMEDROP, 3, 0}}, {}, {{G_CLEAR, 0, 0}, {G_KEEP, C_DOG, 0}}},
  {"STHENO", "Tell Me More", "Stheno only respects a full table.", 4, 1, 1,
    {{C_SILENCE, 6, SMALL_T}, {C_WEATHER, 2, DEEP_T}},
    {{C_STORY, 4, 0}, {C_COMPLIMENT, 1, 0}, {C_OVERSHARE, 6, 0}}, {{C_GOSSIP, 2, 0}}, {{G_TOTAL, 0, 21}}},
  {"CAPTAIN YTH", "Long Silences", "Yth can wait. Your side of the table can't.", 4, 1, 1,
    {{C_SILENCE, 6, SMALL_T}, {C_LOADED, 2, SMALL_T}, {C_WEATHER, 4, DEEP_T}, {C_STORY, 5, SMALL_Y}},
    {{C_FOLLOW, 2, 0}, {C_COMPLIMENT, 2, 0}}, {{C_HONEST, 4, 0}, {C_RANT, 5, 0}}, {{G_CLEAR, 0, 0}, {G_KEEP, C_STORY, 0}}},
  {"DIONAEA", "The Closer", "You get one good argument. Make it late.", 4, 1, 1,
    {{C_BAGGAGE, 2, SMALL_T}, {C_NEEDY, 2, SMALL_T}, {C_WALLS, 5, DEEP_T}, {C_PHONE, 2, DEEP_T}},
    {{C_WARMUP, 3, 0}, {C_CLOSING, 1, 0}, {C_DAD, 2, 0}}, {{C_FOLLOW, 2, 0}, {C_ACTUALLY, 2, 0}}, {{G_CLEAR, 0, 0}}},
  {"GLORB", "Second Helping", "Some things land better the second time.", 3, 1, 0,
    {{C_BAGGAGE, 7, SMALL_T}, {C_WEATHER, 4, SMALL_T}, {C_NEEDY, 7, SMALL_T}, {C_WEATHER, 2, DEEP_T}, {C_HOTTAKE, 5, SMALL_Y}},
    {{C_CALLBACK, 1, 0}, {C_PUNCHLINE, 1, 0}, {C_CHANGE, 1, 0}, {C_FOLLOW, 5, 0}}, {}, {{G_CLEAR, 0, 0}}},
  {"DALE", "Who's Paying", "The bill comes every round and goes to whoever looks strongest.", 3, 2, 1,
    {{C_BILL, 9, DEEP_T}, {C_LOADED, 4, SMALL_T}, {C_EX, 6, SMALL_T}, {C_SILENCE, 7, SMALL_T}, {C_HOTTAKE, 7, SMALL_Y}},
    {{C_NAMEDROP, 2, 0}, {C_CALLBACK, 1, 0}, {C_AGREE, 3, 0}}, {{C_PUNCHLINE, 1, 0}, {C_HONEST, 2, 0}}, {{G_CLEAR, 0, 0}}},
};
