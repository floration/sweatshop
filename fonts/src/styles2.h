// The genre-free fonts: 100 of them, sorted by look instead of by game type.
#pragma once
#include "styles.h"

static void defineLooks() {
    // 16 Clean Sans
    F("Plainspoken", 16).W(44).Xh(520);
    F("Northbound", 16).W(52).Contrast(.78f).Wid(1.06f).Waist(.54f);
    F("Open Window", 16).W(46).Alt(AB_FLOW).Xh(530);
    F("Common Ground", 16).W(68).Xh(545);
    F("Side Street", 16).W(42).Sl(.17f).Xh(525);
    F("Corner Office", 16).W(50).Sq(.42f).Alt(AB_FLOW).Xh(550);
    F("Long Weekend", 16).W(44).Alt(AB_UNI).Caps(2).Wid(1.12f);
    F("Tin Roof", 16).W(48).Oct(.3f).Xh(540).Wid(1.04f);
    F("Glass Elevator", 16).W(18).Xh(480).Wid(1.05f).Waist(.44f);
    F("Middle Name", 16).W(46).Contrast(.55f).Fx(FL).Xh(490);
    // 17 Serif
    F("Second Edition", 17).W(44).Contrast(.42f).Ser(3).Xh(460);
    F("Letterhead", 17).W(36).Contrast(.45f).Ser(2).Wid(1.08f).Xh(450);
    F("Old Orchard", 17).W(50).Contrast(.5f).Ser(3).Xh(480).Rough(4);
    F("Margin Notes", 17).W(38).Contrast(.4f).Ser(3).Sl(.2f).Xh(470);
    F("Silk Thread", 17).W(36).Contrast(.1f).Ser(1, 1).Wid(.95f);
    F("Velvet Rope", 17).W(78).Contrast(.13f).Ser(1, 1).Xh(530);
    F("Marrow", 17).W(82).Contrast(.4f).Ser(2).Xh(560);
    F("Sunday Paper", 17).W(62).Contrast(.3f).Ser(3).Wid(.82f).Xh(550);
    F("Ivory Tower", 17).W(34).Contrast(.35f).Ser(2).Caps(1).Alt(AB_DECO);
    F("Paperweight", 17).W(70).Contrast(.45f).Ser(3).Caps(1).Waist(.56f);
    // 18 Slab and Typewriter
    F("Carbon Copy", 18).W(30).R().Ser(1, 1).Dist(.8f).Rough(6);
    F("Index Card", 18).W(28).R().Ser(1, 1).Xh(520);
    F("Freight Yard", 18).W(80).Ser(1, .75f).Caps(2).Wid(.9f);
    F("Bricklayer", 18).W(88).Ser(1, .8f).Fx(BR).Caps(2).Wid(1.1f);
    F("Loading Dock", 18).W(72).Ser(1, .8f).Fx(ST).Caps(2);
    F("Postmark", 18).W(54).Ser(1, .9f).Dist(.77f).Rough(8);
    F("Cast Iron", 18).W(86).Ser(1, .9f).Xh(560).Wid(1.05f);
    F("Ledger Line", 18).W(40).Ser(1, .8f).Wid(.8f).Xh(530);
    F("Toolbox", 18).W(66).Oct(.4f).Ser(1, .8f).Xh(540);
    F("Bookshelf", 18).W(58).Ser(1, .9f).Contrast(.6f).Sl(.14f);
    // 19 Script: joined-up handwriting
    F("Dear Friend", 19).W(24).R().Alt(AB_SCRIPT).Sl(.28f).Xh(430);
    F("Love Letter", 19).W(40).Cal(42, .25f).Alt(AB_SCRIPT).Sl(.3f).Xh(420);
    F("Soda Fountain", 19).W(56).R().Alt(AB_SCRIPT).Sl(.2f).Xh(500);
    F("Fast Signature", 19).W(15).R().Alt(AB_SCRIPT).Sl(.45f).Xh(340).Wid(1.25f);
    F("Recipe Box", 19).W(32).R().Alt(AB_SCRIPT).Xh(470);
    F("Neon Diner", 19).W(52).R().Alt(AB_SCRIPT).Sl(.22f).Fx(IN).Xh(500).Wid(1.1f);
    F("Wedding Cake", 19).W(34).Cal(50, .13f).Alt(AB_SCRIPT).Sl(.35f).Xh(400).Wid(1.05f);
    F("Sky Writer", 19).W(44).R().Alt(AB_SCRIPT).Sl(.1f).Rough(12).Xh(480);
    F("Fresh Paint", 19).W(66).Cal(30, .5f).Alt(AB_SCRIPT).Sl(.24f).Xh(520);
    F("School Desk", 19).W(20).R().Alt(AB_SCRIPT).Sl(.12f).Xh(500).Wid(.95f);
    // 20 Rounded
    F("Marshmallow", 20).W(98).R().Xh(600).Alt(AB_FLOW).Wid(1.2f);
    F("Soap Bubble", 20).W(70).R().Fx(OU).Alt(AB_FLOW).Xh(550).Wid(1.1f);
    F("Warm Milk", 20).W(50).R().Alt(AB_FLOW).Xh(530);
    F("Bubble Wrap", 20).W(52).R().Fx(BB | SA).Xh(560).Wid(1.15f);
    F("Dumpling", 20).W(86).R().Trap(-.18f).Fx(SA).Xh(570).Wid(1.1f);
    F("Rubber Duck", 20).W(78).R().Alt(AB_UNI).Fx(IN).Caps(2).Wid(1.15f);
    F("Lollipop", 20).W(40).R().Fx(BT | SA).Xh(530).Wid(1.1f);
    F("Noodle", 20).W(26).R().Sq(.45f).Alt(AB_FLOW).Xh(560);
    F("Pillow Fort", 20).W(88).R().Sq(.4f).Fx(VA).Caps(2).Wid(1.15f);
    F("Slow Sunday", 20).W(64).R().Alt(AB_UNI).Caps(2).Sl(.1f).Wid(1.05f);
    // 21 Art Deco
    F("Grand Lobby", 21).W(34).Alt(AB_DECO).Caps(2);
    F("Cocktail Hour", 21).W(74).Alt(AB_DECO).Caps(2).Fx(LL).Wid(1.08f);
    F("Ocean Liner", 21).W(60).Alt(AB_DECO).Caps(2).Contrast(.2f);
    F("Midnight Revue", 21).W(78).Alt(AB_DECO).Caps(2).Fx(HF).Wid(1.06f);
    F("Theater Row", 21).W(66).Alt(AB_DECO).Caps(2).Fx(IN);
    F("Champagne Toast", 21).W(14).Alt(AB_DECO).Caps(1).Xh(420);
    F("Jazz Cellar", 21).W(84).Alt(AB_DECO).Caps(2).Contrast(.14f).Wid(1.05f);
    F("Revolving Door", 21).W(72).Alt(AB_DECO).Caps(2).Fx(SPL);
    F("Penthouse", 21).W(48).Alt(AB_DECO).Caps(2).Wid(.72f).Ser(1, .6f);
    F("Chrysanthemum", 21).W(56).R().Alt(AB_DECO).Caps(2).Fx(BT).Contrast(.45f);
    // 22 Tall and Narrow
    F("Stilts", 22).W(34).Wid(.46f).Sq(.6f).Xh(580);
    F("Skyscraper", 22).W(72).Wid(.5f).Sq(.7f).Caps(2);
    F("Matchstick", 22).W(13).Wid(.42f).Sq(.5f).Caps(2).Waist(.66f);
    F("Beanpole", 22).W(48).R().Wid(.5f).Sq(.6f).Xh(590).Alt(AB_FLOW);
    F("Door Frame", 22).W(46).Wid(.5f).Sq(.7f).Caps(2).Tile(1);
    F("Tight Squeeze", 22).W(66).Wid(.52f).Oct(.45f).Caps(2);
    F("Long Story", 22).W(44).Wid(.54f).Contrast(.4f).Ser(3).Xh(560);
    F("Venetian Blind", 22).W(70).Wid(.58f).Sq(.6f).Caps(2).Scan(48, 13, 0, 1e5f);
    F("Flagpole", 22).W(38).Wid(.5f).Ser(1, .9f).Caps(2).Sq(.5f);
    F("Giraffe Neck", 22).W(42).Wid(.52f).Sq(.5f).Caps(2).Waist(.74f).Fx(FL);
    // 23 Textured
    F("Newsprint", 23).W(90).Fx(HT).Caps(2).Wid(1.1f);
    F("Pencil Shade", 23).W(80).R().Fx(HA).Caps(2).Wid(1.12f);
    F("Dry Plaster", 23).W(84).Fx(CR).Caps(2).Sq(.3f).Wid(1.05f);
    F("Potato Stamp", 23).W(78).R().Rough(16).Dist(.78f).Alt(AB_UNI).Caps(2).Wob(10);
    F("Cookie Cutter", 23).W(74).R().Fx(ZZ).Caps(2).Wid(1.12f);
    F("Worn Denim", 23).W(66).Ser(1, .8f).Fx(HA).Dist(.84f).Caps(2).Wid(1.1f);
    F("Sandpaper", 23).W(66).Dist(.7f).Rough(5).Xh(550);
    F("Moth Wing", 23).W(62).Contrast(.35f).Ser(2).Dist(.74f).Rough(6);
    F("Fade Away", 23).W(82).Fx(GS).Caps(2).Sq(.3f).Wid(1.08f);
    F("Torn Paper", 23).W(86).Fx(SPL).Rough(18).Caps(2);
    // 24 Ornamental
    F("Thornbush", 24).W(44).Contrast(.45f).Fx(TH).Ser(2).Caps(1);
    F("Heartstrings", 24).W(74).R().Holes(2).Caps(2).Wid(1.1f);
    F("Jewel Box", 24).W(72).Contrast(.45f).Ser(2).Holes(1).Caps(2).Wid(1.05f);
    F("Cut Paper", 24).W(66).Fx(SO).Caps(2).Wid(1.1f);
    F("Name Tile", 24).W(56).Tile(2).Caps(2);
    F("Poker Chip", 24).W(46).R().Tile(3).Caps(2);
    F("Marquee Bulb", 24).W(30).R().Fx(BB).Caps(2).Alt(AB_DECO).Wid(1.05f);
    F("Garden Gate", 24).W(34).R().Fx(BT | TH).Caps(1).Contrast(.6f);
    F("Lace Trim", 24).W(80).R().Fx(LL).Caps(2).Alt(AB_UNI).Wid(1.12f);
    F("Pinhole", 24).W(76).Oct(.4f).Holes(3).Caps(2);
    // 25 Pixel and Dot
    F("Cross Stitch", 25).Pix(100, 100, 6);
    F("Diamond Board", 25).Pix(100, 100, 5);
    F("Ring Binder", 25).Pix(105, 105, 7).Caps(2);
    F("Blob Grid", 25).Pix(100, 100, 8);
    F("Tall Bit", 25).Pix(70, 140, 0);
    F("Flat Bit", 25).Pix(130, 80, 0).Caps(2);
    F("Pushpin", 25).Pix(90, 110, 1).Caps(2);
    F("Bathroom Tile", 25).Pix(110, 110, 2).Caps(2);
    F("Leaning Bit", 25).Pix(80, 100, 8).Sl(.3f);
    F("Hollow Bit", 25).Pix(110, 110, 4);
}
