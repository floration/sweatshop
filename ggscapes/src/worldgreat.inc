    // more great works, the way worldwonder.h writes them. Included in the middle of its list
    { "the seed vault", 40, 0, R"(
n=noise 'snowfields' 1:200 2:5 3:.42 5:0 6:30 7:5
near=spot 'smooth where the vault is' 0:256 1:312 2:40 3:56
n1=blend 'smooth' 1:3 (n - near)
up=line 'the mountain' 1:150 2:140 4:0 d:0,110,512,110
u1=levels 'how high' 0:0 1:1 2:0 3:66 (up)
fj=line 'the fjord' 1:36 2:56 4:0 d:0,462,512,462
f1=levels 'how deep' 0:0 1:1 2:0 3:84 (fj)
a=math 'snow on the mountain' (n1 u1)
b=math 'raised' 1:27 (a)
h=math 'and the fjord' 0:1 (b f1)
w=world 2:#dce8f0 5:1 6:3 7:#1c3c54 (h)
paint 'snow' 0:#f0f5fa 3:#d4e2ee 7:.25 8:2
steep=slope 'steep' 1:24 2:42 (h)
paint 'rock' 0:#54525a 3:#706e76 7:.4 8:5 (steep)
shore=band 'where the waves get to' 0:-300 1:5 2:1 (h)
paint 'wet stones' 0:#3c3e44 3:#585a60 7:.3 8:6 (shore)
place 'the vault' [grown:seed vault] 0:256 1:305.5 4:29.6 6:3 8:24
road=lane 'the only road' [grown:gravel drive] d:2,344,120,342,256,340,390,344,510,344
off=near 'off the road' 0:1 1:6 2:2 (road)
lv=slope 'level enough' 0:1 1:16 2:28 (h)
g=math 'room' 0:2 (off lv)
place 'who came to bring something' [grown:snowcat] 0:274 1:333 2:70
place [grown:radio mast] 0:352 1:300 8:6
place 'where they sleep' [grown:row of habitats] 0:170 1:318 3:1 8:16
put 'rocks in the snow' [grown:chipped granite] 0:.5 1:15 2:.5 3:44 5:1 6:.4 7:1.7 10:.9 11:.95 12:1.1
put 'drifts' [grown:clay mound] 0:.6 1:13 2:.5 3:26 5:1 6:.7 7:2 8:.3 10:2.4 11:3 12:4 (g)
fl=band 'on the water' 0:-300 1:0 2:1 (h)
put 'ice on the fjord' [grown:slate slab] 0:.8 1:9 2:.6 3:90 4:0 5:1 6:.8 7:2.6 8:.4 10:3 11:3 12:3 16:3 (fl)
)" },
    { "a thousand torii", 34, 0, R"(
n=noise 'wooded hills' 1:200 2:5 3:.42 5:24 6:74 7:5
way=line 'the way' 1:16 2:30 4:0 d:256,512,256,395,200,330,200,250,280,190,280,60
end=spot 'a clearing at its end' 0:280 1:44 2:30 3:30
lk=spot 'a pond' 0:346 1:410 2:40 3:58
c1=math 'level' 0:4 (way end)
c=math 'level' 0:4 (c1 lk)
f=blend 'cut into the hills' 1:22 (n - c)
p0=spot 'the pond' 0:346 1:410 2:30 3:12
p=levels 'how deep' 0:0 1:1 2:0 3:5 (p0)
h=math 'dug' 0:1 (f p)
w=world 2:#4c6034 5:1 6:21 7:#2c5450 (h)
paint 'moss' 0:#486430 3:#66783c 8:2
paint 'raked gravel' 0:#b0a894 3:#c4bcaa 7:.35 8:4 (c1)
place 'forty gates' [grown:avenue of torii] 0:256 1:446 6:0 8:3
place 'round the bend' [grown:avenue of torii] 0:228 1:362 2:43 3:.86 8:3
place 'and on' [grown:avenue of torii] 0:200 1:290 3:.84 8:3
place 'and on' [grown:avenue of torii] 0:240 1:220 2:-53 3:.94 8:3
place 'the last ones' [grown:avenue of torii] 0:280 1:138 3:.94 8:3
lane 'stone by stone' [grown:garden path] d:256,509,256,399
lane 'stone by stone' [grown:garden path] d:252,390,204,335
lane 'stone by stone' [grown:garden path] d:200,326,200,256
lane 'stone by stone' [grown:garden path] d:206,246,274,195
lane 'stone by stone' [grown:garden path] d:280,184,280,78
place 'the shrine' [grown:tiered pavilion] 0:280 1:44 8:14
place 'one in the water' [grown:torii gate] 0:346 1:410 3:2.2 4:16.8 6:3 8:0
place 'of stone' [grown:stone torii] 0:256 1:398 3:.9 8:4
place 'for looking at it' [grown:lake pavilion] 0:296 1:410 2:90 8:10
w0=levels 'in the woods' 0:.72 1:.4 (c)
g=slope 'where trees hold' 0:1 1:30 2:42 (h)
wood=math 'the woods' 0:2 (w0 g)
ed=near 'close to the way' 1:9 2:4 (way)
e1=math 'beside it' 0:1 (ed way)
put 'cedars' [grown:tall thin fir] 0:.9 1:8.5 2:.2 3:42 5:2 6:.7 7:1.25 (wood)
put 'maples' [grown:maple in autumn] 0:.7 1:19 2:.3 3:34 5:3 6:.5 7:.9 (wood)
put [grown:bamboo] 0:.6 1:13 2:.7 3:36 5:2 6:.7 7:1.2 (wood)
put [grown:forest fern] 0:.8 1:5 2:.5 3:40 5:0 6:.7 7:1.5 (wood)
put 'lanterns' [grown:paper lantern] 0:.7 1:13 2:0 3:30 5:1 6:.45 7:.6 8:0 (e1)
put 'moss' [grown:mossy boulder] 0:.6 1:15 2:.4 3:40 5:1 6:.4 7:1.1 (wood)
put 'cherries' [grown:cherry in bloom] 0:.7 1:15 2:0 3:20 5:3 6:.7 7:1 (lk)
wet=band 'open water' 0:-300 1:19.5 2:.4 (h)
put [grown:lotus] 0:.6 1:7 2:.6 3:90 4:0 5:1 6:.7 7:1.3 8:0 16:3 (wet)
)" },
    { "mountain tunnels", 31, 0, R"(
plain=noise 'the valleys' 1:128 2:2 5:9.7 6:10.4 7:3
hills0=noise 'mountains' 1:200 2:6 3:.46 5:40 6:112 7:6
hills=math 'nowhere too low for a tunnel' 0:4 1:56 2:14 (hills0)
ridge=line 'they lie across' 1:136 2:40 4:0 d:0,256,512,256
h0=formula 'mountains, and their foot is where the portals are' [max(a, min(b, 20.7 + (94.5 - abs(512 * fract(z / 512) - 256)) * (.8 + .9 * noise(x / 38, z / 38))))] (plain hills)
t1=line 'under the first road' 1:13 2:1 4:0 d:256,0,256,512
t2=line 'under the highway' 1:25 2:1 4:0 d:400,0,400,512
t3=line 'under the railway' 1:13 2:1 4:0 d:110,0,110,512
s1=spot 'room before it' 0:256 1:369 2:17.2 3:1 4:1
s2=spot 'room before it' 0:256 1:143 2:17.2 3:1 4:1
s3=spot 'room before it' 0:400 1:375 2:23.2 3:1 4:1
s4=spot 'room before it' 0:400 1:137 2:23.2 3:1 4:1
s5=spot 'room before it' 0:110 1:369 2:17.2 3:1 4:1
s6=spot 'room before it' 0:110 1:143 2:17.2 3:1 4:1
a1=math 'bored' 0:4 (t1 t2)
bore=math 'all three' 0:4 (a1 t3)
b1=math 'cut away' 0:4 (s1 s2)
b2=math 'cut away' 0:4 (s3 s4)
b3=math 'cut away' 0:4 (s5 s6)
b4=math 'cut away' 0:4 (b1 b2)
b5=math 'cut away' 0:4 (b4 b3)
all=math 'dug' 0:4 (bore b5)
h=blend 'down to the road' 1:10 (h0 - all)
world 2:#5c7840 (h)
paint 'meadow' 0:#5c8438 3:#84984c 8:2
steep=slope 'cliffs' 1:40 2:55 (h)
paint 'rock' 0:#8c847c 3:#6c665e 7:.3 8:5 (steep)
top=band 'too high for grass' 0:78 1:400 2:12 (h)
paint 'bare tops' 0:#9c968c 3:#7c766e 7:.4 8:6 (top)
in=line 'as long as the tunnels' 1:189 2:1 4:0 d:0,256,512,256
o1=line 'a little wider than the bore' 1:17 2:1 4:0 d:256,0,256,512
o2=line 'a little wider than both bores' 1:29 2:1 4:0 d:400,0,400,512
o3=line 'a little wider than the bore' 1:17 2:1 4:0 d:110,0,110,512
o4=math 'over them' 0:4 (o1 o2)
o5=math 'over them' 0:4 (o4 o3)
lid=math 'only inside the mountain' 0:2 (o5 in)
thick=formula 'down to the road, but not in the tunnels' [max(1.5, a - 8 - 10.4 * b)] (h0 bore)
top0=formula 'just over the ground, and up to the portals' [max(a + .12, 20.4)] (h0)
layer 'the mountain over the road' 3:0 4:1 5:0 6:.7 7:#78ac49 10:#acc663 13:#a69e93 (top0 thick lid)
set 'light on the way in' [sky:sun direction] 2:.86
place 'south' [grown:tunnel portal] 0:256 1:348.66 4:9.67 6:3 8:16
place 'north' [grown:tunnel portal] 0:256 1:163.34 2:180 4:9.67 6:3 8:16
place 'and between them' [grown:stone tunnel] 0:256 1:256 4:9.67 6:3 8:0
place 'of the highway' [grown:twin tunnel portals] 0:400 1:348.71 4:9.67 6:3 8:22
place 'of the highway' [grown:twin tunnel portals] 0:400 1:163.29 2:180 4:9.67 6:3 8:22
place 'one bore' [grown:concrete tunnel] 0:394 1:256 4:9.67 6:3 8:0
place 'and the other' [grown:concrete tunnel] 0:406 1:256 4:9.67 6:3 8:0
place 'of the railway' [grown:railway tunnel portal] 0:110 1:348.63 4:9.67 6:3 8:16
place 'of the railway' [grown:railway tunnel portal] 0:110 1:163.37 2:180 4:9.67 6:3 8:16
place 'and between them' [grown:railway tunnel] 0:110 1:256 4:9.67 6:3 8:0
r1=lane 'the old road' [grown:road with traffic] 1:.4 d:256,2,256,510
r2=lane 'one way' [grown:road with traffic] 1:.7 d:394,2,394,510
r3=lane 'the other' [grown:road with traffic] 1:.7 d:406,2,406,510
r4=lane 'the railway' [grown:railway with a train] d:110,2,110,510
n1=near 'off the roads' 0:1 1:8 2:3 (all)
gr=slope 'where trees hold' 0:1 1:30 2:42 (h)
g1=math 'where trees grow' 0:2 (n1 gr)
no=change 'not on the lid' (o5)
g2=math 'where trees grow' 0:2 (g1 no)
hi=change 'not too high' (top)
g=math 'where trees grow' 0:2 (g2 hi)
val=change 'in the valleys' (ridge)
v=math 'in the valleys' 0:2 (val g)
put [grown:spruce] 0:.9 1:8 2:.6 3:42 5:1 6:.5 7:1.1 (g)
put 'on the lid too' [grown:tall grass] 0:.8 1:4 2:.2 3:40 5:0 6:.7 7:1.2 16:5 (lid)
put 'and trees' [grown:spruce] 0:.7 1:8 2:.2 3:36 5:1 6:.4 7:.8 16:5 (lid)
put [grown:cottage] 0:.6 1:51 2:.4 3:12 5:7 6:.9 7:1.1 (v)
put [grown:oak] 0:.5 1:22 2:.5 3:20 5:4 6:.6 7:1 (v)
put [grown:tall grass] 0:.6 1:5 2:.5 3:30 5:0 6:.5 7:1 (v)
)" },
    { "breakwaters and levees", 32, 0, R"(
sea0=noise 'sea floor' 1:128 2:4 5:-18 6:-10 7:4
land0=noise 'low land' 1:170 2:3 5:.7 6:1.7 7:6
sh=line 'the land' 1:210 2:14 4:0 d:0,150,512,150
g0=blend 'land and sea' (sea0 land0 sh)
rv=line 'the river, higher than the fields when it rains' 1:44 2:12 4:0 d:0,90,512,90
r1=levels 'its bed' 0:0 1:1 2:0 3:9 (rv)
g1=math 'with a river' 0:1 (g0 r1)
l1=line 'a levee' 1:6 2:15 4:0 d:0,44,512,44
l2=line 'a levee' 1:6 2:15 4:0 d:0,136,512,136
l3=line 'the sea wall' 1:7 2:14 4:0 d:0,262,512,262
l4=math 'levees' 0:4 (l1 l2)
lv=math 'and the sea wall' 0:4 (l4 l3)
l5=levels 'how high' 0:0 1:1 2:-14 3:6 (lv)
cu=line 'water for the fields' 1:7 2:3 4:0 d:256,96,256,226
cu1=levels 'dug' 0:0 1:1 2:0 3:24 (cu)
b1=line 'the west breakwater' 1:7 2:22 4:1 d:80,262,70,340,110,410,196,440
b2=line 'the east breakwater' 1:7 2:22 4:1 d:432,262,446,350,400,424,300,462
b3=line 'one that stands alone' 1:7 2:22 4:0 d:196,492,296,500
b4=math 'breakwaters' 0:4 (b1 b2)
b5=math 'breakwaters' 0:4 (b4 b3)
b6=levels 'how high' 0:0 1:1 2:-26 3:3.6 (b5)
m1=math 'raised' 0:4 (g1 l5)
m2=math 'the ditch goes through under the sluice' 0:1 (m1 cu1)
m3=math 'never too deep' 0:4 1:-22 (m2)
h=math 'and the breakwaters' 0:4 (m3 b6)
w=world 2:#64803c 5:1 6:0 7:#2c4c58 (h)
paint 'grass' 0:#5c8038 3:#84904c 8:2
f0=cells 'fields' 0:2 1:52 2:.1 3:0 4:1 5:4
f1=change 'not on the levees' (lv)
f2=math 'behind the levees' 0:2 (f1 sh)
paint 'fields' 0:#a8a04c 3:#5c8c3c 7:.05 8:3 (f2 f0)
paint 'rock of the breakwaters' 0:#74706a 3:#908c84 7:.4 8:5 (b5)
wl=band 'where the waves get to' 0:-300 1:2.2 2:.6 (h)
sd=line 'at the sea' 1:26 2:8 4:0 d:0,276,512,276
wl2=math 'below the sea wall' 0:2 (wl sd)
paint 'stone' 0:#54524e 3:#6c6a64 7:.3 8:6 (wl2)
place 'the sluice' [grown:levee sluice] 0:256 1:136 4:-1.6 6:3 8:12
place 'at the harbor mouth' [grown:lighthouse] 0:196 1:440 3:.6 8:5
place 'and the other one' [grown:lighthouse] 0:300 1:462 3:.6 8:5 9:.6 10:1 11:.7
sl0=levels 'from a little under water' 0:.62 1:.72 (b5)
low=levels 'not on top' 0:.995 1:.93 (b5)
sl1=math 'on the slopes' 0:2 (sl0 low)
put 'tetrapods' [grown:tetrapods] 0:1 1:8.5 2:0 3:90 4:0 5:2 6:.7 7:1.05 8:.5 13:.08 (sl1)
put 'loose ones' [grown:one tetrapod] 0:.8 1:4 2:.1 3:90 4:0 5:.5 6:.9 7:1.4 8:.3 9:.6 13:.08 (sl1)
lane 'on the levee' [grown:gravel drive] d:2,136,230,136
lane 'on the levee' [grown:gravel drive] d:284,136,510,136
rd=lane 'behind the sea wall' [grown:country road] 1:.4 d:2,232,510,232
off=near 'off the road' 0:1 1:6 2:2 (rd)
dr=near 'off the water' 0:1 1:4 2:2 (w)
q=math 'dry' 0:2 (off dr)
fl=math 'dry, level' 0:2 (q f2)
put [grown:row houses] 0:.7 1:51 2:0 3:8 5:12 6:.9 7:1.1 13:.1 (fl)
put 'farms' [grown:cottage] 0:.6 1:43 2:.3 3:8 5:7 6:.9 7:1.1 13:.1 (fl)
put [grown:wind turbine] 0:.6 1:102 2:0 3:8 5:5 6:.8 7:1 (fl)
put [grown:poplar] 0:.5 1:15 2:.4 3:14 5:2 6:.6 7:1 (fl)
put [grown:tall grass] 0:.6 1:5 2:.4 3:30 5:0 6:.4 7:.8 (q)
hb=band 'deep enough' 0:-300 1:-7 2:1 (h)
put 'boats' [grown:canal boat] 0:.7 1:51 2:0 3:90 4:0 5:9 6:.9 7:1.4 8:.3 16:3 (hb)
put 'gulls' [grown:gulls] 0:.8 1:102 2:0 3:90 4:0 5:0 6:.8 7:1.4 15:45
)" },
    { "the pyramids", 11, 0, R"(
d0=waves 'dunes' 0:73 1:30 2:.6 3:.7 4:0 5:9 6:4
d1=noise 'uneven' 1:128 2:4 5:0 6:7 7:6
dune=math 'sand' (d0 d1)
c1=spot 'level' 0:150 1:150 2:84 3:40 4:1
c2=spot 'level' 0:300 1:250 2:60 3:40 4:1
c3=spot 'level' 0:400 1:350 2:46 3:40 4:1
way=line 'the causeway' 1:26 2:26 4:0 d:150,240,150,440
c4=math 'level' 0:4 (c1 c2)
c5=math 'level' 0:4 (c4 c3)
c=math 'level' 0:4 (c5 way)
h=blend 'leveled for them' 1:5 (dune - c)
w=world 2:#dcb880 (h)
paint 'sand' 0:#e0bc84 3:#cca068 7:.3 8:2
paint 'trodden' 0:#c8a878 3:#b8946c 7:.4 8:4 (c)
place 'the great one' [grown:great pyramid] 0:150 1:150 6:3 4:4.6 8:76
place 'the second' [grown:pyramid with a golden tip] 0:300 1:250 3:1.25 6:3 4:4.7 8:52
place 'the third' [grown:worn pyramid] 0:400 1:350 3:1.2 6:3 4:4.8 8:36
place 'for a queen' [grown:worn pyramid] 0:262 1:120 3:.55 8:18
place 'for a queen' [grown:worn pyramid] 0:262 1:160 3:.5 8:18
place 'for a queen' [grown:steep pyramid] 0:436 1:400 3:.6 8:14
place 'at the causeway' [grown:pair of obelisks] 0:150 1:262 8:8
place 'at its end' [grown:pair of obelisks] 0:150 1:432 3:.8 8:8
place 'one that is still being made' [grown:marble blocks] 0:214 1:300 3:1.2 8:8 9:1 10:.8 11:.52
lane 'the causeway' [grown:processional way] d:150,246,150,452
sd=line 'beside it' 1:18 2:1 4:0 d:150,274,150,424
sd1=line 'not on it' 1:11 2:1 4:0 d:150,240,150,440
row=math 'two rows' 0:1 (sd sd1)
put 'statues along the way' [grown:robed statue] 0:1 1:9 2:0 3:16 5:2 6:1.5 7:1.6 10:1 11:.82 12:.6 13:.05 (row)
free0=change 'outside' (c)
fr=near 'far enough' 0:1 1:14 2:6 (c)
lv=slope 'level enough' 0:1 1:12 2:22 (h)
f=math 'free' 0:2 (free0 lv)
f1=math 'free' 0:2 (f fr)
put 'tombs of the others' [grown:burial mound] 0:.7 1:73 2:.3 3:12 5:16 6:.5 7:.8 10:2 11:1.3 12:1.5 13:.1 (f1)
put 'who builds them lives here' [grown:mud brick houses] 0:.7 1:64 2:.6 3:12 5:10 6:.8 7:1 8:.1 (f1)
put [grown:temple column] 0:.6 1:30 2:.6 3:12 5:2 6:.7 7:1.1 10:1.1 11:.9 12:.66 (f)
put [grown:fallen slabs] 0:.6 1:24 2:.6 3:16 5:2 6:.6 7:1.2 10:1.2 11:.9 12:.6 (f)
put 'blocks that fell off' [grown:marble blocks] 0:.5 1:34 2:.5 3:16 5:3 6:.3 7:.6 8:.4 10:1 11:.78 12:.5 (f)
oasis=stamps 'where water is' 0:3 1:256 2:.7 3:18 4:26 6:1 7:0 8:7
o1=math 'not in the way' 0:2 (oasis free0)
paint 'green' 0:#84904c 3:#a8a064 7:.4 8:6 (o1)
put [grown:fan palm] 0:.9 1:5 2:.2 5:1.5 6:.6 7:1.1 (o1)
put [grown:tall grass] 0:.7 1:4 2:.2 5:0 6:.6 7:1.2 (o1)
)" },
    { "spiral towers", 17, 0, R"(
base=noise 'dry hills' 1:256 2:4 3:.4 5:0 6:44 7:12
c1=spot 'level' 0:176 1:200 2:58 3:44
c2=spot 'level' 0:366 1:120 2:40 3:40
c3=spot 'level' 0:372 1:356 2:52 3:44
c4=math 'level' 0:4 (c1 c2)
c=math 'level' 0:4 (c4 c3)
h=blend 'leveled' 1:18 (base - c)
w=world 2:#c89c68 5:1 6:6 7:#3c7c84 (h)
paint 'dry earth' 0:#c49a68 3:#a88c54 7:.35 8:2
court=levels 'courts' 0:.9 1:.96 (c)
tile=cells 'paving' 0:1 1:5 2:0
paint 'courts' 0:#b48c5c 3:#dcb884 7:.1 8:5 (court tile)
place 'the great spiral' [grown:spiral minaret] 0:176 1:200 3:1.5 8:36
place 'the white one' [grown:tall spiral tower] 0:366 1:120 3:1.35 8:26
place 'the third' [grown:spiral minaret] 0:372 1:356 2:120 3:1.1 8:28 9:1.05 10:.92 11:.86
place 'the wall' [grown:castle wall] 0:152 1:262 3:1.3 8:10 9:1.3 10:1.05 11:.8
place 'the wall' [grown:castle wall] 0:200 1:262 3:1.3 8:10 9:1.3 10:1.05 11:.8
place 'its gate' [grown:castle gate] 0:176 1:262 3:1.2 8:12 9:1.3 10:1.05 11:.8
o0=change 'outside' (c)
lv=slope 'level enough' 0:1 1:14 2:26 (h)
dry=near 'dry' 0:1 1:4 2:3 (w)
o1=math 'level, dry' 0:2 (lv dry)
o=math 'outside' 0:2 (o0 o1)
rd=roads 'from one to the next' [grown:processional way] 0:5 1:.4 (o1)
off=near 'off the road' 0:1 1:5 2:2 (rd)
f=math 'free' 0:2 (o off)
put 'smaller ones' [grown:spiral minaret] 0:.7 1:102 2:0 3:14 5:18 6:.4 7:.7 13:.1 (f)
put [grown:onion tower] 0:.6 1:85 2:0 3:14 5:7 6:.8 7:1.1 10:1 11:.86 12:.7 (f)
put 'the town' [grown:mud brick houses] 0:.7 1:37 2:.4 3:14 5:10 6:.8 7:1.1 8:.1 13:.06 (f)
put [grown:fan palm] 0:.7 1:13 2:.6 5:1.5 6:.6 7:1.1 (f)
put 'thorn bushes' [mesh:bush] 0:.5 1:9 2:.5 5:0 6:.5 7:1.2 10:1 11:.95 12:.6 (f)
ed=levels 'at the edge of the courts' 0:.5 1:.9 (c)
e1=math 'at the edge' 0:1 (ed court)
put [grown:temple column] 0:.9 1:9 2:0 3:16 5:2 6:.5 7:.6 10:1 11:.8 12:.6 (e1)
put 'birds' [grown:crows circling] 0:.8 1:170 2:0 3:90 5:0 6:.9 7:1.3 15:80
)" },
    { "fortified islands", 39, 0, R"(
floor=noise 'sea floor' 1:128 2:4 5:-20 6:-9 7:4
i0=spot 'the island with the town' 0:256 1:256 2:44 3:26
i1=warp 'uneven' 0:9 1:32 (i0)
i2=levels 'how high' 0:.1 1:.8 2:-16 3:13 (i1)
flat=spot 'level on top' 0:256 1:256 2:43 3:6
k0=stamps 'reefs' 0:0 1:73 2:.55 3:6 4:16 6:17 7:.5 8:6
g1=math 'reefs' (floor k0)
g2=math 'the island' 0:4 (g1 i2)
s1=spot 'made for a fort' 0:110 1:116 2:62 3:14
s2=spot 'made for a fort' 0:410 1:404 2:62 3:14
s3=spot 'made for a small one' 0:404 1:106 2:42 3:14
s4=math 'under the forts' 0:4 (s1 s2)
s=math 'under the forts' 0:4 (s4 s3)
g3=blend 'filled up for them' 1:-2.4 (g2 - s)
h=blend 'level on top' 1:13 (g3 - flat)
w=world 2:#8c8468 5:1 6:0 7:#2c5868 (h)
paint 'grass' 0:#6c7c44 3:#8c8c54 8:2
steep=slope 'cliffs' 1:26 2:42 (h)
paint 'rock' 0:#7c7468 3:#5c564e 7:.3 8:5 (steep)
wet=band 'where the waves get to' 0:-300 1:2.5 2:.8 (h)
paint 'dark rock' 0:#4c4a44 3:#64605a 7:.3 8:6 (wet)
place 'the fort in the west' [grown:sea fort] 0:110 1:116 4:-3 6:3 8:0
place 'the fort in the east' [grown:sea fort] 0:410 1:404 2:-140 4:-3 6:3 8:0 9:1.05 10:.96 11:.9
place 'the small one' [grown:small sea fort] 0:404 1:106 2:-30 4:-3 6:3 8:0
place 'the gate' [grown:castle gate] 0:256 1:287.4 8:8
place 'the wall' [grown:castle wall] 0:278.2 1:278.2 2:45 8:5
place 'the wall' [grown:castle wall] 0:287.4 1:256 2:90 8:5
place 'the wall' [grown:castle wall] 0:278.2 1:233.8 2:135 8:5
place 'the wall' [grown:castle wall] 0:256 1:224.6 2:180 8:5
place 'the wall' [grown:castle wall] 0:233.8 1:233.8 2:-135 8:5
place 'the wall' [grown:castle wall] 0:224.6 1:256 2:-90 8:5
place 'the wall' [grown:castle wall] 0:233.8 1:278.2 2:-45 8:5
place 'a corner' [grown:castle tower] 0:269.5 1:287 3:.8 8:4
place 'a corner' [grown:castle tower] 0:287 1:269.5 3:.8 8:4
place 'a corner' [grown:castle tower] 0:287 1:242.5 3:.8 8:4
place 'a corner' [grown:castle tower] 0:269.5 1:225 3:.8 8:4
place 'a corner' [grown:castle tower] 0:242.5 1:225 3:.8 8:4
place 'a corner' [grown:castle tower] 0:225 1:242.5 3:.8 8:4
place 'a corner' [grown:castle tower] 0:225 1:269.5 3:.8 8:4
place 'a corner' [grown:castle tower] 0:242.5 1:287 3:.8 8:4
place 'in the middle' [grown:bell tower] 0:256 1:250 3:1.3 8:8
in=spot 'inside the walls' 0:256 1:256 2:25 3:2
put [grown:timbered house] 0:1 1:13 2:0 3:14 5:5 6:.7 7:.9 13:.1 (in)
put [grown:crooked house] 0:.8 1:11 2:0 3:14 5:5 6:.6 7:.8 13:.1 (in)
dry=band 'on the island' 0:4 1:11 2:1 (h)
put [grown:blown by the wind] 0:.6 1:9 2:.4 3:44 5:2 6:.6 7:1 (dry)
deep=band 'deep enough' 0:-300 1:-7 2:1 (h)
put 'boats' [grown:canal boat] 0:.5 1:64 2:0 3:90 4:0 5:9 6:.9 7:1.3 8:.3 16:3 (deep)
rk=band 'reefs' 0:-1 1:6 2:.6 (g1)
put 'reefs' [grown:chipped granite] 0:.7 1:9 2:.3 3:60 4:0 5:2 6:.8 7:2.6 8:.6 (rk)
put 'gulls' [grown:gulls] 0:.8 1:102 2:0 3:90 4:0 5:0 6:.8 7:1.4 15:50
)" },
    { "the treehouse village", 31, 0, R"(
n=noise 'the forest floor' 1:170 2:5 3:.42 5:6 6:34 7:5
in=spot 'where the village is' 0:267 1:267 2:52 3:30
h=blend 'almost level' 1:14 (n - in)
world 2:#54703a (h)
paint 'moss and leaves' 0:#486830 3:#7c7440 8:2
paint 'paths' 0:#7c6844 3:#5c7038 7:.7 8:4 (in)
place 'the first' [grown:treehouse on two floors] 0:256 1:256 8:5
place [grown:treehouse] 0:278 1:256 2:90 8:5
place [grown:treehouse] 0:256 1:278 2:-90 8:5
place [grown:treehouse on two floors] 0:278 1:278 2:180 8:5
place [grown:treehouse] 0:234 1:256 2:-90 8:5
place [grown:treehouse] 0:256 1:234 2:180 8:5
place [grown:treehouse] 0:234 1:234 2:135 8:5
place [grown:treehouse] 0:278 1:300 8:5
place [grown:treehouse on two floors] 0:300 1:300 2:45 8:5
place [grown:treehouse] 0:300 1:278 2:90 8:5
place 'from tree to tree' [grown:rope bridge] 0:267 1:256 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:256 1:267 2:90 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:267 1:278 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:245 1:256 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:256 1:245 2:90 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:245 1:234 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:278 1:289 2:90 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:289 1:300 3:.95 4:9 8:0
place 'from tree to tree' [grown:rope bridge] 0:289 1:278 3:.95 4:9 8:0
place 'where they meet' [grown:campfire] 0:244 1:290 8:6
place 'what was there first' [grown:treehouse on two floors] 0:120 1:380 2:60 8:6
place [grown:treehouse] 0:420 1:130 2:-60 8:6
place [grown:treehouse] 0:400 1:420 2:-120 8:6
out=change 'round it' (in)
hold=slope 'where trees hold' 0:1 1:30 2:42 (h)
wd=math 'the forest' 0:2 (out hold)
put 'giants' [grown:oak] 0:1 1:17 2:.2 3:36 5:5 6:1.3 7:2.1 (wd)
put [grown:old pine] 0:.7 1:15 2:.4 3:36 5:3 6:.9 7:1.5 (wd)
put [grown:birch clump] 0:.5 1:15 2:.5 3:30 5:3 6:.7 7:1.1 (wd)
put [grown:forest fern] 0:.8 1:3.5 2:.5 3:36 5:0 6:.8 7:1.8
put [grown:bracken] 0:.6 1:6 2:.6 3:36 5:0 6:.7 7:1.4
put 'grass between them' [grown:tall grass] 0:.9 1:3 2:.4 3:30 5:0 6:.4 7:.9 (in)
put 'young trees' [grown:birch clump] 0:.6 1:14 2:.3 3:30 5:4 6:.4 7:.7 (in)
put [grown:bluebells] 0:.6 1:4 2:.8 3:30 5:0 6:.8 7:1.5
put [grown:fallen log] 0:.6 1:19 2:.3 3:24 5:2 6:.8 7:1.5 (wd)
put [grown:mossy stump] 0:.6 1:15 2:.3 3:30 5:1 6:.8 7:1.6 (out)
put [grown:fly agaric] 0:.5 1:9 2:.7 3:30 5:0 6:.7 7:1.6
life 'fireflies' 0:10 1:30 2:.8 3:.12 4:.5 5:#f0ff90 (in)
)" },
    { "hanging monasteries", 31, 0, R"(
up=noise 'mountains' 1:200 2:5 3:.42 5:60 6:112 7:4
near=line 'level along the edge' 1:130 2:70 4:0 d:0,250,150,250,220,290,400,290,470,250,512,250
flat=blend 'as high as it takes' 1:64 (up - near)
gorge=line 'the gorge' 1:84 2:2 4:0 d:0,250,150,250,220,290,400,290,470,250,512,250
low=noise 'its floor' 1:64 2:4 5:3 6:9 7:3
h=blend 'cut by the river' (flat low gorge)
r0=line 'the river' 1:15 2:9 4:1 d:0,250,150,256,220,282,300,296,400,284,470,254,512,250
r1=levels 'its bed' 0:0 1:1 2:0 3:8 (r0)
hh=math 'with a river' 0:1 (h r1)
world 2:#7c7c50 5:1 6:2 7:#3c7470 (hh)
paint 'grass' 0:#647c3c 3:#848848 8:2
steep=slope 'cliffs' 1:34 2:52 (hh)
st=noise 'layers and streaks' 0:3 1:20 2:4 5:0 6:1 7:9
paint 'the cliffs' 0:#a89478 3:#84735c 7:.1 8:5 (steep st)
bank=band 'at the river' 0:-300 1:3.2 2:.6 (hh)
paint 'gravel' 0:#a49c88 3:#bcb4a0 8:6 (bank)
place 'the hanging monastery' [grown:hanging monastery] 0:310 1:248 4:15 6:3 8:8
place 'the one across' [grown:hanging monastery] 0:334 1:332 2:180 4:18 6:3 8:8
place 'the old one' [grown:hanging monastery] 0:72 1:208 4:14 6:3 8:8
place 'for one who wants to be alone' [grown:hermitage on a cliff] 0:371 1:248.2 4:22 6:3 8:4 9:1.06 10:1.02 11:.94
place 'for another one' [grown:hermitage on a cliff] 0:76 1:292 2:180 4:20 6:3 8:4 9:1.06 10:1.02 11:.94
place 'where the path begins' [grown:lake pavilion] 0:258 1:272 2:20 3:.8 8:9
place 'above' [grown:tiered pavilion] 0:300 1:214 3:1.2 8:14
place 'above' [grown:tiered pavilion] 0:96 1:330 2:180 8:14
lane 'the pilgrims way' [grown:deer trail] d:2,268,110,270,190,298,300,312,400,304,470,274,510,266
hold=slope 'where trees hold' 0:1 1:30 2:42 (hh)
dry=band 'dry' 0:3 1:300 2:.5 (hh)
g=math 'where trees grow' 0:2 (hold dry)
top=change 'above' (gorge)
g1=math 'above' 0:2 (g top)
g2=math 'down there' 0:2 (g gorge)
put [grown:old pine] 0:.9 1:9 2:.4 3:40 5:2 6:.4 7:.9 (g1)
put [grown:maple in autumn] 0:.5 1:17 2:.5 3:36 5:3 6:.5 7:.8 (g1)
put [grown:bamboo] 0:.7 1:10 2:.6 3:36 5:2 6:.7 7:1.3 (g2)
put [grown:mossy boulder] 0:.7 1:11 2:.4 3:50 5:1 6:.5 7:2 (g2)
put 'holding on to the cliff' [grown:bonsai] 0:.8 1:9 2:.3 3:90 5:0 6:3 7:6 16:4 (steep)
put [grown:tall grass] 0:.6 1:5 2:.5 3:34 5:0 6:.5 7:1.1 (g)
weather 'mist in the gorge' 0:5 1:.18 (gorge)
put 'birds' [grown:eagle] 0:.8 1:128 2:0 3:90 4:0 5:0 6:.9 7:1.3 15:70 (gorge)
)" },
    { "sunken plazas", 31, 0, R"(
flat=noise 'almost level' 1:256 2:2 5:3.7 6:4.3 7:4
s1=spot 'level' 0:150 1:150 2:34 3:12 4:1
s2=spot 'level' 0:380 1:370 2:34 3:12 4:1
s3=spot 'level' 0:380 1:130 2:34 3:12 4:1
s4=math 'level' 0:4 (s1 s2)
s=math 'level' 0:4 (s4 s3)
f=blend 'round the plazas' 1:4 (flat - s)
a1=spot 'dug out' 0:143.5 1:150 2:17.5 3:1 4:1
a2=spot 'dug out' 0:156.5 1:150 2:17.5 3:1 4:1
b1=spot 'dug out' 0:380 1:363.5 2:17.5 3:1 4:1
b2=spot 'dug out' 0:380 1:376.5 2:17.5 3:1 4:1
c1=spot 'dug out' 0:373.5 1:130 2:17.5 3:1 4:1
c2=spot 'dug out' 0:386.5 1:130 2:17.5 3:1 4:1
m1=math 'dug out' 0:4 (a1 a2)
m2=math 'dug out' 0:4 (b1 b2)
m3=math 'dug out' 0:4 (c1 c2)
m4=math 'dug out' 0:4 (m1 m2)
pit=math 'one floor down' 0:4 (m4 m3)
d=levels 'how deep' 0:0 1:1 2:0 3:11 (pit)
h=math 'dug' 0:1 (f d)
world 2:#a8a49c (h)
tile=cells 'slabs' 0:1 1:6 2:0
paint 'slabs' 0:#98948c 3:#bcb8ae 7:.05 8:2 (- tile)
gar0=cells 'gardens' 0:2 1:30 2:0 3:0 4:1 5:7
gar=levels 'some of them' 0:.62 1:.64 (gar0)
o0=change 'not round the plazas' (s)
gd=math 'gardens' 0:2 (gar o0)
paint 'gardens' 0:#5c8c40 3:#74a04c 7:.1 8:4 (gd)
place 'the first plaza' [grown:sunken plaza] 0:150 1:150 4:-4.03 6:3 8:24
place 'the second' [grown:sunken plaza] 0:380 1:370 2:90 4:-4.03 6:3 8:24 9:1 10:.95 11:.88
place 'the third' [grown:sunken plaza] 0:380 1:130 2:180 4:-4.03 6:3 8:24 9:.94 10:.98 11:1
place 'at its corner' [grown:white obelisk] 0:150 1:196 3:.34 8:6
r1=lane 'the avenue' [grown:city street] 1:.6 d:256,2,256,510
r2=lane 'the other avenue' [grown:city street] 1:.6 d:2,256,510,256
of1=near 'off the avenue' 0:1 1:8 2:2 (r1)
of2=near 'off the other one' 0:1 1:8 2:2 (r2)
off=math 'off the streets' 0:2 (of1 of2)
lot0=math 'free' 0:2 (off o0)
free=change 'not in the gardens' (gd)
lot=math 'free' 0:2 (lot0 free)
put [grown:towers with skybridges] 0:.4 1:170 2:0 3:8 5:26 6:.6 7:.8 8:0 (lot)
put [grown:stepped skyscraper] 0:.5 1:73 2:0 3:8 5:17 6:.8 7:1.3 8:0 (lot)
put [grown:flats with balconies] 0:.8 1:51 2:0 3:8 5:16 6:.9 7:1.3 8:0 (lot)
put 'trees' [mesh:tree_green] 0:.9 1:9 2:.1 3:20 5:1.5 6:.6 7:1 (gd)
put [grown:flower bed] 0:.8 1:8 2:.2 3:14 5:1 6:.8 7:1.1 (gd)
put [grown:four-armed street lamp] 0:.8 1:19 2:0 3:14 5:1 6:1 7:1 8:0 (lot0)
ed=math 'round the plazas' 0:1 (s pit)
put [grown:clipped ball] 0:.8 1:11 2:0 3:8 5:1 6:.8 7:1.2 8:0 (ed)
)" },
    { "the last furnaces", 34, 0, R"(
n=noise 'almost level' 1:128 2:4 5:1.4 6:3.2 7:4
heap0=noise 'heaps of slag' 0:3 1:102 2:4 5:-9 6:17 7:8
far=line 'behind the works' 1:70 2:60 4:0 d:0,470,512,470
heap=math 'only there' 0:2 (heap0 far)
h=math 'slag heaps' (n heap)
w=world 2:#6c6450 5:1 6:1.7 7:#4c4434 (h)
paint 'cinders and weeds' 0:#645c4c 3:#74743c 8:2
o0=noise 'where nothing grows' 1:51 2:4 7:4
o1=levels 'some places' 0:.52 1:.7 (o0)
paint 'rust and oil' 0:#7c4c30 3:#4c4640 7:.4 8:4 (o1)
paint 'slag' 0:#4c4644 3:#6c5c50 7:.3 8:5 (heap)
place 'the first furnace' [grown:blast furnace] 0:196 1:132 8:26 9:.86 10:.68 11:.6
place 'the second furnace' [grown:blast furnace] 0:276 1:132 8:26 9:.86 10:.68 11:.6
place 'the third' [grown:blast furnace] 0:356 1:132 8:26 9:.86 10:.68 11:.6
place 'the rolling mill' [grown:abandoned factory] 0:110 1:240 3:1.5 8:36
place 'the foundry' [grown:abandoned factory] 0:250 1:252 3:1.3 8:32 9:.95 10:.95 11:.9
place 'the workshop' [grown:gutted factory] 0:350 1:250 3:1.3 8:20
place 'more halls' [grown:abandoned factory] 0:420 1:340 2:90 3:1.2 8:28
place 'the pattern shop' [grown:gutted factory] 0:130 1:350 2:180 3:1.2 8:20 9:1 10:.8 11:.7
place 'silos' [grown:cement silos] 0:440 1:150 3:1.1 8:20 9:.9 10:.8 11:.7
place 'more silos' [grown:small grain elevator] 0:446 1:232 2:-90 3:.8 8:20 9:.86 10:.76 11:.66
place [grown:brick chimneys] 0:120 1:130 3:1 8:14
place [grown:settling basins] 0:240 1:350 8:20 9:.8 10:.7 11:.56
rl=lane 'where trains came' [grown:forgotten railway] d:2,186,510,186
rd=lane 'where workers came' [grown:old highway] d:2,300,510,300
of1=near 'off the rails' 0:1 1:4 2:2 (rl)
of2=near 'off the road' 0:1 1:6 2:2 (rd)
of=math 'free' 0:2 (of1 of2)
lv=slope 'level enough' 0:1 1:20 2:34 (h)
f=math 'free' 0:2 (of lv)
put [grown:ore heap and stacker] 0:.7 1:102 2:0 3:10 5:22 6:.7 7:1 10:.8 11:.7 12:.7 (f)
put [grown:rusty drums] 0:.7 1:22 2:.5 3:14 5:2 6:.8 7:1.2 (f)
put [grown:wrecked car] 0:.6 1:43 2:.3 3:14 5:4 6:1 7:1 (f)
put [grown:forgotten digger] 0:.6 1:85 2:0 3:14 5:6 6:1 7:1.2 (f)
put 'wagons nobody fetched' [grown:coal wagon] 0:.6 1:51 2:.3 3:10 5:6 6:1 7:1 10:.8 11:.6 12:.5 (f)
put [grown:rubble heap] 0:.7 1:15 2:.4 3:24 5:1 6:.7 7:1.8 10:1 11:.8 12:.7 (f)
put [grown:steel coils] 0:.5 1:43 2:.4 3:10 5:4 6:.8 7:1.1 10:.9 11:.6 12:.45 (f)
put 'birches came back' [grown:birch clump] 0:.7 1:13 2:.6 3:30 5:3 6:.4 7:.9 (f)
put [grown:brambles] 0:.6 1:9 2:.6 3:30 5:1 6:.6 7:1.2 (f)
put [grown:tall grass] 0:.7 1:4 2:.6 3:34 5:0 6:.5 7:1.1 10:1 11:.95 12:.7 (f)
put 'crows' [grown:crows circling] 0:.8 1:128 2:0 3:90 5:0 6:.8 7:1.2 15:50
)" },
    { "silos on the plain", 16, 0, R"(
h=noise 'as flat as land gets' 1:256 2:3 5:0 6:3.2 7:4
w=world 2:#a89850 (h)
f0=cells 'fields' 0:2 1:85 2:0 3:0 4:1 5:4
paint 'wheat and stubble' 0:#d0a850 3:#a88c4c 7:.05 8:2 (- f0)
gr0=levels 'some are green' 0:.70 1:.72 (f0)
paint 'maize' 0:#5c7c34 3:#6c8c3c 7:.1 8:3 (gr0)
yd=line 'along the railway' 1:86 2:8 4:0 d:0,216,512,216
paint 'gravel and weeds' 0:#94886c 3:#7c7c54 7:.4 8:5 (yd)
place 'the great elevator' [grown:grain elevator] 0:200 1:226 2:180 3:1.2 8:36
place 'the one next to it' [grown:grain elevator] 0:320 1:226 2:180 3:1 8:32 9:.94 10:.9 11:.84
place 'the old one' [grown:small grain elevator] 0:420 1:222 2:180 3:.9 8:24
place 'for cement' [grown:cement silos] 0:90 1:224 8:18
r1=lane 'the railway' [grown:railway with a train] d:2,176,510,176
r2=lane 'the road' [grown:country road] 1:.4 d:2,270,510,270
r3=lane 'a road across' [grown:country road] 1:.3 d:460,2,460,510
of1=near 'off the rails' 0:1 1:6 2:2 (r1)
of2=near 'off the road' 0:1 1:6 2:2 (r2)
of3=near 'off the other road' 0:1 1:6 2:2 (r3)
of4=math 'off the roads' 0:2 (of1 of2)
off=math 'off the roads' 0:2 (of4 of3)
y1=math 'in the yard' 0:2 (yd off)
out=change 'outside the yard' (yd)
f=math 'in the fields' 0:2 (out off)
g1=change 'not in the maize' (gr0)
f1=math 'in the wheat' 0:2 (f g1)
g2=math 'in the maize' 0:2 (f gr0)
put [grown:grain silos] 0:.8 1:64 2:0 3:8 5:14 6:.7 7:1 (y1)
put [grown:semi truck] 0:.7 1:34 2:0 3:8 5:8 6:1 7:1 8:0 (y1)
put 'a farm' [grown:grain silos] 0:.6 1:128 2:0 3:8 5:14 6:.5 7:.7 (f)
put 'a farmhouse' [grown:cottage] 0:.6 1:102 2:0 3:8 5:8 6:1 7:1.1 (f)
put [grown:combine harvester] 0:.7 1:128 2:0 3:8 5:6 6:1 7:1.1 8:0 (f1)
put 'wheat' [grown:wheat field] 0:.9 1:3.5 2:0 3:20 5:0 6:.9 7:1.2 13:.1 (f1)
put 'maize' [grown:tall grass] 0:.9 1:4 2:0 3:20 5:0 6:1.6 7:2.2 10:.7 11:.9 12:.6 (g2)
put [grown:farm windmill] 0:.6 1:128 2:0 3:8 5:4 6:.9 7:1.2 (f)
lane 'phones' [grown:telephone poles] d:2,284,510,284
)" },
    { "the listening valley", 42, 0, R"(
hills=noise 'mountains' 1:256 2:6 3:.44 5:24 6:132 7:6
in0=spot 'the high plain' 0:270 1:270 2:190 3:60
in=warp 'not quite round' 0:18 1:85 (in0)
pl=noise 'level' 1:128 2:2 5:19.7 6:20.3 7:3
h0=blend 'a plain between mountains' (hills pl in)
bw=spot 'level round the hollow' 0:140 1:140 2:92 3:26
h1=blend 'level round it' 1:20 (h0 - bw)
away=line 'how far from its middle' 3:2 5:1 d:140,140,140.5,140
hole=formula 'as deep as the dish' [if(a < 56, 1.4 + 18.1 * (1 - a * a / 3136), 1.4 * smooth(59, 56, a))] (away)
h=math 'with the hollow' 0:1 (h1 hole)
world 2:#8c8458 (h)
paint 'dry grass' 0:#9c9058 3:#848c50 8:2
steep=slope 'steep' 1:26 2:42 (h)
paint 'rock' 0:#8c7c6c 3:#6c6058 7:.3 8:5 (steep)
top=band 'snow stays here' 0:104 1:400 2:10 (h)
paint 'snow' 0:#f0f4f8 3:#dce4ec 7:.15 8:7 (top)
place 'the one in the hollow' [grown:dish in a hollow] 0:140 1:116.9 4:2.7 6:3 8:86
place 'the great one' [grown:great radio dish] 0:364 1:140 3:1.25 8:36
place 'listening together' [grown:array dish] 0:270 1:280 2:20 8:14
place [grown:array dish] 0:270 1:316 2:20 8:14
place [grown:array dish] 0:270 1:352 2:20 8:14
place [grown:array dish] 0:270 1:388 2:20 8:14
place [grown:array dish] 0:239 1:262 2:20 8:14
place [grown:array dish] 0:208 1:244 2:20 8:14
place [grown:array dish] 0:301 1:262 2:20 8:14
place [grown:array dish] 0:332 1:244 2:20 8:14
place [grown:array dish] 0:363 1:226 2:20 8:14
place 'who listens' [grown:warehouse] 0:372 1:330 2:-90 3:.5 8:20 9:1.1 10:1.1 11:1.1
place [grown:radio mast] 0:400 1:356 8:6
r1=lane 'along the dishes' [grown:gravel drive] d:290,268,290,400
r2=lane 'to the hall' [grown:gravel drive] d:290,350,352,350
of1=near 'off the road' 0:1 1:4 2:2 (r1)
of2=near 'off the other one' 0:1 1:4 2:2 (r2)
off=math 'off the roads' 0:2 (of1 of2)
lv=slope 'where things hold' 0:1 1:28 2:40 (h)
g=math 'free' 0:2 (off lv)
o0=change 'not on the plain' (in)
wd=math 'on the slopes' 0:2 (o0 g)
nt=change 'below the snow' (top)
wd1=math 'on the slopes' 0:2 (wd nt)
put [grown:old pine] 0:.7 1:11 2:.6 3:40 5:2 6:.5 7:1 (wd1)
put [grown:spruce] 0:.7 1:9 2:.6 3:40 5:2 6:.5 7:1 (wd1)
put 'bushes' [mesh:bush] 0:.5 1:9 2:.5 3:34 5:0 6:.4 7:1 10:1 11:.95 12:.6 (g)
put [grown:tall grass] 0:.7 1:5 2:.5 3:34 5:0 6:.4 7:.8 10:1.1 11:1 12:.7 (g)
put 'rocks' [grown:chipped granite] 0:.5 1:19 2:.5 3:40 5:1 6:.4 7:1.3 (g)
)" },
    { "the artificial reef", 43, 0, R"(
sand=noise 'sand' 1:170 2:4 3:.4 5:-24 6:-15 7:4
rip=waves 'ripples' 0:6 1:40 2:.3 3:.6 4:0 5:.25
h=math 'rippled' (sand rip)
world 2:#d8c8a0 5:1 6:0 7:#1890b8 11:62 12:90 (h)
paint 'sand' 0:#e4d6b0 3:#cdbd94 7:.1 8:2 (- rip)
site0=noise 'where it was sunk' 1:128 2:2 7:9
site=levels 'in groups' 0:.42 1:.58 (site0)
paint 'grown over' 0:#9c9070 3:#7c8460 7:.5 8:4 (site)
place 'the ship' [grown:shipwreck] 0:256 1:250 2:30 3:1.2 8:22
place 'the airplane' [grown:sunken airplane] 0:150 1:300 2:-40 3:1.1 8:14
place 'the submarine' [grown:sunken submarine] 0:380 1:180 2:70 8:20
place 'made to be lived in' [grown:artificial reef] 0:296 1:300 2:15 3:1.2 8:9
place 'made to be lived in' [grown:artificial reef] 0:214 1:204 2:80 3:1.2 8:9
place 'made to be lived in' [grown:artificial reef] 0:324 1:246 2:-30 3:1.2 8:9
place [grown:sunken container] 0:206 1:270 2:20 8:6
place [grown:sunken container] 0:306 1:200 2:-60 8:6
place 'and one who watches over it' [grown:robed statue] 0:262 1:292 3:2 8:4 9:.9 10:1 11:.8
put [grown:artificial reef] 0:.8 1:43 2:0 3:30 4:2 5:8 6:.7 7:1.1 (site)
put [grown:reef balls] 0:1 1:17 2:.1 3:36 4:2 5:4 6:.6 7:1.3 8:.1 (site)
put [grown:tetrapods] 0:.6 1:51 2:0 3:36 4:2 5:5 6:.5 7:.8 8:.2 (site)
put 'drums' [grown:oil drums] 0:.5 1:51 2:0 3:36 4:2 5:3 6:.8 7:1.2 (site)
put [grown:coral heads] 0:.7 1:7 2:.4 3:80 4:2 5:.7 6:.5 7:1.3 9:.5 13:.5 (site)
put [grown:staghorn coral] 0:.7 1:4 2:.5 3:75 4:2 5:.5 6:.5 7:1.3 9:.5 13:.5 (site)
put [grown:soft coral] 0:.7 1:4 2:.5 3:80 4:2 5:0 6:.6 7:1.3 13:.5 (site)
put [grown:tube sponges] 0:.6 1:7 2:.5 3:80 4:2 5:0 6:.6 7:1.4 13:.6 (site)
put [grown:sea fan] 0:.6 1:6 2:.5 3:80 4:2 5:0 6:.7 7:1.6 13:.6 (site)
out=change 'on the sand' (site)
put [grown:seagrass] 0:.8 1:3.5 2:.95 3:24 4:2 5:0 6:.7 7:1.4 (out)
put [grown:handful of starfish] 0:.4 1:13 2:.4 3:30 4:2 5:0 6:.8 7:1.3 8:0 9:1 (out)
put 'a turtle' [grown:sea turtle] 0:.6 1:64 2:0 3:60 4:2 5:0 6:.9 7:1.2 15:7
life 'reef fish' 0:1 1:60 2:1.6 3:.3 (site)
life 'silver fish' 0:0 1:30 2:1.6 3:.6 8:2
life 'sharks' 0:3 1:6 3:.6 8:3
life 'manta rays' 0:4 1:4 3:.6 8:4 (out)
life 'bubbles' 0:11 1:8 3:.5 8:5 (site)
)" },
    { "the lagoon", 10, 0, R"(
in0=spot 'inside the ring' 0:256 1:256 2:148 3:34
deep=noise 'the open sea' 1:128 2:3 5:-34 6:-24 7:4
shoal=noise 'the lagoon' 1:85 2:4 5:-4.4 6:-1.8 7:6
b0=blend 'shallow inside' (deep shoal in0)
r0=line 'the ring' 1:26 2:44 4:2 d:256,96,376,140,420,256,370,374,256,414,142,372,94,256,140,142
r1=warp 'uneven' 0:12 1:51 (r0)
gap=spot 'the way in' 0:256 1:414 2:20 3:20
ng=change 'not there' (gap)
r2=math 'the ring' 0:2 (r1 ng)
r3=levels 'how high' 0:0 1:1 2:-28 3:4 (r2)
i0=stamps 'little islands' 0:0 1:85 2:.5 3:8 4:16 6:7.5 7:.4 8:6
i1=math 'only inside' 0:2 (i0 in0)
b1=math 'islands' (b0 i1)
h0=math 'all of it' 0:4 (b1 r3)
bump=noise 'uneven' 1:32 2:3 5:-.4 6:.6 7:8
h=math 'uneven' (h0 bump)
w=world 2:#f0e4c4 5:1 6:0 7:#28b4bc (h)
paint 'white sand' 0:#f8eed4 3:#ecdcb4 7:.3 8:2
g0=band 'behind the beach' 0:1.7 1:60 2:.6 (h)
paint 'green' 0:#5c9040 3:#84a050 7:.3 8:4 (g0)
dk=band 'coral under water' 0:-300 1:-3.4 2:.5 (h)
paint 'coral' 0:#6c8468 3:#3c6c74 7:.6 8:5 (dk)
put [grown:coconut palm] 0:.9 1:9 2:.3 3:30 5:2 6:.6 7:1.1 9:.2 (g0)
put [grown:fan palm] 0:.6 1:11 2:.4 3:30 5:2 6:.4 7:.7 (g0)
put [grown:hibiscus] 0:.6 1:9 2:.5 3:30 5:0 6:.8 7:1.5 (g0)
put [grown:tall grass] 0:.6 1:5 2:.6 3:30 5:0 6:.4 7:.8 (g0)
be=band 'the beach' 0:.3 1:1.7 2:.2 (h)
put [grown:driftwood] 0:.5 1:13 2:.3 3:30 5:1 6:.8 7:1.5 (be)
put [grown:sea shells] 0:.5 1:9 2:.3 3:30 5:0 6:.8 7:1.6 (be)
sh=band 'shallow enough to stand in' 0:-3 1:-.8 2:.3 (h)
hs=math 'inside the ring' 0:2 (sh in0)
put 'over the water' [grown:hut on stilts] 0:.8 1:23 2:.5 3:60 4:0 5:6 6:.9 7:1.2 8:.8 16:3 (hs)
bt=band 'deep enough' 0:-6 1:-2 2:.3 (h)
b2=math 'inside the ring' 0:2 (bt in0)
put 'boats' [grown:canal boat] 0:.6 1:43 2:0 3:60 4:0 5:5 6:.5 7:.7 8:.2 16:3 (b2)
put 'coral heads' [grown:coral heads] 0:.7 1:9 2:.5 3:60 4:2 5:1 6:.7 7:1.4 (in0)
put 'gulls' [grown:gulls] 0:.8 1:128 2:0 3:90 4:0 5:0 6:.8 7:1.3 15:45
life 'reef fish' 0:1 1:30 2:1.2 3:.4 (in0)
)" },
    { "the reservoir", 31, 0, R"(
n=noise 'hills' 1:200 2:5 3:.42 5:14 6:94 7:5
l0=line 'the valley it fills' 1:280 2:60 4:0 d:0,262,512,262
l1=warp 'with side valleys' 0:26 1:102 (l0)
bw=line 'lower toward the dam' 1:120 2:84 4:0 d:0,72,512,72
n0=blend 'lower toward the dam' 1:3 (n - bw)
h0=blend 'a valley' 1:-16.5 (n0 - l1)
sp=stamps 'islands that were hills' 0:0 1:170 2:.6 3:12 4:22 6:26 7:.4 8:5
dam=line 'the dam' 1:9 2:40 4:0 d:0,130,512,130
i1=near 'far from the dam' 0:1 1:46 2:20 (dam)
sp1=math 'out in the lake' 0:2 (sp i1)
h1=math 'islands' (h0 sp1)
bl=line 'below the dam' 1:126 2:16 4:0 d:0,64,512,64
h2=blend 'the valley below' 1:1.8 (h1 - bl)
d1=levels 'how high' 0:0 1:1 2:-18 3:8 (dam)
h=math 'dammed' 0:4 (h2 d1)
w=world 2:#64803c 5:1 6:0 7:#1c4c5c (h)
paint 'meadow' 0:#5c8038 3:#80904c 8:2
steep=slope 'steep' 1:30 2:44 (h)
paint 'rock' 0:#8c8478 3:#6c665c 7:.3 8:4 (steep)
lk=change 'on the lake side' (bl)
lo=band 'where the water was in spring' 0:-300 1:5.5 2:.5 (h)
bare=math 'bare shore' 0:2 (lk lo)
paint 'bare shore' 0:#c4a880 3:#a88c68 7:.3 8:6 (bare)
rr=line 'the side to the water' 1:30 2:4 4:0 d:0,152,512,152
rr1=math 'stones on it' 0:2 (rr lk)
paint 'stones of the dam' 0:#8c8880 3:#a8a49c 7:.4 8:7 (rr1)
crest=line 'on the dam' 1:8 2:1 4:0 d:0,130,512,130
paint 'gravel' 0:#a89c88 3:#948874 7:.3 8:8 (crest)
rl=lane 'along the dam' [grown:gravel drive] d:2,130,510,130
place 'the intake' [grown:intake tower] 0:220 1:158 4:-16 6:3 8:6
place 'for when it is too full' [grown:bell-mouth spillway] 0:320 1:196 3:1.2 4:-16.2 6:3 8:0
place 'the village that was here' [grown:bell tower] 0:150 1:262 4:-9 6:3 8:0
place 'the waterworks' [grown:settling basins] 0:240 1:66 8:20
place [grown:warehouse] 0:310 1:70 3:.6 8:18
dry=near 'dry' 0:1 1:3 2:2 (w)
up=band 'above the bare shore' 0:6.5 1:300 2:1 (h)
hold=slope 'where trees hold' 0:1 1:30 2:42 (h)
g0=math 'where trees grow' 0:2 (up hold)
dn=change 'not on the dam' (dam)
g=math 'where trees grow' 0:2 (g0 dn)
fl=math 'below the dam' 0:2 (bl dn)
put [grown:spruce] 0:.9 1:8 2:.5 3:42 5:1.5 6:.5 7:1.1 (g)
put [grown:birch clump] 0:.5 1:15 2:.6 3:36 5:2 6:.5 7:1 (g)
put [grown:cottage] 0:.5 1:51 2:.4 3:14 5:7 6:.9 7:1.1 (fl)
put [grown:oak] 0:.6 1:20 2:.4 3:20 5:4 6:.6 7:1 (fl)
put [grown:tall grass] 0:.7 1:5 2:.4 3:34 5:0 6:.4 7:.9 (fl)
sh=math 'bare, dry' 0:2 (bare dry)
put 'stumps' [grown:mossy stump] 0:.6 1:9 2:.4 3:36 5:1 6:.7 7:1.4 10:.9 11:.75 12:.65 (sh)
put 'driftwood' [grown:driftwood] 0:.6 1:9 2:.4 3:36 5:1 6:.8 7:1.6 (sh)
put 'stones' [grown:loose stones] 0:.6 1:7 2:.4 3:40 5:0 6:.8 7:1.6 (sh)
)" },
    { "the ornamental lake", 31, 0, R"(
n=noise 'gentle hills' 1:200 2:4 3:.4 5:2 6:20 7:5
flat=spot 'the garden' 0:256 1:256 2:146 3:70
g0=blend 'laid out level' 1:2.2 (n - flat)
a=spot 'the lake' 0:256 1:256 2:86 3:9
b=spot 'an arm of it' 0:350 1:330 2:34 3:9
c=spot 'another arm' 0:164 1:176 2:36 3:9
ab=math 'the lake' 0:4 (a b)
lk0=math 'the lake' 0:4 (ab c)
lk=warp 'as if nobody had dug it' 0:9 1:51 (lk0)
is=spot 'the island' 0:256 1:256 2:15 3:4
cw=line 'a causeway' 1:5 2:3 4:0 d:150,256,362,256
i2=spot 'a wild island' 0:290 1:312 2:7 3:6
s1=spot 'a gap for the bridge' 0:298 1:256 2:6 3:1.5
s2=spot 'a gap for the bridge' 0:214 1:256 2:6 3:1.5
s=math 'gaps' 0:4 (s1 s2)
cw1=math 'with gaps' 0:1 (cw s)
ld0=math 'land' 0:4 (is cw1)
ld=math 'land' 0:4 (ld0 i2)
wt=math 'water' 0:1 (lk ld)
wt1=levels 'how deep' 0:0 1:1 2:0 3:5.4 (wt)
h=math 'dug' 0:1 (g0 wt1)
w=world 2:#5c8c3c 5:1 6:1.1 7:#2c5c50 (h)
lawn=waves 'mown' 0:8 1:20 2:.9
paint 'lawn' 0:#5c9438 3:#70a448 7:.05 8:2 (- lawn)
paint 'gravel' 0:#cdbf9c 3:#dccfb0 7:.3 8:4 (cw1)
place 'the pavilion on the island' [grown:tiered pavilion] 0:256 1:256 3:.95 8:10
place 'the moon bridge' [grown:stone moon bridge] 0:214 1:256 4:1 6:3 8:5
place 'the red bridge' [grown:red arched bridge] 0:298 1:256 4:1 6:3 8:5
place 'for looking at it' [grown:lake pavilion] 0:256 1:356 2:180 8:11
place 'the other one' [grown:lake pavilion] 0:378 1:236 2:-90 3:.9 8:10
place [grown:fountain] 0:256 1:148 3:1.4 8:7
place 'on the wild island' [grown:cherry in bloom] 0:290 1:312 3:1.1 8:3
p1=lane 'round the lake' [grown:garden path] d:256,372,340,392,412,330,384,256,372,180,300,150,256,134
p2=lane 'round the lake' [grown:garden path] d:256,372,180,340,140,280,112,220,104,160,170,120,256,134
of1=near 'off the path' 0:1 1:3 2:1 (p1)
of2=near 'off the other half' 0:1 1:3 2:1 (p2)
off=math 'off the paths' 0:2 (of1 of2)
dr=near 'off the water' 0:1 1:3 2:1 (w)
f0=math 'free' 0:2 (off dr)
nc=change 'not on the island' (ld0)
f=math 'free' 0:2 (f0 nc)
bk=near 'at the water' 1:7 2:3 (w)
e=math 'the bank' 0:2 (bk f)
far=change 'round the garden' (flat)
wd=math 'the park' 0:2 (far f)
put [grown:willow] 0:.8 1:21 2:.1 3:24 5:4 6:.7 7:1 (e)
put [grown:irises] 0:.9 1:4 2:.6 3:34 5:0 6:.8 7:1.4 (e)
put [grown:azalea] 0:.8 1:7 2:.5 3:30 5:1 6:.7 7:1.4 (e)
put [grown:cattails] 0:.6 1:6 2:.8 3:34 5:0 6:.7 7:1.2 (e)
put [grown:cherry in bloom] 0:.7 1:20 2:.4 3:24 5:4 6:.7 7:1.1 (f)
put [grown:maple in autumn] 0:.5 1:26 2:.4 3:24 5:4 6:.6 7:1 (f)
put 'clipped' [grown:clipped ball] 0:.6 1:13 2:.5 3:20 5:1 6:.7 7:1.3 (f)
put [grown:oak] 0:.9 1:15 2:.3 3:34 5:4 6:.6 7:1.1 (wd)
put [grown:spruce] 0:.6 1:13 2:.5 3:34 5:3 6:.5 7:1 (wd)
sf=band 'shallow' 0:-3.8 1:.4 2:.3 (h)
put [grown:lotus] 0:.8 1:7 2:.8 3:90 4:0 5:1 6:.7 7:1.3 8:0 16:3 (sf)
put [grown:water lilies] 0:.8 1:6 2:.7 3:90 4:0 5:1 6:.8 7:1.5 8:0 16:3 (sf)
life 'carp' 0:1 1:16 2:.7 3:.5 (wt)
)" },
    { "infinity pools", 31, 0, R"(
d=line 'how far from the sea' 3:2 5:1 4:0 d:0,500,512,500
st=formula 'a terrace for each row' [if(a < 60, max(2 - (60 - a) * .34, -14), 2 + 5 * ((a - 60) / 36 - fract((a - 60) / 36) + smooth(0, .11, fract((a - 60) / 36))))] (d)
u=noise 'uneven' 1:51 2:3 5:-.15 6:.15 7:4
h=math 'the hill above the sea' (st u)
w=world 2:#b8a888 5:1 6:0 7:#1c84a0 (h)
paint 'pale stone' 0:#cdc0a4 3:#dcd2ba 7:.3 8:2
b0=band 'the beach' 0:-300 1:2.8 2:.3 (h)
paint 'sand' 0:#f0e0b8 3:#e4d0a0 7:.3 8:4 (b0)
steep=slope 'the walls between' 1:20 2:34 (h)
paint 'dry stone walls' 0:#a89c84 3:#8c8270 7:.3 8:6 (steep)
gr0=noise 'gardens' 1:40 2:3 7:9
gr=levels 'some of it is green' 0:.44 1:.54 (gr0)
nb=change 'not on the beach' (b0)
gr1=math 'gardens' 0:2 (gr nb)
paint 'gardens' 0:#6c9440 3:#8ca454 7:.2 8:5 (gr1)
place 'the first pool' [grown:infinity pool] 0:96 1:411 8:10
place [grown:infinity pool] 0:256 1:411 3:1.2 8:12
place [grown:infinity pool] 0:416 1:411 8:10
place 'a row higher' [grown:infinity pool] 0:176 1:375 8:10
place [grown:infinity pool] 0:336 1:375 8:10
place 'higher still' [grown:infinity pool] 0:96 1:339 8:10
place [grown:infinity pool] 0:256 1:339 8:10
place [grown:infinity pool] 0:416 1:339 8:10
place 'nearly at the top' [grown:infinity pool] 0:176 1:303 8:10
place [grown:infinity pool] 0:336 1:303 8:10
place 'on the other side' [grown:infinity pool] 0:128 1:77 2:180 8:10
place [grown:infinity pool] 0:320 1:77 2:180 8:10
place [grown:infinity pool] 0:224 1:113 2:180 8:10
place [grown:infinity pool] 0:416 1:113 2:180 8:10
place [grown:infinity pool] 0:128 1:149 2:180 8:10
place 'whose pool it is' [grown:modern villa] 0:96 1:385 3:.8 8:12
place [grown:modern villa] 0:256 1:384 3:.85 8:12
place [grown:modern villa] 0:416 1:385 3:.8 8:12
place [grown:modern villa] 0:176 1:349 3:.8 8:12
place [grown:modern villa] 0:336 1:349 3:.8 8:12
place [grown:modern villa] 0:96 1:313 3:.8 8:12
place [grown:modern villa] 0:256 1:313 3:.8 8:12
place [grown:modern villa] 0:416 1:313 3:.8 8:12
place [grown:modern villa] 0:128 1:103 2:180 3:.8 8:12
place [grown:modern villa] 0:320 1:103 2:180 3:.8 8:12
place [grown:modern villa] 0:224 1:139 2:180 3:.8 8:12
place [grown:modern villa] 0:416 1:139 2:180 3:.8 8:12
lv=slope 'level enough' 0:1 1:14 2:24 (h)
f=math 'on the terraces' 0:2 (lv nb)
g=math 'in the gardens' 0:2 (lv gr1)
put 'cypresses' [grown:poplar] 0:.5 1:17 2:.3 3:20 5:1.5 6:.3 7:.5 10:.7 11:.8 12:.7 (g)
put [grown:bougainvillea] 0:.8 1:9 2:.3 3:20 5:1 6:.8 7:1.4 (f)
put [grown:fan palm] 0:.6 1:15 2:.3 3:20 5:2 6:.5 7:.9 (f)
put [grown:aloe in bloom] 0:.6 1:7 2:.5 3:20 5:0 6:.8 7:1.4 (g)
put 'olive bushes' [mesh:bush] 0:.6 1:7 2:.5 3:20 5:0 6:.5 7:1.1 10:.9 11:1 12:.8 (g)
put 'on the beach' [grown:coconut palm] 0:.6 1:17 2:.3 3:24 5:2 6:.6 7:1 (b0)
wt=band 'deep enough' 0:-300 1:-4 2:.5 (h)
put 'boats' [grown:canal boat] 0:.7 1:51 2:0 3:90 4:0 5:9 6:.8 7:1.3 8:.3 16:3 (wt)
)" },
    { "ziggurats", 17, 0, R"(
n=noise 'the plain between the rivers' 1:200 2:4 3:.4 5:4 6:9 7:5
c1=spot 'the sacred court' 0:180 1:190 2:58 3:12 4:1
c2=spot 'the second court' 0:372 1:330 2:44 3:12 4:1
c3=spot 'the third court' 0:380 1:120 2:42 3:12 4:1
c4=math 'courts' 0:4 (c1 c2)
c=math 'courts' 0:4 (c4 c3)
h0=blend 'built up level' 1:10 (n - c)
rv=line 'the river' 1:34 2:16 4:1 d:0,420,130,400,256,430,390,410,512,420
r1=levels 'its bed' 0:0 1:1 2:0 3:12 (rv)
cn=line 'a canal' 1:9 2:4 4:0 d:276,0,276,430
cn1=levels 'dug' 0:0 1:1 2:0 3:8 (cn)
h1=math 'the canal' 0:1 (h0 cn1)
h=math 'the river' 0:1 (h1 r1)
w=world 2:#c8a874 5:1 6:2 7:#4c6c58 (h)
paint 'dry mud' 0:#c4a470 3:#b08c5c 7:.35 8:2
tile=cells 'bricks' 0:1 1:5 2:0
paint 'courts' 0:#bc9868 3:#d4b484 7:.1 8:5 (c tile)
gn=near 'where water reaches' 1:20 2:26 (w)
nc=change 'outside the courts' (c)
gn1=math 'green' 0:2 (gn nc)
paint 'fields' 0:#7c9444 3:#a09c54 7:.4 8:4 (gn1)
place 'the great one' [grown:ziggurat] 0:180 1:190 3:1.5 8:50
place 'the tall one' [grown:tall ziggurat] 0:372 1:330 8:44
place 'the third' [grown:ziggurat] 0:380 1:120 2:90 8:34 9:1.05 10:.9 11:.8
place 'before the stairs' [grown:pair of obelisks] 0:180 1:262 3:.6 8:7 9:1 10:.8 11:.6
place 'the gate' [grown:castle gate] 0:180 1:290 3:1.3 8:12 9:.6 10:.8 11:1.4
place 'the wall' [grown:castle wall] 0:155.5 1:290 3:1.3 8:10 9:.6 10:.8 11:1.4
place 'the wall' [grown:castle wall] 0:204.5 1:290 3:1.3 8:10 9:.6 10:.8 11:1.4
rd=lane 'the way of the gods' [grown:processional way] d:180,306,180,386
off=near 'off the road' 0:1 1:4 2:1 (rd)
dr=near 'off the water' 0:1 1:4 2:2 (w)
f0=math 'free' 0:2 (off dr)
f=math 'free' 0:2 (f0 nc)
gf=math 'in the fields' 0:2 (f gn1)
put [grown:coconut palm] 0:.8 1:10 2:.5 3:20 5:2 6:.5 7:.9 (gf)
put [grown:barley] 0:.8 1:4 2:.6 3:16 5:0 6:.8 7:1.2 (gf)
put 'streets of them' [grown:mud brick houses] 0:.8 1:37 2:.5 3:10 5:10 6:.9 7:1.1 8:.05 13:.06 (f)
put 'houses' [grown:mud brick house] 0:.6 1:21 2:.6 3:12 5:5 6:.8 7:1.1 8:.05 13:.06 (f)
put [grown:amphoras] 0:.6 1:15 2:.5 3:14 5:1 6:1 7:1.8 (f)
put [grown:fan palm] 0:.5 1:15 2:.5 3:16 5:2 6:.5 7:.9 (f)
rs=band 'in the shallows' 0:-1 1:2.4 2:.3 (h)
put [grown:cattails] 0:.9 1:4 2:.5 3:44 4:0 5:0 6:.9 7:1.6 (rs)
wt=band 'deep enough' 0:-300 1:-2 2:.5 (h)
put 'boats' [grown:canal boat] 0:.7 1:51 2:0 3:90 4:0 5:6 6:.7 7:1 8:.3 16:3 (wt)
)" },
    { "temples in the jungle", 34, 0, R"(
n=noise 'the jungle' 1:200 2:5 3:.42 5:8 6:54 7:6
c1=spot 'a plaza' 0:200 1:200 2:58 3:26
c2=spot 'a plaza' 0:350 1:240 2:40 3:26
c3=spot 'a plaza' 0:270 1:380 2:46 3:26
way=line 'the white road' 1:12 2:16 4:0 d:200,200,350,240,270,380
a1=math 'plazas' 0:4 (c1 c2)
a2=math 'plazas' 0:4 (a1 c3)
c=math 'and roads' 0:4 (a2 way)
h0=blend 'level' 1:16 (n - c)
cen=spot 'the well' 0:120 1:330 2:15 3:3
ce1=levels 'how deep' 0:0 1:1 2:0 3:44 (cen)
h=math 'with the sacred well' 0:1 (h0 ce1)
w=world 2:#4c6c30 5:1 6:1 7:#1c6458 (h)
paint 'jungle floor' 0:#486c2c 3:#64783c 8:2
pz=levels 'the middle of them' 0:.8 1:1 (c)
paint 'worn plaster' 0:#a8a484 3:#7c8c54 7:.6 8:4 (pz)
steep=slope 'rock' 1:36 2:50 (h)
paint 'limestone' 0:#c8c0a8 3:#8c8870 7:.3 8:5 (steep)
place 'the great temple' [grown:pyramid with stairs] 0:200 1:200 3:1.2 8:40
place 'the temple of the jaguar' [grown:pyramid with stairs] 0:350 1:240 2:-90 3:.8 8:28 9:.86 10:.9 11:.8
place 'the third' [grown:pyramid with stairs] 0:270 1:384 2:180 3:.9 8:30 9:.92 10:.96 11:.84
place 'half covered' [grown:steep pyramid] 0:420 1:130 3:1.2 8:16 9:.7 10:.8 11:.62
place 'the idol' [grown:stone idol] 0:200 1:252 3:2 8:4
place 'the idol' [grown:stone idol] 0:306 1:240 2:-90 3:1.6 8:4
place 'columns that carried a roof' [grown:temple column] 0:236 1:330 3:.6 8:2 9:.9 10:.95 11:.8
place [grown:temple column] 0:304 1:330 3:.6 8:2 9:.9 10:.95 11:.8
nc=change 'outside' (c)
hold=slope 'where trees hold' 0:1 1:34 2:46 (h)
j=math 'the jungle' 0:2 (nc hold)
e=levels 'at the edges' 0:.98 1:.6 (c)
e1=math 'at the edges' 0:2 (e hold)
put 'giants' [mesh:tree_green] 0:1 1:10 2:.1 3:44 5:2 6:1.2 7:2.3 (j)
put [grown:tree fern] 0:.8 1:8 2:.4 3:44 5:1 6:.8 7:1.6 (e1)
put [grown:banana plant] 0:.7 1:9 2:.5 3:40 5:1 6:.8 7:1.5 (e1)
put [grown:monstera] 0:.8 1:5 2:.4 3:44 5:0 6:.8 7:1.6 (e1)
put [grown:fan palm] 0:.6 1:11 2:.4 3:40 5:2 6:.7 7:1.2 (e1)
put [grown:orchid] 0:.5 1:7 2:.6 3:40 5:0 6:.8 7:1.6 (e1)
put 'fallen stones' [grown:mossy boulder] 0:.6 1:13 2:.4 3:36 5:1 6:.4 7:1.1 (e1)
put [grown:tall grass] 0:.5 1:5 2:.6 3:30 5:0 6:.4 7:.8 (pz)
put 'parrots, or bats' [grown:crows circling] 0:.8 1:170 2:0 3:90 5:0 6:.8 7:1.1 15:55 10:1 11:.4 12:.3
weather 'steam' 0:5 1:.10 (j)
)" },
    { "dolmens and menhirs", 18, 0, R"(
n=noise 'the moor' 1:256 2:4 3:.4 5:4 6:40 7:5
c1=spot 'level' 0:140 1:140 2:26 3:40
c2=spot 'level' 0:380 1:130 2:20 3:40
f1=line 'level, where the rows are' 1:70 2:60 4:0 d:60,330,450,330
c3=math 'level' 0:4 (c1 c2)
c=math 'level' 0:4 (c3 f1)
h=blend 'almost level' 1:18 (n - c)
w=world 2:#7c8048 5:1 6:7.4 7:#2c3c38 (h)
paint 'grass' 0:#74843c 3:#94904c 8:2
he=noise 'heather' 1:51 2:4 7:9
he1=levels 'some of it' 0:.50 1:.64 (he)
paint 'heather' 0:#6c5450 3:#7c6c48 7:.4 8:4 (he1)
place 'the great circle' [grown:great stone circle] 0:140 1:140 3:1.3 8:22
place 'a small ring' [grown:ring of standing stones] 0:380 1:130 3:1.4 8:12
place 'a grave' [grown:long stone grave] 0:264 1:210 2:40 3:1.2 8:9
place 'the great table' [grown:dolmen] 0:270 1:120 2:-20 3:1.6 8:7
place 'a grave' [grown:burial mound] 0:440 1:226 2:30 8:18
place 'the tallest' [grown:menhir] 0:214 1:240 3:1.9 8:4
r1=line 'a row' 1:3 2:1 4:0 d:70,304,440,304
r2=line 'a row' 1:3 2:1 4:0 d:70,317,440,317
r3=line 'a row' 1:3 2:1 4:0 d:70,330,440,330
r4=line 'a row' 1:3 2:1 4:0 d:70,343,440,343
r5=line 'a row' 1:3 2:1 4:0 d:70,356,440,356
q1=math 'rows' 0:4 (r1 r2)
q2=math 'rows' 0:4 (r3 r4)
q3=math 'rows' 0:4 (q1 q2)
q=math 'five rows' 0:4 (q3 r5)
put 'thousands of them' [grown:menhir] 0:1 1:5 2:0 3:30 5:1 6:.32 7:.62 8:.1 9:.2 (q)
out=near 'away from the rows' 0:1 1:9 2:3 (q)
lv=slope 'where they stand' 0:1 1:18 2:28 (h)
dr=near 'dry' 0:1 1:3 2:2 (w)
g0=math 'free' 0:2 (out lv)
g=math 'free' 0:2 (g0 dr)
put [grown:dolmen] 0:.8 1:102 2:0 3:16 5:6 6:.7 7:1.1 (g)
put [grown:menhir] 0:.6 1:47 2:.3 3:20 5:2 6:.5 7:1.2 9:.3 (g)
put 'mounds' [grown:burial mound] 0:.6 1:128 2:0 3:14 5:12 6:.4 7:.7 (g)
hg=math 'in the heather' 0:2 (g he1)
put [grown:heather] 0:.9 1:4 2:.3 3:34 5:0 6:.7 7:1.4 (hg)
put [grown:broom in bloom] 0:.5 1:11 2:.6 3:30 5:0 6:.7 7:1.3 (g)
put [grown:tall grass] 0:.8 1:4.5 2:.4 3:34 5:0 6:.4 7:.9 (g)
put 'bent by the wind' [grown:blown by the wind] 0:.5 1:34 2:.5 3:26 5:3 6:.6 7:1 (g)
put 'stones' [grown:mossy boulder] 0:.5 1:19 2:.5 3:34 5:1 6:.3 7:.9 (g)
put 'crows' [grown:crows circling] 0:.7 1:170 2:0 3:90 5:0 6:.8 7:1.1 15:40
)" },
    { "amphitheaters", 17, 0, R"(
n=noise 'dry hills' 1:200 2:5 3:.42 5:16 6:78 7:5
c1=spot 'level' 0:180 1:190 2:48 3:34
c2=spot 'level' 0:370 1:330 2:36 3:34
c3=spot 'level' 0:370 1:130 2:32 3:34
way=line 'the road between' 1:12 2:24 4:0 d:180,262,276,262,370,262
a1=math 'level' 0:4 (c1 c2)
a2=math 'level' 0:4 (a1 c3)
c=math 'level' 0:4 (a2 way)
h=blend 'level where it has to be' 1:24 (n - c)
world 2:#a89868 (h)
paint 'dry grass' 0:#b0a064 3:#8c9050 8:2
steep=slope 'steep' 1:26 2:40 (h)
paint 'pale rock' 0:#d0c0a0 3:#a89474 7:.3 8:5 (steep)
ct=levels 'worn bare' 0:.7 1:1 (a2)
paint 'worn bare' 0:#d0bc94 3:#bca880 7:.4 8:4 (ct)
place 'the great theater' [grown:amphitheater] 0:180 1:190 3:1.2 8:46
place 'the one nobody plays in' [grown:overgrown amphitheater] 0:370 1:330 2:200 8:30
place 'the small one' [grown:amphitheater] 0:370 1:130 2:-60 3:.7 8:28 9:1.04 10:.98 11:.9
place 'a temple was here' [grown:temple column] 0:262 1:240 8:2
place [grown:temple column] 0:270 1:240 8:2
place [grown:temple column] 0:278 1:240 8:2
place [grown:ruined column] 0:286 1:240 8:2
place [grown:temple column] 0:262 1:228 8:2
place [grown:ruined column] 0:270 1:228 8:2
place [grown:ruined column] 0:286 1:228 8:2
place 'the poet' [grown:robed statue] 0:240 1:276 3:1.4 8:3
rd=lane 'the road between' [grown:roman road] d:180,262,276,262,370,262
off=near 'off the road' 0:1 1:4 2:1 (rd)
nc=change 'round them' (a2)
lv=slope 'where trees hold' 0:1 1:28 2:42 (h)
g0=math 'free' 0:2 (off nc)
g=math 'free' 0:2 (g0 lv)
put 'cypresses' [grown:poplar] 0:.8 1:13 2:.5 3:34 5:1.5 6:.5 7:.9 10:.7 11:.8 12:.7 (g)
put 'olive trees' [grown:oak] 0:.7 1:13 2:.5 3:30 5:3 6:.3 7:.5 10:.95 11:1 12:.9 (g)
put 'umbrella pines' [grown:acacia] 0:.6 1:22 2:.4 3:30 5:4 6:.7 7:1.1 10:.8 11:.95 12:.7 (g)
put 'bushes' [mesh:bush] 0:.7 1:7 2:.5 3:34 5:0 6:.4 7:1.1 10:1 11:1 12:.7 (g)
put [grown:ruined column] 0:.5 1:34 2:.5 3:20 5:2 6:.6 7:1 (g)
put 'fallen stones' [grown:marble blocks] 0:.5 1:34 2:.5 3:20 5:3 6:.3 7:.6 8:.3 (g)
put [grown:poppies] 0:.6 1:7 2:.7 3:30 5:0 6:.8 7:1.5 (g)
put [grown:tall grass] 0:.7 1:5 2:.4 3:34 5:0 6:.4 7:.9 10:1.2 11:1.05 12:.7 (g)
)" },
    { "the valley of tombs", 11, 0, R"(
n=noise 'bare mountains' 1:200 2:6 3:.44 5:48 6:112 7:7
v0=line 'the valley' 1:290 2:30 4:0 d:0,266,512,266
v=warp 'with side valleys' 0:20 1:85 (v0)
fl=noise 'its floor' 1:128 2:3 5:9.5 6:12 7:3
h0=blend 'cut into the mountains' (n fl v)
g1=spot 'the garden' 0:180 1:256 2:74 3:14 4:1
h1=blend 'level' 1:11 (h0 - g1)
po=line 'the long pool' 1:10 2:.6 4:0 d:180,292,180,318
po1=levels 'dug' 0:0 1:1 2:0 3:3 (po)
h=math 'with the pool' 0:1 (h1 po1)
w=world 2:#c8a878 5:1 6:10.2 7:#2c7c84 (h)
paint 'sand' 0:#d4b484 3:#bc9868 7:.3 8:2
steep=slope 'cliffs' 1:30 2:46 (h)
ly=noise 'layers' 0:3 1:26 2:4 7:9
paint 'cliffs' 0:#c49468 3:#9c6c4c 7:.1 8:5 (steep ly)
bd=line 'round the pool' 1:18 2:.8 4:0 d:180,288,180,322
paint 'marble' 0:#e4dccc 3:#d0c4b0 7:.1 8:6 (bd)
gr=line 'the garden' 1:60 2:2 4:0 d:180,280,180,326
ng=change 'not on the marble' (bd)
gr1=math 'lawns' 0:2 (gr ng)
paint 'lawns' 0:#6c9444 3:#84a454 7:.1 8:4 (gr1)
place 'the domed one' [grown:domed mausoleum] 0:180 1:246 3:1.3 8:30
place 'with a blue dome' [grown:tomb with a blue dome] 0:310 1:210 8:20
place 'and another' [grown:tomb with a blue dome] 0:384 1:290 2:180 3:.8 8:16
place 'and another' [grown:tomb with a blue dome] 0:440 1:216 3:.7 8:14
place 'the oldest' [grown:burial mound] 0:66 1:220 3:1.3 8:22 9:1.6 10:1.2 11:1.1
place [grown:burial mound] 0:60 1:300 2:180 8:18 9:1.6 10:1.2 11:1.1
place 'at the gate' [grown:pair of obelisks] 0:180 1:346 3:.5 8:5
rd=lane 'the road through it' [grown:processional way] d:2,352,170,352,300,256,400,250,510,256
off=near 'off the road' 0:1 1:4 2:1 (rd)
lv=slope 'level enough' 0:1 1:16 2:28 (h)
n1=change 'not in the garden' (g1)
f0=math 'free' 0:2 (off lv)
f1=math 'free' 0:2 (f0 n1)
f=math 'on the floor of the valley' 0:2 (f1 v)
ft0=levels 'where the cliffs begin' 0:.1 1:.4 (v)
ft1=levels 'and end' 0:.95 1:.6 (v)
ft=math 'at the cliffs' 0:2 (ft0 ft1)
put 'tombs in the rock' [grown:tomb in the rock] 0:.8 1:43 2:0 3:60 5:8 6:.8 7:1.2 8:1 10:1 11:.8 12:.62 (ft)
put 'small tombs' [grown:domed mausoleum] 0:.6 1:73 2:0 3:10 5:10 6:.25 7:.4 10:1 11:.86 12:.68 (f)
put 'mounds' [grown:burial mound] 0:.6 1:64 2:.2 3:14 5:9 6:.3 7:.6 10:1.7 11:1.2 12:1.1 (f)
put 'stones with names on them' [grown:gravestone] 0:.7 1:6 2:.7 3:16 5:0 6:.8 7:1.2 10:1.2 11:1 12:.8 (f)
put [grown:fallen slabs] 0:.5 1:24 2:.5 3:20 5:2 6:.6 7:1.2 10:1.2 11:.9 12:.6 (f)
put 'dry bushes' [mesh:bush] 0:.5 1:9 2:.6 3:30 5:0 6:.4 7:1 10:1 11:.9 12:.55 (f)
ed=near 'by the lawns' 0:0 1:1 2:1 (bd)
gt=math 'in the garden' 0:1 (gr1 ed)
put 'cypresses' [grown:poplar] 0:1 1:7 2:0 3:16 5:1 6:.35 7:.4 10:.65 11:.75 12:.65 13:.03 (gt)
put [grown:flower bed] 0:.7 1:8 2:0 3:16 5:1 6:.7 7:.9 (gt)
)" },
