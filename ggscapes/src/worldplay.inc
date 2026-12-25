    // skiing, sculptures and graffiti (growplay.h), the way worldwonder.h writes them. Included at the end of its list
    { "ski slopes", 31, 0, R"(
d=formula 'from one ridge to the next' [fract(z / 512) * 512]
up=formula 'long slopes in front, cliffs behind' [8 + 105 * max(if(a < 80, smooth(-20, 80, a), 1 - smooth(80, 410, a)), smooth(492, 592, a))] (d)
n=noise 'uneven' 1:128 2:5 3:.45 5:-9 6:13 7:5
r1=line 'the blue run' 1:30 2:16 4:1 d:176,104,110,170,150,240,90,320,170,400
r2=line 'the red run' 1:26 2:14 4:1 d:262,104,322,170,276,250,330,330,276,400
r3=line 'the slalom' 1:30 2:14 4:0 d:452,110,452,392
va=line 'the valley' 1:84 2:36 4:0 d:0,448,512,448
g1=math 'groomed' 0:4 (r1 r2)
g=math 'groomed' 0:4 (g1 r3)
s0=math 'smooth' 0:4 (g va)
s1=change 'where nobody goes' (s0)
n1=math 'uneven off the runs' 0:2 (n s1)
h0=math 'with bumps' (up n1)
b1=spot 'level' 0:216 1:416 2:17 3:12
b2=spot 'level' 0:216 1:92 2:17 3:16
c1=spot 'level' 0:390 1:420 2:19 3:12
c2=spot 'level' 0:390 1:86 2:19 3:16
h1=blend 'for a lift' 1:8.2 (h0 - b1)
h2=blend 'for a lift' 1:113 (h1 - b2)
h3=blend 'for the gondolas' 1:8.2 (h2 - c1)
h=blend 'for the gondolas' 1:114 (h3 - c2)
world 2:#e8f0f8 (h)
paint 'deep snow' 0:#eef4fa 3:#d6e2ee 7:.2 8:2
co=waves 'left by the groomer' 0:90 1:4 2:.9
paint 'groomed' 0:#f8fbff 3:#dfe8f2 7:.05 8:4 (g co)
steep=slope 'steep' 1:36 2:50 (h)
paint 'rock' 0:#5c5a5e 3:#7c7a7c 7:.4 8:5 (steep)
place 'the chairlift starts' [grown:lift station] 0:216 1:416 2:180 8:10
place 'and ends' [grown:lift station] 0:216 1:92 8:10
place 'the gondolas start' [grown:gondola station] 0:390 1:420 2:180 8:12
place 'and end' [grown:gondola station] 0:390 1:86 8:12
lane 'the chairlift' [grown:chairlift] d:216,407.5,216,100.5
lane 'the gondolas' [grown:gondola lift] d:390,409.4,390,96.6
place 'the lodge' [grown:ski lodge] 0:296 1:438 2:180 8:16
place 'one with a view' [grown:ski lodge] 0:340 1:92 2:10 3:.8 8:13 9:1.2 10:1.1 11:.9
place 'who is who, and where' [grown:piste map] 0:246 1:426 2:20 8:4
place 'while they eat' [grown:skis at the hut] 0:277 1:426 2:172 8:3
place [grown:skis at the hut] 0:316 1:426 2:186 8:3
place [grown:snowman] 0:262 1:438 2:-20 8:2
place [grown:igloo] 0:140 1:436 2:-30 8:6
place [grown:snowcat] 0:188 1:436 2:60 8:5
place 'jumps' [grown:jumps and rails] 0:286 1:240 2:-10 7:1 8:0
place [grown:snow cannon] 0:300 1:362 2:-120 7:.4 8:3
place [grown:snow cannon] 0:120 1:372 2:120 7:.4 8:3
place [grown:snow cannon] 0:474 1:330 2:-100 7:.4 8:3
place [grown:snow cannon, off] 0:430 1:210 2:80 7:.4 8:3
place 'gate' [grown:slalom gate] 0:447 1:150 7:1 8:0
place 'gate' [grown:blue slalom gate] 0:457 1:172 7:1 8:0
place 'gate' [grown:slalom gate] 0:447 1:194 7:1 8:0
place 'gate' [grown:blue slalom gate] 0:457 1:216 7:1 8:0
place 'gate' [grown:slalom gate] 0:447 1:238 7:1 8:0
place 'gate' [grown:blue slalom gate] 0:457 1:260 7:1 8:0
place 'gate' [grown:slalom gate] 0:447 1:282 7:1 8:0
place 'gate' [grown:blue slalom gate] 0:457 1:304 7:1 8:0
place 'racing' [grown:skier] 0:451.5 1:227 2:-30 7:1 8:0
place 'on the blue run' [grown:skiers and a snowboarder] 0:125 1:272 2:-30 7:1 8:0
place 'on the blue run' [grown:skiers and a snowboarder] 0:130 1:206 2:25 7:1 8:0 9:1.2 10:.6 11:1.4
place 'on the red run' [grown:skiers and a snowboarder] 0:304 1:296 2:30 7:1 8:0 9:.7 10:1.2 11:1
place 'on the red run' [grown:skiers and a snowboarder] 0:306 1:196 2:-25 7:1 8:0
place 'at the bottom' [grown:skiers and a snowboarder] 0:256 1:398 2:-60 7:1 8:0 9:1.1 10:1 11:.6
place 'coming over the edge' [grown:skier] 0:284 1:128 2:25 7:1 8:0 9:.4 10:1.1 11:1.8
place 'a net' [grown:orange snow net] 0:473 1:232 2:90 7:1 8:0
place 'a net' [grown:orange snow net] 0:473 1:217 2:90 7:1 8:0
place 'a net' [grown:orange snow net] 0:473 1:247 2:90 7:1 8:0
rd=lane 'to the next valley' [grown:village street] d:2,474,170,470,340,476,510,470
of=near 'off the road' 0:1 1:5 2:3 (rd)
o1=math 'off the runs' 0:2 (s1 of)
hold=slope 'where trees hold' 0:1 1:32 2:44 (h)
wd=math 'the forest' 0:2 (o1 hold)
hi=band 'not at the very top' 0:0 1:101 2:8 (h)
wo=math 'the forest' 0:2 (wd hi)
vl=near 'beside the road' 1:26 2:6 (rd)
vi=math 'the village' 0:2 (vl of)
put [grown:spruce in snow] 0:.9 1:9 2:.45 3:44 5:2 6:.5 7:1.15 (wo)
put 'young ones' [grown:spruce in snow] 0:.5 1:5 2:.6 3:44 5:1 6:.2 7:.4 (wo)
put 'the village' [grown:timbered house] 0:.9 1:23 2:.1 3:12 5:7 6:.8 7:1 10:1.25 11:1.25 12:1.3 13:.1 (vi)
put [grown:old street lamp] 0:.7 1:21 2:0 3:12 5:2 6:.9 7:1 (vi)
put 'rocks' [grown:chipped granite] 0:.5 1:21 2:.5 3:60 5:1 6:.5 7:1.8 10:.9 11:.92 12:1 (wo)
)" },
    { "the ski jump", 19, 0, R"(
a=formula 'from one to the next' [fract(z / 512) * 512]
h0=formula 'a hill to land on' [8 + 62 * max(min(smooth(-82, 28, a), 1 - smooth(141, 292, a)), smooth(430, 540, a))] (a)
n=noise 'uneven' 1:128 2:5 3:.45 5:-8 6:26 7:5
way=line 'what is kept clear' 1:104 2:70 4:0 d:256,0,256,512
nw=change 'beside it' (way)
n1=math 'uneven' 0:2 (n nw)
h=math 'the land' (h0 n1)
world 2:#dce8f4 (h)
paint 'snow' 0:#eef4fa 3:#d2deec 7:.2 8:2
hill=line 'where they land' 1:34 2:4 4:0 d:256,140,256,420
paint 'groomed' 0:#fafcff 3:#e4ecf6 7:.05 8:4 (hill)
k1=line 'the red line' 1:2 2:.6 4:0 d:240,250,272,250
paint 'the red line' 0:#d03830 3:#d03830 8:6 (k1)
k2=line 'the blue one' 1:1.5 2:.6 4:0 d:240,226,272,226
paint 'the blue one' 0:#2c5cc4 3:#2c5cc4 8:7 (k2)
place 'the jump' [grown:ski jump] 0:256 1:100 8:20
place 'in the air' [grown:ski jumper] 0:256 1:172 3:1.05 4:10 8:0
place 'who jumped before' [grown:skier] 0:262 1:330 2:40 7:1 8:0
place 'the finish' [grown:ski lodge] 0:326 1:396 2:-60 8:16
place 'an igloo' [grown:igloo] 0:176 1:400 2:60 8:6
place [grown:snowman] 0:192 1:384 2:40 8:2
place [grown:snow cannon] 0:222 1:300 2:-60 7:.4 8:3
place [grown:snow cannon] 0:290 1:220 2:60 7:.4 8:3
place 'nets round the finish' [grown:orange snow net] 0:256 1:424 8:0
place 'nets round the finish' [grown:orange snow net] 0:241 1:424 8:0
place 'nets round the finish' [grown:orange snow net] 0:271 1:424 8:0
place [grown:snowcat] 0:206 1:340 2:110 8:5
place [grown:piste map] 0:300 1:420 2:-30 8:3
li=line 'beside it' 1:50 2:2 4:0 d:256,170,256,420
li1=line 'not on it' 1:42 2:2 4:0 d:256,150,256,430
la=math 'two rows' 0:1 (li li1)
put 'lights' [grown:four-armed street lamp] 0:1 1:19 2:0 3:40 5:1 6:1.6 7:1.7 (la)
wn=near 'round it' 0:1 1:3 2:1 (way)
wd=levels 'the forest' 0:.55 1:.15 (way)
hold=slope 'where trees hold' 0:1 1:34 2:46 (h)
wo=math 'the forest' 0:2 (wd hold)
wo1=math 'the forest' 0:2 (wo wn)
put [grown:spruce in snow] 0:.9 1:8.5 2:.35 3:46 5:2 6:.6 7:1.3 (wo1)
put [grown:spruce in snow] 0:.5 1:5 2:.6 3:46 5:1 6:.2 7:.45 (wo1)
lift=lane 'a lift for whoever does it again' [grown:old wooden lift] d:176,376,176,60
)" },
    { "the sculpture park", 31, 0, R"(
n=noise 'gentle hills' 1:200 2:4 3:.4 5:3 6:18 7:5
lk0=spot 'a pond' 0:330 1:300 2:34 3:14
lk1=spot 'more of it' 0:378 1:330 2:22 3:12
lk2=math 'the pond' 0:4 (lk0 lk1)
lk=warp 'uneven' 0:8 1:46 (lk2)
rd=spot 'round the pond' 0:346 1:310 2:70 3:44
h0=blend 'level' 1:6 (n - rd)
p1=spot 'level' 0:150 1:150 2:20 3:26
p2=spot 'level' 0:256 1:200 2:16 3:24
p3=spot 'level' 0:150 1:350 2:20 3:26
q1=blend 'level' 1:12 (h0 - p1)
q2=blend 'level' 1:10 (q1 - p2)
q3=blend 'level' 1:9 (q2 - p3)
dp=levels 'how deep' 0:0 1:1 2:0 3:5 (lk)
h=math 'dug' 0:1 (q3 dp)
w=world 2:#5c8c3c 5:1 6:4.6 7:#2c5c58 (h)
mow=waves 'mown' 0:30 1:9 2:1
paint 'lawn' 0:#5c9038 3:#78a84c 7:.05 8:2 (- mow)
wl0=noise 'long grass' 1:73 2:3 7:9
wl=levels 'long grass' 0:.56 1:.62 (wl0)
paint 'long grass' 0:#8c9c4c 3:#a8a85c 7:.3 8:3 (wl)
a1=lane 'the way round' [grown:garden path] d:20,256,90,190,150,196,210,180,256,240,250,310,190,330,150,390
a2=lane 'the way round the pond' [grown:garden path] d:256,240,310,240,390,250,440,320,390,390,300,380,250,310
a3=lane 'to the hill' [grown:garden path] d:210,180,240,120,320,90,400,110,430,190,390,250
f1=near 'off the path' 0:1 1:3 2:1 (a1)
f2=near 'off the path' 0:1 1:3 2:1 (a2)
f3=near 'off the path' 0:1 1:3 2:1 (a3)
f4=math 'off the paths' 0:2 (f1 f2)
f5=math 'off the paths' 0:2 (f4 f3)
dr=near 'off the water' 0:1 1:3 2:1 (w)
f=math 'free' 0:2 (f5 dr)
place 'bent steel' [grown:bent steel plates] 0:150 1:150 3:1.5 8:16
place 'the spider' [grown:giant spider] 0:256 1:200 3:1.5 8:13
place 'the bean' [grown:mirror bean] 0:150 1:350 2:20 3:1.3 8:14
place 'in the pond' [grown:golden ring] 0:334 1:296 3:1.8 4:4.2 6:3 8:0
place 'the mobile' [grown:standing mobile] 0:292 1:262 2:30 3:1.6 8:10
place 'the boulders' [grown:stacked boulders] 0:222 1:272 3:1.5 8:9
place 'the dog' [grown:balloon dog] 0:270 1:340 2:40 3:2 8:10
place 'the cubes' [grown:balanced cubes] 0:414 1:284 3:1.5 8:8
place 'letters' [grown:big letters] 0:210 1:380 2:10 3:2 8:13
place 'needles' [grown:needles] 0:400 1:150 3:1.6 8:11
place 'wind' [grown:wind vanes] 0:340 1:120 3:2 8:11
place 'the stack' [grown:twisting stack] 0:120 1:240 3:1.6 8:9
place 'chairs' [grown:arch of chairs] 0:200 1:232 2:35 3:1.8 8:10
place 'walking' [grown:walking figures] 0:350 1:224 2:-20 3:1.6 8:9
place 'pierced' [grown:pierced stone] 0:270 1:150 2:20 3:1.7 8:8
place 'pierced' [grown:pierced bronze] 0:420 1:360 2:-50 3:1.5 8:8
place 'twisted' [grown:twisted ring] 0:80 1:300 2:40 3:1.2 8:10
place 'the blue dog' [grown:blue balloon dog] 0:300 1:410 2:-20 3:2 8:8
place 'an old idea' [grown:marble bust] 0:180 1:290 2:30 3:2.2 8:6
place 'a knot' [grown:trefoil knot] 0:440 1:220 3:2 8:7
fa=near 'beside the path' 1:9 2:3 (a1)
fb=near 'beside the path' 1:9 2:3 (a2)
fc=math 'beside the paths' 0:4 (fa fb)
fd=math 'beside the paths' 0:2 (fc f)
put 'benches' [mesh:bench] 0:.7 1:24 2:0 3:14 5:1.5 6:.9 7:1 (fd)
put 'clipped' [grown:clipped ball] 0:.5 1:17 2:.4 3:16 5:1.5 6:.6 7:1.1 (fd)
put [grown:oak] 0:.6 1:51 2:.35 3:24 5:6 6:.8 7:1.2 (f)
put [grown:birch clump] 0:.5 1:46 2:.4 3:24 5:5 6:.7 7:1 (f)
ou=near 'far from the paths' 0:1 1:46 2:20 (a1)
ov=near 'far from the paths' 0:1 1:46 2:20 (a2)
ox=near 'far from the paths' 0:1 1:46 2:20 (a3)
oy=math 'far off' 0:2 (ou ov)
oz=math 'the wood round it' 0:2 (oy ox)
put 'the wood' [grown:oak] 0:.9 1:13 2:.2 3:34 5:4 6:.7 7:1.2 (oz)
lg=math 'long grass' 0:2 (wl f)
put [grown:tall grass] 0:.9 1:3.5 2:.2 3:30 5:0 6:.5 7:.9 (lg)
put [grown:daisies] 0:.6 1:5 2:.5 3:30 5:0 6:.8 7:1.3 (lg)
bk=near 'at the water' 1:5 2:2 (w)
bk1=math 'the bank' 0:2 (bk f)
put [grown:irises] 0:.8 1:4 2:.6 3:34 5:0 6:.8 7:1.3 (bk1)
)" },
    { "the painted yard", 10, 0, R"(
n=noise 'almost level' 1:200 2:3 5:2.6 6:3.4 7:4
em=line 'the road up on its bank' 1:20 2:15 4:0 d:0,256,512,256
yd=line 'level for the rails' 1:92 2:10 4:0 d:0,346,512,346
sk=spot 'level' 0:130 1:110 2:30 3:12 4:1
l0=math 'level' 0:4 (yd sk)
nr=line 'level' 1:42 2:8 4:0 d:0,256,512,256
l1=math 'level' 0:4 (l0 nr)
fl=blend 'level' 1:3 (n - l1)
em1=levels 'how high' 0:0 1:1 2:0 3:6.1 (em)
gap=line 'the way through' 1:13 2:.8 4:0 d:256,220,256,292
gp=change 'not there' (gap)
em2=math 'the bank' 0:2 (em1 gp)
h=math 'the land' (fl em2)
world 2:#7c7c54 (h)
paint 'thin grass' 0:#747c48 3:#948c64 7:.4 8:2
paint 'gravel' 0:#7c766c 3:#989084 7:.4 8:3 (yd)
th=line 'asphalt' 1:9 2:.8 4:0 d:256,214,256,300
paint 'asphalt' 0:#484848 3:#585858 7:.2 8:5 (th)
lot=line 'concrete' 1:76 2:3 4:0 d:0,128,512,128
paint 'concrete' 0:#94908a 3:#a8a49c 7:.3 8:4 (lot)
place 'the underpass' [grown:painted underpass] 0:256 1:256 4:2.92 6:3 8:0
br=line 'to the bridge' 1:7 2:.8 4:0 d:216,256,296,256
paint 'asphalt' 0:#404040 3:#505050 7:.2 8:6 (br)
t1=lane 'up there' [grown:country road] 1:.5 d:2,256,220,256
t2=lane 'up there' [grown:country road] 1:.5 d:292,256,510,256
r1=lane 'track 1' [grown:railway] d:2,322,510,322
r2=lane 'track 2' [grown:railway] d:2,334,510,334
r3=lane 'track 3' [grown:railway] d:2,346,510,346
r4=lane 'track 4' [grown:forgotten railway] d:2,358,510,358
r5=lane 'track 5' [grown:railway] d:2,370,510,370
place 'a train' [grown:painted train] 0:176 1:322 4:.55 8:0
place 'its second car' [grown:painted train] 0:196.4 1:322 2:180 4:.55 8:0 9:1.05 10:.98 11:.9
place 'its third' [grown:painted train] 0:216.8 1:322 4:.55 8:0 9:.92 10:1 11:1.05
place 'one that stands here for good' [grown:painted train] 0:310 1:346 2:180 4:.55 8:0 9:1.1 10:.96 11:.88
place 'and its other half' [grown:painted train] 0:330.4 1:346 4:.55 8:0
place 'coal' [grown:coal wagon] 0:120 1:346 2:90 4:.55 8:0
place 'on its own' [grown:painted train] 0:380 1:334 4:.55 8:0 9:.9 10:1.05 11:1
place [grown:painted train] 0:240 1:370 2:180 4:.55 8:0
place 'the skate park' [grown:skate park] 0:130 1:112 8:18
place 'the house with flowers' [grown:painted house] 0:216 1:92 8:12
place 'the house with an eye' [grown:house with an eye] 0:300 1:92 8:12
place 'the works, closed' [grown:abandoned factory] 0:400 1:110 3:1.2 8:34
place 'a wall' [grown:painted wall] 0:60 1:160 8:5
place 'a wall' [grown:tagged wall] 0:74.2 1:160 8:5
place 'a wall' [grown:painted wall] 0:88.4 1:160 2:180 8:5
place 'a wall' [grown:painted wall] 0:310 1:160 8:5 9:1.06 10:.96 11:.9
place 'a wall' [grown:tagged wall] 0:324.2 1:160 2:180 8:5
place 'a wall along the tracks' [grown:painted wall] 0:150 1:306 8:4
place 'a wall along the tracks' [grown:tagged wall] 0:164.2 1:306 8:4
place 'a wall along the tracks' [grown:painted wall] 0:178.4 1:306 2:180 8:4
place 'a wall along the tracks' [grown:painted wall] 0:192.6 1:306 8:4 9:.95 10:1 11:1.04
place 'a wall along the tracks' [grown:tagged wall] 0:340 1:306 2:180 8:4
place 'a wall along the tracks' [grown:painted wall] 0:354.2 1:306 8:4
place [grown:warehouse] 0:110 1:420 2:180 3:.7 8:24
place [grown:blue warehouse] 0:380 1:424 2:180 3:.55 8:26
place [grown:shipping containers] 0:240 1:410 2:20 8:14
place 'left in a hurry' [grown:spray cans] 0:250 1:300.4 8:0
place 'left in a hurry' [grown:spray cans] 0:184 1:308.6 8:0
st=lane 'the street' [grown:city street] 1:.4 d:2,190,510,190
u1=lane 'down to it' [grown:country road] d:256,196,256,214
u2=lane 'and out again' [grown:country road] d:256,298,256,312
o1=near 'off the street' 0:1 1:5 2:2 (st)
o2=near 'off the road' 0:1 1:3 2:2 (t1)
o3=near 'off the road' 0:1 1:3 2:2 (t2)
o4=near 'off the way' 0:1 1:6 2:2 (th)
o5=math 'free' 0:2 (o1 o2)
o6=math 'free' 0:2 (o3 o4)
o7=math 'free' 0:2 (o5 o6)
ny=change 'not between the rails' (yd)
nl=change 'not on the concrete' (lot)
f=math 'free' 0:2 (o7 ny)
g=math 'where something grows' 0:2 (f nl)
rr=near 'off the rails' 0:1 1:2 2:1 (r1)
wy=math 'between the rails' 0:2 (yd rr)
put 'grows between the rails' [grown:thistles] 0:.5 1:9 2:.5 3:20 5:0 6:.6 7:1.1 (wy)
put [grown:birch clump] 0:.6 1:15 2:.5 3:34 5:3 6:.5 7:.9 (g)
put [grown:tall grass] 0:.8 1:4 2:.4 3:40 5:0 6:.5 7:1.1 (g)
put 'bushes' [mesh:bush] 0:.7 1:7 2:.5 3:40 5:0 6:.5 7:1.2 10:.95 11:1 12:.8 (g)
sd=line 'the back of it' 1:110 2:6 4:0 d:0,450,512,450
sd1=math 'behind the tracks' 0:2 (sd g)
put 'flats' [grown:flats with balconies] 0:.7 1:51 2:0 3:10 5:16 6:.9 7:1.2 8:0 (sd1)
lf=math 'on the concrete' 0:2 (lot o1)
put [grown:trash cans] 0:.5 1:34 2:.2 3:10 5:2 6:.8 7:1 (lf)
put [grown:rusty drums] 0:.5 1:37 2:.3 3:10 5:2 6:.7 7:1 (lf)
put 'rubble' [grown:rubble heap] 0:.5 1:43 2:.3 3:10 5:3 6:.3 7:.6 (lf)
put [grown:old street lamp] 0:.6 1:34 2:0 3:10 5:2 6:1.1 7:1.2 (lf)
)" },
