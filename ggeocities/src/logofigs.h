// logofigs.h - the little pictures of the operator logos, one X per dot, none taller than the 14 dots of a phone line. Rows end with a slash. Included by logos.h.
// To add one: a name and its rows, or a name and one of the formulas of lgFormula() that start with "=".
#pragma once
struct LgFig { const char *name, *art; };
static const LgFig LG_FIGS[] = {
    { "one of the icons", "" },
    { "sitting cat", ".X....X..../.XX..XX..../.XXXXXX..../.X.XX.X..../.XXXXXX..../..XXXX...X./..XXXXX...X/.XXXXXXX..X/.XXXXXXXX.X/.XXXXXXXX.X/.XXXXXXXXX./.XX.XXXXX../.XX.XXXXX.." },
    { "walking cat", ".X............X.X/X.............XXX/X............XXXX/X...........XXXXX/.X.XXXXXXXXXXXXX./..XXXXXXXXXXXXX../..XXXXXXXXXXXX.../..XXXXXXXXXXX..../..XX.XX..XX.XX.../..X...X..X...X.../.XX..XX.XX..XX..." },
    { "dog", "............XX.../...........XXXX../X..........XX.XXX/.X.........XXXXXX/.XX.......XXXXX../..XXXXXXXXXXX..../..XXXXXXXXXXX..../..XXXXXXXXXX...../..XXXXXXXXXX...../..XX.X..XX.X...../..X..X..X..X...../.XX.XX.XX.XX....." },
    { "duck", ".....XXX....../....XX.XX...../....XXXXXXX.../....XXXXX...../.....XXX....../X....XXXX...../XX.XXXXXXX..../XXXXXXXXXXX.../.XXXXXXXXXX.../..XXXXXXXX..../....XXXX......" },
    { "swan", "..........XXX../.........XX.XX./.........X...XX/.........XX..../..........XX.../...........XX../..XXXX......X../.XXXXXXX...XX../XXXXXXXXX.XXX../.XXXXXXXXXXXX../..XXXXXXXXXX.../....XXXXXX....." },
    { "elephant", "....XXXXXX......../..XXXXXXXXXXXX..../.XXXXXXXXXX.XXX.../.XXXXXXXXX.XXXXX../XXXXXXXXXX.XXX.XX./XXXXXXXXXX.XXXXXX./XXXXXXXXXXX.XXXXX./X.XXXXXXXXXXXXX.XX/X.XXXXXXXXXX.X..XX/..XXX.XXXXXX....XX/..XXX..XXXXX....XX/..XXX..XXX.....XX./..XXX..XXX........" },
    { "horse", ".............X../...........XXXX./..........XXX.XX/..........XXXXXX/X........XXXX.XX/XX.XXXXXXXXX..../X.XXXXXXXXXX..../X.XXXXXXXXXX..../..XXXXXXXXXXX.../..XX.....XX.XX../.XX.......X..XX./.X.......XX...../XX......XX......" },
    { "giraffe", "........X../.......XXX./.......X.XX/.......XXXX/......XX.../......XX.../.....XXX.../.....XX..../X.XXXXXX.../.XX.XX.X.../.XXXXXXX.../.XX..XX..../.X....X..../.X....X...." },
    { "rabbit", ".XX...XX./.XX...XX./.XXX.XXX./..XX.XX../..XXXXX../.XXXXXXX./.XX.X.XX./.XXXXXXX./.XXX.XXX./..XXXXX../.XXXXXXX./XXXXXXXXX/.XXX.XXX." },
    { "penguin", "..XXXXX../.XXXXXXX./.X.XXX.X./.XXXXXXX./..XXXXX../.XX...XX./XXX...XXX/XXX...XXX/XXX...XXX/.XX...XX./.XX...XX./..XXXXX../.XXX.XXX." },
    { "gull", "X.............X/XXX.........XXX/.XXXX.....XXXX./..XXXXXXXXXXX../....XXXXXXX..../......XXX....../.....XXXXX...../......X.X......" },
    { "bat", "......X...X....../..XXX.XX.XX.XXX../.XXXXXXXXXXXXXXX./XXXXXXX.X.XXXXXXX/XXXXXXXXXXXXXXXXX/XX.XX.XXXXX.XX.XX/X...X..XXX..X...X/........X........" },
    { "fish", ".....XXXXX....../X...XXXXXXXX..../XX.XXXXXXX.XX.../XXXXXXXXXXXXXX../.XXXXXXXXXXXXXX./XXXXXXXXXXXX..../XX.XXXXXXXXXXX../X...XXXXXXXX..../.....XXXXX......" },
    { "whale", "...........X.X..../..........X.X.X.../............X...../......XXXXXXX...../X.X..XXXXXXXXXXX../XXX.XXXXXXXXXX.XX./.XXXXXXXXXXXXXXXX./..XXXXXXXXXXXX..../...XXXXXXXXXXXXX../....XXXXXXXXXX...." },
    { "turtle", "....XXXXX....../...X.X.X.X..XX./..X.X.X.X.XXX.X/..XX.X.X.XXXXXX/.XXXXXXXXXXX.../X.XXXXXXXXX..../..XX.....XX..../..XX.....XX...." },
    { "snail", "............X.X/...XXXXX....X.X/..X.....X..XXXX/.X..XXX..X.XXXX/.X.X...X.X.XXX./.X.X.X.X.X.XXX./.X..XX.X.XXXXX./..X....XXXXXXX./...XXXXXXXXXX../.XXXXXXXXXXXX.." },
    { "spider", "..X..X...X..X../.X..X.....X..X./.X..X.XXX.X..X./..XX.XXXXX.XX../....XXXXXXX..../.XXX.XXXXX.XXX./X...X.XXX.X...X/...X.X.X.X.X.../..X..X...X..X../..X.........X.." },
    { "butterfly", "....X.....X..../XXX..X...X..XXX/XXXXX.X.X.XXXXX/XX..XX.X.XX..XX/XX..XXXXXXX..XX/XXXXXXXXXXXXXXX/.XXXXXXXXXXXXX./..XXX.XXX.XXX../.XX.XX.X.XX.XX./.XXXXX.X.XXXXX./..XXX.....XXX.." },
    { "owl", "X.........X/XXXXXXXXXXX/XX...X...XX/XX.X.X.X.XX/XX...X...XX/XXXX.X.XXXX/.XXXX.XXXX./.XX.X.X.XX./.XXX.X.XXX./..XX.X.XX../..XXXXXXX../...XX.XX..." },
    { "frog", ".XXX.....XXX./X.X.X...X.X.X/X...XXXXX...X/XXXXXXXXXXXXX/XXXXXXXXXXXXX/XX.........XX/XXXXXXXXXXXXX/.XXXXXXXXXXX./XX.XXXXXXX.XX/XXX.......XXX" },
    { "crocodile", "..............XX....../XX..X.X.X.X.XXX.XXXXXX/.XXXXXXXXXXXXXXXXXXXXX/..XXXXXXXXXXXXX.X.X.X./....XXXXXXXXXXXXXXXXX./....XX.....XX........./...XX.....XX.........." },
    { "dinosaur", "........XXXXXX./.......XX.XXXXX/.......XXXXXXXX/.......XXXXX.../.......XXXXXXX./X.....XXXXX..../XX...XXXXXXX.../XXXXXXXXXXX.X../.XXXXXXXXXX..../..XXXXXXXX...../....XXXXX....../....XX.XX....../....X...X....../....XX..XX....." },
    { "sheep", "...XX.XX.XX..../..XXXXXXXXXX.../.XXXXXXXXXXXXX./XXXXXXXXXXXXXXX/XXXXXXXXXXXX.XX/.XXXXXXXXXXXXXX/XXXXXXXXXXXXX../.XXXXXXXXXXX.../..X.X...X.X..../..X.X...X.X...." },
    { "teddy bear", ".XX.....XX./XXXX...XXXX/XXXXXXXXXXX/.XXXXXXXXX./.XX.XXX.XX./.XXXX.XXXX./.XXX...XXX./..XXXXXXX../.XXXXXXXXX./XXXX...XXXX/XXX.....XXX/.XXX...XXX./.XXXX.XXXX." },
    { "man", "..XXX../..XXX../..XXX../...X.../.XXXXX./XXXXXXX/X.XXX.X/X.XXX.X/X.XXX.X/..XXX../..X.X../..X.X../.XX.XX." },
    { "woman", "..XXX../.XXXXX./.XXXXX./...X.../.XXXXX./X.XXX.X/X.XXX.X/..XXX../.XXXXX./XXXXXXX/..X.X../..X.X../..X.X.." },
    { "dancer", "X...XXX...X/.X..XXX..X./.X..XXX..X./..X..X..X../...XXXXX.../....XXX..../....XXX..../....XXX..../...XXXX..../..XX..XX.../.XX....XX../.X......X../XX......XX." },
    { "raver", "....XXX.../....XXX.../....XXX..X/X....X..X./.X.XXXXX../..XXXXX.../....XXX.../....XXX.../....XXXX../...XX..XX./...X....X./...X...XX./..XX......" },
    { "runner", ".......XXX../.......XXX../.......XXX../...XXXXX..../..X.XXX.X.X./.X..XXX..X../....XXX...../...XXXX...../..XX..XX..../XXX....XX.../X.......X.../........XX.." },
    { "skateboarder", ".....XXX...../.....XXX...../.....XXX...X./.X....X...X../..X.XXXXXX.../...XXXXX...../.....XXX...../.....XXXX..../....XX..XX.../....X....X.../...XX....XX../.XXXXXXXXXXXX/...X......X.." },
    { "robot", ".....X...../.....X...../..XXXXXXX../..X.XXX.X../..XXXXXXX../..XX...XX../..XXXXXXX../X.........X/XXXXXXXXXXX/X.XX.X.XX.X/X.XXXXXXX.X/..XX...XX../.XXX...XXX." },
    { "witch", ".......XX.........../......XXX.........../.....XXXXX........../...XXXXXXXXX......../......XXX.........../......XXXX........../.....XXXXXX........./XX..XXXXXXXXX......./XXXXXXXXXXXXXXXXXXXX/XX...XXXXX........../.......XX.........../.......XXX.........." },
    { "alien", "..XXXXXXX../.XXXXXXXXX./XXXXXXXXXXX/XXXXXXXXXXX/X...XXX...X/X....X....X/XX...X...XX/XXX..X..XXX/.XXXXXXXXX./..XXX.XXX../...XXXXX.../....XXX...." },
    { "skull", "..XXXXXXX../.XXXXXXXXX./XXXXXXXXXXX/XX...X...XX/XX...X...XX/XX...X...XX/XXXXX.XXXXX/.XXX...XXX./..XXXXXXX../..X.X.X.X../..X.X.X.X../...XXXXX..." },
    { "ghost", "...XXXXX.../..XXXXXXX../.XXXXXXXXX./.XX..X..XX./.XX..X..XX./XXXXXXXXXXX/XXXXXXXXXXX/XXXX...XXXX/XXXX...XXXX/XXXXXXXXXXX/XXXXXXXXXXX/X.XX.X.XX.X" },
    { "pumpkin", "......XX....../.....XX......./..XXXXXXXXXX../.XXXXXXXXXXXX./XXX.XXXXXX.XXX/XX...XXXX...XX/XXXXXX..XXXXXX/XXXXXXXXXXXXXX/XX..X..X..X.XX/XXX........XXX/.XXXXXXXXXXXX." },
    { "space bug", ".X..XXX..X./..XXXXXXX../.XXXXXXXXX./XX..XXX..XX/XXXXXXXXXXX/..X.X.X.X../.X.X...X.X./X...X.X...X" },
    { "heart", "..XXX.XXX../.XXXXXXXXX./XXXXXXXXXXX/XXXXXXXXXXX/XXXXXXXXXXX/.XXXXXXXXX./..XXXXXXX../...XXXXX.../....XXX..../.....X....." },
    { "broken heart", "..XXX...XXX../.XXXX..XXXXX./XXXXXX..XXXXX/XXXXX..XXXXXX/XXXXXX..XXXXX/.XXXXXX..XXX./..XXXX..XXX../...XXXX..X.../....XX..X..../.....XX....../......X......" },
    { "star", ".....X...../.....X...../....XXX..../....XXX..../XXXXXXXXXXX/.XXXXXXXXX./..XXXXXXX../...XXXXX.../..XXXXXXX../..XXX.XXX../.XX.....XX." },
    { "moon", "....XXXX./..XXXX.../.XXXX..../.XXX...../XXXX...../XXXX...../XXXX...../XXXX...../.XXXX...X/.XXXXXXXX/..XXXXXX./....XXX.." },
    { "sun", "......X....../..X...X...X../...X.....X.../.....XXX...../....XXXXX..../...XXXXXXX.../XX.XXXXXXX.XX/...XXXXXXX.../....XXXXX..../.....XXX...../...X.....X.../..X...X...X../......X......" },
    { "cloud", ".....XXXX......./...XX....XXX..../..X.........X.../.X..........XXX./X..............X/X..............X/.X............X./..XXXXXXXXXXXX.." },
    { "note", "...XX../...X.X./...X..X/...X..X/...X.X./...X.../...X.../.XXX.../XXXX.../XXXX.../.XX...." },
    { "two notes", "..XXXXXXXXX/..XXXXXXXXX/..X.......X/..X.......X/..X.......X/..X.......X/..X.......X/XXX.....XXX/XXX.....XXX/XXX.....XXX/.X.......X." },
    { "palm tree", "...XXX..XXX../.XXX.XXXX.XXX/XX..XXXXXX..X/X..XX.XX.XX../..XX..XX..XX./..X..XXX...X./.....XX....../.....XX....../....XX......./....XX......./....XX......./...XXX......./.XXXXXXXX...." },
    { "pine", "....X..../...XXX.../...XXX.../..XXXXX../...XXX.../..XXXXX../.XXXXXXX./..XXXXX../.XXXXXXX./XXXXXXXXX/....X..../....X...." },
    { "tree", "..XXXXX../.XXXXXXX./XXXXXXXXX/XXX.XXXXX/XXXXXX.XX/.XXXXXXX./..XXXXX../....X..../....X..../....X..../...XXX..." },
    { "cactus", "...XXX.../...XXX.../...XXX.XX/XX.XXX.XX/XX.XXX.XX/XX.XXXXXX/XXXXXXXX./.XXXXX.../...XXX.../...XXX.../...XXX.../..XXXXX.." },
    { "daisy", "..XX.XX../.XXXXXXX./XXXX.XXXX/.XX...XX./XXXX.XXXX/.XXXXXXX./..XX.XX../....X..../XX..X..XX/XXX.X.XXX/.XXXXXXX./...XXX.../....X...." },
    { "rose", "..XXXXX../.X.XXX.X./XX.X.X.XX/XXX.XX.XX/XX.XXX.XX/.XX...XX./..XXXXX../....X..../.XX.X..../XXXXX.XX./..XXXXXXX/....XXX../....X...." },
    { "tulip", ".X..X..X./.XX.X.XX./.XXXXXXX./.XXXXXXX./.XXXXXXX./..XXXXX../...XXX.../....X..../X...X...X/XX..X..XX/.XX.X.XX./..XXXXX../....X...." },
    { "clover", "....XX.XX..../....XXXXX..../....XXXXX..../.XX..XXX..XX./XXXXX.X.XXXXX/XXXXXXXXXXXXX/XXXXX.X.XXXXX/.XX..XXX..XX./....XXXXX..../....XXXXX..../....XX.XX..../.......X...../........XX..." },
    { "mushroom", "....XXXXX..../..XXX..XXXX../.XXXX..XXXXX./.X..XXXXX..X./XX..XXXXX..XX/XXXXXX.XXXXXX/.XXXXXXXXXXX./....X...X..../....X.X.X..../....X...X..../....XXXXX...." },
    { "cherries", ".......XXXX./......X.XXXX/.....X...XX./....X.X...../...X...X..../...X....X.../.XXXX..XXXX./X.XXXXX.XXXX/XXXXXXXXXXXX/XXXXXXXXXXXX/.XXXX..XXXX." },
    { "apple", "......XX.../.....XX..../.....X...../..XXX.XXX../.XXXXXXXXX./XX.XXXXXXXX/X.XXXXXXXXX/X.XXXXXXXXX/XXXXXXXXXXX/.XXXXXXXXX./..XXXXXXX../...XX.XX..." },
    { "house", ".........XX../......X..XX../.....XXX.XX../....XXXXXXX../...XXXXXXXX../..XXXXXXXXXX./.XXXXXXXXXXXX/..X........X./..X.XX..XX.X./..X.XX..XX.X./..X.....XX.X./..XXXXXXXXXX." },
    { "castle", "X.X.X.....X.X.X/XXXXX.....XXXXX/.XXX..X.X..XXX./.X.X.XXXXX.X.X./.XXXXXXXXXXXXX./.XXXXXXXXXXXXX./.X.XXXX.XXXX.X./.XXXXX...XXXXX./.XXXXX...XXXXX./.XXXXX...XXXXX./XXXXXX...XXXXXX" },
    { "iron tower", ".....X...../.....X...../.....X...../....XXX..../.....X...../....X.X..../....XXX..../....X.X..../...XXXXX.../...X.X.X.../..XXXXXXX../..XX...XX../.XX.....XX./XXX.....XXX" },
    { "car", ".....XXXXXXX....../....XX..X..XX...../...XX...X...XX..../.XXXXXXXXXXXXXXXX./XXXXXXXXXXXXXXXXXX/XX.XX.XXXXXX.XX.XX/..XXXX......XXXX../...XX........XX..." },
    { "truck", "XXXXXXXXXXXXXX......../XXXXXXXXXXXXXX......../XXXXXXXXXXXXXX.XXXX.../XXXXXXXXXXXXXX.X..XX../XXXXXXXXXXXXXX.X...X../XXXXXXXXXXXXXX.XXXXXX./XXXXXXXXXXXXXXXXXXXXXX/XX.XX.XX.XXXXXXX.XX.XX/..XXXX..XXXX....XXXX../...XX....XX......XX..." },
    { "motorbike", "...........XX...../.........XX......./.XXXXX..XXXX....../..XXXXXXXXXXX...../....XXXXXXX.XX..../.XXXX.XXXXX..XXXX./X....XXXXXX.X....X/X.XX.XXXXXXXX.XX.X/X.XX.XXXX...X.XX.X/X....X......X....X/.XXXX........XXXX." },
    { "steam engine", "XXXXXXX.......XXX./.X...X..XX.....X../.X...X..XX.....X../.X...XXXXXXXXXXXX./.XXXXXXXXXXXXXXXX./.XXXXXXXXXXXXXXXX./.XXXXXXXXXXXXXXXX./.XXXXXXXXXXXXXXXXX/..XXX..XXX..XXX.XX/.X...XX...XX...X../..XXX..XXX..XXX..." },
    { "wagon", "XXXXXXXXXXXXX/X...X...X...X/X...X...X...X/XXXXXXXXXXXXX/XXXXXXXXXXXXX/XXXXXXXXXXXXX/..XXX...XXX../..X.X...X.X../..XXX...XXX.." },
    { "airplane", "XX................../XXX.....XXX........./XXXX.....XXX......../XXXXXXXXXXXXXXXXX.../XXXXXXXXXXXXXXXX.XX./.XXX.X.X.X.X.X.XXXXX/..XXXXXXXXXXXXXXXXX./.......XXXX........../......XXXX.........../.....XXXX............" },
    { "sailing boat", "......X......./......XX....../......XXX...../....X.XXXX..../...XX.XXXXX.../..XXX.XXXXXX../.XXXX.XXXXXXX./......X......./XXXXXXXXXXXXXX/.XXXXXXXXXXXX./..XXXXXXXXXX.." },
    { "rocket", "....X..../...XXX.../..XXXXX../..XXXXX../..XX.XX../..XX.XX../..XXXXX../..XXXXX../.XXXXXXX./XXXXXXXXX/XX.XXX.XX/X..XXX..X/....X..../...X.X..." },
    { "flying saucer", "......XXXXX....../.....X.....X...../....X.......X..../..XXXXXXXXXXXXX../XXXXXXXXXXXXXXXXX/XX.XX.XX.XX.XX.XX/..XXXXXXXXXXXXX../....X...X...X...." },
    { "bomb", "........X.X/.......X.../......X...X/.....XX..../...XXXXX.../..XX.XXXX../.XX.XXXXXX./.X.XXXXXXX./.XXXXXXXXX./.XXXXXXXXX./..XXXXXXX../...XXXXX..." },
    { "beer", ".XX.XXX..../XXXXXXXX.../X......XXX./X.X.X..X..X/X.X.X..X..X/X.X.X..X..X/X.X.X..X..X/X.X.X..XXX./X......X.../XXXXXXXX..." },
    { "cocktail", "X.........X/XXXXXXXXXXX/.X.XX....X./..X.XX..X../...X...X.../....X.X..../.....X...../.....X...../.....X...../.....X...../...XXXXX..." },
    { "wine", "X.....X/X.....X/XXXXXXX/XXXXXXX/XXXXXXX/.XXXXX./..XXX../...X.../...X.../...X.../..XXX../.XXXXX." },
    { "bottle", ".XXX./.XXX./..X../.XXX./.XXX./XXXXX/XXXXX/X...X/X.X.X/X...X/XXXXX/XXXXX/XXXXX" },
    { "coffee", "...X..X......./....X..X....../...X..X......./............../XXXXXXXXXX..../XXXXXXXXXXXX../XXXXXXXXXX..X./XXXXXXXXXX..X./XXXXXXXXXXXX../.XXXXXXXX...../XXXXXXXXXX...." },
    { "burger", "...XXXXXXX.../.XXX.XX.XXXX./XXXXXXXXXXXXX/............./XXXXXXXXXXXXX/X.XX.XXX.XX.X/............./XXXXXXXXXXXXX/.XXXXXXXXXXX." },
    { "pizza", ".XXXXXXXXXXX./XXXXXXXXXXXXX/.X.........X./.X..XX..X..X./..X.XX....X../..X....XX.X../...X...XX.X../...X.X...X.../....X...X..../....X..X...../.....X.X...../......X......" },
    { "ice cream", "...XXX.../..XXXXX../.XX.XXXX./.X.XXXXX./XXXXXXXXX/XXXXXXXXX/.XXXXXXX./.X.X.X.X./..X.X.X../..XX.XX../...X.X.../...XXX.../....X...." },
    { "guitar", ".XXXX.XXX.............../XXXXXXXXXX..........X.X./XXXX..XXXXXXXXXXXXXXXXXX/XXX....XXXXXXXXXXXXXXXXX/XXXX..XXXXXXXXXXXXXXXXXX/XXXXXXXXXX..........X.X./.XXXX.XXX..............." },
    { "trumpet", ".....................X/......X.X.X.........XX/XX....X.X.X.......XXXX/XXXXXXXXXXXXXXXXXXXXXX/XX...X.X.X.X...X..XXXX/.....X.X.X.X...X....XX/......XXXXXXXXX......X" },
    { "microphone", "..XXXX../.X.X.XX./XX.X.X.X/X.X.X.XX/XX.X.X.X/.XXXXXX./..XXXX../..X..X../..XXXX../..XXXX../..XXXX../...XX.../...XX..." },
    { "headphones", "....XXXXX..../..XXX...XXX../.XX.......XX./.X.........X./X...........X/X...........X/XXX.......XXX/XXXX.....XXXX/XXXX.....XXXX/XXXX.....XXXX/XXX.......XXX" },
    { "cassette", "XXXXXXXXXXXXXXXXX/X...............X/X.XXXXXXXXXXXXX.X/X.XX..XXXXX..XX.X/X.X.XX.XXX.XX.X.X/X.XX..XXXXX..XX.X/X.XXXXXXXXXXXXX.X/X...............X/X...XXXXXXXXX...X/XXXXXXXXXXXXXXXXX" },
    { "telephone", "..XXXXXXXXXXXXX../.XXXXXXXXXXXXXXX./XXXX..X...X..XXXX/XXXX..XXXXX..XXXX/.....XXXXXXX...../....XXX...XXX..../...XXX.X.X.XXX.../..XXXX.....XXXX../.XXXXX.X.X.XXXXX./.XXXXXX...XXXXXX./.XXXXXXXXXXXXXXX." },
    { "mobile", "......X./......X./.XXXXXX./XX....XX/X......X/X......X/XX....XX/XXXXXXXX/XX.XX.XX/XXXXXXXX/XX.XX.XX/XXXXXXXX/.XXXXXX." },
    { "envelope", "XXXXXXXXXXXXXXXXX/XX.............XX/X.XX.........XX.X/X...XX.....XX...X/X.....XX.XX.....X/X......XXX......X/X...............X/X...............X/X...............X/XXXXXXXXXXXXXXXXX" },
    { "television", "...X.....X.../....X...X..../.....X.X...../XXXXXXXXXXXXX/X.........XXX/X.X.......X.X/X.........XXX/X.........X.X/X.........XXX/XXXXXXXXXXXXX/..XX.....XX.." },
    { "computer", ".XXXXXXXXXXXXX./.X...........X./.X.X.XXXX....X./.X.X.X.......X./.X.XXXX.XX...X./.X...........X./.XXXXXXXXXXXXX./......XXX....../XXXXXXXXXXXXXXX/X.X.X.X.X.X.X.X/XXXXXXXXXXXXXXX" },
    { "gamepad", "...XXXX....XXXX.../.XXXXXXXXXXXXXXXX./XXXX.XXXXXXXX.XXXX/XXX...XXXXXX...XXX/XXXX.XXX..XXX.XXXX/XXXXXXXXXXXXXXXXXX/XXXXX........XXXXX/.XXX..........XXX." },
    { "floppy disk", "XXXXXXXXXX./XX.XXXX.XXX/XX.XXXX.XXX/XX.XXXX.XXX/XX......XXX/XXXXXXXXXXX/XX.......XX/XX.XXXXX.XX/XX.......XX/XX.XXXXX.XX/XXXXXXXXXXX" },
    { "light bulb", "..XXXXX../.X.....X./X..X.X..X/X...X...X/X...X...X/X...X...X/.X..X..X./..XXXXX../..X...X../..XXXXX../..XXXXX../...XXX..." },
    { "lightning", "....XXXX/...XXXX./..XXXX../.XXXX.../XXXXXXXX/...XXXX./..XXXX../..XXX.../.XXX..../.XX...../.X......" },
    { "flame", "....X..../....XX.../...XXX.../..XXXX.X./.XXXXXXX./XXXXXXXXX/XXXX.XXXX/XXX..XXXX/XX...X.XX/XX.....XX/.XX...XX./..XXXXX.." },
    { "umbrella", "......X....../...XXXXXXX.../..XXXXXXXXX../.XXXXXXXXXXX./XXXXXXXXXXXXX/X..X..X..X..X/......X....../......X....../......X....../....X.X....../....XXX......" },
    { "sunglasses", "XXXXXXXXXXXXXXXXX/XXXXXXX.X.XXXXXXX/.X.XXXX...X.XXXX./.XX.XXX...XX.XXX./..XXXX.....XXXX.." },
    { "sneaker", "XXXXX.........../XXXXXX........../XXXX.XX........./XXXXX.XX......../XXXXXX.XXXXX..../XXXXXXXXXXXXXX../XXXXXXXXXXXXXXX./................/XXXXXXXXXXXXXXX." },
    { "crown", "X.....X.....X/XX...XXX...XX/XXX..XXX..XXX/XXXXXXXXXXXXX/XXXXXXXXXXXXX/XX.XX.X.XX.XX/XXXXXXXXXXXXX/............./XXXXXXXXXXXXX" },
    { "trophy", "..XXXXXXX../XXXX.XXXXXX/X.XX.XXXX.X/X.XX.XXXX.X/.XXX.XXXXX./..XXXXXXX../...XXXXX.../....XXX..../.....X...../.....X...../...XXXXX.../..XXXXXXX.." },
    { "anchor", "....XXX..../....X.X..../....XXX..../..XXXXXXX../.....X...../.....X...../.....X...../X....X....X/XX...X...XX/XXX..X..XXX/.XX..X..XX./..XXXXXXX../....XXX...." },
    { "dagger", ".......X............../.......X............../XXXXXX.XXXXXXXXXXXXXX./XXXXXX.X.............X/XXXXXX.XXXXXXXXXXXXXX./.......X............../.......X.............." },
    { "key", ".XXXX............/XX..XX.........../X....XXXXXXXXXXXX/X....XXXXXXXXXXXX/XX..XX.....XX.XX./.XXXX......XX..X." },
    { "chess knight", "...X.X..../..XXXXX.../.XX.XXXX../XXXXXXXXX./XXXXXXXXX./XX.XXXXXX./...XXXXXX./..XXXXXX../..XXXXXX../.XXXXXXXX./XXXXXXXXXX/XXXXXXXXXX" },
    { "die", "XXXXXXXXXXX/X.........X/X.XX...XX.X/X.XX...XX.X/X.........X/X....X....X/X.........X/X.XX...XX.X/X.XX...XX.X/X.........X/XXXXXXXXXXX" },
    { "hand", "....XX...../.XX.XX.XX../.XX.XX.XX../.XX.XX.XX../.XX.XX.XX.X/.XXXXXXXXXX/.XXXXXXXXXX/.XXXXXXXXX./.XXXXXXXX../..XXXXXXX../..XXXXXX.../...XXXXX..." },
    { "lips", "....XXX...XXX..../..XXXXXXXXXXXXX../.XXXXXXXXXXXXXXX./XXXX.........XXXX/XX.XXXXXXXXXXX.XX/.XXXXXXXXXXXXXXX./..XXXXXXXXXXXXX../....XXXXXXXXX..../......XXXXX......" },
    { "eye", ".....XXXXXXX...../...XX..XXX..XX.../..X...XXXXX...X../.X...XXX..XX...X./X....XXX..XX....X/.X...XXXXXXX...X./..X...XXXXX...X../...XX..XXX..XX.../.....XXXXXXX....." },
    { "paw", "...XX.XX.../...XX.XX.../XX.XX.XX.XX/XX.......XX/XX..XXX..XX/...XXXXX.../..XXXXXXX../..XXXXXXX../..XXX.XXX.." },
    { "smiley", "=smile" }, { "black smiley", "=dark" }, { "sad face", "=sad" }, { "radiation sign", "=rad" }, { "yin and yang", "=yin" }, { "peace sign", "=peace" }, { "planet with a ring", "=saturn" }, { "globe", "=globe" }, { "football", "=ball" }, { "basketball", "=basket" }, { "eight ball", "=eight" }, { "record", "=disc" }, { "target", "=target" }, { "atom", "=atom" }, { "clock", "=clock" }, { "gear", "=gear" } };
