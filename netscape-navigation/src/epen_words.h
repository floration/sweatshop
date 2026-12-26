// epen_words.h - Epenstein3D: everything that is said in the house. Lists are split at | and one of them is picked.
// The owner, the servants and the top models are invented. {D} is the way to the bottle, {N} the number of doors.
#pragma once
#include "room.h"

static const char* const EP_LOADING[] = { "Building the same room 90 times", "Hanging the doors", "Removing the oil from the doors", "Telling the servants nothing" };

// ---- servants. They work here, so sometimes they know something
static const char* const EP_HINT =
    "The bottle? {D}, sir. I dusted it once. It was not dusty.|I heard something slippery fall over. {D} of here.|{D}. But I say that to everybody.|A bottle was carried {D} this morning. On a pillow.|"
    "If I were a bottle I would be {D} of here. I have thought about this a lot.|{D}, sir. Behind a door. I know that does not help.|I was told not to tell you. {D}.|The cook saw it {D}. The cook has one good eye, but it is very good.|{D}. Follow the squeaking, then go the other way.";
static const char* const EP_HINT_HERE = "It is in this room, sir. I have been looking at it all day.|You are warm, sir. That is not a compliment. It is in here.|In here, sir. We were all wondering when you would come.";
static const char* const EP_SERVANT =
    "This is the blue room, sir. No. This is the other blue room.|I have been carrying this tray since 1991. Nobody has told me where.|There are {N} doors, sir. I have been bitten by four of them.|I was hired to open one door. Then you built the rest.|"
    "Dinner is in the dining room. If you find it, tell us.|I polish the left handles. Gerald does the right ones. We do not speak.|The house is not lost, sir. We are in it.|My shift ended two corridors ago.|Every portrait is of you, sir. We ran out of walls, not of portraits.|"
    "I tried butter on the hinges. Now we have mice, but they are quiet.|Sir squeaks a little himself. It is the shoes.|I left a trail of olives to find my way back. A model ate them. It was her first meal of the week.|The elevator is behind a door. It is a painting of an elevator.|"
    "I once met a man in here who was looking for the exit. He is the gardener now.|Please close the door, sir. No, do not. Please do not touch it at all.";
// ---- top models. They were booked for a party, and it has not started
static const char* const EP_MODEL =
    "I was booked for a party. In March.|Is this the kitchen? I am not hungry. I only want to look at it.|I have walked down this corridor eleven times. I was very good every time.|My agent said New York. This is mostly wallpaper.|"
    "I do not turn around for less than ten thousand dollars. So I do not know what is behind me.|I am thirty-four and I have a degree in hinges. Nobody ever asks.|That noise is a G sharp. All of your doors are G sharps.|I am not lost. I am posing.|"
    "Somebody said there would be a photographer. There is a man with a tray.|This plant and I have the same agent.|I ate an olive. It was on the floor. I followed them for an hour.|You are the owner? You look like the picture. All ninety of them.|"
    "Do not point that antenna at me. This coat has its own insurance.|It is so quiet between the doors. I had a thought in here once.|My coat is fake. My opinion of this house is real.|You want oil for a door? In Milan we just leave it open.|I would help you look, but I only have one expression, and this is it.";
