// quarter_words.h - everything that is said and printed in After-Life. One line each, so more can be added easily.
// Dr. Elwood Pruitt is 81 and has worked in the Blue Mesa Research Facility since before it had a roof.
#pragma once

static const int QL_DAYS = 5;
static const char* const QL_DAY[QL_DAYS] = { "MONDAY", "TUESDAY", "WEDNESDAY", "THURSDAY", "FRIDAY" };
static const char* const QL_DAYLINE[QL_DAYS] = {
    "Five more days",
    "Four more days. The coffee is new",
    "Three more days. There is an experiment. You are not invited",
    "Two more days. It smells a little burnt",
    "The last day. Bring a pen" };
static const char* const QL_CHAPTER[QL_DAYS] = { "BLUE MESA INBOUND", "ANOMALOUS PAPERWORK", "UNFORESEEN INCONVENIENCES", "\"WE'VE GOT VISITORS\"", "FORGET ABOUT FREE TIME" };
static const char* const QL_SUBJECT =                        // on the first day, letter by letter
    "SUBJECT:\n>Dr. Elwood Pruitt\n>Male, age 81\nEDUCATION:\n>Ph.D., the subject no longer exists\nPOSITION:\n>Seated\nASSIGNMENT:\n>Form 27-B\nCLEARANCE:\n>Level 3. The elevator only goes to 2\nDISASTER RESPONSE PRIORITY:\n>Discretionary";
// the voice of the suit. O.A.P. stands for something, nobody has asked
static const char* const QL_HELLO[QL_DAYS] = {
    "Welcome to the O.A.P. Mark One protective suit, for use in hazardous office conditions.",
    "Welcome back. Vital signs: some.",
    "High-impact reaction to breakfast detected. Please sit down.",
    "Warning. Hazardous colleague detected.",
    "This suit is due back on Friday. Today is Friday." };
static const char* const QL_SUITKNEES = "Warning. Knees critical.|Seek seating immediately.|Minor joint detected. It is also a major joint.|User standing is imminent. User standing is no longer imminent.";
static const char* const QL_SUITCRAMP = "Minor fracture detected. It is from 1987.|Hand failure. The other hand has been informed.|Automatic massage engaged. There is no automatic massage.";
static const char* const QL_SUITHEAL = "Lubricant administered.|Knees restored to 1974 levels. They were bad in 1974.|Synthetic cartilage applied.";
static const char* const QL_SUITPOWER = "Power is up. Expect nothing.|Suit charged. The knees do half of the work now, the suit does the other half.|Battery accepted.";
static const char* const QL_TORCH = "The flashlight. Its battery is in the remote control. The remote control is at home.|Click. No. Click. No.|I will switch it on when it gets brighter.";