static const int NLGFIG = cnt(LG_FIGS);
static int lgId(const char* n) { for (int i = 0; i < NLGFIG; i++) if (!strcmp(LG_FIGS[i].name, n)) return i; return -1; }

static Px lgClose(const Px& a) {   // what the ink goes all the way around is paper, not a hole
    const int W = a.w + 2, H = a.h + 2; std::vector<u8> out((size_t)W * H, 0); std::vector<int> st = { 0 }; out[0] = 1; while (!st.empty()) { const int k = st.back(), x = k % W, y = k / W; st.pop_back(); static const int D[4][2] = { { 1, 0 }, { -1, 0 }, { 0, 1 }, { 0, -1 } }; for (auto& d : D) { const int X = x + d[0], Y = y + d[1]; if (X < 0 || Y < 0 || X >= W || Y >= H || out[(size_t)Y * W + X] || a.at(X - 1, Y - 1)) continue; out[(size_t)Y * W + X] = 1; st.push_back(Y * W + X); } }
    Px o = a; for (int y = 0; y < a.h; y++) for (int x = 0; x < a.w; x++) if (!a.at(x, y) && !out[(size_t)(y + 1) * W + x + 1]) o.set(x, y, GAP_); return o;
}
static Px lgFormula(const std::string& s) {
    const bool sat_ = s == "=saturn", at_ = s == "=atom"; const int W = sat_ ? 21 : at_ ? 17 : 13, H = 13; Px o(W, H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) {
        const float u = x - (W - 1) / 2.f, v = y - 6.f, d = sqrtf(u * u + v * v), a = atan2f(v, u); const bool in = d < 6.5f, rim = in && d > 5.5f, eyes = fabsf(fabsf(u) - 2) < .6f && v >= -3 && v <= -1, grin = d > 2.9f && d < 4.3f && v > .8f; bool on = false;
        if (s == "=smile") on = rim || eyes || grin; else if (s == "=dark") on = in && !eyes && !grin; else if (s == "=sad") { const float e = sqrtf(u * u + (v - 5.4f) * (v - 5.4f)); on = rim || eyes || (e > 2.6f && e < 3.9f && v < 4.2f && v > 1); }
        else if (s == "=rad") { const float q = (a - TAU / 4) / TAU * 3, w = fabsf(q - roundf(q)); on = d < 1.5f || (d > 2.4f && in && w < .25f); } else if (s == "=yin") { const float e = sqrtf(u * u + (v + 3) * (v + 3)), g = sqrtf(u * u + (v - 3) * (v - 3)); bool k = u > 0; if (e < 3) k = true; if (g < 3) k = false; if (e < 1.1f) k = false; if (g < 1.1f) k = true; on = rim || (in && k); }
        else if (s == "=peace") on = rim || (in && (fabsf(u) < .6f || (v > 0 && fabsf(fabsf(u) - v) < .8f))); else if (sat_) { const float w = v + u * .3f, e = sqrtf(powf(u / 9.6f, 2) + powf(w / 2.6f, 2)); const bool ring = fabsf(e - .94f) < .14f, front = w > 0; on = d < 5.2f ? (front ? ring || e > 1.32f : true) : ring; }
        else if (s == "=globe") on = rim || (in && (y == 6 || y == 3 || y == 9 || x == 6 || fabsf(sqrtf(powf(u / 3.4f, 2) + powf(v / 6, 2)) - 1) < .16f)); else if (s == "=ball") { bool k = d < 2.1f; for (int i = 0; i < 5; i++) { const float b = -TAU / 4 + (i + .5f) * TAU / 5; if (hypotf(u - 5.7f * cosf(b), v - 5.7f * sinf(b)) < 1.9f) k = true; const float c = -TAU / 4 + i * TAU / 5; if (fabsf(u * sinf(c) - v * cosf(c)) < .5f && u * cosf(c) + v * sinf(c) > 2) k = true; } on = rim || (in && k); }
        else if (s == "=basket") on = rim || (in && (x == 6 || y == 6 || fabsf(hypotf(u - 7.5f, v) - 5) < .55f || fabsf(hypotf(u + 7.5f, v) - 5) < .55f)); else if (s == "=eight") { static const char* const E[] = { "111", "101", "111", "101", "111" }; const bool k = fabsf(u) < 1.5f && fabsf(v) < 2.5f && E[(int)v + 2][(int)u + 1] == '1'; on = in && (d > 3.5f || k); }
        else if (s == "=disc") { const float q = fractf(a / TAU * 2 + .12f); on = in && d > 1 && !(d > 2 && d < 2.9f) && !(q < .22f && (fabsf(d - 4.2f) < .5f || fabsf(d - 5.6f) < .4f)); } else if (s == "=target") on = in && (int)(d / 1.45f) % 2 == 0;
        else if (at_) { on = d < 1.6f; for (int i = 0; i < 3; i++) { const float b = i * TAU / 6, X = u * cosf(b) + v * sinf(b), Y = -u * sinf(b) + v * cosf(b); if (fabsf(sqrtf(powf(X / (i ? 6.6f : 7.8f), 2) + powf(Y / 2.5f, 2)) - 1) < .17f) on = true; } } else if (s == "=clock") on = rim || (x == 6 && y > 2 && y < 7) || (y == 6 && x > 5 && x < 9);
        else { const float U = fabsf(u), V = fabsf(v), D = fabsf(U - V) * .707f; on = d > 1.9f && (d < 4.7f || (U < 1.6f && V < 6.6f) || (V < 1.6f && U < 6.6f) || (D < 1.1f && d < 6.6f)); }
        if (on) o.set(x, y, INK_); else if (in && s != "=rad" && s != "=gear" && !sat_ && !at_) o.set(x, y, GAP_);
    } return o;
}
static const Px& lgFig(int id) {
    static const std::vector<Px> V = [] { std::vector<Px> v; for (auto& f : LG_FIGS) { if (f.art[0] == '=') { v.push_back(lgFormula(f.art).trim()); continue; } auto l = split(f.art, '/'); size_t w = 1; for (auto& s : l) w = std::max(w, s.size()); Px o((int)w, std::max(1, (int)l.size())); for (size_t y = 0; y < l.size(); y++) for (size_t x = 0; x < l[y].size(); x++) if (l[y][x] == 'X') o.set((int)x, (int)y, INK_); v.push_back(lgClose(o)); } return v; }(); return V[clampv(id, 0, NLGFIG - 1)];
}
static const Px& lgFig(const char* n) { return lgFig(lgId(n)); }
static Px lgScale(const Px& a, int H) {   // smaller, each new dot decided by the majority under it
    H = std::max(1, H); const int W = std::max(1, (a.w * H + a.h / 2) / a.h); if (H >= a.h) return a; Px o(W, H); for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int i = 0, g = 0, n = 0; for (int b = 0; b < 4; b++) for (int e = 0; e < 4; e++) { const u32 c = a.at((int)((x + (e + .5f) / 4) * a.w / W), (int)((y + (b + .5f) / 4) * a.h / H)); n++; i += c == INK_; g += c == GAP_; } if (i * 100 >= n * 44) o.set(x, y, INK_); else if ((i + g) * 2 > n) o.set(x, y, GAP_); } return o;
}
static Px lgFit(const Px& a, int w, int h) { int H = std::min(a.h, h); while (H > 3 && a.w * H / a.h > w) H--; return lgScale(a, H); }
// the twelve signs of the zodiac
static const LgFig LG_SIGNS[] = {
    { "ARIES", ".XX...XX./X..X.X..X/X..X.X..X/....X..../....X..../....X..../....X..../....X...." }, { "TAURUS", "X.......X/.X.....X./..XXXXX../.X.....X./X.......X/X.......X/.X.....X./..XXXXX.." }, { "GEMINI", "X.......X/.XXXXXXX./..X...X../..X...X../..X...X../..X...X../.XXXXXXX./X.......X" }, { "CANCER", "..XXXXXX./.XX.....X/X..X...../.XX...XX./.....X..X/X.....XX./.XXXXXX.." },
    { "LEO", "...XXX.../..X...X../..X...X../...X..X../.XXX..X../X..X..X../X..X..X.X/.XX....X." }, { "VIRGO", "X.XX.XX.../.X..X..XX./.X..X..X.X/.X..X..X.X/.X..X..XX./.X..X..X../.X..X.XX../.......XX." }, { "LIBRA", "...XXX.../..X...X../..X...X../...X.X.../XXXX.XXXX/........./XXXXXXXXX" }, { "SCORPIO", "X.XX.XX.../.X..X..X../.X..X..X../.X..X..X../.X..X..X.X/.X..X..XXX/.X..X...XX/.......XXX" },
    { "SAGITTARIUS", "....XXXXX/.......XX/......X.X/.X...X..X/..X.X..../...X...../..X.X..../.X...X.../X........" }, { "CAPRICORN", "X..XX..../.XX..X.../.X...X.../.X...X.../.X...XXX./.X..X...X/....X...X/...X.XXX./.XX......" }, { "AQUARIUS", "..X...X...X/.X.X.X.X.X./X...X...X../.........../..X...X...X/.X.X.X.X.X./X...X...X.." }, { "PISCES", "X.......X/.X.....X./..X...X../..X...X../XXXXXXXXX/..X...X../..X...X../.X.....X./X.......X" } };
static Px lgSign(int i) { auto l = split(LG_SIGNS[i].art, '/'); size_t w = 1; for (auto& s : l) w = std::max(w, s.size()); Px o((int)w, (int)l.size()); for (size_t y = 0; y < l.size(); y++) for (size_t x = 0; x < l[y].size(); x++) if (l[y][x] == 'X') o.set((int)x, (int)y, INK_); return o; }