// ten of them have a name and something of their own to say. In the order of EP_CAST (epen_people.h), the last ones there
struct EpModelWords { const char* name; const char* says; };
static const int EP_NAMED = 10;
static const EpModelWords EP_NAMES[EP_NAMED] = {
    { "DAGMAR, 31", "I played bass in Hamburg for nine years. Your doors are out of tune.|The hair takes two hours. I have used the time in here to do it four times.|I kicked one of your doors. It thanked me in G sharp." },
    { "YEWANDE, 29", "This dress does not fit through eleven of your doors. I have a list.|I am also an architect. I would like to speak to yours. I would like to speak to him outside.|I turned around in the corridor once. It took a paragraph." },
    { "PRISCILLA, 38", "I am knitting a map of this house. So far it is a scarf.|I sent you an invoice in March. And in April. I number them now.|The sweater is my own design. The corridor is not anybody's design." },
    { "OKSANA, 27", "I was a pilot before this. I have never been this lost in an airplane.|The suit is for skydiving. Your ceilings are too low, but I am patient.|In a cockpit every door means something." },
    { "MEI-LIN, 33", "They said it would rain. They did not say it would be inside.|I brought my own hat. It is the only thing in this house that works.|Under the sink in the green room it drips. That is the nicest sound you have." },
    { "BETTINA, 41", "I can fix the doors. I said so in March. You said you had people for that.|It is not the oil, it is the hinges. They are on upside down.|I have a wrench and a cover of a magazine. Guess which one gets me in anywhere." },
    { "SOLEDAD, 35", "The rose is real. It has been alive longer than your party.|I danced for the footman. He gave me directions. Both were wrong.|I can hear which door it is by now. That was the fourth one on the left." },
    { "INGRID, 30", "I am writing a poem about your house. It has one word and it repeats.|I am on the phone with my gallery. They want to buy the corridor.|I only wear black. It is so that I can find myself." },
    { "FARIDA, 28", "I finished my law degree in your library. It is a wall with books on it.|The glasses are for the wallpaper.|Our lawyers have met. Mine is me." },
    { "GWEN, 36", "I wore this for the year 2000. At this speed I will be here for it.|The champagne is from the party. It was flat in May.|I do not get cold. I am mostly foil." },
};
// ---- what the owner thinks
static const char* const EP_THOUGHTS =
    "This one looks familiar.|You have been here. Or in the one that looks like it.|Something squeaks, far away. It is yours.|You bought this house without looking. You are looking now.|The neighbors have moved. Twice.|"
    "Your arm is tired. It is a heavy phone.|You own a table. You own the same table everywhere.|A corridor. They are how the rooms get around.|You had a map. It is in one of the rooms.";
static const char* const EP_DOOR = "SQUEEEAK|EEEEEEEE|SKREEEK|IIIIIIIIK|KREEEEE|NNNNGEEEK";
static const char* const EP_WALL = "That is a wall. It does not squeak. It is your favorite.|A wall. You built it to have something to put doors in.|Nothing happens. Quietly.|You press the wall. This is not that kind of game.|Stone. You were told it was marble.";
static const char* const EP_PORTRAIT = "It is you, in oil. Even he has some.|You, painted in 1989. The painter was paid per tooth.|A portrait of you. He looks like he knows where it is.";
// ---- who he calls. It costs three dollars a minute
static const char* const EP_CALL =
    "You call the kitchen. It rings behind a door. You do not know which one.|Nobody picks up. They can hear the doors through the phone.|You call the hardware store. They say oil. You say yes. They hang up.|You have one new message. It is a squeak.|"
    "You call yourself. It is busy.|You order a pizza. They ask which room. You both laugh, and then only they do.|The battery lasts 20 minutes. It has said 19 since March.|You call the man who sold you the house. He says it was one room when he had it.|"
    "Your lawyer says you can not sue a hinge. He is looking into it.|No reception. You hold it higher. Now it is higher.|You call information. You ask where the oil is. They ask which city.|Wrong number. You talk for a while anyway.|"
    "You call the locksmith. He is still in here from last time.|It weighs two pounds. That is what makes it portable.";

// ---- the bottles that lie around. The last one is the one
struct EpOil { const char* name; const char* text; int score; };
static const int EP_OILS = 6;
static const EpOil EP_OIL[EP_OILS] = {
    { "OLIVE OIL", "Olive oil. Good on bread. A door is not bread.", 100 },
    { "MOTOR OIL", "Motor oil. The hinges would start, and then you would have to park them.", 200 },
    { "FISH OIL", "Fish oil. You tried it in the east wing. That is why it is locked up and nobody talks about it.", 300 },
    { "SNAKE OIL", "Snake oil. It cures everything except doors.", 500 },
    { "MIDNIGHT OIL", "Midnight oil. It is meant to be burned.", 1000 },
    { "BABY OIL", "THE BABY OIL! Mild. Clear. Made for the softest hinges.", 10000 },
};
static const int EP_BABY = EP_OILS - 1;
static const char* const EP_STORY[] = {
    "NEW YORK CITY, 1997.", "Walt Epenstein owns the largest townhouse in Manhattan. It has about 90 rooms and he has seen nine.",
    "Every door in it squeaks. The city can hear him go to the bathroom.", "Somewhere in this house is ONE BOTTLE OF BABY OIL. It is the only thing that is gentle enough for the hinges.",
    "There are no enemies. There are only servants, and top models who were booked for a party." };