// ------------------------------------------------------------------ the forms
enum { QT_SECURITY, QT_SCIENCE, QT_ACCOUNTS, QL_TRAYS }; static const char* const QL_TRAY[QL_TRAYS] = { "SECURITY", "SCIENCE", "ACCOUNTS" };
enum { QS_NONE, QS_YES, QS_NO };                             // which stamp a form wants, and which box
struct QlForm {
    int day; const char *no, *title, *body, *how;            // how: the small print. The self test checks that it says the same as the five numbers below
    int stamp; bool sign, staple; int tick, tray;
};
static const QlForm QL_FORMS[] = {
    // Monday
    { 0, "27-B", "Request for a New Pen", "My pen is empty. I have been pressing harder since April. I am asking for one (1) pen. Blue, if there is a choice.\n\nDr. Oates, Sector C",
        "Stamp DENIED. Send to ACCOUNTS.", QS_NO, false, false, 0, QT_ACCOUNTS },
    { 0, "3", "Receipt of This Form", "With this form you confirm that you have received this form. If you have not received this form, do not fill in this form.",
        "Sign on the line. Send to SCIENCE.", QS_NONE, true, false, 0, QT_SCIENCE },
    { 0, "112", "Lost: One Lunch", "Left in the refrigerator on level 3. Tuna. It had my name on it. It now has somebody else's name on it, over my name.\n\nDr. Fenwick",
        "Stamp APPROVED. Send to SECURITY.", QS_YES, false, false, 0, QT_SECURITY },
    { 0, "40", "Yearly Eye Test", "Can you read this?\n\nIf you can read this, you do not need this form. If you can not, please tell us which part.",
        "Tick YES. Send to SCIENCE.", QS_NONE, false, false, 1, QT_SCIENCE },
    { 0, "61-A", "Permission to Move a Chair", "From: the left side of the room. To: the right side of the room. Reason: the draft. The chair is ready. It has been ready since 1989.",
        "Stamp APPROVED and sign. Send to SCIENCE.", QS_YES, true, false, 0, QT_SCIENCE },
    { 0, "8", "Birthday Collection", "For somebody in Sector F. We do not know who. There is a card. Please give two dollars or explain yourself on the back.",
        "Staple the corner, the money is in there. Send to ACCOUNTS.", QS_NONE, false, true, 0, QT_ACCOUNTS },
    // Tuesday
    { 1, "27-C", "Appeal: New Pen", "I asked for a pen. It was denied. I am writing this with a carrot. Please think about it again.\n\nDr. Oates, Sector C",
        "Stamp DENIED. Send to ACCOUNTS.", QS_NO, false, false, 0, QT_ACCOUNTS },
    { 1, "900", "Large Experiment (Wednesday)", "We would like to put the new sample into the big machine at 110 percent. The machine goes up to 100. Is that all right?\n\nThe young people from level 9",
        "Not our department. Stamp APPROVED. Send to SCIENCE.", QS_YES, false, false, 0, QT_SCIENCE },
    { 1, "14", "Elevator Inspection", "The elevator was inspected. It goes up. It goes down. It also goes a third way. We have asked it to stop that.",
        "Sign, then staple the corner. Send to SECURITY.", QS_NONE, true, true, 0, QT_SECURITY },
    { 1, "55", "Are You Satisfied?", "Your opinion matters. On a scale from yes to no, how satisfied are you with the length of the corridor?",
        "Tick NO. Send to ACCOUNTS.", QS_NONE, false, false, 2, QT_ACCOUNTS },
    { 1, "71", "Request for Shorter Corridor", "The walk to the office takes me 50 minutes. When I arrive it is time for the walk back. Could it be moved closer?\n\nE. Pruitt",
        "This is your own request. You can not approve it. Stamp DENIED and sign. Send to SECURITY.", QS_NO, true, false, 0, QT_SECURITY },
    { 1, "3", "Receipt of Form 3", "You have signed form 3. This is form 3, which says that we have it. Please sign it, so that we know that you know.",
        "Sign on the line. Staple the corner. Send to SCIENCE.", QS_NONE, true, true, 0, QT_SCIENCE },
    // Wednesday
    { 2, "900-X", "URGENT: Stop the Experiment", "The numbers are wrong! Please stop everything before 10 a.m.! This is the most important paper you will ever hold!\n\nReceived in this office: 2 p.m.",
        "Too late. Stamp DENIED. Send to SCIENCE.", QS_NO, false, false, 0, QT_SCIENCE },
    { 2, "16", "Noise Complaint", "There was a loud noise. After that there was a second noise, which was green. I have a headache and a taste of coins.\n\nDr. Fenwick",
        "Stamp APPROVED. Sign. Send to SECURITY.", QS_YES, true, false, 0, QT_SECURITY },
    { 2, "77", "Broken Lamp", "The lamp in the corridor is red now. It also turns. Nobody asked for that. Please send somebody with a ladder.",
        "Stamp APPROVED. Staple the corner. Send to ACCOUNTS.", QS_YES, false, true, 0, QT_ACCOUNTS },
    { 2, "5", "Fire Drill: Did You Take Part?", "There was a fire drill today. It was very well done. There was even a fire. Did you leave the building?",
        "Tick NO. Send to SECURITY.", QS_NONE, false, false, 2, QT_SECURITY },
    { 2, "27-D", "Second Appeal: Pen", "There is a hole in my wall. There is a light in the hole. I can see a different sky. I would like to write this down.\n\nDr. Oates",
        "Stamp DENIED. Sign. Send to ACCOUNTS.", QS_NO, true, false, 0, QT_ACCOUNTS },
    { 2, "120", "Overtime", "Because of what happened some colleagues will be here longer. Some of them will be here in other places.",
        "Sign and staple. Send to ACCOUNTS.", QS_NONE, true, true, 0, QT_ACCOUNTS },
    // Thursday
    { 3, "1", "New Employee: Kevin", "Name: KEVIN. Age: YES. Height: IT DEPENDS. Arms: 3. Earlier jobs: THE OCEAN. Can start: HAS STARTED.",
        "Welcome him. Stamp APPROVED and sign. Send to ACCOUNTS.", QS_YES, true, false, 0, QT_ACCOUNTS },
    { 3, "112", "Lost: One Dr. Fenwick", "Last seen near the refrigerator on level 3. He was holding a tuna sandwich. The sandwich was found.",
        "Stamp APPROVED. Send to SECURITY.", QS_YES, false, false, 0, QT_SECURITY },
    { 3, "33", "wEt FoRm", "we are plEased to be hEre. the cEiling is good. is it alLowed to live in the cEiling. we alrEady do",
        "tick YES. send to SCIENCE.", QS_NONE, false, false, 1, QT_SCIENCE },
    { 3, "18", "Visitors Without a Badge", "Several visitors were seen without a badge. Some of them were seen without a front. Rules are rules.",
        "Stamp DENIED. Staple the corner. Send to SECURITY.", QS_NO, false, true, 0, QT_SECURITY },
    { 3, "27-E", "Pen", "PEN\n\nPEN\n\nit is quiet in here now. dr. oates",
        "Stamp DENIED. Send to ACCOUNTS.", QS_NO, false, false, 0, QT_ACCOUNTS },
    { 3, "202", "Use of a Crowbar Indoors", "A man in an orange suit was seen hitting boxes with a crowbar. There was nothing in the boxes. He looked in every one.",
        "Sign. Send to SECURITY.", QS_NONE, true, false, 0, QT_SECURITY },
    // Friday. The last one always comes last
    { 4, "27-F", "Your Pen Has Arrived", "Dear Dr. Oates,\n\nenclosed you will find one (1) pen. Blue. We are sorry that it took a while.",
        "Staple the pen to the form. Send to ACCOUNTS.", QS_NONE, false, true, 0, QT_ACCOUNTS },
    { 4, "2", "Employee of the Week", "Kevin has been here for one day. He is never late, because he is in the ceiling. Everybody likes Kevin.",
        "Stamp APPROVED. Send to SCIENCE.", QS_YES, false, false, 0, QT_SCIENCE },
    { 4, "44", "Was It Your Fault?", "Something happened on Wednesday. We are asking everybody. Did you approve the large experiment?",
        "Tick NO and sign. Send to SECURITY.", QS_NONE, true, false, 2, QT_SECURITY },
    { 4, "9", "End of the World", "The world may end on Saturday. Please empty your desk before you leave and turn off the light.",
        "Sign. Staple the corner. Send to SCIENCE.", QS_NONE, true, true, 0, QT_SCIENCE },
    { 4, "65", "Application for Retirement", "After 58 years I would like to stop.\n\nDr. Elwood Pruitt, 81\n\nThis form counts only if it is complete. Take your time.",
        "Stamp APPROVED. Sign. Staple the corner. Send to ACCOUNTS.", QS_YES, true, true, 0, QT_ACCOUNTS },
};
static const int QL_FORM_N = (int)(sizeof QL_FORMS / sizeof *QL_FORMS);
static const int QL_QUOTA[QL_DAYS] = { 4, 5, 5, 5, 5 };      // how many of them come in on each day

