    // what could not be anywhere (growmarvel.h), the way worldwonder.h writes them. Included at the end of its list
    { "the last flower", 54, 0, R"(
r=formula 'from the middle' [sqrt((x - 256) * (x - 256) + (z - 256) * (z - 256))]
un=noise 'uneven' 1:64 2:5 3:.45 5:-1 6:1 7:9
far=noise 'hills outside' 0:1 1:128 2:4 3:.4 5:-6 6:17 7:4
h0=formula 'an isle, and gardens between rings of water' [-5 + 9.6 * smooth(33, 20, a) + (9 + 2 * b) * (smooth(95, 104, a) - smooth(107, 117, a)) + (14 + 3 * b) * (smooth(139, 148, a) - smooth(152, 163, a)) + (13 + 2 * b) * smooth(186, 200, a) + c * smooth(204, 236, a)] (r un far)
w=world 2:#4c7c54 5:1 6:0 7:#1c6c8c 11:3 12:30 (h0)
hue=formula 'which flowers where' [sin(atan(z - 256, x - 256) * 3 + a * .055 + b * 2.2)] (r un)
fa=formula 'rose' [smooth(.35, .55, a)] (hue)
fb=formula 'violet' [smooth(-.35, -.55, a)] (hue)
fc=formula 'white and blue' [smooth(.34, .20, abs(a))] (hue)
dry=near 'off the water' 0:1 1:1.5 2:1 (w)
bank=near 'at the water' 1:5 2:2 (w)
paint 'meadow' 0:#2c5c40 3:#3c6c44 7:.4 8:2
paint 'rose' 0:#944468 3:#4c6440 7:.45 8:3 (fa un)
paint 'violet' 0:#54408c 3:#2c5c54 7:.45 8:4 (fb un)
paint 'pale' 0:#4c6ca0 3:#386c54 7:.45 8:5 (fc un)
paint 'pale sand' 0:#a89490 3:#846c80 7:.3 8:6 (bank)
place 'the tree' [grown:tree of light] 0:256 1:256 4:3.6 6:3 8:9
place 'the first petals' [grown:crown of stone petals] 0:256 1:256 2:8 4:-3 6:3 8:0
place 'the second' [grown:crown of blue petals] 0:256 1:256 2:-14 4:-3 6:3 8:0
place 'the third' [grown:crown of high petals] 0:256 1:256 2:15 4:-3 6:3 8:0
place 'a river that forgot to fall' [grown:river in the air] 0:256 1:256 2:20 4:2 6:3 8:0
place 'and its sister' [grown:river in the air] 0:256 1:256 2:200 4:2 6:3 8:0
place 'a garden' [grown:floating garden] 0:196 1:318 2:30 3:.8 4:86 6:3 8:0
place 'a garden' [grown:floating garden] 0:330 1:300 2:140 3:.6 4:112 6:3 8:0
place 'a garden' [grown:floating garden] 0:306 1:178 2:250 3:.7 4:128 6:3 8:0
place 'a garden' [grown:floating garden] 0:168 1:204 2:80 3:.5 4:138 6:3 8:0
place 'a garden, further out' [grown:floating garden] 0:76 1:436 2:10 3:1.2 4:104 6:3 8:0
place 'a garden, further out' [grown:floating garden] 0:452 1:420 2:200 3:.9 4:76 6:3 8:0
place 'a garden, further out' [grown:floating garden] 0:448 1:74 2:300 3:1.4 4:150 6:3 8:0
place 'a garden, further out' [grown:floating garden] 0:60 1:80 2:120 3:1 4:124 6:3 8:0
place 'on the lake' [grown:giant lotus] 0:224 1:306 2:20 6:2 8:0
place 'on the lake' [grown:blue giant lotus] 0:250 1:318 2:70 6:2 8:0
place 'on the lake' [grown:giant lotus] 0:288 1:311 2:50 3:.8 6:2 8:0
place 'on the lake' [grown:blue giant lotus] 0:312 1:272 2:10 3:1.1 6:2 8:0
place 'on the lake' [grown:giant lotus] 0:306 1:226 2:80 3:.9 6:2 8:0
place 'on the lake' [grown:giant lotus] 0:200 1:262 2:33 3:1.1 6:2 8:0
place 'on the lake' [grown:blue giant lotus] 0:212 1:218 2:44 3:.9 6:2 8:0
place 'on the lake' [grown:giant lotus] 0:256 1:196 2:5 6:2 8:0
ga=math 'rose, dry' 0:2 (fa dry)
gb=math 'violet, dry' 0:2 (fb dry)
gc=math 'pale, dry' 0:2 (fc dry)
put [grown:field of lupins] 0:1 1:3.5 2:.1 3:40 5:0 6:1.2 7:1.9 13:.25 (gb)
put [grown:field of tulips] 0:1 1:3.5 2:.1 3:40 5:0 6:1.3 7:2 13:.25 (ga)
put [grown:field of cornflowers] 0:1 1:3.5 2:.1 3:40 5:0 6:1.1 7:1.7 13:.2 (gc)
put [grown:foxgloves] 0:.6 1:7 2:.4 3:40 5:0 6:1.2 7:2 13:.3 (ga)
put [grown:white lilies] 0:.6 1:7 2:.4 3:40 5:0 6:1.2 7:2 13:.2 (gc)
put [grown:moonflowers] 0:.5 1:9 2:.4 3:40 5:0 6:1.2 7:2 (dry)
put 'trees in bloom' [grown:cherry in bloom] 0:.6 1:17 2:.4 3:26 5:4 6:.8 7:1.5 10:1.1 11:.9 12:1.05 13:.2 (ga)
put 'trees in bloom' [grown:cherry in bloom] 0:.5 1:19 2:.4 3:26 5:4 6:.8 7:1.6 10:.72 11:.66 12:1.3 13:.2 (gb)
put 'reeds of light' [grown:glowing sea pens] 0:.6 1:7 2:.6 3:60 5:0 6:.8 7:1.8 (bank)
put 'on the water' [grown:water lilies] 0:.5 1:11 2:.6 3:90 4:2 5:1 6:1 7:2 15:0 16:3
put 'seeds of light' [grown:seed of light] 0:.6 1:15 2:.3 3:90 5:0 6:.5 7:1.6 8:-3 15:90
life 'specks of light' 0:10 1:60 2:1.4 3:.5 4:.4 5:#ffd89c 8:2
life 'more, blue' 0:10 1:40 2:1 3:.2 4:.3 5:#9ce8ff 8:6 (bank)
)" },
    // and what could be nearly anywhere, but for one tree. It opens at the height of one's eyes (EYES in scene.h), at the start of a path
    { "the way home", 55, 0, R"(
un=noise 'uneven' 1:64 2:5 3:.45 5:-1 6:1 7:9
mt=noise 'mountains' 0:1 1:128 2:6 3:.5 5:0 6:1 7:5
rim=formula 'all round the valley' [1 - (1 - smooth(118, 250, abs(mod(x, 512) - 256 + 9 * a))) * (1 - smooth(98, 12, mod(z, 512) + 7 * a)) * (1 - smooth(458, 510, mod(z, 512) + 7 * a))] (un)
lake=formula 'the lake' [smooth(1.16, .84, sqrt(((x - 256) / 84) * ((x - 256) / 84) + ((z - 236) / 44) * ((z - 236) / 44)) + .07 * a)] (un)
br=line 'the brook' 1:13 2:9 4:1 d:318,256,338,300,318,342,262,366,196,372,150,398,96,404
pond=spot 'the pond it ends in' 0:92 1:400 2:20 3:16
b1=line 'below one waterfall' 1:15 2:10 4:1 d:136,40,142,92,166,150,196,206
b2=line 'below the other' 1:13 2:9 4:1 d:384,40,376,96,350,158,320,206
wet1=math 'what is wet' 0:4 (br pond)
wet2=math 'and in the north' 0:4 (b1 b2)
land=formula 'the valley and its mountains' [3.4 + 1.1 * b + 7 * smooth(385, 452, mod(z, 512)) +9 * smooth(74, 26, sqrt((x - 256) * (x - 256) + (z - 128) * (z - 128))) + exp(1.25 * log(max(a, .0001))) * (82 + 11 * b + (55 + 85 * max(smooth(330, 60, mod(z, 512)), smooth(380, 505, mod(z, 512)))) * c)] (rim un mt)
crag=noise 'gullies' 0:1 1:64 2:5 3:.55 5:-1 6:1 7:14
land2=formula 'rough where it is steep' [a + 15 * b * c * smooth(.05, .4, b)] (land rim crag)
steps=formula 'two steps the rivers fall over' [mix(a, 3 + 85 * smooth(37, 33, z), smooth(0, 14, z) * smooth(110, 60, z) * max(smooth(17, 11, abs(x - 137)), smooth(16, 10, abs(x - 383))))] (land2)
wet=math 'all of the running water' 0:4 (wet1 wet2)
h0=formula 'water cut into it' [mix(a, -2.6, max(b, c))] (steps lake wet)
w=world 2:#5c7434 5:1 6:0 7:#2c6478 (h0)
lev=slope 'level enough' 0:1 1:22 2:38 (h0)
steep=slope 'too steep to grow on' 0:0 1:42 2:58 (h0)
dry=near 'off the water' 0:1 1:1.2 2:1 (w)
bank=near 'at the water' 1:4 2:3 (w)
low=formula 'the floor of it' [smooth(.10, .03, a)] (rim)
foot=formula 'where the woods are' [smooth(.02, .09, a) * smooth(.95, .70, a + .15 * b)] (rim un)
high=band 'above the trees' 0:118 1:2000 2:16 (h0)
patch=noise 'patches' 0:1 1:32 2:4 3:.5 5:0 6:1 7:21
wa=line 'along the path' 1:30 2:20 4:1 d:257,457,252,440,266,404,256,372,236,340,196,316,158,290,144,250
wb=line 'and on to the tree' 1:30 2:20 4:1 d:144,250,160,212,198,180,232,162
way=math 'along all of it' 0:4 (wa wb)
paint 'meadow' 0:#5c7834 3:#80883c 7:.5 8:2
paint 'under the trees' 0:#485430 3:#5c5434 7:.5 8:3 (foot)
paint 'stone' 0:#8c8e94 3:#a49e92 7:.5 8:4 (steep)
paint 'snow' 0:#dce4ec 3:#c4d0dc 7:.2 8:5 (high)
paint 'gravel at the water' 0:#8c8068 3:#6c6450 7:.5 8:6 (bank)
place 'the one thing that cannot be' [grown:the oldest tree] 0:256 1:126 2:20 4:-3 6:0 8:26
place 'a waterfall' [grown:waterfall] 0:137 1:34 2:180 4:0 6:3 8:6
place 'a waterfall' [grown:waterfall] 0:383 1:34 2:180 3:.99 4:0 6:3 8:6
place 'somebody is home' [grown:cottage] 0:206 1:298 2:-8 6:0 8:8
place 'its boat' [grown:rowing boat] 0:236 1:275 2:60 4:-.25 6:2 8:2
place 'an oak to stand under' [grown:spreading oak] 0:247.5 1:451 2:40 3:1.1 6:0 8:0
place 'a place to sit' [mesh:bench] 0:261 1:443 2:8 6:0 8:0 9:#94704c
place 'a gate of roses' [grown:rose arch] 0:206 1:309 2:-8 6:0 8:1
place 'by the door' [grown:hydrangea] 0:201 1:304 2:0 6:0 8:0
place 'by the door' [grown:hydrangea] 0:212 1:303 2:70 3:.9 6:0 8:0
place 'at the pond' [grown:spreading oak] 0:118 1:385 2:10 3:1.1 6:0 8:4
place 'over the lake' [grown:old cherry in bloom] 0:183 1:281 2:200 3:1 6:0 8:3
place 'by the brook' [grown:old cherry in bloom] 0:274 1:378 2:0 3:1.1 6:0 8:3
place 'by the house' [grown:old cherry in bloom] 0:220 1:299 2:90 3:.9 6:0 8:3
lane 'the path' [grown:footpath] 1:0 d:257,457,252,440,266,404,256,372,236,340,196,316,158,290,144,250
lane 'and on to the tree' [grown:footpath] 1:0 d:144,250,160,212,198,180,232,162
field=formula 'open meadow' [a * b * c] (low dry lev)
near_=math 'meadow by the path' 0:2 (field way)
hem=band 'its edges' 0:.55 1:2 2:.2 (way)
side=math 'grass at its edges' 0:2 (field hem)
fl1=formula 'where the poppies are' [a * smooth(.50, .62, b)] (field patch)
fl2=formula 'where the daisies are' [a * smooth(.50, .38, b)] (field patch)
wood=formula 'in the woods' [a * b * (1 - c)] (foot dry steep)
put 'grass' [grown:meadow grass] 0:1 1:3.34 2:0 3:34 5:0 6:.95 7:1.25 9:1 13:.2 14:3 (field)
put 'right beside it' [grown:grass at the wayside] 0:1 1:3.34 2:0 3:34 5:0 6:.9 7:1.4 9:1 13:.2 14:25 (side)
put 'and again' [grown:grass at the wayside] 0:1 1:3.34 2:0 3:34 5:0 6:.9 7:1.4 9:1 13:.2 14:26 (side)
put 'and between them' [grown:grass at the wayside] 0:1 1:3.34 2:0 3:34 5:0 6:.9 7:1.4 9:1 13:.2 14:27 (side)
put 'and a little taller' [grown:tall grass] 0:.3 1:3 2:.5 3:34 5:0 6:.5 7:.9 13:.25 14:23 (field)
put 'clover' [grown:clover] 0:1 1:1.5 2:0 3:30 5:0 6:.9 7:1.5 13:.2 14:24 (near_)
put [grown:field of poppies] 0:.75 1:3.6 2:.4 3:30 5:0 6:.8 7:1.25 13:.15 14:4 (fl1)
put [grown:field of daisies] 0:.85 1:3.4 2:.3 3:30 5:0 6:.8 7:1.2 13:.1 14:5 (fl2)
put [grown:buttercups] 0:.7 1:2.6 2:.4 3:30 5:0 6:.8 7:1.3 13:.15 14:6 (near_)
put [grown:field of cornflowers] 0:.45 1:4.2 2:.6 3:30 5:0 6:.7 7:1.1 13:.15 14:7 (near_)
put [grown:foxgloves] 0:.4 1:5.5 2:.6 3:36 5:0 6:.8 7:1.3 13:.2 14:8 (near_)
put 'along the water' [grown:cattails] 0:.5 1:5 2:.7 3:60 5:0 6:.7 7:1.1 14:9 (bank)
put 'along the water' [grown:irises] 0:.5 1:4 2:.6 3:60 4:1 5:0 6:.9 7:1.4 14:10 (bank)
put 'on the lake' [grown:white water lilies] 0:.5 1:9 2:.75 3:90 4:2 5:1 6:.8 7:1.4 14:11 15:0 16:3 (bank)
put 'in the woods' [grown:spreading oak] 0:.6 1:15 2:.3 3:40 5:4 6:.8 7:1.3 13:.2 14:12 (wood)
put 'in the woods' [grown:young oak] 0:.7 1:10 2:.3 3:44 5:3 6:.8 7:1.4 13:.25 14:13 (wood)
put 'in the woods' [grown:spruce] 0:.75 1:7.5 2:.4 3:52 5:2.5 6:.8 7:1.6 13:.2 14:14 (wood)
put 'under the trees' [grown:forest fern] 0:.4 1:5 2:.5 3:40 5:0 6:.8 7:1.5 13:.2 14:15 (wood)
put 'fallen from above' [grown:mossy boulder] 0:.25 1:19 2:.4 3:44 5:1.5 6:.4 7:1.3 13:.15 14:16 (wood)
put 'trees left standing' [grown:young oak] 0:.10 1:26 2:.3 3:20 5:4 6:.8 7:1.2 13:.15 14:17 (field)
)" },
