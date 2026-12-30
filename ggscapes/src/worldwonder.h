// worldwonder.h - ready-made worlds of rare nature and of great works, as text: one line for each node, much smaller in the program than
// code. Included by worlds.h, inside its namespace; STARTS lists them at its end.
//   name=type 'its label' [what] knob:number knob:#color d:x,z,x,z (first second third)
// name is for the lines after it, type the id in NODES, put is short for scatter, and - stands for an input with nothing in it.
#pragma once
static int g_badLines = 0; // the self-test looks at this
static void fromText(Mk& m, const char* t) {
    std::map<std::string, int> names;
    auto name = [&](const char*& p) { std::string s; while (isalnum((u8)*p) || *p == '_') s += *p++; return s; };
    while (*t) {
        while (*t == '\n' || *t == ' ') t++;
        if (!*t) break;
        std::string id, type = name(t);
        if (*t == '=') t++, id = type, type = name(t);
        const int k = nodeType(type == "put" ? "scatter" : type);
        if (k < 0) {
            g_badLines++;
            while (*t && *t != '\n') t++;
            continue;
        }
        const int n = m.node(k, "", {});
        Node& q = m.g.n[n];
        if (k == N_SCATTER) q.v[14] = (float)(n % 990 + 2);
        while (*t && *t != '\n') {
            if (*t == ' ') t++;
            else if (*t == '\'' || *t == '[') {
                const char end = *t == '[' ? ']' : '\'';
                std::string s;
                for (t++; *t && *t != end; t++) s += *t;
                if (*t) t++;
                if (end == '\'') q.label = s;
                else {
                    q.what = s;
                    if (q.label.empty() && s.find(':') != std::string::npos) q.label = s.substr(s.find(':') + 1);
                }
            } else if (*t == '(') {
                int slot = 0;
                for (t++; *t && *t != ')' && *t != '\n';) {
                    if (*t == ' ') { t++; continue; }
                    if (*t == '-') { t++, slot++; continue; }
                    const std::string s = name(t);
                    if (s.empty()) { g_badLines++, t++; continue; }
                    if (!names.count(s) || slot >= NI) g_badLines++;
                    else q.in[slot] = names[s];
                    slot++;
                }
                if (*t == ')') t++;
            } else if (*t == 'd' && t[1] == ':') {
                int c = 0;
                char* e = 0;
                for (t += 2; c < 16; t++) {
                    q.v[DOTS_AT + c++] = strtof(t, &e);
                    t = e;
                    if (*t != ',') break;
                }
                q.v[0] = (float)(c / 2);
            } else {
                char* e = 0;
                const int at = (int)strtol(t, &e, 10);
                if (e == t || *e != ':' || at < 0 || at >= NP) { g_badLines++, t++; continue; }
                t = e + 1;
                if (*t == '#') m.color(n, at, (u32)strtoul(t + 1, &e, 16));
                else q.v[at] = strtof(t, &e);
                t = e;
            }
        }
        if (!id.empty()) names[id] = n;
    }
}