// ------------------------------------------------------------------ on the way. The voice in the tram: first meters, then what it says
struct QlTold { float at; const char* s; };
static const QlTold QL_TRAM[QL_DAYS][4] = {
    { { 2, "Good morning, and welcome to the Blue Mesa automated tram. It is 8:47 a.m." }, { 16, "The temperature is 68 degrees. On some levels it is not." }, { 30, "Please keep your arms and legs. You will need them for work." }, { 44, "You will arrive shortly. Dr. Pruitt, you may begin to stand up." } },
    { { 2, "Good morning. This is the same tram as yesterday." }, { 16, "A reminder: the green liquid is not for drinking. The blue liquid is a color error of the green liquid." }, { 30, "Today is somebody's birthday. Statistically." }, { 44, "Next stop: Sector E, offices, archive, and bench." } },
    { { 2, "Good morning. Today there is an experiment. Expected danger: some." }, { 16, "Should you see a second sky, please report it to the first person you see." }, { 30, "The cafeteria has soup. The soup has been asked to remain calm." }, { 44, "Have a safe day. This is a recording. I have never been here." } },
    { { 2, "Good. Morning. Welcome. To. Well." }, { 16, "The temperature is." }, { 30, "Please do not feed the colleagues in the ceiling." }, { 44, "Days without an incident: thank you for asking." } },
    { { 2, "Good morning, Dr. Pruitt. It is just us now." }, { 16, "I looked up how long you have been riding with me. It is 4 years, without the stops." }, { 30, "They gave me a face once, for the poster. Nobody hung it up." }, { 44, "This is your stop. It was always your stop." } },
};
// people who stand around. who: a row of QL_CAST; x, y: where; turn: where they look, in degrees
enum { QC_BALD, QC_BUN, QC_CURLY, QC_GUARD, QC_SUIT, QC_PLUMBER, QC_HAT, QC_MARINE, QC_KEVIN, QC_CRAB, QC_ALL };
struct QlStand { int day, who; float x, y, turn; const char* says; };
static const QlStand QL_STANDS[] = {
    { 0, QC_GUARD, -2.35f, 7.3f, 0, "Morning, Doc. Catch me later, I'll buy you a prune juice!" },
    { 0, QC_BALD, .72f, 14.7f, 180, "Ah, Pruitt! We passed each other here yesterday. Were you on your way in, or still on your way out?" },
    { 0, QC_BUN, 6.2f, 20.45f, 120, "Don't get up. Oh. You are up." },
    { 1, QC_GUARD, -2.35f, 7.3f, 0, "Hey, Doc. Badge? Ha, I'm kidding. Nobody would pretend to be you." },
    { 1, QC_CURLY, -.72f, 14.6f, 0, "The sample came last night! It hums. We think it likes us. Tomorrow we put it in the machine!" },
    { 1, QC_BUN, 3.0f, 20.45f, 90, "They asked me whether 110 percent is a lot. I said it depends of what." },
    { 1, QC_SUIT, 0, 21.1f, 0, nullptr },
    { 2, QC_GUARD, -2.35f, 7.3f, 0, "Big day, Doc. If you hear something loud, that's level 9. If you hear nothing, that's worse." },
    { 2, QC_BALD, .72f, 14.7f, 180, "I can't talk, Pruitt, I have to be at the machine in four minutes. Walk with me! No? No." },
    { 2, QC_CURLY, -.72f, 17.0f, 0, "I forgot my goggles! Do you think it matters? It probably does not matter." },
    { 2, QC_SUIT, .25f, 19.2f, 0, nullptr },
    { 3, QC_KEVIN, -2.35f, 7.3f, 0, "Mrrrb." },
    { 3, QC_PLUMBER, .72f, 14.7f, 180, "..." },
    { 3, QC_CRAB, -.55f, 18.6f, 0, "Skree." },
    { 3, QC_HAT, 4.6f, 20.5f, 90, "Mmmf. MMMF. Mmmf pen." },
    { 3, QC_SUIT, -.3f, 21.1f, 60, nullptr },
    { 4, QC_KEVIN, -2.35f, 7.3f, 0, "Mrrrb. Doc." },
    { 4, QC_MARINE, -.72f, 13.4f, 0, "Sir. We are the auditors. There were supposed to be no survivors in this department." },
    { 4, QC_KEVIN, .72f, 15.6f, 180, "Blorp blorp. Congra. Tulations." },
    { 4, QC_HAT, 5.9f, 20.5f, 100, "Mmmf! Mmmf mmmf blue!" },
    { 4, QC_BUN, 3.2f, 20.45f, 90, "You came to work. Elwood, there is no roof on level 2. You came to work." },
    { 4, QC_SUIT, 0, 20.9f, 0, nullptr },
};
// the man in the suit. Whenever he is seen he throws a smoke bomb at his own feet. It is a bad one, so he runs away as well. This is what Pruitt thinks of it
static const char* const QL_SUITSEEN[QL_DAYS] = {
    "There is a man in a blue suit.",
    "A man in a blue suit. He threw something at his own feet, coughed, and ran away. I hope that was not my appointment.",
    "The man in the suit again. I can still see you, young man. It is only smoke up to the knee.",
    "He did the thing with the smoke. I clapped. He seemed pleased.",
    "There he goes. In 58 years nobody has told him that we can all see him run." };
