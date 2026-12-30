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