static const Start WONDERFUL[] = {
    { "travertine terraces", 31, 0, R"(
hill=noise 'the hill' 1:256 2:3 3:.3 5:-8 6:84 7:4
basins=terrace 'basins' 0:4 1:.94 2:.94 (hill)
h=formula 'a rim round each' [a + p * smooth(.20, .03, fract(b / 4)) * smooth(.0, .02, fract(b / 4))] 0:.7 (basins hill)
w=noise 'springs' 1:200 2:2 7:9
wh=levels 'where the springs run' 0:.40 1:.52 (w)
flat=slope 'level ground' 0:1 1:9 2:20 (h)
pool=formula 'water in the basins' [b * c * smooth(.16, .26, fract(a / 4))] (hill flat wh)
green=change 'where no water comes' (wh)
world 2:#8c9458 (h)
paint 'grass' 0:#64803c 3:#98985c 8:2
paint 'travertine' 0:#f2ead8 3:#e0c8a0 7:.12 8:4 (wh)
steep=slope 'steep' 1:26 2:44 (h)
drape=math 'steep, where water runs' 0:2 (steep wh)
paint 'draperies' 0:#fbf6ea 3:#d4b080 7:.45 8:6 (drape)
paint 'blue pools' 0:#3cb8cc 3:#8cdcd8 7:.25 8:8 (pool)
on=math 'level, and white' 0:2 (flat wh)
put [grown:great travertine cascade] 0:.8 1:102 2:0 3:16 5:12 6:.8 7:1.2 8:.4 10:1.6 11:1.52 12:1.4 13:.03 (on)
put [grown:travertine pools] 0:.7 1:51 2:.2 3:18 5:6 6:.6 7:1.1 8:.3 10:1.6 11:1.52 12:1.4 13:.03 (on)
put [grown:dry travertine] 0:.5 1:47 2:.2 3:18 5:5 6:.6 7:1.1 8:.3 10:1.4 11:1.35 12:1.3 13:.03 (green)
out=math 'level, and green' 0:2 (flat green)
put [grown:spruce] 0:.8 1:9 2:.8 3:34 5:1 6:.5 7:1 (green)
put [grown:oak] 0:.5 1:22 3:26 5:4 6:.5 7:.9 (out)
put [grown:tall grass] 0:.6 1:5 3:30 5:0 6:.5 7:1 (green)
put [grown:heather] 0:.5 1:8 2:.7 3:30 5:0 6:.7 7:1.3 (green)
)" },
    { "geysers and sulfur springs", 42, 0, R"(
wild=noise 'hills round it' 1:256 2:5 3:.42 5:2 6:88 7:15
basin=noise 'almost level' 1:128 2:2 5:0 6:1.4 7:3
in0=spot 'the basin' 2:120 3:110
in=warp 'crooked' 0:34 1:128 (in0)
h=blend 'a basin in the hills' (wild basin in)
world 2:#8c8a6c (h)
out=change 'outside of it' (in)
core=levels 'nothing grows here' 0:.6 1:.95 (in)
paint 'dry grass' 0:#8c8c54 3:#a89a60 8:2
paint 'sinter' 0:#e4dccc 3:#cdbfa6 7:.3 8:4 (core)
run=path 'where the hot water runs off' 0:0 1:2 2:5 3:7 4:60 5:128 6:4
wet=math 'in the basin' 0:2 (run core)
paint 'orange, by what lives in it' 0:#d88438 3:#a8542c 7:.45 8:6 (wet)
yellow0=noise 'yellow places' 1:85 2:4 7:8
yellow1=levels 'only some' 0:.55 1:.68 (yellow0)
yellow=math 'in the basin' 0:2 (yellow1 core)
paint 'sulfur' 0:#e8cc48 3:#cc9c34 7:.5 8:7 (yellow)
put [grown:rainbow spring] 0:1 1:102 2:0 3:5 5:16 6:.9 7:1.3 8:.05 9:1 13:.03 (core)
put [grown:erupting geyser] 0:.9 1:85 2:0 3:6 5:11 6:.8 7:1.3 8:.15 10:1.45 11:1.45 12:1.5 13:0 (core)
put [grown:emerald spring] 0:.8 1:51 2:.2 3:5 5:8 6:.7 7:1.3 8:.04 9:1 13:.05 (core)
put [grown:sulfur chimneys] 0:.9 1:34 2:.3 3:8 5:5 6:.6 7:1.3 8:.1 13:.05 (yellow)
put [grown:sulfur mound] 0:.8 1:16 2:.5 3:12 5:2 6:.5 7:1.3 8:.08 13:.05 (yellow)
put [grown:sleeping geyser] 0:.7 1:47 2:0 3:6 5:4 6:.7 7:1.4 8:.1 13:.05 (core)
put 'dead trees' [mesh:pine_dead] 0:.4 1:19 2:.6 3:12 5:1 6:.5 7:1 (core)
put [grown:spruce] 0:.8 1:9 2:.6 3:36 5:2 6:.5 7:1.1 (out)
put [grown:tall grass] 0:.7 1:5 2:.5 3:30 5:0 6:.5 7:1 (out)
)" },
    { "the basalt coast", 18, 0, R"(
land=noise 'coast' 1:256 2:4 3:.4 5:-34 6:52 7:8
cliff=terrace 'flows of lava, one on the other' 0:15 1:.9 2:.85 (land)
tops=cells 'six-sided tops' 0:2 1:6 2:.45 3:-3 4:3 5:3
h=math 'columns in it' (cliff tops)
stacks=stamps 'stacks out at sea' 0:3 1:102 2:.5 3:5 4:10 6:30 7:.5 8:7
st=levels 'from the sea floor' 0:0 1:30 2:-20 3:16 (stacks)
all=math 'all of it' 0:4 (h st)
world 2:#5c5a54 5:1 6:0 7:#1c4c5c (all)
paint 'grass on top' 0:#5c7c38 3:#84904c 8:2 7:.2
rock=slope 'sides' 1:20 2:34 (all)
paint 'basalt' 0:#3c3a3c 3:#585658 7:.4 8:5 (rock)
surf=band 'where the waves get to' 0:-300 1:5 2:1.5 (all)
paint 'bare and black' 0:#343436 3:#4c4c4c 7:.4 8:6 (surf)
low=band 'by the sea' 0:-1 1:7 2:1 (all)
high=band 'on top' 0:10 1:400 2:2 (all)
level=slope 'level' 0:1 1:20 2:34 (all)
up=math 'level, on top' 0:2 (high level)
put [grown:basalt organ] 0:.9 1:34 2:.2 3:50 4:0 5:5 6:.8 7:1.6 8:2 10:1.5 11:1.45 12:1.45 13:.05 (low)
put [grown:basalt columns] 0:.9 1:19 2:.3 3:50 4:0 5:4 6:.6 7:1.4 8:1.2 10:1.5 11:1.45 12:1.45 13:.05 (low)
put [grown:basalt steps] 0:.8 1:13 2:.4 3:50 4:0 5:3 6:.5 7:1.2 8:.6 10:1.5 11:1.45 12:1.45 13:.05 (low)
put [grown:broken watchtower] 0:.8 1:256 2:0 3:16 5:5 6:1 7:1.2 (up)
put [grown:heather] 0:.7 1:6 2:.6 3:34 5:0 6:.7 7:1.4 (up)
put [grown:tall grass] 0:.8 1:5 3:34 5:0 6:.5 7:1.1 (up)
put 'gulls' [grown:gulls] 0:.8 1:102 2:0 3:90 4:0 5:0 6:.8 7:1.4 15:60
)" },
    { "hoodoos", 17, 0, R"(
plateau=noise 'plateau' 1:256 2:4 3:.36 5:58 6:78 7:5
bowl0=stamps 'amphitheaters' 0:3 1:256 2:1 3:80 4:112 5:.5 6:1 7:0 8:3
bowl=warp 'eaten into the edge' 0:30 1:64 (bowl0)
cut=curve 'how the walls stand' 2:0 3:.12 4:.42 5:.80 6:1 8:62 (bowl)
fins=noise 'fins' 0:2 1:43 2:4 5:0 6:22 7:9
at0=band 'on the slopes' 0:.10 1:.86 2:.12 (bowl)
fin=math 'only there' 0:2 (fins at0)
dug=math 'dig' 0:1 (plateau cut)
sum=math 'fins on the slopes' (dug fin)
h=terrace 'layers' 0:5 1:.6 2:.55 (sum)
world 2:#d08050 (h)
band0=formula 'thin layers' [smooth(.35, .65, fract(a / 7 + .25 * sin(a / 3)))] (h)
paint 'orange and pink' 0:#d87848 3:#f0b888 7:.05 8:2 (- band0)
band1=formula 'a white one now and then' [smooth(.80, .86, fract(a / 17))] (h)
paint 'white layers' 0:#f4e8d4 3:#f0dcc0 7:.1 8:4 (band1)
top=band 'on the plateau' 0:54 1:400 2:3 (h)
level=slope 'level ground' 0:1 1:14 2:28 (h)
wood=math 'level, on the plateau' 0:2 (top level)
paint 'red earth and grass' 0:#a8683c 3:#8c8448 7:.4 8:5 (wood)
put [grown:hoodoos] 0:1 1:17 2:.1 3:42 5:4 6:.6 7:1.7 8:1.2 13:.05 (at0)
put [grown:lone hoodoo] 0:.8 1:15 2:.3 3:48 5:2.5 6:.7 7:2 8:.8 13:.05 (at0)
put [grown:white hoodoos] 0:.6 1:43 2:.3 3:36 5:4 6:.7 7:1.4 8:.6 13:.05 (at0)
put [grown:lone hoodoo] 0:.6 1:26 2:.3 3:24 5:3 6:.8 7:1.8 8:.5 13:.05 (level)
put 'pines' [mesh:pine] 0:.7 1:10 2:.6 5:2 6:.5 7:1 (wood)
put [grown:tumbleweed] 0:.4 1:19 3:24 5:0 6:.7 7:1.4 (level)
)" },
    { "fairy chimneys", 42, 0, R"(
ground=noise 'valleys' 1:256 2:4 3:.38 5:0 6:46 7:21
soft=noise 'worn tuff' 0:3 1:40 2:3 5:0 6:9 7:6
base=math 'folds in it' (ground soft)
cones0=stamps 'cones of tuff' 0:1 1:40 2:.7 3:9 4:18 5:.9 6:24 7:.5 8:3
where0=noise 'where they stand' 1:170 2:2 7:4
where=levels 'in groups' 0:.42 1:.55 (where0)
cones=math 'only there' 0:2 (cones0 where)
h=math 'all of it' (base cones)
world 2:#d8c4a0 (h)
lay=formula 'pale layers' [fract(a / 23 + .1 * sin(a / 5))] (h)
paint 'tuff' 0:#e4d2b0 3:#d0a884 7:.1 8:2 (- lay)
level=slope 'level ground' 0:1 1:14 2:26 (h)
away=change 'between the groups' (where)
fields=math 'fields' 0:2 (level away)
paint 'dry grass' 0:#a89c5c 3:#8c9050 7:.4 8:4 (fields)
among=slope 'not too steep' 0:1 1:24 2:36 (h)
in=math 'among them' 0:2 (among where)
put [grown:fairy chimneys] 0:1 1:30 2:.1 3:30 5:7 6:.8 7:1.5 8:.8 13:.05 (in)
put [grown:lone fairy chimney] 0:.9 1:19 2:.2 3:34 5:4 6:.7 7:1.6 8:.6 13:.05 (in)
road=roads 'roads' [grown:country road] 0:4 1:.2 (fields)
put [grown:cottage] 0:.7 1:47 2:.4 3:14 5:7 6:.9 7:1.1 13:.1 (fields)
put [grown:hot air balloon] 0:.9 1:74 2:0 3:90 5:0 6:.8 7:1.2 15:90
put [grown:rainbow balloon] 0:.9 1:102 2:0 3:90 5:0 6:.8 7:1.2 15:110
put [grown:zigzag balloon] 0:.8 1:102 2:0 3:90 5:0 6:.8 7:1.1 15:70
put [grown:spiral balloon] 0:.8 1:128 2:0 3:90 5:0 6:.8 7:1.2 15:100
put 'poplars' [mesh:tree_green] 0:.4 1:13 2:.7 5:1 6:.6 7:1.1 (fields)
put [grown:tall grass] 0:.6 1:6 3:26 5:0 6:.5 7:1 (fields)
put 'dry bushes' [mesh:bush] 0:.4 1:9 2:.5 3:30 5:0 6:.5 7:1.1 10:1 11:.9 12:.6 (among)
)" },
    { "tiankengs", 31, 0, R"(
karst=noise 'plateau' 1:200 2:5 3:.42 5:70 6:104 7:3
peg=stamps 'karst hills' 0:0 1:64 2:.8 3:20 4:36 5:.9 6:38 7:.5 8:5
top=math 'hills on it' (karst peg)
pit0=stamps 'heavenly pits' 0:3 1:256 2:1 3:44 4:76 5:.55 6:1 7:.1 8:9
pit=warp 'ragged' 0:9 1:40 (pit0)
floor=noise 'fallen rock' 0:3 1:51 2:4 5:4 6:22 7:8
h=blend 'straight down' (top floor pit)
steep=slope 'cliffs' 1:44 2:58 (h)
world 2:#5c6c3c 5:1 6:6 7:#1c5c54 (h)
paint 'jungle floor' 0:#4c6c30 3:#6c7c3c 8:2
streak=noise 'streaks' 0:1 1:12 2:3 4:5 7:4
paint 'limestone' 0:#c4bca8 3:#7c7868 7:.15 8:5 (steep streak)
in=levels 'at the bottom' 0:.75 1:.95 (pit)
out=change 'above' (pit)
grow=slope 'where trees hold' 0:1 1:36 2:46 (h)
dark=math 'down there' 0:2 (in grow)
up=math 'up there' 0:2 (out grow)
paint 'moss' 0:#3c6428 3:#587c30 7:.3 8:6 (dark)
put [grown:tree fern] 0:.9 1:8 2:.3 3:46 5:1 6:.8 7:1.6 (dark)
put 'trees down there' [mesh:tree_green] 0:.8 1:9 2:.3 3:44 5:2 6:1 7:2 (dark)
put [grown:monstera] 0:.8 1:5 2:.4 3:46 5:0 6:.8 7:1.6 (dark)
put [grown:mossy boulder] 0:.7 1:11 2:.4 3:50 5:1 6:.8 7:3 (dark)
put 'jungle' [mesh:tree_green] 0:1 1:7.5 2:.1 3:46 5:1 6:.7 7:1.5 (up)
put [grown:bamboo] 0:.6 1:13 2:.6 3:36 5:2 6:.7 7:1.3 (up)
put 'hanging plants' [grown:roots on the wall] 0:.7 1:7 2:.4 3:90 5:0 6:.9 7:2.4 16:4 (steep)
weather 'mist in the pits' 0:5 1:.12 (in)
put 'birds' [grown:gulls] 0:.7 1:128 2:0 3:90 4:0 5:0 6:.8 7:1.2 15:50
)" },
    { "cenotes", 44, 0, R"(
plain=noise 'flat limestone' 1:170 2:4 5:0 6:6 7:3
hole0=stamps 'where the roof fell in' 0:3 1:128 2:.9 3:15 4:32 5:.6 6:1 7:0 8:4
hole=warp 'ragged' 0:5 1:24 (hole0)
deep=noise 'their floor' 1:40 2:4 5:-34 6:-14 7:5
h=blend 'straight down to the water' (plain deep hole)
sea=world 2:#6c7c44 5:1 6:-7 7:#1484a4 11:34 12:50 (h)
steep=slope 'cliffs' 1:44 2:58 (h)
paint 'jungle floor' 0:#54702c 3:#7c7c44 8:2
paint 'limestone' 0:#d0c4a8 3:#8c8468 7:.4 8:5 (steep)
under=band 'under water' 0:-300 1:-7 2:.6 (h)
paint 'white rock' 0:#c8d0b8 3:#98a890 8:6 (under)
land=band 'dry' 0:-.5 1:300 2:.4 (h)
level=slope 'not too steep' 0:1 1:24 2:36 (h)
j=math 'jungle' 0:2 (land level)
put [grown:stone idol] 0:.8 1:85 2:0 3:12 5:4 6:2 7:4 (j)
put [grown:ruined column] 0:.6 1:30 2:.5 3:14 5:2 6:.8 7:1.3 (j)
put 'trees' [mesh:tree_green] 0:.9 1:8.5 2:.2 5:1.5 6:.7 7:1.5 (j)
put [grown:fan palm] 0:.6 1:13 2:.4 5:1.5 6:.7 7:1.2 (j)
put [grown:monstera] 0:.8 1:5 2:.4 5:0 6:.7 7:1.4 (j)
put [grown:hibiscus] 0:.4 1:11 2:.4 5:0 6:.7 7:1.2 (j)
put 'roots to the water' [grown:roots on the wall] 0:1 1:4 2:.2 3:90 4:0 5:0 6:.7 7:1.7 16:4 (steep)
put [grown:hanging ivy] 0:.8 1:5 2:.3 3:90 4:0 5:0 6:.8 7:1.8 16:4 (steep)
wet=band 'open water' 0:-300 1:-9 2:.5 (h)
put [grown:water lilies] 0:.6 1:9 2:.7 3:90 4:0 5:0 6:.8 7:1.5 8:0 16:3 (wet)
life 'small fish' 0:0 1:14 3:.6 (wet)
life 'turtles' 0:5 1:3 3:.7 8:3 (wet)
life 'swallows and bats' 0:9 1:6 3:.8 8:2 (hole)
)" },
    { "salt polygons", 19, 0, R"(
low=noise 'almost level' 1:200 2:3 5:-.09 6:.10 7:5
cell=cells 'polygons' 0:1 1:22 2:.9 3:0 4:1 5:3
ridge=levels 'raised edges' 0:.34 1:.04 2:0 3:.55 (cell)
white=levels 'where the salt grows' 0:.40 1:.12 (cell)
flat=math 'with raised edges' (low ridge)
far0=noise 'mountains' 0:2 1:256 2:5 5:-70 6:62 7:6
far=math 'none here' 0:4 1:0 (far0)
h=math 'all of it' (flat far)
world 2:#d8ccc0 (h)
paint 'salt' 0:#d4c8bc 3:#c0b0a4 7:.3 8:2
paint 'edges' 0:#ffffff 3:#fcfaf8 7:0 8:4 (white)
tint0=noise 'where it is pink' 1:150 2:3 7:12
tint=levels 'only some' 0:.55 1:.8 (tint0)
paint 'pink from algae' 0:#e8b8b0 3:#f0d0c8 7:.4 8:3 (tint)
rock=band 'mountains' 0:1.6 1:400 2:1 (h)
paint 'bare rock' 0:#94786c 3:#7c5c58 7:.3 8:6 (rock)
dry=change 'on the flat' (rock)
put 'heaps of salt' [grown:ore heap and stacker] 0:.6 1:170 2:0 3:6 5:20 6:.7 7:.9 10:1 11:1 12:1 13:0 (dry)
put [grown:salt spikes] 0:.6 1:43 2:.6 3:8 5:3 6:.5 7:1.3 (dry)
put 'one truck' [grown:delivery truck] 0:.6 1:170 2:0 3:6 5:4 6:1 7:1 13:.4 (dry)
)" },
    { "a field of lava", 14, 0, R"(
flow=noise 'old flows' 1:200 2:5 3:.45 5:0 6:11 7:9
rope=waves 'ropes' 0:6 1:35 2:.2 3:1 4:0 5:.9 6:5
plate=cells 'broken crust' 0:2 1:9 2:1 3:-.8 4:.9 5:6
rough=math 'crust and ropes' (rope plate)
cone0=stamps 'one volcano' 0:6 1:512 2:1 3:128 4:128 5:.2 6:92 7:0 8:2
cone=math 'on it' (flow cone0)
land=math 'and small things' (cone rough)
run=path 'rivers of lava' 0:0 1:2 2:9 3:12 4:70 5:128 6:7
dig=levels 'their beds' 0:0 1:1 2:0 3:15 (run)
h=math 'dug by them' 0:1 (land dig)
low=math 'nothing lower than this' 0:4 1:-3 (h)
world 2:#2c2828 5:1 6:2 7:#ff5a14 10:1 (low)
crack=cells 'cracks' 0:1 1:14 5:6
paint 'crust' 0:#242022 3:#443c3a 7:.2 8:2 (- crack)
young=band 'close to the lava' 0:-300 1:3.6 2:1.6 (low)
paint 'still hot' 0:#e85a18 3:#7c2c18 7:.4 8:7 (young)
rust=noise 'older' 1:128 2:4 7:3
red=levels 'only some' 0:.56 1:.75 (rust)
paint 'rusty cinders' 0:#6c3428 3:#542c28 7:.5 8:4 (red)
dry=band 'on the crust' 0:2.4 1:300 2:.5 (low)
put [grown:hot lava crust] 0:.9 1:7 2:.4 3:36 5:0 6:.7 7:1.8 (young)
put [grown:broken lava crust] 0:.8 1:9 2:.4 3:36 5:0 6:.8 7:2 (dry)
put [grown:lava columns] 0:.6 1:22 2:.5 3:30 5:2 6:.8 7:2.2 10:.9 11:.86 12:.86 (dry)
put 'spatter cones' [grown:sulfur chimneys] 0:.7 1:47 2:.2 3:20 5:4 6:.6 7:1.3 10:.34 11:.26 12:.28 (dry)
put 'burnt trees' [mesh:pine_dead] 0:.4 1:26 2:.7 3:24 5:1 6:.5 7:1 10:.3 11:.28 12:.28 (dry)
life 'embers' 0:10 1:30 2:1 3:.4 4:1.6 5:#ff7c28
)" },
    { "moulins in the ice", 19, 0, R"(
ice0=noise 'the glacier' 1:256 2:4 3:.32 5:20 6:52 7:6
bump=noise 'wind and sun' 0:3 1:26 2:3 5:0 6:2.2 7:4
ice=math 'uneven' (ice0 bump)
c=cells 'crevasses' 0:3 1:51 2:1 3:0 4:1 5:7
w0=noise 'where it is torn' 1:128 2:2 7:3
torn=levels 'only here' 0:.5 1:.62 (w0)
gap=formula 'cut' [smooth(.55, .95, a) * b] (c torn)
g1=levels 'how deep' 0:0 1:1 2:0 3:26 (gap)
cut=math 'torn open' 0:1 (ice g1)
m0=stamps 'moulins' 0:3 1:85 2:.85 3:7 4:14 5:.7 6:1 7:0 8:11
mill=warp 'round, not quite' 0:3 1:16 (m0)
m1=levels 'all the way down' 0:0 1:1 2:0 3:48 (mill)
hole=math 'drilled by water' 0:1 (cut m1)
s0=path 'streams on the ice' 0:0 1:3 2:4 3:4 4:70 5:85 6:9
s1=levels 'their beds' 0:0 1:1 2:0 3:2.6 (s0)
bed=math 'with streams' 0:1 (hole s1)
peak=noise 'mountains' 0:2 1:256 2:6 5:-90 6:112 7:14
h=math 'rock above the ice' 0:4 2:4 (bed peak)
world 2:#dcecf4 5:1 6:1 7:#0c5c9c (h)
paint 'old snow' 0:#eef5fa 3:#d0e4f0 7:.3 8:2
deep=math 'cuts and holes' 0:4 (gap mill)
steep=slope 'steep' 1:30 2:50 (h)
paint 'blue ice' 0:#5cb4e4 3:#a4dcf4 7:.4 8:4 (steep)
paint 'the deep blue' 0:#1c6cc4 3:#3c98dc 7:.3 8:6 (deep)
paint 'meltwater' 0:#1cb4e8 3:#5cd4f4 7:.1 8:8 (s0)
diff=math 'how far it stands out' 0:1 (peak bed)
rock=levels 'bare rock' 0:0 1:3 (diff)
paint 'rock' 0:#5c5854 3:#7c746c 7:.3 8:9 (rock)
on=change 'on the ice' (rock)
put [grown:ice stalagmites] 0:.5 1:26 2:.6 3:28 5:2 6:.8 7:2 (on)
edge=band 'at the edge of the rock' 0:-3 1:1 2:2 (diff)
put 'moraine' [grown:chipped granite] 0:.9 1:7 2:.2 3:50 5:1 6:.4 7:2.4 (edge)
put 'moraine' [grown:rubble heap] 0:.8 1:9 2:.2 3:46 5:1 6:.8 7:2 (edge)
)" },
    { "danxia", 34, 0, R"(
fold=noise 'folds' 0:2 1:200 2:5 3:.42 5:0 6:88 7:12
r=erosion 'rain' 0:36 1:1.1 2:.3 (fold)
wob=noise 'bent layers' 1:170 2:3 5:0 6:44 7:8
lay=formula 'layers that lean' [a + b] (r wob)
hard=formula 'hard ones stand out' [a + p * smooth(.3, .6, fract(b / 9))] 0:1.6 (r lay)
world 2:#c46840 (hard)
t0=formula 'red to yellow' [.5 + .5 * sin(a / 5.3) * cos(a / 13)] (lay)
paint 'red and yellow sandstone' 0:#b8432c 3:#eaa850 7:0 8:2 (- t0)
t1=formula 'cream' [smooth(.76, .82, fract(a / 19)) * smooth(.98, .92, fract(a / 19))] (lay)
paint 'cream layers' 0:#f4e2bc 3:#ecd0a0 7:0 8:4 (t1)
t2=formula 'gray blue' [smooth(.40, .46, fract(a / 31)) * smooth(.60, .54, fract(a / 31))] (lay)
paint 'gray blue layers' 0:#7c8ca0 3:#94a4ac 7:0 8:5 (t2)
t3=formula 'dark red' [smooth(.10, .14, fract(a / 13)) * smooth(.26, .22, fract(a / 13))] (lay)
paint 'dark red layers' 0:#7c2820 3:#943828 7:0 8:3 (t3)
low=flow 'dry streams' 0:60 1:1.2 (hard)
bed=levels 'only the beds' 0:.55 1:.9 (low)
level=slope 'level' 0:1 1:18 2:30 (hard)
g=math 'level, in the beds' 0:2 (bed level)
paint 'silt in the beds' 0:#d8a478 3:#c48c60 7:.3 8:8 (bed)
road=roads 'a boardwalk' [grown:boardwalk] 0:4 1:0 3:1 (level)
put 'dry bushes' [mesh:bush] 0:.6 1:8 2:.4 3:26 5:0 6:.4 7:1 10:.9 11:.95 12:.6 (g)
put [grown:tall grass] 0:.5 1:6 2:.4 3:26 5:0 6:.4 7:.8 (g)
)" },
    { "the glowing beach", 45, 0, R"(
n=noise 'coast' 1:256 2:4 3:.4 7:23
h=curve 'deep, then beach, then dunes' 0:.2 1:.85 2:0 3:.30 4:.44 5:.60 6:1 7:-16 8:22 (n)
world 2:#8c8478 5:1 6:0 7:#0c5890 10:1 (h)
paint 'sand' 0:#a89c88 3:#8c8474 8:2
inland=band 'behind the beach' 0:6 1:100 2:2 (h)
paint 'dune grass' 0:#4c6040 3:#6c7050 7:.4 8:4 (inland)
wave0=noise 'how far each wave came' 1:20 2:3 5:-.7 6:.7 7:5
edge0=math 'uneven' (h wave0)
edge=band 'where the waves break' 0:-1.1 1:.35 2:.25 (edge0)
paint 'blue light in the surf' 0:#28e0ff 3:#1c8cf0 7:.35 8:9 (edge)
line=band 'one wave further up' 0:.75 1:.95 2:.12 (edge0)
paint 'what the last wave left' 0:#40f0f0 3:#2898d8 7:.6 8:8 (line)
at=band 'along the water' 0:-2 1:1 2:.6 (h)
life 'light in the water' 0:10 1:60 2:1.4 3:.02 4:.3 5:#40e0ff (at)
life 'more of it' 0:10 1:50 2:.8 3:.04 4:.2 5:#58f8e0 8:4 (at)
back=band 'back of the beach' 0:2.4 1:9 2:1.5 (h)
put [grown:coconut palm] 0:.8 1:9 2:.7 5:1 6:.8 7:1.3 (back)
dry=band 'dry sand' 0:.9 1:3 2:.4 (h)
put [grown:driftwood] 0:.6 1:17 2:.3 5:0 6:.7 7:1.7 (dry)
put [grown:campfire] 0:.8 1:102 2:0 3:12 5:3 6:.9 7:1.2 (back)
put [grown:sunken rowing boat] 0:.7 1:85 2:0 3:12 5:3 6:.9 7:1.1 (dry)
put [grown:tall grass] 0:.8 1:4.5 5:0 6:.6 7:1.1 (inland)
wet=band 'shallow' 0:-3 1:-.4 2:.4 (h)
put 'glowing stones' [grown:glowing popcorn] 0:.6 1:7 2:.7 3:30 4:0 5:0 6:.7 7:1.8 (wet)
)" },
    { "frozen waterfalls", 35, 0, R"(
up=noise 'mountains' 1:256 2:5 3:.42 5:34 6:62 7:4
gorge=line 'the gorge' 1:52 2:7 5:1 d:0,250,130,250,200,290,320,290,390,250,512,250
rim=noise 'the river ice' 1:43 2:3 5:0 6:1.6 7:3
near=line 'level along the edge' 1:110 2:60 5:1 d:0,250,130,250,200,290,320,290,390,250,512,250
flat=blend 'as high as a waterfall' 1:26 (up - near)
h=blend 'cut into them' (flat rim gorge)
world 2:#e4ecf2 (h)
paint 'snow' 0:#f2f6fa 3:#dce8f0 7:.2 8:2
steep=slope 'cliffs' 1:44 2:60 (h)
paint 'dark rock' 0:#54525a 3:#74727a 7:.4 8:5 (steep)
river=line 'the river' 1:13 2:9 5:1 d:0,250,130,250,200,290,320,290,390,250,512,250
paint 'ice on the river' 0:#8cc8e4 3:#c4e4f0 7:.35 8:6 (river)
place [grown:frozen waterfall] 0:60 1:223 3:1.18 6:3 8:14 9:1.45 10:1.4 11:1.35
place [grown:frozen waterfall] 0:92 1:222.5 3:1.1 6:3 8:12 9:1.45 10:1.4 11:1.35
place [grown:narrow frozen waterfall] 0:118 1:223 3:1.4 6:3 8:8 9:1.45 10:1.4 11:1.35
place [grown:frozen waterfall] 0:238 1:269 3:1.2 6:3 8:14 9:1.45 10:1.4 11:1.35
place [grown:frozen waterfall] 0:276 1:269 3:1.2 6:3 8:14 9:1.45 10:1.4 11:1.35
place [grown:narrow frozen waterfall] 0:306 1:267.5 2:-8 3:1.4 6:3 8:8 9:1.45 10:1.4 11:1.35
place [grown:frozen waterfall] 0:256 1:321 2:180 3:1.18 6:3 8:14 9:1.45 10:1.4 11:1.35
place [grown:frozen waterfall] 0:430 1:223 3:1.2 6:3 8:14 9:1.45 10:1.4 11:1.35
place [grown:frozen waterfall] 0:462 1:277 2:180 3:1.18 6:3 8:14 9:1.45 10:1.4 11:1.35
place [grown:narrow frozen waterfall] 0:70 1:277 2:180 3:1.38 6:3 8:8 9:1.45 10:1.4 11:1.35
on=slope 'where trees hold' 0:1 1:26 2:38 (h)
off=change 'not in the gorge' (gorge)
wood=math 'above' 0:2 (on off)
put [grown:spruce in snow] 0:.8 1:9 2:.6 3:36 5:2 6:.5 7:1.1 (wood)
bank=math 'beside the river' 0:1 (gorge river)
put 'blocks of ice' [grown:ice stalagmites] 0:.6 1:15 2:.5 3:20 5:1 6:.6 7:1.4 (bank)
put 'snowed-in rocks' [grown:chipped granite] 0:.7 1:11 2:.4 3:30 5:1 6:.4 7:1.6 (bank)
put 'dead trees' [mesh:pine_dead] 0:.3 1:19 2:.4 5:1 6:.4 7:.8 (bank)
)" },
    { "where the meteorite fell", 31, 0, R"(
plain=noise 'plain' 1:200 2:5 3:.4 5:0 6:9 7:4
far0=line 'how far from the middle' 1:1 2:1 3:2 5:1 d:256,256,256.5,256
rough=noise 'not quite round' 1:85 2:4 5:-16 6:16 7:9
d=math 'how far, about' (far0 rough)
bowl=formula 'the crater' [if(a < 124, -64 + 92 * (a / 124) ^ 2.6, 28 * (124 / max(a, 1)) ^ 4) + 24 * exp(-(a / 17) ^ 2)] (d)
slump=terrace 'walls that slid down' 0:14 1:.6 2:.55 (bowl)
ray=noise 'thrown out' 0:3 1:36 2:4 5:0 6:7 7:3
by=band 'round the rim' 0:118 1:190 2:36 (d)
thrown=math 'only there' 0:2 (ray by)
b=math 'the hole in the plain' (plain slump)
h=math 'and what was thrown out' (b thrown)
world 2:#b0906c (h)
paint 'dry plain' 0:#a89464 3:#c0a478 7:.3 8:2
in=band 'inside' 0:-10 1:116 2:8 (d)
layer=formula 'layers in the walls' [fract(a / 11)] (h)
paint 'torn layers' 0:#a4603c 3:#d8b48c 7:.1 8:4 (in layer)
floor=band 'floor' 0:-10 1:52 2:10 (d)
paint 'dust and glass' 0:#94887c 3:#b4a898 7:.3 8:5 (floor)
paint 'white from the shock' 0:#d8ccb8 3:#b89c80 7:.5 8:3 (by)
mid=band 'the middle' 0:-10 1:34 2:6 (d)
put [grown:shatter cones] 0:1 1:6 2:.3 3:50 5:1 6:.7 7:2.6 (mid)
put 'a piece of it' [grown:old meteorite] 0:1 1:22 2:0 3:30 5:4 6:.5 7:1 8:.4 (floor)
put [grown:shatter cones] 0:.5 1:15 2:.5 3:40 5:1 6:.6 7:1.6 (in)
put 'blocks from below' [grown:chipped granite] 0:.8 1:8 2:.4 3:44 5:1 6:.5 7:3 (by)
put 'rubble' [grown:rubble heap] 0:.7 1:9 2:.4 3:44 5:0 6:.7 7:1.8 (in)
out=band 'far enough' 0:170 1:600 2:20 (d)
level=slope 'level ground' 0:1 1:14 2:26 (h)
o=math 'level, outside' 0:2 (out level)
put 'dry bushes' [mesh:bush] 0:.6 1:9 2:.5 5:0 6:.5 7:1.1 10:1 11:.9 12:.6 (o)
put [grown:ocotillo] 0:.4 1:22 2:.4 5:1 6:.7 7:1.2 (o)
road=roads 'the way there' [grown:gravel drive] 0:3 1:0 (o)
)" },
    { "lines in the desert", 11, 0, R"(
edge0=noise 'hills' 1:256 2:5 3:.45 5:0 6:66 7:8
in0=spot 'the plain' 0:256 1:256 2:176 3:70 4:1
in=warp 'crooked' 0:22 1:64 (in0)
plain=noise 'as flat as it gets' 1:128 2:2 5:0 6:.6 7:3
h=blend 'a plain between hills' (edge0 plain in)
world 2:#8c5c44 (h)
paint 'dark stones' 0:#8c5840 3:#74483a 7:.35 8:2
steep=slope 'steep' 1:20 2:36 (h)
paint 'pale hills' 0:#b88c68 3:#a07454 7:.3 8:3 (steep)
body=line 'its body' 1:3 2:1.5 4:2 d:206,250,250,232,292,240,300,256,292,270,250,276
beak=line 'its beak' 1:3 2:1.5 d:300,256,420,262
w1=line 'a wing' 1:3 2:1.5 4:0 d:246,232,196,130,210,128,256,226,222,118,236,116,268,232
w2=line 'the other' 1:3 2:1.5 4:0 d:246,278,196,380,210,382,256,284,222,392,236,394,268,276
tail=line 'its tail' 1:3 2:1.5 4:0 d:206,250,112,220,112,232,196,256,112,244,112,258,206,262
feet=line 'its feet' 1:3 2:1.5 4:0 d:230,278,222,312,214,304,222,312,230,304
b1=math 'a bird' 0:4 (body beak)
b2=math 'a bird' 0:4 (b1 w1)
b3=math 'a bird' 0:4 (b2 w2)
b4=math 'a bird' 0:4 (b3 tail)
bird=math 'a bird' 0:4 (b4 feet)
paint 'the hummingbird' 0:#f0d8b0 3:#e8c898 7:0 8:8 (bird)
away=line 'how far from its middle' 3:2 d:380,370,380.5,370
coil=formula 'a spiral' [smooth(.30, .16, abs(fract(a / 11 - atan(z - 370, x - 380) / (2 * pi)) - .5)) * smooth(46, 43, a)] (away)
paint 'the spiral' 0:#f0d8b0 3:#e8c898 7:0 8:8 (coil)
l1=line 'a line' 1:5 2:1.5 d:70,440,452,84
l2=line 'another' 1:3 2:1.5 d:84,70,180,452
l3=line 'the runway' 1:16 2:1.5 d:330,72,448,190
ls=math 'lines' 0:4 (l1 l2)
all=math 'lines' 0:4 (ls l3)
paint 'the straight lines' 0:#e8cca0 3:#dcbc90 7:.05 8:7 (all)
s1=line 'a star' 1:3 2:1.5 4:2 d:110,330,128,372,170,372,138,398,150,440,110,414,70,440,82,398
paint 'a star' 0:#f0d8b0 3:#e8c898 7:0 8:8 (s1)
put 'stones' [grown:loose stones] 0:.4 1:14 2:.4 5:0 6:.5 7:1 10:.7 11:.55 12:.48
place 'from up here one sees them' [grown:hot air balloon] 0:300 1:330 4:70 6:0
)" },
    { "canals and locks", 31, 0, R"(
land=noise 'flat country' 1:200 2:3 3:.3 5:1.1 6:2.2 7:4
c1=path 'the great canal' 0:0 1:1 2:14 3:3 4:0
c2=path 'one across' 0:1 1:1 2:11 3:3 4:0
c3=path 'ditches' 0:1 1:4 2:3 3:3 4:0
both=math 'canals' 0:4 (c1 c2)
wet=math 'all water' 0:4 (both c3)
dug=levels 'how deep' 0:0 1:1 2:0 3:6 (wet)
h=math 'dug by hand' 0:1 (land dug)
w=world 2:#64843c 5:1 6:0 7:#34545c (h)
paint 'meadow' 0:#5c8838 3:#78984c 8:2
bed0=cells 'fields' 0:2 1:64 2:0 3:0 4:1 5:4
bed=levels 'flower fields' 0:.50 1:.54 (bed0)
rows=waves 'rows' 0:8 1:0 2:0 3:0
paint 'red and yellow' 0:#d83c34 3:#f0c838 7:0 8:4 (bed bed0)
r0=levels 'thin' 0:.8 1:.95 (rows)
r1=math 'only in the fields' 0:2 (r0 bed)
paint 'paths between the rows' 0:#5c7c38 3:#5c7c38 7:0 8:5 (r1)
quay=near 'along the canals' 1:4 2:2 (both)
q1=math 'dry' 0:1 (quay wet)
paint 'brick' 0:#9c6450 3:#84584c 7:.2 8:6 (q1)
place 'the lock' [grown:canal lock] 0:256 1:140 4:-4.4 6:3 8:16
place 'another' [grown:canal lock] 0:256 1:400 4:-4.4 6:3 8:16
place 'a bridge' [grown:stone bridge] 0:256 1:330 2:0 3:1 8:8
place [grown:canal boat] 0:253.5 1:205 6:2 4:-.3 8:0
place [grown:canal boat] 0:258.5 1:300 2:180 6:2 4:-.3 8:0 9:#f0b0a0
place [grown:canal boat] 0:253.5 1:64 6:2 4:-.3 8:0 9:#b0d0ff
place [grown:canal boat] 0:258.5 1:466 6:2 4:-.3 8:0 9:#fff0a0
place [grown:canal boat] 0:150 1:256 2:90 6:2 4:-.3 8:0
place [grown:canal boat] 0:380 1:256 2:90 6:2 4:-.3 8:0 9:#ffd0a0
off=near 'off the water' 0:1 1:7 2:3 (w)
m0=near 'near the canals' 1:26 2:4 (both)
by=math 'near, and dry' 0:2 (off m0)
place [grown:pastel row houses] 0:288 1:215 2:-90 8:22
place [grown:pastel row houses] 0:224 1:300 2:90 8:22
place [grown:pastel row houses] 0:288 1:300 2:-90 8:22
place [grown:pastel row houses] 0:224 1:215 2:90 8:22
free=change 'not in the flowers' (bed)
grass=math 'meadow, dry' 0:2 (off free)
put 'mills' [grown:farm windmill] 0:.9 1:74 2:0 3:10 5:9 6:1.2 7:1.7 (grass)
put [grown:cottage] 0:.6 1:64 2:.2 3:10 5:9 6:.9 7:1.1 13:.1 (grass)
put [grown:field of tulips] 0:.9 1:4 2:0 3:16 5:0 6:.9 7:1.3 13:.1 (bed)
put 'trees along the canals' [mesh:tree_green] 0:.6 1:14 2:0 3:16 5:2 6:.7 7:1 (by)
put [grown:tall grass] 0:.6 1:5 2:.4 3:26 5:0 6:.4 7:.9 (grass)
reed=band 'at the edge' 0:-.6 1:.4 2:.3 (h)
put [grown:cattails] 0:.5 1:5 2:.5 3:60 4:0 5:0 6:.6 7:1 (reed)
)" },
    { "rice terraces", 37, 0, R"(
hill=noise 'steep hills' 1:256 2:4 3:.34 5:-4 6:118 7:6
step=terrace 'built by hand' 0:3 1:.96 2:.98 (hill)
h=formula 'a wall round each, to hold the water' [a + p * smooth(.24, .05, fract(b / 3)) * smooth(0, .02, fract(b / 3))] 0:.6 (step hill)
world 2:#5c7c34 5:1 6:3.2 7:#7c9484 (h)
flat=slope 'level' 0:1 1:12 2:24 (h)
field=formula 'fields' [b * smooth(.2, .3, fract(a / 3))] (hill flat)
kind=noise 'who is how far' 1:51 2:2 7:9
wet0=levels 'flooded' 0:.50 1:.53 (kind)
high=band 'as far up as water gets' 0:-300 1:82 2:5 (hill)
f1=math 'fields' 0:2 (field high)
wet=math 'flooded fields' 0:2 (f1 wet0)
paint 'walls of earth' 0:#5c7430 3:#7c6c40 7:.4 8:2
paint 'young rice' 0:#84b83c 3:#a8c848 7:.15 8:4 (f1 kind)
paint 'water with the sky in it' 0:#b4ccd4 3:#8cb0b8 7:.1 8:6 (wet)
top=change 'above the fields' (high)
paint 'forest' 0:#38602c 3:#4c7034 7:.3 8:7 (top)
dry0=change 'not flooded' (wet0)
dry=math 'dry fields' 0:2 (f1 dry0)
put 'rice' [grown:tall grass] 0:.9 1:3.5 2:.1 3:16 5:0 6:.4 7:.7 10:.95 11:1 12:.7 (dry)
put 'farms' [grown:hut on stilts] 0:.8 1:51 2:.5 3:16 5:6 6:.9 7:1.2 8:.4 (f1)
put 'forest on top' [mesh:tree_green] 0:1 1:8 2:.1 3:46 5:1 6:.7 7:1.4 (top)
put [grown:bamboo] 0:.7 1:22 2:.6 3:40 5:3 6:.6 7:1.1 (high)
put [grown:banana plant] 0:.6 1:26 2:.5 3:30 5:1 6:.8 7:1.2 (f1)
put [grown:tree fern] 0:.6 1:13 2:.5 3:46 5:1 6:.7 7:1.2 (top)
road=roads 'a path' [grown:forest track] 0:4 1:.2 3:1 (field)
weather 'mist' 0:5 1:.3 (top)
)" },
    { "the rock-cut city", 17, 0, R"(
up=noise 'the mountain' 1:200 2:5 3:.4 5:44 6:86 7:7
rough=noise 'domes' 0:3 1:51 2:3 5:0 6:14 7:3
rock=math 'domes on it' (up rough)
near=line 'as high as the temples' 1:150 2:50 4:0 d:0,256,512,256
top=blend 'level along the edge' 1:40 (rock - near)
street=line 'the street' 1:66 2:4 4:0 d:0,256,512,256
siq=path 'the narrow way in' 0:0 1:1 2:7 3:4 4:44 5:128 6:4
all0=math 'cut out' 0:4 (street siq)
n1=line 'room for temples' 1:7 2:1.5 4:0 d:52,222,206,222
n2=line 'room for temples' 1:7 2:1.5 4:0 d:303,222,424,222
n3=line 'room for temples' 1:7 2:1.5 4:0 d:89,290,218,290
n4=line 'room for temples' 1:7 2:1.5 4:0 d:332,290,428,290
n5=math 'north' 0:4 (n1 n2)
n6=math 'south' 0:4 (n3 n4)
n7=math 'cut back' 0:4 (n5 n6)
all=math 'cut out' 0:4 (all0 n7)
sand=noise 'sand' 1:64 2:3 5:0 6:.5 7:2
h=blend 'cut into the rock' (top sand all)
world 2:#c88058 (h)
s0=noise 'bent' 1:64 2:3 5:0 6:3 7:8
sw=formula 'swirls in the rock' [fract(a / 9 + b)] (h s0)
paint 'sandstone' 0:#c06c48 3:#e4ac84 7:.05 8:2 (- sw)
paint 'sand' 0:#dca478 3:#c88c64 7:.2 8:5 (all)
place [grown:temple in the rock] 0:128 1:222.3 6:3 8:19
place [grown:temple in the rock] 0:200 1:289.7 2:180 6:3 8:19 9:#f4e4e0
place [grown:tomb in the rock] 0:166 1:222 3:.95 6:3 8:12
place [grown:tomb in the rock] 0:192 1:222 3:1.05 6:3 8:12
place [grown:tomb in the rock] 0:92 1:222 3:1 6:3 8:12
place [grown:tomb in the rock] 0:64 1:222 3:.9 6:3 8:12
place [grown:tomb in the rock] 0:160 1:290 2:180 6:3 8:12
place [grown:tomb in the rock] 0:132 1:290 2:180 3:.9 6:3 8:12
place [grown:tomb in the rock] 0:104 1:290 2:180 3:1.1 6:3 8:12
place [grown:temple in the rock] 0:350 1:222.3 3:1.05 6:3 8:20
place [grown:temple in the rock] 0:410 1:289.7 2:180 6:3 8:19
place [grown:tomb in the rock] 0:316 1:222 6:3 8:12
place [grown:tomb in the rock] 0:384 1:222 3:.95 6:3 8:12
place [grown:tomb in the rock] 0:410 1:222 3:1.1 6:3 8:12
place [grown:tomb in the rock] 0:372 1:290 2:180 6:3 8:12
place [grown:tomb in the rock] 0:344 1:290 2:180 3:.9 6:3 8:12
place [grown:ruined arena] 0:470 1:256 3:.55
in=levels 'on the street' 0:.9 1:1 (street)
put [grown:ruined column] 0:.8 1:14 2:.2 3:12 5:3 6:.8 7:1.4 10:1 11:.8 12:.66 (in)
put [grown:fallen slabs] 0:.6 1:19 2:.4 3:14 5:2 6:.6 7:1.2 10:1 11:.7 12:.55 (in)
put [grown:amphoras] 0:.5 1:24 2:.3 3:12 5:1 6:.8 7:1.2 (in)
put [grown:tumbleweed] 0:.5 1:15 2:.3 3:16 5:0 6:.5 7:1 (in)
put 'dry bushes' [mesh:bush] 0:.4 1:10 2:.5 3:30 5:0 6:.5 7:1.1 10:1 11:.9 12:.6
)" },
    { "halls cut under the hill", 44, 0, R"(
a=path 'halls one way' 0:0 1:4 2:30 3:2 4:0
b=path 'halls the other way' 0:1 1:2 2:24 3:2 4:0
d=path 'narrow ways' 0:1 1:4 2:9 3:2 4:0
two=math 'halls' 0:4 (a b)
open=math 'all that was dug out' 0:4 (two d)
great=spot 'the great hall' 2:62 3:3 4:1
dug=math 'with the great hall' 0:4 (open great)
f0=levels 'the great hall lies lower' 0:0 1:1 2:0 3:-5 (great)
f1=terrace 'steps down' 0:1 1:.7 (f0)
wall=levels 'solid rock' 0:1 1:0 2:0 3:46 (dug)
h=math 'floor and walls' (f1 wall)
world 2:#c0a888 (h)
tile=cells 'paving' 0:1 1:4 2:0
paint 'paving' 0:#a89478 3:#c4b090 7:.1 8:2 (- tile)
roof0=levels 'higher in the great hall' 0:0 1:1 2:11 3:24 (great)
r2=levels 'the halls are higher than the ways' 0:0 1:1 2:-5 3:0 (two)
r1=math 'and in the halls' (roof0 r2)
shaft0=stamps 'shafts for light' 0:3 1:85 2:.6 3:4 4:7 5:0 6:1 7:0 8:3
shaft=math 'only over what is open' 0:2 (shaft0 dug)
roof 'the roof' 2:#b89c78 5:#94785c 8:14 9:.7 10:.6 11:.6 12:.1 13:3 14:.6 15:.1 19:0 (r1 shaft)
floor=levels 'open floor' 0:.9 1:1 (dug)
place [grown:pale temple in the rock] 0:256 1:196 4:-5 6:3 8:8
place [grown:pale temple in the rock] 0:256 1:316 2:180 4:-5 6:3 8:8
edge=band 'along the walls' 0:.3 1:.97 2:.1 (dug)
put 'pillars left standing' [grown:temple column] 0:1 1:17 2:0 3:10 4:0 5:3 6:1.1 7:1.3 13:.1 (floor)
put [grown:campfire] 0:.7 1:43 2:0 3:10 5:2 6:.6 7:.9 (floor)
put [grown:amphoras] 0:.7 1:9 2:.4 3:10 5:1 6:.8 7:1.3 (edge)
put [grown:robed statue] 0:.7 1:30 2:0 3:10 5:2 6:1.4 7:2.4 (floor)
put 'torches' [grown:wall torch] 0:1 1:8 2:0 3:90 5:0 6:1 7:1.3 8:0 13:0 16:4
put 'niches' [grown:candle niche] 0:.8 1:9 2:0 3:90 5:0 6:1 7:1.4 8:0 13:0 16:4
put [grown:sacks] 0:.5 1:17 2:.5 3:10 5:1 6:.7 7:1 (floor)
life 'dust in the light' 0:12 1:24 2:1 3:.5 5:#fff0d0
)" },
    { "the great dam", 34, 0, R"(
hills=noise 'mountains' 1:256 2:5 3:.4 5:62 6:126 7:5
v=line 'the valley' 1:70 2:96 4:0 d:256,0,256,512
bed=noise 'its floor' 1:85 2:3 5:0 6:4 7:3
v0=blend 'a valley' (hills bed v)
r=line 'the river' 1:18 2:12 4:0 d:256,0,256,150,220,220,256,300,256,512
r1=levels 'its bed' 0:0 1:1 2:0 3:9 (r)
v1=math 'with a river' 0:1 (v0 r1)
at=line 'where the dam stands' 1:46 2:20 4:0 d:0,310,512,310
prop=line 'rock on both sides' 1:146 2:1 4:0 d:256,0,256,512
p0=math 'only at the dam' 0:1 (at prop)
p1=levels 'solid' 0:0 1:1 2:-50 3:70 (p0)
p2=math 'the dam is tied into the rock' 0:4 2:8 (v1 p1)
end0=line 'the far end of the valley' 1:16 2:26 4:0 5:1 d:0,498,512,498
end1=levels 'higher than the lake' 0:0 1:1 2:-50 3:64 (end0)
h=math 'closed behind the lake' 0:4 2:8 (p2 end1)
world 2:#6c7c48 5:1 6:0 7:#2c6474 (h)
paint 'meadow' 0:#5c7c38 3:#8c8c50 8:2
steep=slope 'cliffs' 1:30 2:44 (h)
paint 'rock' 0:#8c8478 3:#6c665c 7:.3 8:5 (steep)
bank=band 'at the river' 0:-300 1:1 2:.6 (h)
paint 'gravel' 0:#a49c88 3:#b8b098 8:6 (bank)
back=line 'behind the dam' 1:172 2:2 4:0 d:0,407,512,407
place 'the dam' [grown:great dam] 0:256 1:310 2:180 3:1 4:-1 6:3 8:40
low=band 'lower than the lake' 0:-300 1:49.5 2:.5 (h)
l0=math 'behind the dam, and low' 0:2 (back low)
l1=levels 'yes or no' 0:.4 1:.6 (l0)
layer 'the lake behind it' 0:50 1:49 3:0 4:1 5:0 6:0 7:#2c6c84 10:#347c90 13:#1c4c60 (- - l1)
line_=band 'where the water stood last year' 0:44 1:54 2:1.5 (h)
b2=math 'at the lake' 0:2 (line_ back)
paint 'bare shore' 0:#c8b48c 3:#b49c78 7:.1 8:7 (b2)
open=change 'not in the lake' (back)
level=slope 'not too steep' 0:1 1:28 2:38 (h)
dry=band 'above the river' 0:1.6 1:600 2:.5 (h)
g0=math 'level, dry' 0:2 (level dry)
up=band 'above the lake' 0:56 1:600 2:2 (h)
g1=math 'here or there' 0:4 (open up)
grow=math 'where things grow' 0:2 (g0 g1)
pad=math 'level, this side' 0:2 (g0 open)
put [grown:substation] 0:1 1:102 2:0 3:8 5:18 6:.8 7:1 (pad)
put [grown:transformer] 0:.6 1:43 2:.3 3:10 5:3 6:.9 7:1.2 (pad)
put [grown:spruce] 0:.9 1:8 2:.5 3:40 5:1 6:.5 7:1.1 (grow)
put [grown:tall grass] 0:.6 1:6 2:.5 3:30 5:0 6:.5 7:1 (grow)
lane 'power, well away from the dam or it would take its place' [grown:high voltage pylons] d:2,120,130,150,256,166,382,150,510,120
)" },
    { "behind the storm barrier", 32, 0, R"(
floor=noise 'sea floor' 1:128 2:4 5:-24 6:-12 7:4
dike=line 'the dike' 1:22 2:26 4:0 d:0,256,512,256
gap=line 'left open for the barrier' 1:176 2:6 4:0 d:256,200,256,312
d0=math 'without the gap' 0:1 (dike gap)
d1=levels 'how high' 0:0 1:1 2:-30 3:9 (d0)
s=line 'the sill under it' 1:26 2:14 4:0 d:160,256,352,256
s1=levels 'how high' 0:0 1:1 2:-30 3:-5 (s)
isle0=line 'an island made for it' 1:40 2:12 4:0 d:90,256,150,256
isle1=line 'and one on the other side' 1:40 2:12 4:0 d:362,256,430,256
i0=math 'islands' 0:4 (isle0 isle1)
i1=levels 'how high' 0:0 1:1 2:-30 3:9.4 (i0)
m1=math 'dike and sill' 0:4 (d1 s1)
m2=math 'and islands' 0:4 (m1 i1)
h=math 'on the sea floor' 0:4 (m2 floor)
w=world 2:#6c7c50 5:1 6:0 7:#2c4c54 (h)
paint 'grass on the dike' 0:#5c7c3c 3:#7c8850 8:2
foot=band 'where waves break' 0:-300 1:5 2:1 (h)
paint 'stone and asphalt' 0:#5c5c5c 3:#747470 7:.3 8:4 (foot)
place 'the barrier' [grown:storm surge barrier] 0:256 1:256 2:0 3:1.17 4:-5 6:3 8:0
road=lane 'over the dike' [grown:country road] d:2,250,150,250
road2=lane 'and on' [grown:country road] d:362,250,510,250
edge=band 'in the surf' 0:-4 1:3 2:1 (h)
sea=line 'the side of the sea' 1:26 2:4 4:0 d:0,282,512,282
e2=math 'on that side' 0:2 (edge sea)
put [grown:tetrapods] 0:1 1:10 2:0 3:60 4:0 5:3 6:.8 7:1.2 8:.4 13:.08 (e2)
put 'loose ones' [grown:one tetrapod] 0:.9 1:4 2:.2 3:70 4:0 5:.5 6:.9 7:1.4 8:.4 9:.5 13:.08 (e2)
top=band 'on top' 0:8 1:20 2:.6 (h)
flat=slope 'level' 0:1 1:6 2:14 (h)
t=math 'level, on top' 0:2 (top flat)
off=near 'off the road' 0:1 1:6 2:3 (road)
off2=near 'off the other road' 0:1 1:6 2:3 (road2)
o2=math 'off both' 0:2 (off off2)
tt=math 'room' 0:2 (t o2)
put [grown:wind turbine] 0:.9 1:51 2:0 3:10 5:5 6:.8 7:1 (tt)
put 'the control room' [grown:modern villa] 0:.8 1:128 2:0 3:8 5:9 6:.8 7:.9 (tt)
put [grown:tall grass] 0:.7 1:5 2:.4 3:30 5:0 6:.4 7:.8 (t)
put 'gulls' [grown:gulls] 0:.8 1:102 2:0 3:90 4:0 5:0 6:.8 7:1.4 15:50
)" },
    { "the palm island", 18, 0, R"(
floor=noise 'sea floor' 1:128 2:3 5:-13 6:-7 7:4
trunk=line 'the trunk' 1:26 2:8 4:0 d:256,500,256,150
f1=line 'fronds' 1:13 2:7 4:1 d:120,330,170,268,256,262,342,268,392,330
f2=line 'fronds' 1:13 2:7 4:1 d:112,270,170,220,256,216,342,220,400,270
f3=line 'fronds' 1:13 2:7 4:1 d:118,212,176,176,256,172,336,176,394,212
f4=line 'fronds' 1:13 2:7 4:1 d:140,158,190,134,256,140,322,134,372,158
ring=line 'the breakwater' 1:11 2:8 4:1 d:88,404,62,300,70,176,150,82,256,60,362,82,442,176,450,300
ring2=line 'its end' 1:11 2:8 4:0 d:450,300,424,404
a1=math 'land' 0:4 (trunk f1)
a2=math 'land' 0:4 (a1 f2)
a3=math 'land' 0:4 (a2 f3)
palm=math 'land' 0:4 (a3 f4)
b1=math 'round it' 0:4 (ring ring2)
i1=levels 'how high' 0:0 1:1 2:-14 3:3 (palm)
i2=levels 'how high' 0:0 1:1 2:-14 3:3.6 (b1)
i3=math 'all that was filled up' 0:4 (i1 i2)
h=math 'on the sea floor' 0:4 (i3 floor)
w=world 2:#d8c8a0 5:1 6:0 7:#18a0b8 (h)
paint 'sand' 0:#ecdcb4 3:#dcc89c 8:2
lawn=levels 'gardens' 0:.92 1:1 (palm)
paint 'lawns' 0:#5c9840 3:#74a84c 7:.1 8:4 (lawn)
paint 'rocks of the breakwater' 0:#8c8478 3:#a89c88 7:.4 8:5 (b1)
main=lane 'the only way in' [grown:city street] d:256,498,256,160
off=near 'off the road' 0:1 1:6 2:2 (main)
lot=math 'plots' 0:2 (lawn off)
put [grown:modern villa] 0:1 1:22 2:0 3:10 5:9 6:.55 7:.75 8:.1 13:.05 (lot)
put 'hotels' [grown:flats with balconies] 0:.7 1:85 2:0 3:10 5:11 6:.8 7:1 13:.05 (lot)
sand=band 'on the beach' 0:1 1:2.8 2:.4 (i1)
put [grown:coconut palm] 0:.9 1:8 2:.1 3:30 5:1 6:.6 7:1 (sand)
put 'on the breakwater' [grown:one tetrapod] 0:.8 1:4 2:.1 3:60 4:0 5:.5 6:.7 7:1.2 8:.3 9:.5 10:1.5 11:1.5 12:1.45 (b1)
put 'pools' [grown:hot tub] 0:.6 1:26 2:0 3:10 5:2 6:1 7:1.6 (lot)
)" },
    { "the open pit", 11, 0, R"(
land=noise 'country' 1:256 2:4 3:.4 5:-2 6:14 7:6
away=line 'how far from the middle' 3:2 d:256,256,256.5,256
bent=noise 'after the ore' 1:128 2:3 5:-26 6:26 7:5
d=math 'how far, about' (away bent)
turn=formula 'one long ramp winds down' [atan(z - 256, x - 256) / (2 * pi)]
down=formula 'benches' [min(0, (floor(a / 13 + b) + smooth(.70, 1, fract(a / 13 + b)) - 14.5) * 9.5)] (d turn)
pit=math 'not under the bottom' 0:4 1:-112 (down)
in=band 'the pit' 0:-20 1:176 2:20 (d)
h0=math 'dug into the country' (land pit)
h=blend 'dug into it' (land h0 in)
world 2:#a07858 5:1 6:-108 7:#1c8c84 (h)
paint 'dry country' 0:#94885c 3:#a89468 7:.3 8:2
ore=formula 'layers' [.5 + .5 * sin(a / 7) * cos(a / 17)] (h)
dug=band 'below the grass' 0:-300 1:-3 2:2 (pit)
paint 'layers' 0:#a8623c 3:#d4b48c 7:.15 8:4 (dug ore)
v=formula 'the ore' [smooth(.55, .7, fract(a / 41)) * smooth(.9, .8, fract(a / 41)) * b] (h dug)
paint 'copper' 0:#5c8c7c 3:#7c9c88 7:.4 8:5 (v)
bench=slope 'level' 0:1 1:7 2:16 (h)
work=math 'on the benches' 0:2 (bench dug)
paint 'tracks' 0:#b89c80 3:#a88c70 7:.2 8:6 (work)
put [grown:dump truck] 0:.8 1:37 2:0 3:10 5:4 6:1.6 7:2 8:0 9:1 (work)
put [grown:excavator] 0:.8 1:51 2:0 3:10 5:5 6:1.3 7:1.8 8:0 9:1 (work)
put [grown:wheel loader] 0:.7 1:57 2:0 3:10 5:4 6:1 7:1.6 8:0 9:1 (work)
put 'blasted rock' [grown:rubble heap] 0:.7 1:13 2:.5 3:26 5:2 6:.8 7:2 10:1 11:.75 12:.6 (dug)
out=band 'outside' 0:200 1:600 2:14 (d)
o=math 'level, outside' 0:2 (out bench)
put 'crushed ore' [grown:ore heap and stacker] 0:1 1:85 2:0 3:10 5:26 6:.9 7:1.2 (o)
put [grown:cement silos] 0:.7 1:128 2:0 3:10 5:16 6:.8 7:1 (o)
put [grown:warehouse] 0:.7 1:102 2:0 3:10 5:22 6:.7 7:.9 (o)
roads 'haul roads' [grown:haul road] 0:5 1:.4 3:.4 (o)
put 'dry bushes' [mesh:bush] 0:.5 1:9 2:.5 5:0 6:.5 7:1.1 10:1 11:.9 12:.6 (o)
)" },
    { "the marble quarry", 31, 0, R"(
mount=noise 'mountains' 0:2 1:256 2:6 3:.45 5:10 6:150 7:6
where0=noise 'where they cut' 1:170 2:3 7:8
where=levels 'yes or no' 0:.50 1:.53 (where0)
sq=cells 'blocks they took' 0:2 1:16 2:0 3:-12 4:0 5:5
low=math 'lower than it was' (mount sq)
low2=math 'much lower' 0:1 1:24 (low)
cut=terrace 'cut straight' 0:8 1:1 2:1 (low2)
h=blend 'a quarry in the mountain' (mount cut where)
world 2:#9c9888 5:1 6:14 7:#1ca8a4 (h)
paint 'gray rock' 0:#8c887c 3:#a4a094 7:.3 8:2
vein=noise 'veins' 0:4 1:26 2:5 7:9
paint 'marble with veins' 0:#f8f6f2 3:#c8ccd0 7:.05 8:6 (where vein)
rest=change 'outside' (where)
green=band 'as far up as trees grow' 0:-300 1:84 2:8 (h)
hold=slope 'where trees hold' 0:1 1:32 2:42 (h)
g0=math 'where trees hold' 0:2 (green hold)
g=math 'outside' 0:2 (g0 rest)
paint 'green' 0:#5c7440 3:#7c8450 7:.4 8:4 (g)
level=slope 'level' 0:1 1:8 2:16 (h)
in=math 'on the floors' 0:2 (level where)
put 'cranes' [grown:tower crane] 0:.8 1:74 2:0 3:10 5:5 6:.7 7:.9 (in)
put [grown:marble blocks] 0:1 1:15 2:.2 3:10 5:6 6:.5 7:1.1 8:0 10:1.6 11:1.6 12:1.6 13:.03 (in)
put [grown:excavator] 0:.7 1:30 2:0 3:10 5:4 6:1 7:1.3 8:0 (in)
put [grown:wheel loader] 0:.7 1:34 2:0 3:10 5:4 6:1 7:1.3 8:0 (in)
put [grown:logging truck] 0:.5 1:64 2:0 3:10 5:6 6:1 7:1 8:0 (in)
foot=hollows 'at the foot of the walls' 1:10 2:1.2 (h)
f=math 'in the quarry' 0:2 (foot where)
put 'waste' [grown:rubble heap] 0:.8 1:8 2:.3 3:34 5:1 6:.6 7:1.5 10:2 11:2 12:2 (f)
put 'pines' [mesh:pine] 0:.8 1:9 2:.5 3:40 5:1 6:.5 7:1 (g)
)" },
    { "labyrinths and sunken gardens", 31, 0, R"(
base=noise 'park' 1:256 2:3 3:.3 5:10.5 6:13.5 7:5
in=spot 'level' 2:226 3:16 4:1
flat=blend 'leveled' 1:12 (base - in)
g1=spot 'the sunken garden' 2:62 3:1 4:1
g2=spot 'one step lower' 2:48 3:1 4:1
g3=spot 'lower still' 2:34 3:1 4:1
g4=spot 'the pool' 2:15 3:1 4:1
s1=math 'steps' (g1 g2)
s2=math 'steps' (s1 g3)
s3=math 'steps' (s2 g4)
dep=levels 'how deep' 0:0 1:4 2:0 3:16 (s3)
h=math 'dug into it' 0:1 (flat dep)
w=world 2:#64883c 5:1 6:-2.2 7:#2c8488 (h)
mow=waves 'mowed in stripes' 0:14 1:45 2:0 3:0
paint 'lawn' 0:#5c8c38 3:#74a048 7:0 8:3 (- mow)
x1=line 'the long walk' 1:11 2:1 4:0 d:256,0,256,512
x2=line 'the walk across' 1:11 2:1 4:0 d:0,256,512,256
x=math 'walks' 0:4 (x1 x2)
paint 'gravel' 0:#dccca8 3:#ccb890 7:.1 8:5 (x)
steep=slope 'walls' 1:28 2:44 (h)
paint 'garden walls' 0:#b8a488 3:#9c8a70 7:.2 8:7 (steep)
place 'the hedge maze' [grown:hedge maze] 0:112 1:112 3:1.9 8:58
place 'the stone one' [grown:stone labyrinth] 0:400 1:400 3:2 8:50
place 'another of hedges' [grown:hedge maze] 0:400 1:112 2:90 3:1.4 8:44
place 'a small one' [grown:stone labyrinth] 0:112 1:400 2:180 3:1.6 8:40
place [grown:fountain] 0:256 1:256 3:2.4 4:1.6 8:8
bed0=math 'terraces of flowers' 0:1 (g1 g3)
bed1=math 'off the walks' 0:1 (bed0 x)
lv=slope 'level' 0:1 1:10 2:20 (h)
bed=math 'beds' 0:2 (bed1 lv)
sq=cells 'square beds' 0:1 1:8 2:0
sq1=levels 'with paths between them' 0:.16 1:.30 (sq)
fb=math 'full of flowers' 0:2 (bed sq1)
paint 'paths between the beds' 0:#e0d0ac 3:#ccb890 7:.1 8:8 (bed)
mix0=cells 'another color in each' 0:2 1:8 2:0 3:0 4:1 5:4
rose=levels 'pink or yellow' 0:.48 1:.52 (mix0)
paint 'pink and yellow flowers' 0:#e8487c 3:#f8d040 7:0 8:10 (fb rose)
vio=levels 'some are violet' 0:.72 1:.74 (mix0)
fv=math 'violet beds' 0:2 (fb vio)
paint 'violet flowers' 0:#8050d0 3:#a880f0 7:.2 8:12 (fv)
put [grown:rose bush] 0:.9 1:5 2:0 3:14 5:.5 6:.8 7:1.2 (fb)
put [grown:flower bed] 0:.9 1:4 2:0 3:14 5:1 6:.8 7:1.1 10:1.3 11:1.3 12:1.3 (fb)
put [grown:tulips] 0:.9 1:2.6 2:0 3:14 5:0 6:.9 7:1.3 10:1.3 11:1.3 12:1.3 (fb)
wt=band 'on the pool' 0:-300 1:-3 2:.3 (h)
put [grown:water lilies] 0:.8 1:6 2:.4 3:90 4:0 5:0 6:.8 7:1.3 8:0 16:3 (wt)
side0=line 'beside the walk' 1:24 2:1 4:0 d:256,0,256,512
side1=line 'beside the other' 1:24 2:1 4:0 d:0,256,512,256
sd=math 'both' 0:4 (side0 side1)
sd1=math 'not on them' 0:1 (sd x)
sd2=math 'not in the garden' 0:1 (sd1 g1)
put 'statues' [grown:robed statue] 0:.9 1:19 2:0 3:14 5:2 6:1.2 7:1.4 (sd2)
put [grown:old street lamp] 0:.8 1:17 2:0 3:14 5:1 6:1 7:1 (sd2)
o0=change 'outside' (in)
put [grown:oak] 0:.8 1:15 2:.3 5:3 6:.6 7:1.1 (o0)
)" },
    { "stepwells", 42, 0, R"(
base=noise 'dry country' 1:200 2:4 3:.4 5:-3 6:15 7:5
c1=spot 'level' 0:150 1:256 2:46 3:40 4:1
c2=spot 'level' 0:366 1:180 2:46 3:40 4:1
c3=spot 'level' 0:366 1:390 2:46 3:40 4:1
c4=math 'level places' 0:4 (c1 c2)
c=math 'level places' 0:4 (c4 c3)
flat=blend 'leveled' 1:0 (base - c)
p1=spot 'a pit' 0:150 1:256 2:18 3:1 4:1
p2=spot 'a pit' 0:366 1:180 2:19 3:1 4:1
p3=spot 'a pit' 0:366 1:390 2:18 3:1 4:1
p4=math 'pits' 0:4 (p1 p3)
p=math 'pits' 0:4 (p4 p2)
dep=levels 'how deep' 0:0 1:1 2:0 3:24 (p)
h=math 'dug' 0:1 (flat dep)
world 2:#c89c68 (h)
paint 'sand and dry grass' 0:#cca068 3:#a89858 7:.35 8:2
court=levels 'courts' 0:.75 1:.8 (c)
tile=cells 'paving' 0:1 1:4 2:0
paint 'courts' 0:#b08c64 3:#d4b084 7:.1 8:5 (court tile)
place 'the great stepwell' [grown:stepwell] 0:150 1:256 4:-14.1 6:3 8:24
place 'the deep one' [grown:deep stepwell] 0:366 1:180 2:180 4:-19.8 6:3 8:25
place 'one more' [grown:stepwell] 0:366 1:390 2:90 4:-14.1 6:3 8:24 9:#ffe0d0
free0=change 'outside the courts' (court)
level=slope 'level' 0:1 1:12 2:22 (h)
free=math 'level, outside' 0:2 (free0 level)
road=roads 'the way from well to well' [grown:forest track] 0:5 1:.4 (free)
put 'the arena' [grown:onion tower] 0:.6 1:128 2:0 3:10 5:8 6:.8 7:1.1 (free)
put [grown:hut on stilts] 0:.5 1:43 2:.5 3:12 5:6 6:.8 7:1.1 10:1 11:.85 12:.66 (free)
w1=spot 'room' 0:150 1:256 2:23 3:1 4:1
w3=spot 'room' 0:366 1:390 2:23 3:1 4:1
w2=spot 'room' 0:366 1:180 2:27 3:1 4:1
w4=math 'room for the wells' 0:4 (w1 w3)
w5=math 'room for the wells' 0:4 (w4 w2)
ed=math 'on the courts, not in the wells' 0:1 (court w5)
put 'jars' [grown:amphoras] 0:.8 1:9 2:.3 3:10 5:1 6:.8 7:1.3 (ed)
put [grown:temple column] 0:.7 1:17 2:0 3:10 5:2 6:.6 7:.8 10:1 11:.8 12:.6 (ed)
put [grown:fan palm] 0:.6 1:15 2:.5 5:1.5 6:.7 7:1.2 (free)
put 'thorn bushes' [mesh:bush] 0:.5 1:9 2:.5 5:0 6:.5 7:1.2 10:1 11:.95 12:.6 (free)
put [grown:tall grass] 0:.5 1:6 2:.5 5:0 6:.4 7:.9 10:1 11:.9 12:.6 (free)
)" },
    { "the dry docks", 33, 0, R"(
sea=line 'the harbor' 1:166 2:2 4:0 d:0,420,512,420
p1=line 'a dock' 1:33 2:1 4:0 d:130,214,130,302
p2=line 'a dock' 1:33 2:1 4:0 d:256,214,256,302
p3=line 'a dock' 1:33 2:1 4:0 d:382,214,382,302
a=math 'docks' 0:4 (p1 p2)
docks=math 'docks' 0:4 (a p3)
s1=levels 'how deep' 0:0 1:1 2:0 3:24 (sea)
d1=levels 'how deep' 0:0 1:1 2:0 3:12 (docks)
quay=value 'the quay, above the water so that the docks stay dry' 0:12.6
q1=math 'the harbor' 0:1 (quay s1)
h=math 'and the docks' 0:1 (q1 d1)
w=world 2:#8c8a84 5:1 6:0 7:#2c4c58 (h)
slab=cells 'slabs' 0:1 1:8 2:0
paint 'concrete' 0:#74726c 3:#9c9a92 7:.25 8:2 (- slab)
n0=noise 'spots' 1:32 2:4 7:4
oil=levels 'oil and rust' 0:.6 1:.8 (n0)
paint 'oil and rust' 0:#6c5848 3:#54504c 7:.4 8:4 (oil)
place 'the first dock' [grown:dry dock with a ship] 0:130 1:258 4:1 6:3 8:0
place 'the second' [grown:dry dock with a ship] 0:256 1:258 4:1 6:3 8:0 9:#ffb0a0
place 'the third' [grown:dry dock with a ship] 0:382 1:258 4:1 6:3 8:0 9:#c0ffd0
k0=line 'kept clear' 1:176 2:2 4:0 d:0,258,512,258
back0=change 'behind the docks' (k0)
dry=change 'not in the water' (sea)
back=math 'behind the docks' 0:2 (back0 dry)
rail=lane 'the railway' [grown:railway] d:2,150,510,150
road=lane 'the road' [grown:haul road] d:2,20,510,20
o1=near 'off the railway' 0:1 1:7 2:3 (rail)
o2=near 'off the road' 0:1 1:7 2:3 (road)
o3=math 'off both' 0:2 (o1 o2)
yard=math 'the yard' 0:2 (back o3)
put [grown:harbor crane] 0:.9 1:85 2:0 3:10 5:16 6:.9 7:1.1 8:0 (yard)
put 'halls' [grown:sawtooth factory] 0:.9 1:85 2:0 3:10 5:26 6:.8 7:1.1 8:0 (yard)
put [grown:shipping containers] 0:.9 1:30 2:.3 3:10 5:12 6:.8 7:1.1 8:0 (yard)
put [grown:steel coils] 0:.7 1:22 2:.3 3:10 5:4 6:.8 7:1.2 8:0 (yard)
put [grown:wheel loader] 0:.6 1:43 2:0 3:10 5:4 6:1 7:1.1 8:0 (yard)
put [grown:semi truck] 0:.6 1:51 2:0 3:10 5:8 6:1 7:1 8:0 (yard)
put 'lamps' [grown:four-armed street lamp] 0:.9 1:34 2:0 3:10 5:1 6:1 7:1.2 8:0 (yard)
)" },
    { "bunkers on the coast", 37, 0, R"(
n=noise 'coast' 1:256 2:4 3:.4 7:31
shore=curve 'sea, beach, dunes' 0:.2 1:.85 2:0 3:.30 4:.42 5:.60 6:.9 7:-15 8:30 (n)
dune0=waves 'dunes' 0:36 1:40 2:.6 3:.7 4:0 5:7 6:4
land=band 'behind the beach' 0:4 1:300 2:5 (shore)
dune=math 'only there' 0:2 (dune0 land)
hole=stamps 'shell holes' 0:2 1:26 2:.35 3:3 4:7 5:1 6:3 7:.4 8:5
hs=math 'and shell holes' (dune hole)
h=math 'all of it' (shore hs)
world 2:#c0ac84 5:1 6:0 7:#34545c (h)
paint 'sand' 0:#c4b08c 3:#ac9874 8:2
paint 'dune grass' 0:#74804c 3:#949058 7:.55 8:4 (land)
wet=band 'wet sand' 0:-300 1:.8 2:.4 (h)
paint 'wet sand' 0:#8c7c60 3:#9c8c70 7:.2 8:5 (wet)
beach=band 'on the beach' 0:-1 1:2.5 2:.6 (h)
level=slope 'level enough' 0:1 1:13 2:22 (h)
site0=math 'level, in the dunes' 0:2 (level land)
put [grown:bunker] 0:1 1:43 2:0 3:18 5:11 6:.9 7:1.3 8:.9 13:.08 (site0)
put 'towers' [grown:broken watchtower] 0:.7 1:102 2:0 3:16 5:6 6:.8 7:1.1 8:.5 10:.85 11:.85 12:.8 (site0)
put [grown:army tank] 0:.6 1:85 2:0 3:16 5:4 6:1 7:1 8:.3 9:1 13:.1 (site0)
put 'in the way of boats' [grown:one tetrapod] 0:.8 1:10 2:.1 3:30 4:0 5:1.5 6:.6 7:.9 8:.3 9:.3 10:1.4 11:1.4 12:1.35 (beach)
put [grown:tetrapods] 0:.6 1:43 2:.2 3:30 4:0 5:5 6:.7 7:1.1 8:.4 10:1.4 11:1.4 12:1.35 (beach)
put [grown:sunken rowing boat] 0:.7 1:74 2:0 3:20 4:0 5:3 6:1 7:1.2 (beach)
roads 'tracks' [grown:forest track] 0:5 1:.3 (site0)
put [grown:tall grass] 0:.9 1:4 2:.6 3:36 5:0 6:.5 7:1 10:.95 11:.95 12:.75 (land)
put [grown:heather] 0:.5 1:8 2:.7 3:34 5:0 6:.6 7:1.1 (land)
)" },
    { "skybridges", 39, 0, R"(
flat=noise 'almost level' 1:256 2:2 5:0 6:1.6 7:4
canal=path 'a canal between them' 0:1 1:1 2:26 3:2 4:0
dug=levels 'how deep' 0:0 1:1 2:0 3:7 (canal)
h=math 'dug' 0:1 (flat dug)
w=world 2:#9c9c98 5:1 6:-1.4 7:#1c5c6c (h)
tile=cells 'plazas' 0:1 1:8 2:0
paint 'plazas' 0:#8c8c88 3:#b8b6b0 7:.05 8:2 (- tile)
gar0=cells 'gardens' 0:2 1:32 2:0 3:0 4:1 5:9
gar=levels 'only some' 0:.66 1:.68 (gar0)
paint 'gardens' 0:#5c8c40 3:#70a04c 7:.1 8:4 (gar)
off=near 'off the water' 0:1 1:3 2:2 (w)
place [grown:towers with skybridges] 0:128 1:128 8:30
place [grown:towers with skybridges] 0:384 1:120 2:90 8:30 9:#d8e8ff
place [grown:towers with skybridges] 0:128 1:390 2:90 3:1.1 8:30 9:#fff0dc
place [grown:towers with skybridges] 0:384 1:392 3:1.15 8:30
place 'over the canal' [grown:towers with skybridges] 0:256 1:210 2:90 3:.9 8:26 9:#e8e8ff
road=roads 'streets' [grown:city street] 0:9 1:.5 5:.5 (off)
o1=near 'off the streets' 0:1 1:7 2:2 (road)
lot=math 'free' 0:2 (off o1)
put [grown:flats with balconies] 0:.8 1:64 2:0 3:8 5:16 6:1 7:1.3 8:0 (lot)
put [grown:stepped skyscraper] 0:.8 1:74 2:0 3:8 5:17 6:.8 7:1.3 8:0 (lot)
g=math 'gardens' 0:2 (lot gar)
put 'trees' [mesh:tree_green] 0:.9 1:9 2:.1 3:20 5:1.5 6:.6 7:1 (g)
put [grown:flower bed] 0:.8 1:9 2:.2 3:14 5:1 6:.8 7:1.1 (g)
put [grown:four-armed street lamp] 0:.8 1:21 2:0 3:14 5:1 6:1 7:1 8:0 (lot)
)" },
#include "worldgreat.inc"
#include "worldplay.inc"
#include "worldmarvel.inc"
};