// what he answers, once, when they have said it
static const char* const QL_REPLY[QC_ALL] = {
    "What?|I am on my way in.|You look well. Who are you?|I can not stop now. I would have to start again.",
    "Good morning, Margaret.|I am up. I regret it.|What day is it? Do not tell me.",
    "That is nice.|In my day we had one machine, and it was a stove.|Ask the young people. I am also the young people's boss, I think.",
    "Good morning, Barry.|My badge is in the other coat. This is the other coat.|How are the kids? I mean mine.",
    "A man in a blue suit. He is gone. He was thin.",
    "The plumber is here. Good.|We have the same suit, and the same cane.|He does not say much. I like him.|The sink is upstairs, young man. The boxes are empty. I packed them.",
    "Dr. Oates has a new hat. It is breathing.|It suits you, Oates. Is it warm?|Not you again. Fill in the form.",
    "Auditors. They always wear green.|I have nothing to declare. I have a sandwich.|Do you have an appointment, young man?",
    "Kevin has lost weight.|He must be from Accounting.|What a firm handshake. It is still shaking.|You should see somebody about that eye, Kevin. All of them.",
    "Somebody has lost a chicken.|Shoo. Shoo. Good chicken.|It wants to sit on my head. I would also like to sit.",
};
// what he thinks while he walks
static const char* const QL_WALK = "One foot. Then the other one.|This corridor was shorter in 1974.|I came here for something. It was work.|My left knee knows it will rain.|I used to run here. Once. There was cake.|"
    "Who put a wall here? Good. I can lean on it.|I am in no hurry. That is not a decision.|If I stop now I will still be here on Thursday.|I can hear the lamps.|They moved the floor.|Halfway. Or not.|There was a bench here. I miss that bench.";
static const char* const QL_KNEES = "One moment.|The knees. One moment.|I am only looking at the wall.|You go ahead. I will catch up.|I am not stuck. I am standing.";
static const char* const QL_FIRST = "The legs do not listen anymore. The crowbar does. Click somewhere.|The crowbar first. Then the leg. Click where to.|Without the crowbar that would be called falling. Click somewhere.";
static const char* const QL_HURRY = "I am hurrying.|This is hurrying.|Faster than this is falling.";
static const char* const QL_WIPE = "There. Now they are evenly dirty.|Better. Or different.|Who made these so small?|I can see my thumb print. It is a good one.";
static const char* const QL_WALLS = "That is a wall.|Not that way.|Closed. It has been closed since the opening.|I do not work in there. Or do I.";

