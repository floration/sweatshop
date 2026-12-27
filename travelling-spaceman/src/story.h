// story.h - what the spaceman, his mother and his boss have to say, and the bubbles and cards they say it in.
// A scene stops the game for a few lines at a turning point of the trip, each one once. In between he mutters now and then, without stopping anything.
#pragma once
#include "ui.h"

enum { W_HIM, W_MOM, W_BOSS };
struct Line { int who; const char* text; };
// SC_ZERO to SC_FAR: the first time he sets foot in the neighborhoods 1 to 5. SC_PICKET to SC_SORT: the same for 7 to 11, which come first but were added last
enum { SC_START, SC_CARPET, SC_ZERO, SC_BEAM, SC_LIGHT, SC_SWING, SC_FAR, SC_OFFICE, SC_END, SC_PICKET, SC_PARCEL, SC_LONG, SC_GATES, SC_SORT, SC_N };
static const std::vector<Line> SCENES[SC_N] = {
    { { W_HIM, "Day one. New cap, and a whole street waiting for its mail." }, { W_MOM, "Sweetie! It's your mother. Did you eat?" }, { W_HIM, "Mom, I'm at work. Also, I'm wearing a helmet." }, { W_MOM, "So that's a no. Did they at least give you a nice bag?" }, { W_HIM, "I found one behind the radiator. It's a bit dusty." }, { W_MOM, "How exciting! Keep your cap on." }, { W_HIM, "There's a handbook in it, too. Page one: walk to the door." } },
    { { W_HIM, "A red carpet! For me?" }, { W_MOM, "Of course it's for you. How is the weather up there?" }, { W_HIM, "There isn't any, Mom. There is no air." }, { W_MOM, "Then take a scarf." } },
    { { W_HIM, "Shiny. But metal doesn't hold on to anybody." }, { W_HIM, "If I step out there, I don't think I'll stop." }, { W_MOM, "Out where? What are you stepping on?" }, { W_HIM, "Bad signal, Mom! Kssshhh! Bye!" } },
    { { W_MOM, "What is that humming?" }, { W_HIM, "Lasers. Everybody on this street has one." }, { W_MOM, "Don't you look into them." }, { W_HIM, "I'm bringing them mirrors. By express mail." }, { W_MOM, "Oh, that will make it much better." } },
    { { W_HIM, "The bridges here are made of light. Sometimes somebody switches them off." }, { W_MOM, "How rude. Who does that?" }, { W_HIM, "So far? Me." } },
    { { W_HIM, "They have a switch for the gravity here." }, { W_MOM, "I told your father those were real!" }, { W_HIM, "And what did he say?" }, { W_MOM, "Not much, dear. He was on the ceiling." } },
    { { W_HIM, "The end of the street. Head Office can't be far now." }, { W_MOM, "Your boss must be so proud of you." }, { W_HIM, "We've never met. All I ever got was a note. It said: Deliver." }, { W_MOM, "Short and clear. I like that." } },
    { { W_HIM, "Head Office. This is it. Cap straight, tie straight." }, { W_HIM, "Which way is straight?" } },
    { { W_BOSS, "So you are the one with the missing mailbag." }, { W_HIM, "The what?" }, { W_BOSS, "That bag. We lost it ninety years ago. You're promoted!" }, { W_HIM, "Do I get a chair?" }, { W_BOSS, "You get a second bag." }, { W_MOM, "Sweetie! It's your mother. Did you eat?" }, { W_HIM, "Not yet, Mom. I'm coming home for dinner." } },
    { { W_HIM, "Fences. In space. Who are they keeping out?" }, { W_MOM, "Mailmen, dear. It was the same with your uncle." }, { W_HIM, "I'll go around." } },
    { { W_HIM, "This one is too big for the bag." }, { W_MOM, "Then lift with your knees!" }, { W_HIM, "I'm pushing it, Mom." }, { W_MOM, "Then push with your knees!" } },
    { { W_HIM, "Who builds a crate two tiles long?" }, { W_MOM, "Somebody with a very long thing." }, { W_HIM, "Good point, Mom." } },
    { { W_HIM, "The gate opens when I stand on this plate. And shuts when I walk to the gate." }, { W_MOM, "Have you tried being in two places?" }, { W_HIM, "Every single day." } },
    { { W_HIM, "The Sorting Yard. Ninety years of mail, and nobody sorted it." }, { W_MOM, "Just like your room." }, { W_HIM, "Mom. I moved out." }, { W_MOM, "Your room didn't." } },
};

enum { M_IDLE, M_SALE, M_LOSTB, M_UNDO, M_AGAIN, M_SLEEP, M_KINDS };
static const std::vector<const char*> MUTTER[M_KINDS] = {
    { "Take your time. The asteroids aren't going anywhere. Well, they are.", "My nose itches. I'm in a helmet. This is a problem.", "Nobody ever mails a chair when you need one.", "They told me not to look down. They didn't say which way that is.", "If I stand still long enough, they'll think I'm a garden gnome." },
    { "Delivered! And only a little bent.", "They look happy. I think. Hard to tell with those eyes.", "Neither snow nor rain. Nobody said anything about vacuum.", "Mom is going to hear about this one.", "The bag never gets any lighter. Then again, nothing does up here." },
    { "I saw my whole life go by. It was mostly doors.", "Let's not tell Mom about that.", "Space is very big. I checked." },
    { "None of that ever happened.", "I'm walking backwards. Very professional.", "Time travel. The mail has never been this early." },
    { "Fresh start. Same cap.", "Let's all pretend I just got here.", "Take two." },
    { "Mmh... return to sender...", "Five more parcels, Mom...", "No... this side up...", "Zzz... insufficient postage..." },
};

