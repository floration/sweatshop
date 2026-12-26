// gamehelp.h - the Help word in the menu bar of every game, and where its site is. The addresses are in web\games.txt and nowhere else.
#pragma once

// x, y: where the word is in the bar. nx: where the next one can be
static void helpWord(int x, int y, const char* icon, const char* title, const char* how, int& nx) {
    if (!barWord(x, y, "Help", nx)) return; const str url = gameUrl(icon);
    openMenu(x, y + 18, { { "How to play", [=] { msg(title, how, icon); } }, { "-" }, { url, [url] { browse(url); } } });
}