// ------------------------------------------------------------------ in the office. minute: after nine o'clock
// The man in the suit has a different idea every day: on Monday he stands in front of the window, on Tuesday he calls, on Wednesday he is very small (TINY),
// on Thursday he calls and is there at once, and Friday is his. This is besides the one time that one meets him on the way to the office.
enum { QE_TANNOY, QE_THINK, QE_RUN, QE_SHAKE, QE_FLASH, QE_ALARM, QE_CALM, QE_RING, QE_VISIT, QE_GONE, QE_TINY };
struct QlEvent { int day, minute, kind, who; const char* s; };   // who: for RUN, VISIT and RING (only QC_SUIT counts there); below zero: to the left
static const QlEvent QL_EVENTS[] = {
    { 0, 6, QE_THINK, 0, "First I sit. That is half of the work." },
    { 0, 50, QE_VISIT, QC_BUN, nullptr }, { 0, 62, QE_THINK, 0, "Margaret is at the window. She waved. I waved last year." }, { 0, 82, QE_GONE, 0, nullptr },
    { 0, 120, QE_TANNOY, 0, "Attention. The lost shoe on level 4 has been found. It is still warm." },
    { 0, 150, QE_VISIT, QC_SUIT, nullptr }, { 0, 172, QE_GONE, 0, "He has thrown a small stink at himself and left. He had no appointment." },
    { 0, 200, QE_RING, 0, nullptr },
    { 0, 260, QE_THINK, 0, "Quiet today. I like it when it is quiet. It is always quiet." },
    { 0, 330, QE_TANNOY, 0, "Attention. Whoever parked on the helicopter, please move." },
    { 1, 6, QE_THINK, 0, "Somebody has moved my chair. No. I have moved." },
    { 1, 24, QE_RING, QC_SUIT, nullptr },
    { 1, 60, QE_RUN, -QC_CURLY - 10, nullptr },
    { 1, 64, QE_THINK, 0, "He is carrying something that glows. They all have new telephones." },
    { 1, 150, QE_TANNOY, 0, "Attention. The sample has arrived. It asks to be called Sample." },
    { 1, 215, QE_RING, 0, nullptr }, { 1, 340, QE_SHAKE, 0, nullptr }, { 1, 346, QE_THINK, 0, "The new sample is settling in." },
    { 2, 20, QE_RUN, QC_BALD, nullptr }, { 2, 28, QE_RUN, QC_CURLY, nullptr },
    { 2, 40, QE_TINY, 0, nullptr }, { 2, 46, QE_THINK, 0, "There is something next to my coffee. It is either a crumb or a man." },
    { 2, 70, QE_TANNOY, 0, "Attention. The experiment begins now. Please hold on to something you like." },
    { 2, 84, QE_SHAKE, 0, nullptr }, { 2, 86, QE_FLASH, 0, nullptr }, { 2, 96, QE_THINK, 0, "They are vacuuming upstairs." },
    { 2, 104, QE_ALARM, 0, nullptr }, { 2, 112, QE_RUN, -QC_BALD - 10, nullptr }, { 2, 116, QE_RUN, -QC_CURLY - 10, nullptr }, { 2, 122, QE_RUN, -QC_BUN - 10, nullptr },
    { 2, 130, QE_THINK, 0, "It must be lunch. Everybody is running." },
    { 2, 160, QE_TANNOY, 0, "Attention. Please walk to the nearest exit. If the exit walks to you, use a different one." },
    { 2, 200, QE_RING, 0, nullptr },
    { 2, 250, QE_FLASH, 0, nullptr }, { 2, 254, QE_RUN, QC_KEVIN, nullptr }, { 2, 262, QE_THINK, 0, "Was that a dog? They let everybody bring a dog now." },
    { 2, 300, QE_RUN, QC_CRAB, nullptr }, { 2, 306, QE_THINK, 0, "Somebody has lost a chicken." },
    { 2, 330, QE_SHAKE, 0, nullptr }, { 2, 334, QE_THINK, 0, "Something fell. It was not me. Good." },
    { 2, 400, QE_RUN, QC_PLUMBER, nullptr }, { 2, 410, QE_THINK, 0, "The plumber. Finally." },
    { 3, 1, QE_ALARM, 0, nullptr }, { 3, 6, QE_THINK, 0, "They have changed the lamps to red. It is supposed to be warm." },
    { 3, 16, QE_SHAKE, 0, nullptr }, { 3, 24, QE_RING, QC_SUIT, nullptr }, { 3, 52, QE_THINK, 0, "Somebody is hanging up a picture. With a very fast hammer." },
    { 3, 70, QE_VISIT, QC_KEVIN, nullptr }, { 3, 84, QE_THINK, 0, "There is Kevin. He is waving. With which arm is he waving." }, { 3, 130, QE_GONE, 0, nullptr },
    { 3, 150, QE_TANNOY, 0, "Attention. To the visitors: the exit is behind you. To the staff: the visitors are behind you." },
    { 3, 180, QE_VISIT, QC_HAT, nullptr }, { 3, 188, QE_THINK, 0, "Dr. Oates is at the window. He has a hat now. He is still asking about the pen." }, { 3, 206, QE_GONE, 0, nullptr },
    { 3, 210, QE_RING, 0, nullptr }, { 3, 262, QE_RUN, QC_PLUMBER, nullptr }, { 3, 266, QE_RUN, QC_KEVIN, nullptr }, { 3, 276, QE_THINK, 0, "Now Kevin is chasing the plumber. Young people." },
    { 3, 300, QE_RUN, -QC_PLUMBER - 10, nullptr }, { 3, 312, QE_THINK, 0, "And back again." }, { 3, 380, QE_FLASH, 0, nullptr }, { 3, 386, QE_THINK, 0, "Somebody is taking photographs." },
    { 4, 5, QE_THINK, 0, "The last day. I should have brought cake. I should have told somebody." }, { 4, 12, QE_SHAKE, 0, nullptr },
    { 4, 16, QE_THINK, 0, "They are all running. There must be cake after all." }, { 4, 26, QE_FLASH, 0, nullptr }, { 4, 30, QE_TANNOY, 0, "Attention. All staff, all soldiers and all visitors: please rush in one direction. Any direction." },
    { 4, 44, QE_VISIT, QC_KEVIN, nullptr }, { 4, 50, QE_THINK, 0, "Kevin came to say goodbye. He is licking the window." }, { 4, 66, QE_GONE, 0, nullptr }, { 4, 70, QE_SHAKE, 0, nullptr },
    { 4, 78, QE_THINK, 0, "The auditors. They are looking for receipts. Loudly." }, { 4, 92, QE_RING, 0, nullptr }, { 4, 110, QE_FLASH, 0, nullptr }, { 4, 118, QE_THINK, 0, "It is hard to staple with all this running." }, { 4, 126, QE_RUN, -QC_PLUMBER - 10, nullptr },
    { 4, 140, QE_SHAKE, 0, nullptr }, { 4, 150, QE_TANNOY, 0, "Attention. The fire has been told to stop. Please wait for its answer." }, { 4, 190, QE_FLASH, 0, nullptr }, { 4, 196, QE_THINK, 0, "Fireworks. For me? No. Nobody knows that I am here." },
    { 4, 230, QE_SHAKE, 0, nullptr }, { 4, 250, QE_TANNOY, 0, "Attention. The world is safe. Correction. Attention." }, { 4, 300, QE_SHAKE, 0, nullptr }, { 4, 320, QE_FLASH, 0, nullptr }, { 4, 380, QE_SHAKE, 0, nullptr },
};
// how much goes wrong by itself. Seconds between two people who run: on his way to the office, and past his window (0: nobody runs); seconds between shots
// somewhere far away; from which minute on this is so at his desk; and who runs
struct QlChaos { float walk, desk, shots; int from; std::vector<int> who; };
static const QlChaos QL_CHAOS[QL_DAYS] = {
    { 0, 0, 0, 0, {} },
    { 0, 40, 0, 60, { QC_CURLY, QC_BALD } },
    { 13, 9, 0, 104, { QC_CURLY, QC_BALD, QC_BUN } },
    { 6.5f, 5.5f, 11, 0, { QC_BALD, QC_CURLY, QC_KEVIN, QC_CRAB, QC_BUN, QC_KEVIN } },
    { 1.5f, 1.0f, 2.2f, 0, { QC_BALD, QC_CURLY, QC_BUN, QC_GUARD, QC_MARINE, QC_MARINE, QC_MARINE, QC_KEVIN, QC_KEVIN, QC_CRAB } } };