// t in lines no wider than w
static std::vector<std::string> inLines(const Font& f, const char* t, float s, float w) {
    std::vector<std::string> o; std::string line, word; for (;; t++) { if (*t && *t != ' ') { word += *t; continue; } const std::string q = line.empty() ? word : line + " " + word; if (!line.empty() && f.width(q.c_str(), s) > w) { o.push_back(line); line = word; } else line = q; word.clear(); if (!*t) break; } if (!line.empty()) o.push_back(line); return o;
}
// only the first n letters, but laid out as if all were there, so no word jumps to the next line while it is being said
static void typed(Ui& ui, const std::vector<std::string>& l, float x, float y, float s, u32 c, int n) { for (size_t i = 0; i < l.size() && n > 0; i++) { ui.text(x, y + i * s * 1.9f, s, l[i].substr(0, n).c_str(), c); n -= (int)l[i].size() + 1; } }
// a speech bubble with its tip at x, y. It stays between top and the bottom of the screen
static void bubble(Ui& ui, const char* t, int n, float x, float y, float top, float a) {
    const float s = 15; const std::vector<std::string> l = inLines(*ui.f, t, s, 360); float w = 0; for (const std::string& q : l) w = tmax(w, ui.f->width(q.c_str(), s)); w += 44; const float h = l.size() * s * 1.9f + 22; x = clampf(x, 60, ui.W - 60); const float X = clampf(x - w / 2, 16, ui.W - w - 16), Y = clampf(y - h - 20, top, 700 - h);
    ui.box(X + 5, Y + 7, w, h, 16, fade(C_INK, 0.5f * a)); if (y - 20 > top + h - 1) ui.arrow(x, Y + h + 5, 0, 1, 15, fade(C_CREAM, a)); ui.box(X, Y, w, h, 16, fade(C_CREAM, a)); typed(ui, l, X + 22, Y + 17, s, fade(C_INK, a), n);
}
// who is on the other end, in a round picture. j: hops while talking
static void portrait(Ui& ui, int who, float x, float y, float r, float j) {
    auto disc = [&](float X, float Y, float R, u32 c) { ui.box(x + (X - R) * r, y + (Y - R) * r, 2 * R * r, 2 * R * r, R * r, c); }; auto bar = [&](float X, float Y, float w, float h, float q, u32 c) { ui.box(x + (X - w / 2) * r, y + (Y - h / 2) * r, w * r, h * r, q * r, c); }; const u32 visor = rgba(0.13f, 0.17f, 0.30f), brown = rgba(0.36f, 0.20f, 0.14f), pink = rgba(0.93f, 0.52f, 0.60f);
    disc(0, 0, 1.08f, C_INK); disc(0, 0, 1, who == W_MOM ? C_TEAL : C_ORANGE);
    if (who == W_MOM) { // curlers, glasses, a necklace
        for (int k = -2; k <= 2; k++) { const float X = k * 0.25f, Y = -0.50f + 0.055f * k * k + j; bar(X, Y, 0.23f, 0.30f, 0.09f, pink); bar(X, Y, 0.23f, 0.05f, 0.02f, C_CREAM); } disc(0, 0.10f + j, 0.56f, C_CREAM); bar(0, 0.12f + j, 0.88f, 0.60f, 0.28f, visor);
        for (int k = -1; k <= 1; k += 2) { disc(k * 0.21f, 0.10f + j, 0.18f, C_GOLD); disc(k * 0.21f, 0.10f + j, 0.135f, visor); disc(k * 0.21f - 0.04f, 0.06f + j, 0.04f, C_WHITE); } bar(0, 0.09f + j, 0.10f, 0.04f, 0.02f, C_GOLD); for (int k = -2; k <= 2; k++) disc(k * 0.17f, 0.80f - 0.035f * k * k, 0.075f, C_CREAM);
    } else { // a very tall hat, a monocle and a moustache
        bar(0, -0.62f + j, 0.62f, 0.52f, 0.05f, brown); bar(0, -0.45f + j, 0.62f, 0.10f, 0.0f, C_GOLD); disc(0, 0.10f + j, 0.54f, C_CREAM); bar(0, 0.06f + j, 0.86f, 0.52f, 0.25f, visor); bar(0, -0.36f + j, 1.02f, 0.10f, 0.05f, brown); disc(0.20f, 0.04f + j, 0.18f, C_GOLD); disc(0.20f, 0.04f + j, 0.135f, visor); disc(0.16f, 0.0f + j, 0.04f, C_WHITE);
        for (int k = -1; k <= 1; k += 2) { bar(k * 0.17f, 0.42f + j, 0.36f, 0.17f, 0.085f, brown); bar(k * 0.36f, 0.37f + j, 0.15f, 0.13f, 0.065f, brown); } bar(0, 0.84f, 0.26f, 0.22f, 0.04f, C_CREAM);
    }
}
// what comes out of the phone, or from behind a desk
static void voiceCard(Ui& ui, int who, const char* t, int n, float in, float time) {
    const float w = 700, s = 16, x = (ui.W - w) / 2 + 40, y = 505 + 160 * (1 - in); const std::vector<std::string> l = inLines(*ui.f, t, s, w - 150); const float h = 118; const bool talks = n < (int)strlen(t);
    ui.card(x + 7, y + 8, w, h, 12, fade(C_INK, 0.6f)); ui.card(x, y, w, h, 12, C_CREAM); ui.text(x + 114, y + 20, 12, who == W_MOM ? "Mom" : "Your Boss", who == W_MOM ? C_TEAL : C_ORANGE); typed(ui, l, x + 112, y + 48, s, C_INK, n); portrait(ui, who, x + 14, y + h / 2, 72, talks ? -0.05f * fabsf(sinf(time * 13)) : 0);
}