// the telephone, one for each day. He always gets there. That is not the problem
static const char* const QL_PHONE[QL_DAYS] = {
    "Hello? They hung up. That is the third time this decade.",
    "Hello? It was my wife. She is asking when I will be home. I said Saturday.",
    "A man was shouting: do not open the. I did not open it. I do not know what it was.",
    "Hello? Somebody was breathing. Wetly. I said I would pass it on.",
    "Hello? It was Personnel. They say I retired in 1996. I said: not without the form." };
static const char* const QL_MISSED = "It has stopped. If it was important they will write a letter.|It was ringing for somebody else. I could hear it.";
static const char* const QL_REACH = "Coming.|I am coming. Do not hang up.|Nearly there. It is 40 centimeters.";
static const char* const QL_PILLS[3] = { "Push down and turn.", "Push. Down. And turn. At the same time. Who thought of this?", "It is open. Two for the hands, one for the walk home." };
static const char* const QL_COFFEE = "Cold. But it is awake.|There is a hair in it. It is mine.|Now I can read. Now I can also not hold still.|This was hot under a different president.";
static const char* const QL_CRAMP = "My hand. One moment.|It has closed by itself. It will open again.|The fingers are having a meeting.";
static const char* const QL_WAKE = "I was not sleeping. I was reading with my eyes closed.|What? Yes. Approved.|I was thinking.|Is it Friday?";
static const char* const QL_DONE = "That one is done. The world turns.|Good. Next.|Very neat. Nobody will ever read it.|Another one. I should get a medal, or a chair.|Done. I could do this until I die.";
static const char* const QL_IDLE = "I can hear my watch.|It is nice to sit.|I have sat in this chair longer than most people have been alive.|The lamp is buzzing in B flat.|What was I doing? This.";
static const char* const QL_EMPTY = "The tray is empty. Now I sit here until five.";
// ---- when the man in the suit calls. He gets a few words out, then it goes off in his booth. Nobody hangs up
static const char* const QL_CALL[2] = { "Doctor... Pruitt. I will be brief. In a moment you will hear... nothing. I will have vanished. Watch.", "Doctor... Pruitt. Me again. This time I am calling from very... far... away. You can not possibly see me." };
static const char* const QL_CALLOVER[2] = { "He did not hang up. I can still hear him on the stairs. My glasses are full of it.", "He took the telephone with him. All of it. There is a lot of cord." };
static const char* const QL_HANGUP = "I have put it down for him.";
// ---- the desk. What he says when he does something to it that the forms did not ask for
static const char* const QL_ONTABLE[4] = {                   // approved, denied, stapled, written on
    "That was the table. The table is approved.", "That was the table. The table has been denied. It is still here.", "I have stapled the table. It will not run away.", "I am writing on the table. My mother is dead, she can not stop me." };
static const char* const QL_ONTHING = "That is approved as well.|It did not ask for that.|Now it is official.|Somebody will have to file that.";
static const char* const QL_ONHAND = "That was my hand. It is staying like that until tomorrow.|My own hand. At least now there is a record of it.";
static const char* const QL_PINNED = "The staple went through. The form is now a part of the table.|I have stapled it to the table. I will pull. It will take a while.";
static const char* const QL_HOLDS = "It is stapled to the table. Pull it off first, with the bare hand.|It does not come. There is a staple in it. Pull.";
static const char* const QL_LOOSE = "There. Most of it.|It has come off. The corner stays here.";
static const char* const QL_KNOCKED = "It fell over. So did I, last week.|That was not me. It was my arm.";
static const char* const QL_SPILLED = "The coffee is on the table. It will dry. In 1961 it also dried.|There it goes. It wanted to leave before me.";
static const char* const QL_NOCOFFEE = "Empty. I will turn it over, so that nobody fills it.";
// what somebody at the window says about the state of the desk, once there is enough on it: approved, denied, stapled, written on, spilled
static const char* const QL_DESKTALK[5] = { "Elwood, you have approved the table.", "Elwood, who denied your table?", "There are staples in the table, Elwood. In the table.", "Is that your handwriting on the table? What does it say? No. Do not tell me.", "There is more coffee under your papers than in your cup." };
static const char* const QL_DESKSPEECH[5] = {                // and the same from the man in the suit, on Friday
    "I see that you have approved... your desk, Doctor. My employers will want to know how it did that.",
    "I see that your desk has been... denied. It took it better than most.",
    "You have stapled the desk, Doctor. To what... end?",
    "I have read your desk, Doctor. All of it. It is better... than the report.",
    "There is coffee on everything. I have always admired... a man who marks his territory." };
static const char* const QL_TINYSEEN[4] = { "There is a very small man on my desk. He is fixing his tie.", "It did not go off. He is looking at it. He is very disappointed.", "He ran behind the coffee. I can see his feet.", "The mug is not where he left it. Now he has to run again." };
static const char* const QL_TINYSTAMPED = "I have stamped him. He was very quick, but not quick enough.";

// ---- what one can read only through the magnifying glass. Somebody has been here before. All of them together are an achievement
enum { QZ_WOOD, QZ_NOTE, QZ_CAP, QZ_MUG, QZ_WALL, QZ_PRINT, QZ_MAT, QZ_EYE, QL_SECRETS };
struct QlSecret { int id, day; float x, y; const char* s; };   // id -1: only for fun. day -1: every day. x, y: its middle, on the desk
static const QlSecret QL_HIDDEN[] = {                        // written on the desk itself
    { QZ_WOOD, 0, 463, -43, "THE TABLE\nCAN HEAR YOU" }, { QZ_WOOD, 1, 463, -43, "THE TABLE SAYS:\nSTAMP LESS" }, { QZ_WOOD, 2, 463, -43, "I WAS A TREE.\nI REMEMBER" }, { QZ_WOOD, 3, 463, -43, "THE FOREST\nIS COMING" }, { QZ_WOOD, 4, 463, -43, "TELL MY LEAVES\nI AM SORRY" },
    { QZ_NOTE, -1, 459, 238, "DON'T TAKE THIS\nDESK. - H., 1958" },
    { QZ_MAT, 0, 264, 100, "NOTHING TO SEE HERE.\nPLEASE GO BACK TO\nTHE SMALL PRINT." }, { QZ_MAT, 1, 264, 100, "THIS MAT IS GREEN\nSO THAT YOU THINK\nOF OUTSIDE." }, { QZ_MAT, 2, 264, 100, "IF YOU FEEL A LIGHT\nPULLING, DO NOT\nPULL BACK." }, { QZ_MAT, 3, 264, 100, "THEY ARE UNDER\nTHE MAT, ELWOOD." }, { QZ_MAT, 4, 264, 100, "LAST DAY.\nYOU MAY KEEP\nTHE MAT." },
    { -1, -1, 33, 132, "NO" }, { -1, -1, 92, 132, "YES" }, { -1, -1, 62, 216, "PUT IT\nBACK" }, { -1, -1, 333, -40, "HERE LIVES THE STAPLER" },
};
static const char* const QL_CAPTEXT[QL_DAYS] = { "PUSH\nDOWN", "PUSH\nHARDER", "ASK A\nCHILD", "IT WAS\nOPEN", "WHY\nNOW" };
static const char* const QL_MUGTEXT = "IF YOU\nCAN READ\nTHIS IT\nIS EMPTY";
static const char* const QL_WALLTEXT[QL_DAYS] = { "PRUITT WAS HERE", "PRUITT IS STILL HERE", "SO WAS HE", "IT IS ALSO IN THIS WALL", "LAST ONE OUT, LIGHTS" };
static const char* const QL_PRINT[] = { "nobody checks this", "page 2 is the wall", "kevin was here", "you have good eyes", "please stop reading", "this line is legal", "the box is a lie" };
static const char* const QL_PEEK[QL_SECRETS] = {             // what he says when he finds one
    "The table is talking to me. In very small letters.", "A note from whoever had this desk before me. He was right.", "There is something written on the cap. It does not help.", "There is writing under the mug. I had to turn it over to be insulted.",
    "Somebody has scratched something into the wall. It looks like my handwriting.", "There is small print below the small print.", "The mat has an opinion.", "The knot in the wood blinked. I will not tell anybody." };
static const char* const QL_ALLFOUND = "I think that was all of it. Now I know everything. None of it was useful.";

// what the office says at the end of the day, from bad to good
static const char* const QL_REMARK[4] = {
    "Dr. Pruitt was present.",
    "Dr. Pruitt has moved some paper from one side to the other. That is the job.",
    "Solid work. Two people have noticed.",
    "Without a mistake. This has never happened. We are looking into it." };
static const char* const QL_NEWS[QL_DAYS] = {
    "Elsewhere: nothing. It was a normal day.",
    "Elsewhere: the sample was moved to level 9. It waved.",
    "Elsewhere: a hole was torn in the fabric of space. Seven sectors are missing. You were not in them.",
    "Elsewhere: a man with a crowbar reached the surface. He was sent back for his badge.",
    "Elsewhere: the world was saved by somebody else. He has not filled in the form." };
static const char* const QL_REMARKLAST = "Dr. Pruitt has left his desk without permission. Somebody will have to fill in a form for that.";
// ------------------------------------------------------------------ the end: Friday, while he stamps his own retirement
static const char* const QL_MAN = "THE MAN IN THE SUIT";
static const char* const QL_LAST[] = {                       // what the man in the suit has to say, one after the other
    "Doctor... Pruitt. The right man, in the wrong... chair.",
    "I have been watching you for 58 years. It was... mostly stapling.",
    "Do you know what a briefcase is, Doctor? It is a suitcase... that gave up. Think about that. I did. On the stairs.",
    "My employers wanted a hero. I ticked... the wrong box. We have all been very polite about it.",
    "Is it really that time... again? I do not know. I have a watch, but it is... decorative." };
static const int QL_LASTS = (int)(sizeof QL_LAST / sizeof *QL_LAST);
static const char* const QL_HEART = "Oh. That is not the knee.";
static const char* const QL_SEQUEL = "Don't hold your thumbs for a sequel.";
static const char* const QL_LAUGH = "Ha. Ha ha. HA HA HA HA HA HAAA!";
static const char* const QL_LOADING[] = { "Waking up", "Looking for the glasses", "Getting into the suit", "Out again. The other leg first", "Leaving the house at five" };
