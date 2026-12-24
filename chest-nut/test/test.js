// Only bundled into obj/test.html, never into the game. The scene comes from the #hash.
// The test browser's clock leaps ahead whenever the page has nothing to do, and waiting for pictures
// counts as nothing. So each tick costs it some real time until the game is up.
let busy = 0;
const hold = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);
ready.then(async ok => {
  clearInterval(hold);
  const scene = location.hash.slice(1), log = [], check = (n, c) => log.push((c ? 'ok   ' : 'FAIL ') + n);
  const click = t => document.querySelector(`[data-tab=${t}]`).click();
  const step = n => { for (let i = 0; i < n; i++) frame(0.016); };
  const total = () => S.bag.concat(G.map(g => g.it)).filter(i => i.t !== 'c').reduce((n, i) => n + i.n, 0);
  const tidy = bag => bag.every(i => { const b = blockers(bag, i, i.x, i.y); return b && !b.length; });
  const labelsOk = () => rows.every(r => r.every((g, i) => g.lab.x >= FL && g.lab.x + g.lab.w <= TX &&(!i || r[i - 1].lab.x + r[i - 1].lab.w <= g.lab.x)));
  const dress = () => { for (const s in SLOTS) S.gear[s] = makeGear(2 + Math.floor(Math.random() * 4), 12, BASES.filter(b => b.kind === SLOTS[s][1])[Math.floor(Math.random() * 2)].id); grown(); };
  const stuff = () => { for (const it of ITEMS) { S.found[it.id] = 1; stow(S.bag, { t: 'm', id: it.id, n: Math.ceil(60 / [1, 2, 4, 10, 40, 200][it.rar]) }); } for (const o of ORBS) stow(S.bag, { t: 'o', id: o.id, n: 4 }); };
  const at = (el, x, y) => { const r = el.getBoundingClientRect(); return { clientX: r.left + x, clientY: r.top + y, button: 0, bubbles: true, pointerId: 1 }; };
  S.mute = true;
  const post = /^fx\d+$/.test(scene) && Object.keys(FX_PRESETS)[scene.slice(2)];
  if (post) { fxPreset(post); if (scene === 'fx0') { devGo('post'); toggleDev(true); } }
  const world = /^world\d$/.test(scene) && Object.keys(FX_WORLDS)[scene.slice(5)];
  if (world) { fxWorld(world); if (scene === 'world1') { devGo('post'); toggleDev(true); } }
  const cellar = homeNode(), noLists = () => { cellar.mobs = []; cellar.chests = []; WORLD.chests = {}; crowd(); };      // most tests want every monster and chest there is, and one thing in each chest
  if (scene === 'self' || scene === 'many') noLists();
  if (scene === 'zonego') travel('bog', true);
  if (/^map_/.test(scene)) goMap(scene.slice(4));
  if (scene === 'board') {                              // the layout plan: one layout at every screen size, made of the lay pictures of the build before
    const pic = (name, w, h, big, small) => `<figure style="margin:0"><img src="shots/${name}.jpg" style="display:block;width:${w}px;height:${h}px;outline:2px solid #6f4b2b"><figcaption style="padding-top:12px;font-size:28px;line-height:32px;color:#edf5f4">${big}<br><span style="font-size:22px;color:#d3b56a">${small}</span></figcaption></figure>`;
    const row = (...p) => `<div style="display:flex;justify-content:space-between;align-items:flex-end">${p.join('')}</div>`;
    const d = document.createElement('div'); d.style.cssText = 'position:fixed;inset:0;z-index:99;background:#161314;padding:36px 50px;display:flex;flex-direction:column;justify-content:space-between';
    d.innerHTML = row(pic('lay', 320, 180, '720p', 'x1, small art'), pic('lay', 480, 270, '1080p', 'x1.5, big art'), pic('lay', 640, 360, '1440p', 'x2, small art doubled'), pic('lay', 960, 540, '4K', 'x3, big art doubled'))
      + row(pic('laywin', 1080, 540, 'Browser with its bars', 'less height: shorter columns, tighter gaps'), pic('laywide', 1290, 540, 'Ultrawide', 'more width: only the floor grows'));
    document.body.append(d); await Promise.all([...d.querySelectorAll('img')].map(i => i.decode().catch(() => 0)));
  }
  if (/^(map|zone|loot|lay)/.test(scene) ||post || world || ['many','huge', 'few', 'framed', 'framedlow', 'thin','wide', 'uhd', 'uhd150', 'tip', 'hover', 'fonts', 'hd', 'hdlow', 'hdmid', 'hdtip'].includes(scene)) {
    if (/^framed/.test(scene)) $('frame720').click();
    S.wait = scene === 'huge' ? 900 : 539; S.gold = 11; S.lvl = 12; dress(); stuff();
    for (let i = 0; i < 5; i++) stow(S.bag, makeGear(i, 12));
    const n = { many: 160, huge: 560, few: 22, wide: 220, tip: 22, fonts: 90 }[scene] || 40;
    for (let i = 0; i < n; i++) { popAny(); step(1); }
    step(60); $('toasts').innerHTML = ''; $('away').classList.remove('on');
    if (scene === 'tip' || scene === 'hdtip') { const it = makeGear(4, 20, 'cone'); S.bag.push(Object.assign(it, { x: 9, y: 6 })); showTip(it, innerWidth - 60, 640, 'Right click: wear', true); }
    if (scene === 'hover') {                          // a label, some buttons and a crafting thing under the mouse, points to spend
      labelAt = () => rows.flat().filter(g => rarOf(g.it) < 4).sort((a, b) => a.lab.y - b.lab.y)[0]; S.pts = 3; dirty = true; step(1);
      for (const b of [$('filter'), $('headBtn'), document.querySelector('.attr button')]) { b.style.setProperty('--edge', b.id === 'filter' ? 'var(--rimhot)' : 'var(--weehot)'); b.style.color = '#ffffff'; }
      showTip(S.bag.find(i => i.t === 'm'), innerWidth - 330, 560, 'Right click: use');
    }
  }
  if (scene === 'zonemap' || scene === 'zonelow') { for (const z of ['woods', 'graves', 'jail']) travel(z, true); $('away').classList.remove('on'); openAtlas(); hintAtlas('temple'); }
  if (scene === 'zonenew') { openAtlas(); hintAtlas('woods'); }
  if (scene === 'zonedev') { WD.node = 'temple'; devGo('world'); toggleDev(true); }
  if (/^loot/.test(scene)) { WD.look = scene === 'lootdev' ? '_strongbox' : '_geode'; WD.set = scene === 'lootdev' ? 'armory' : 'gems'; WD.group = scene === 'lootdev' ? 'Anything' : 'Gems'; devGo('loot'); toggleDev(true); if (scene === 'lootlow') setTimeout(() => { lootPage.querySelector('.main').scrollTop = 1e5; }); }
  if (scene === 'hoverbig') { devGo('hover'); toggleDev(true); devEl.style.cssText = 'top:0;left:0;zoom:2;max-height:none'; }
  if (scene === 'hoverdev' || scene === 'hoverbag') {   // the Hover tab, and an item in the bag with its marker and description
    dress(); stuff(); const it = makeGear(4, 20, 'cone'); S.bag.push(Object.assign(it, { x: 8, y: 5 })); showBag();
    const r = $('bag').getBoundingClientRect(); $('bag').dispatchEvent(new PointerEvent('pointermove', { clientX: r.left + 8.5 * cell, clientY: r.top + 5.5 * cell, bubbles: true }));
    if (scene === 'hoverdev') { devGo('hover'); toggleDev(true); }
  }
  if (/^bag/.test(scene)) {                            // a tab of the bag, full of things
    const wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10), of = pickable.map(fromPick).filter(it => tabOf(it) === scene.slice(3));
    dress(); if (scene === 'baggear') ['ring1', 'ring4', 'ring6', 'ring9'].forEach((s, i) => { S.gear[s] = of.filter(it => it.id.startsWith('l_amulet_'))[i * 5]; }); stuff(); for (let i = 0; i < 46; i++) stow(S.bag, of[Math.floor(i * of.length / 46)]); for (const it of S.bag) artOf(it);
    await Promise.all(Object.values(pics).map(i => i.decode())); clearInterval(wait); openTab(scene.slice(3)); showBag();
    if (scene !== 'baggear') { const r = $('bag').getBoundingClientRect(); $('bag').dispatchEvent(new PointerEvent('pointermove', { clientX: r.left + 3.5 * cell, clientY: r.top + 1.5 * cell, bubbles: true })); }
  }
  if (scene === 'order') {                            // the loot without its labels, some of it around the crates
    S.wait = 539; for (let i = 0; i < 45; i++) { popAny(); step(1); } step(80);
    props.filter(p => p.solid).forEach((p, i) => { for (const [dx, dy] of [[-0.5, -p.im.height * 0.7], [0.6, -p.im.height * 0.5], [0.2, p.fr / 2 + 6]]) { lay(makeGear(i % 4, 9), 0, 0, true); const g = G[G.length - 1]; g.x = (p.x + dx * p.r - FL) / FW; g.y = (p.y + dy) / H; } });
    $('toasts').innerHTML = ''; fxWorld('As is'); $('names').click();
  }
  if (scene === 'air') {S.wait = 539; for (let i = 0; i < 40; i++) { popAny(); step(2); } requestAnimationFrame = () => 0; }
  if (scene === 'peen' || scene === 'hdpeen') { S.lvl = 9; stuff(); S.cm = S.top = 700; S.tower = ['pan', 'bou', 'tot', 'col', 'pyr', 'pil', 'obe', 'jud', 'lav', 'cin', 'moo', 'tab', 'pai', 'nut', 'pan', 'bou', 'tot', 'pyr']; click('peen'); step(5); drawTower(1); }
  if (scene === 'brags') { S.popped = 1234; checkBrags(); click('brags'); }
  if (scene === 'card') { S.cm = 72000; S.lvl = 31; S.popped = 4210; S.maxWait = 539; dress();
    const c = drawCard(); c.style.cssText = 'position:fixed;left:0;top:0;z-index:9'; document.body.append(c); }
  if (scene === 'fonts') { await choose(fontList.find(f => f.id === DEFAULT_FONT)); toggleDev(true); devList.scrollTop = 0; step(20); }
  if (scene === 'fits') {
    // every font, at every tab: does any text spill out of its box? Frames reach past their box on purpose, so they are off here.
    document.head.insertAdjacentHTML('beforeend', '<style>*::before, *::after { display: none !important; }</style>');
    const was = DEV.font;
    for (let i = 0; i < 60; i++) { popAny(); step(1); } step(60);
    for (const f of fontList.filter(f => !f.bad)) {
      await useFont(f); step(2);
      const bad = new Set();
      for (const t of document.querySelector('nav').hidden ? ['hero'] : ['hero', 'peen', 'brags']) {
        click(t); bagDirty = dirty = true; showUI(1e9);
        for (const e of document.querySelectorAll('button, .attr, #sheet, #stats, .pane, #shelf, #right h2, header, #who, .slot span')) {
          if (e.closest('#dev') || !e.offsetParent) continue;
          if (e.scrollWidth > e.clientWidth + 1) bad.add(e.id || e.className || e.textContent.slice(0, 16));
        }
      }
      let over = 0;
      for (const r of rows) for (let i = 1; i < r.length; i++) if (r[i].lab.x < r[i - 1].lab.x + r[i - 1].lab.w) over++;
      log.push(`${bad.size || over ? 'FAIL ' : 'ok   '}fits: ${f.name}${bad.size ? ' spills: ' + [...bad].join(' | ') : ''}${over ? ' label overlaps ' + over : ''}`);
    }
    DEV.font = was;
    const pre = document.createElement('pre'); pre.style.cssText = 'position:fixed;inset:0;z-index:20;background:#111;color:#eee;columns:3;font:13px/18px Consolas;white-space:pre-wrap;text-transform:none;padding:10px';
    pre.textContent = log.join('\n'); document.body.append(pre);
  }
  if (scene === 'sheet') {
    const d = document.createElement('div');
    d.style.cssText = 'position:fixed;inset:0;z-index:9;background:#14100c;color:#ffeccb;padding:10px 20px;columns:3;letter-spacing:0';
    for (const f of fontList) {
      const p = document.createElement('div'); p.style.cssText = 'break-inside:avoid;margin-bottom:12px';
      p.innerHTML = `<small style="font:12px system-ui;color:#999"></small><div style="font:${14.4 / f.cap}px/28px ${f.fam},monospace">Greedy Oven Mitts of Homework +12% (539)<br><span style="font-variant-caps:small-caps">Shard of Extra: Small Caps 0123456789</span><br><span style="font-size:${9 / f.cap}px;line-height:18px">Legendary traffic cone, 1% better drops each</span></div>`;
      p.firstChild.textContent = `${f.id} / ${f.name} / ${f.from} ${f.missing ? 'missing ' + f.missing : ''}`; d.append(p);
    }
    document.body.append(d);
  }
  if (/^items/.test(scene)) {                           // items: everything from the top; items2 to 10: some groups in full
    devGo('items'); toggleDev(true); pickPage.querySelector('[data-pick]').click();
    const wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);
    await Promise.all([...pickPage.querySelectorAll('img')].map(i => i.decode())); clearInterval(wait);
    const some = { items2: 'dagger sword bigsword', items3: 'ring amulet belt mat', items4: 'helmet shoes', items5: 'smallshield largeshield', items6: 'food spice dust organic', items7: 'ingot scrap mech craft', items8: 'body monster', items9: 'leather metal', items11: 'robe', items12: 'cube', items13: 'doll', items14: 'dagger sword', items15: 'skull', items10: 'gem jewel card scroll book' }[scene];
    if (/^items1[1-5]$/.test(scene)) pickPage.querySelector('[data-big="3"]').click();
    if (some) { devEl.style.cssText = 'top:0;left:0;width:1000px;max-height:none'; for (const e of pickPage.querySelectorAll('[data-group]')) e.hidden = !some.split(' ').includes(e.dataset.group); }
  }
  if (/^chests/.test(scene)) {                          // the chest viewer, chests2: all of them at triple size
    devGo('chests'); toggleDev(true);
    if (scene === 'chests2') { rackPage.querySelector('[data-big="3"]').click(); devEl.style.cssText = 'top:0;left:0;width:1200px;max-height:none'; }
  }
  if (/^maps/.test(scene)) {                            // the Maps tab, maps2: all of them
    goMap('swamp'); devGo('maps'); toggleDev(true);
    if (scene === 'maps') { notes = { p_swamp_boat: 'more holes, some moss', t_floor_swamp: 'less algae' }; openNote('p_swamp_boat'); } else { mapPage.querySelector('[data-map=""]').click(); devEl.style.cssText = 'top:0;left:0;width:1200px;max-height:none'; }
  }
  if (/^ui/.test(scene)) {                             // the UI tab, ui2: all of it
    devGo('ui'); toggleDev(true);
    if (scene === 'ui') { notes = { 'ui:Bag': 'cells a bit darker', 'mob_lich': 'crown bigger' }; openNote('ui:Bag'); } else devEl.style.cssText = 'top:0;left:0;width:1000px;max-height:none';
  }
  if (scene === 'notes') {                              // a note between the item cells
    devGo('items'); toggleDev(true); const wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);
    await Promise.all([...pickPage.querySelectorAll('img')].map(i => i.decode())); clearInterval(wait);
    notes = { [pickable.filter(k => k.startsWith('l_helmet_'))[2]]: 'horns longer', l_helmet_dragon: 'more teeth' }; openNote('l_helmet_dragon');
  }
  if (scene === 'changes') {                           // before and after of everything that was drawn again. The old pictures are kept in obj/before by tools/render.py
    const list = `helmet: executioner_hood iron_mask stag_antlers plague_doctor dragon; shoes: mossy_stone vampire_court; smallshield: winged_leather rawhide_drum; largeshield: stained_glass feathered_wing; robe: fire_mage storm_caller; sword: black_rune vampire; dagger: cult_ritual; cube: heart_casket;
      ring: spider bat; amulet: rune_stone bat spider thunderbolt; mat: dragon_scales glass_shards spider_legs claws lead_plates steel_bars flint; ingot: iron_pyramid dark_metal_bars star_metal; craft: basalt_block black_wool window_glass blank_paper; scrap: ripped_rag broken_plate old_boot; body: beard guts_bucket handful_of_teeth; monster: giant_spider_fangs dragon_tongue gargoyle_chip;
      mob: stag fly roach mosquito ladybug firefly antlion spider angler`;
    const all = list.split(';').flatMap(l => { const [g, n] = l.split(':'); return n.trim().split(/\s+/).map(x => g.trim() === 'mob' ? 'mob_' + x : `l_${g.trim()}_${x}`); });
    const d = document.createElement('div'); d.style.cssText = 'position:fixed;inset:0;z-index:20;background:#2b2223;padding:10px;display:flex;flex-wrap:wrap;gap:10px;align-content:flex-start;letter-spacing:0;text-transform:none';
    d.innerHTML = all.map(k => `<div style="background:#120f10;padding:6px 8px;text-align:center;font:13px system-ui;color:#d8c8b0"><div style="display:flex;gap:10px;align-items:center;justify-content:center"><img src="before/${k}.png"><span style="color:#e8b450">&rarr;</span><img src="../art/${k}.png"></div>${k.replace(/^l_[a-z]+_|^mob_/, '').replace(/_/g, ' ')}</div>`).join('');
    document.body.append(d); const wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);
    await Promise.all([...d.querySelectorAll('img')].map(i => i.decode().then(() => { i.style.cssText = `image-rendering:pixelated;width:${i.naturalWidth * 2}px`; }, () => i.remove()))); clearInterval(wait);
  }
  if (/^mobs/.test(scene)) {                            // the monster viewer, mobs2: all of them at triple size
    devGo('mobs'); toggleDev(true);
    if (scene === 'mobs') { notes = { mob_ghoul: 'longer arms', mob_lich: 'crown a bit bigger, eyes less bright' }; openNote('mob_lich'); }
    if (scene !== 'mobs') denPage.querySelector(`[data-kind="${{ mobs2: 'Skeletons', mobs4: 'Insects', mobs5: 'Plants' }[scene] || ''}"]`).click();
    if (scene !== 'mobs') { denPage.querySelector('[data-big="3"]').click(); devEl.style.cssText = 'top:0;left:0;width:1500px;max-height:none'; }
  }
  if (scene === 'many') { const hurt = () => { for (const m of dens) if (m.pal === BOSS) m.hp = 4; requestAnimationFrame(hurt); }; hurt(); }          // the boss, cracked open, also if the column is filled again
  if (scene === 'pull') {                           // dev items in the bag, worn, on the ground and one on the cursor
    devGo('items'); toggleDev(true);
    const of = (g, i) => fromPick(pickable.filter(k => k.startsWith(`l_${g}_`))[i]), wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);
    for (const [s, g] of [['weapon', 'bigsword'], ['off', 'smallshield'], ['head', 'helmet'],['body', 'metal'], ['ring1', 'ring'], ['feet', 'shoes'], ['belt', 'belt']]) S.gear[s] = of(g, 7);
    for (const g of ['robe', 'book', 'sword', 'dagger', 'largeshield', 'gem', 'jewel', 'card', 'scroll', 'skull', 'vial', 'food', 'monster']) stow(S.bag, of(g, 5));
    for (const g of ['robe', 'helmet', 'book', 'skull', 'vial']) lay(of(g, 9), 0, 0, true);
    for (const g of G) artOf(g.it);
    showBag(); showHero();
    await Promise.all([...Object.values(pics), ...pickPage.querySelectorAll('img')].map(i => i.decode())); clearInterval(wait);
    step(30); showHero(); held = pulled = of('leather', 4); moveHeld({ clientX: 640, clientY: 420 });
  }
  if (/^drop/.test(scene)) {                       // carrying an item over the bag: the frame where it would land. The extra frames are copies, to see them in every size
    const of = (g, i) => fromPick(pickable.filter(k => k.startsWith(`l_${g}_`))[i]), wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);
    S.bag = []; for (const g of ['robe', 'dagger', 'dagger', 'smallshield', 'ring']) stow(S.bag, of(g, 5));
    const carry = (it, x, y) => { held = it; const r = $('bag').getBoundingClientRect(), [w, h] = sizeOf(it); lastMove = { clientX: r.left + (x + w / 2) * cell, clientY: r.top + (y + h / 2) * cell, target: $('bag') }; artOf(it); moveHeld(lastMove); return $('ghost'); };
    const show = () => {
    const more = []; for (const [g, x, y] of [['ring', 7, 0], ['belt', 9, 0], ['bigsword', 10, 2], ['dagger', 8, 3], ['helmet', 5, 5]]) { const c = carry(of(g, 3), x, y).cloneNode(); c.id = 'ghost'; more.push(c); if (g !== 'bigsword') { const n = c.cloneNode(); n.className = 'no'; n.style.top = parseFloat(c.style.top) + (g === 'helmet' ? 2.5 : 1.25) * cell + 'px'; if (g === 'dagger') n.style.left = 9.25 * cell + 'px', n.style.top = c.style.top; more.push(n); } }
    $('ghost').remove(); held = of('leather', 4); showBag(); carry(held, scene === 'dropno' ? 0 : 3, scene === 'dropno' ? 2 : 1);
    for (const c of document.querySelectorAll('#stash > #ghost')) c.remove();
    if (scene === 'drops') $('stash').append(more[0].cloneNode(), ...more);      // next to the bag, which is filled again now and then. The game takes the first one for its own
    };
    show(); await Promise.all(Object.values(pics).map(i => i.decode())); clearInterval(wait); setTimeout(show, 600);      // the windows have their final size by then
  }
  if (scene === 'heads' || scene === 'fit') {          // every helmet on its head, and the tab that sets them
    const wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10), ids = headIds();
    for (const id of ids) { artOf({ t: 'g', id }); pic(wornName(id)); }
    await Promise.all(Object.values(pics).map(i => i.decode())); clearInterval(wait);
    if (scene === 'heads') {
      const d = document.createElement('div'); d.style.cssText = 'position:fixed;inset:0;z-index:20;background:#2b2223;padding:8px;display:flex;flex-wrap:wrap;gap:8px;align-content:flex-start';
      for (const id of ids) { const c = blank(136, 168); drawHero(c.getContext('2d'), { head: { t: 'g', id } }); d.append(c); }
      document.body.append(d);
    } else {
      S.gear.head = fromPick('l_helmet_crown'); $('headBtn').click(); await new Promise(r => setTimeout(r, 50));
      ED.mode = 'hide'; ED.size = 7; ED.drag = { hide: 1 }; brushHead([5, 38], [18, 44]); ED.drag = null; ED.at = [18, 44]; showHero();
    }
  }
  if (/^worn\d/.test(scene)) {           // everything that can be worn, on you: armor, then weapons, then off hands
    const wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10), kind = { worn1: 'body', worn2: 'weapon', worn3: 'off' }[scene], ids = Object.keys(BASE).filter(id => BASE[id].kind === kind);
    for (const id of ids) pic(wornName(id));
    await Promise.all(Object.values(pics).map(i => i.decode())); clearInterval(wait);
    const d = document.createElement('div'); d.style.cssText = 'position:fixed;inset:0;z-index:20;background:#2b2223;padding:8px;display:flex;flex-wrap:wrap;gap:8px;align-content:flex-start';
    for (const id of ids) { const c = blank(136, 168); drawHero(c.getContext('2d'), { [kind]: { t: 'g', id } }); d.append(c); }
    document.body.append(d);
  }
  if (scene === 'grips') {               // hilts close up, six times the size (the hands are just below the picture)
    const ids = ['plng', 'self', 'axe', 'bow', 'rod', 'shov', 'l_sword_viking', 'l_dagger_kris', 'l_bigsword_greatsword', 'l_sword_katana'], wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);
    for (const id of [...ids, 'l_metal_full_plate', 'l_robe_monk']) pic(wornName(id));
    await Promise.all(Object.values(pics).map(i => i.decode())); clearInterval(wait);
    const d = document.createElement('div'); d.style.cssText = 'position:fixed;inset:0;z-index:20;background:#2b2223;padding:8px;display:flex;flex-wrap:wrap;gap:8px;align-content:flex-start';
    ids.forEach((id, i) => { const c = blank(136, 168), v = blank(360, 480), g = v.getContext('2d'); drawHero(c.getContext('2d'), { weapon: { t: 'g', id }, ...(i % 3 ? { body: { t: 'g', id: i % 3 > 1 ? 'l_robe_monk' : 'l_metal_full_plate' } } : {}) }); g.imageSmoothingEnabled = false; g.drawImage(c, 0, 88, 60, 80, 0, 0, 360, 480); d.append(v); });
    document.body.append(d);
  }
  if (scene === 'slots') { dress(); stuff(); SL.sel = 'ring4'; devGo('slots'); toggleDev(true); showBag(); step(5); }
  if (scene === 'gear') {
    const d = document.createElement('div');
    d.style.cssText = 'position:fixed;inset:0;z-index:9;background:#2b2223;padding:10px;display:flex;flex-wrap:wrap;gap:14px;align-items:center;align-content:flex-start';
    const all = BASES.map(b => ({ t: 'g', id: b.id })).concat(ORBS.map(o => ({ t: 'o', id: o.id })), ITEMS.map(i => ({ t: 'm', id: i.id })), { t: 'c' });
    d.innerHTML = all.map(i => `<img src="${artOf(i).url}">`).join(''); document.body.append(d);
  }
  bagDirty = dirty = true; showUI(1e9);
  if (scene === 'self') {
    check('fonts unpack', ok && FONT_FILES.length && fontList.length === FONT_FILES.length && document.fonts.check('24px Game'));
    check('starts in Optimus Princeps', gameFace.pick.name === 'OptimusPrincepsSemiBold' && !gameFace.pick.missing);
    {
      const known = new Set(PALETTE), odd = new Set(), scan = (what, c) => {
        const d = c.getContext('2d').getImageData(0, 0, c.width, c.height).data;
        for (let i = 0; i < d.length; i += 4) if (d[i + 3]) { const h = '#' + [d[i], d[i + 1], d[i + 2]].map(v => v.toString(16).padStart(2, '0')).join(''); if (d[i + 3] < 255 || !known.has(h)) odd.add(what + ' ' + h); }
      };
      const extra = {}, wait = setInterval(() => { for (let i = 0; i < 1.5e7; i++) busy = (busy * 31 + i) | 0; }, 10);      // the dev items, which the game itself doesn't load
      await Promise.all(Object.keys(FILES).filter(isLate).map(k => { extra[k] = new Image(); extra[k].src = url(k); return extra[k].decode(); })); clearInterval(wait);
      fxWorld('As is'); scan('ground', back); fxWorld('Darker');      // as painted; the sliders may darken it to anything
      for (const k in FILES) { const p = extra[k] || pic(k), c = blank(p.width, p.height); c.getContext('2d').drawImage(p, 0, 0); scan(k, c); }
      PIECES.forEach(p => ['shelf', 'items'].forEach(k => scan(p.id, segment(p.id, k))));
      drawHero($('body').getContext('2d'), S.gear); scan('portrait', $('body')); drawTower(0); scan('tower', sky);
      { const bare = Object.keys(BASE).filter(id => /^(body|head|weapon|off)$/.test(BASE[id].kind) && !FILES[wornName(id)]); check('everything you can wear has a picture on you' + (bare.length ? ': not ' + bare.slice(0, 8).join(', ') : ''), !bare.length); }
      check('all art is on the palette' + (odd.size ? ': ' + [...odd].slice(0, 8).join(', ') : ''), !odd.size);
    }
    for (const f of fontList) log.push(`     ${f.bad ? 'BROKEN ' : ''}${f.id} = ${f.name}, capitals ${f.cap.toFixed(2)}${f.missing ? ', missing ' + f.missing : ''}`);
    { const start = DEV.font, one = fontList[fontList.length - 1]; await choose(one); check('picking a font sticks', gameFace.pick === one && JSON.parse(localStorage.getItem(DEV_KEY)).font === one.id); await choose(fontList.find(f => f.id === start) || fontList[0]); }
    {
      // post effects lie over everything but the dev panel: text, items and art all have to be below them, whatever they are inside of
      const lay = +getComputedStyle(fxLayer.lens).zIndex; check('the dev panel stays above post effects', lay > 0 && +getComputedStyle($('dev')).zIndex > lay);
      const zOf = (e, pseudo) => { let z = 0; const s = getComputedStyle(e, pseudo); if (s.position !== 'static' && s.zIndex !== 'auto') z = +s.zIndex; for (let p = pseudo ? e : e.parentElement; p && p !== document.body; p = p.parentElement) { const q = getComputedStyle(p); if ((q.position !== 'static' && q.zIndex !== 'auto') || q.transform !== 'none' || q.opacity !== '1' || q.filter !== 'none' || q.isolation === 'isolate') z = q.zIndex === 'auto' ? 0 : +q.zIndex; } return z; };
      const saved = [S.gear, S.bag]; S.gear = {}; S.bag = []; for (const s in SLOTS) S.gear[s] = makeGear(1, 1, BASES.find(b => b.kind === SLOTS[s][1]).id); stow(S.bag, { t: 'm', id: 'fork', n: 3 }); openTab('mats'); showBag();
      const low = new Set(), walk = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
      while (walk.nextNode()) { const e = walk.currentNode.parentElement; if (walk.currentNode.data.trim() && !e.closest('script, style, #dev') && zOf(e) > lay) low.add(e.id || e.className || e.tagName); }
      for (const e of document.querySelectorAll('#bag img, .slot img, .piece img, #coinPic, #field, #tower, #worn, #held, #tip, #away, #toasts')) if (zOf(e) >= lay) low.add(e.id || 'item');
      check('post effects reach all text and items' + (low.size ? ': ' + [...low] : ''), !low.size && document.querySelectorAll('.slot img').length === Object.keys(SLOTS).length);
      const high = [['#ground'], ['#sky'], ['#body'], ['#skull'], ['#crest'], ['#maw'], ['aside', '::after'], ['#left', '::before'], ['header', '::after'], ['#stash', '::before'], ['#bag', '::after'], ['.slot', '::before'], ['.slot', '::after']].filter(([q, p]) => zOf(document.querySelector(q), p) >= lay).map(p => p.join(''));
      for (const b of document.querySelectorAll('header button, main button')) if (zOf(b, '::before') >= lay) high.push('button ' + (b.id || b.textContent));
      check('post effects reach all the interface art' + (high.length ? ': ' + high : ''), !high.length);
      [S.gear, S.bag] = saved; openTab('gear'); showBag();
    }
    {
      const on = () => Object.values(fxLayer).filter(d => !d.hidden).length, hit = () => { const r = $('popAll').getBoundingClientRect(); return document.elementFromPoint(r.left + 20, r.top + 20) === $('popAll'); };
      const shown = Object.keys(fxLayer).filter(n => !fxLayer[n].hidden).join(' '), says = k => fxPage.querySelector(`[data-fx=${k}]`).nextElementSibling.textContent;
      check(`the game starts with the default look (${shown})`, shown === 'color dither steps scan' && FX_SET.every(([k]) => FX[k] === FX_START[k]) && says('contrast') === '120%' && says('dither') === '50%' && says('scan') === '10%' && says('scansize') === '2px' && says('dmove') === '1/s' && FX_DITHERS[FX.dpat][0] === 'Bayer 2x2' && hit());
      check('and with the darker world', fxPage.querySelector('[data-fxw=Darker]').getAttribute('aria-pressed') === 'true'); fxWorld('As is');
      fxPreset('Off'); check('Off is really off', on() === 0 && !fxClock);
      const turn = (k, v) => { const i = fxPage.querySelector(`[data-fx=${k}]`); i.value = v; i.dispatchEvent(new Event('input', { bubbles: true })); return i; };
      const dead = FX_SET.filter(([k, , rest, lo, hi]) => !/^w|size|cut|tintc|dpat|dsplit|dmove/.test(k) && (turn(k, hi), !on() || (turn(k, rest), on()))).map(f => f[0]);
      check('every post slider does something and goes away again' + (dead.length ? ': ' + dead : ''), !dead.length);
      const known = new Set(Object.keys(FX_REST)), odd = Object.entries(FX_PRESETS).filter(([n, p]) => { fxPreset(n); return Object.keys(p).some(k => !known.has(k)) || !hit() || (n !== 'Off') !== on() > 0; }).map(p => p[0]);
      check('post presets work and let clicks through' + (odd.length ? ': ' + odd : ''), !odd.length);
      {
        const flat = FX_DITHERS.filter((d, p) => { const r = [...fxRanks(p)].sort((a, b) => a - b); return r.some((v, i) => Math.abs(v - (i + 0.5) / r.length) > 1e-4); }).map(d => d[0]);
        check(`${FX_DITHERS.length} dither patterns, all even, no two alike` + (flat.length ? ': ' + flat : ''), !flat.length && new Set(FX_DITHERS.map((d, p) => fxTile(p, 0))).size === FX_DITHERS.length);
        const lum = h => 0.3 * parseInt(h.slice(1, 3), 16) + 0.59 * parseInt(h.slice(3, 5), 16) + 0.11 * parseInt(h.slice(5), 16);
        check('color sets go from dark to light', FX_SETS.slice(1).every(s => s.slice(2).every((h, i) => lum(h) > lum(s[i + 1]))));
        fxPreset('Off'); turn('dither', 1); const looks = new Set(FX_DITHERS.map((d, p) => { turn('dpat', p); return fxLayer.dither.style.backgroundImage; })); turn('dmove', 5);
        check('picking a pattern changes it, shimmer runs the clock', looks.size === FX_DITHERS.length && (fxStill || fxClock > 0));
        fxPreset('Off'); check('and it all stops again', !fxClock && on() === 0);
      }
      {
        const bg = back.getContext('2d'), all = () => new Uint32Array(bg.getImageData(0, 0, W, H).data.buffer), same = (a, b) => a.every((v, i) => v === b[i]);
        const spine = new Uint32Array(bones.getContext('2d').getImageData(0, 0, W, H).data.buffer), plain = all(), sum = p => p.reduce((n, v, i) => spine[i] ? n : n + (v & 255) + (v >> 8 & 255) + (v >> 16 & 255), 0);
        const lazy = FX_WKEYS.filter(k => { if (k === 'wtintc') turn('wtint', 0.5); if (k === 'wvigsize') turn('wvig', 0.5); const a = all(), f = FX_SET.find(f => f[0] === k); turn(k, f[4]); const moved = !same(a, all()); fxWorld('As is'); return !moved || !same(plain, all()); });
        check('every world slider changes the ground and goes away again' + (lazy.length ? ': ' + lazy : ''), !lazy.length && on() === 0);
        const t = performance.now(); fxWorld('Night'); const ms = Math.round(performance.now() - t), dark = all();
        check(`the world gets darker on its own (to ${Math.round(sum(dark) / sum(plain) * 100)}%, ${ms} ms), the spines stay gold`, sum(dark) < sum(plain) * 0.7 && spine.every((v, i) => v >>> 24 !== 255 || dark[i] === v) && on() === 0);
        fxPreset('CGA'); const kept = same(dark, all()); fxPreset('Off'); fxPage.querySelector('[data-fxon]').click(); const hidden = same(plain, all()); fxPage.querySelector('[data-fxon]').click();
        check('other presets leave the world alone, compare shows it plain', kept && hidden && same(dark, all())); fxWorld('As is');
      }
      fxPreset('Dungeon'); check('post settings are saved', JSON.parse(localStorage.getItem(FX_KEY)).vig === FX_PRESETS.Dungeon.vig);
      fxPage.querySelector('[data-fxon]').click(); check('compare hides it all', on() === 0 && FX.vig > 0 && !fxClock);
      turn('hue', 40).dispatchEvent(new Event('dblclick', { bubbles: true })); turn('contrast', 2).dispatchEvent(new Event('dblclick', { bubbles: true })); check('double click puts a slider back to the default look', FX.hue === 0 && FX.contrast === 1.2);
      const right = el => { const e = new MouseEvent('contextmenu', { bubbles: true, cancelable: true, button: 2 }); el.dispatchEvent(e); return e.defaultPrevented; };
      right(turn('hue', 40).closest('label')); right(turn('contrast', 2)); turn('dpat', 5); right(fxPage.querySelector('[data-fx=dpat]')); check('right click does too, lists as well', FX.hue === 0 && FX.contrast === 1.2 && FX.dpat === FX_START.dpat);
      const old = DEV.space; DEV.space = 2; right(fontPage.querySelector('[data-k=space]')); check('and for the font settings', DEV.space === 0); DEV.space = old; applyDev(); saveDev();
      check('the browser menu never opens', [document.body, $('lvl'), $('body'), cv, $('coinPic'), devEl].every(right));
      check('font sliders ignore post sliders', !('hue' in DEV) && !('undefined' in DEV)); fxPreset('Off');
    }
    {
      const old = S.gear, look = gear => { S.gear = gear; showHero(); return $('worn').toDataURL(); }, hat = id => ({ head: makeGear(0, 1, id) });
      const hood = look({}), hats = BASES.filter(b => b.kind === 'head').map(b => look(hat(b.id))), off = look({});
      check('every helmet looks different, without one the skull is bare', hats.length === 4 && new Set([hood, ...hats]).size === 5 && off === hood);
      check('head changes from the full body picture get bigger with the skull', biggerHead('cone item 0,-18 skull 3,6 behind mask *') === 'cone item 0,-24 skull 4,8 behind mask *');
      const all = headIds(), round = headLine('x', { ix: -3, iy: 4, x: 5, y: -6, lay: 'front', mask: '12z5z01' });
      check(`every one of ${all.length} helmets has a head setting`, all.every(id => HEADS[id]) && Object.keys(HEADS).every(id => all.includes(id)) && headLine(...readHead(round)) === round);
      const m = new Uint8Array(HEAD_W * HEAD_H).map((_, i) => i % 97 < 40 || i > 1600 ? 1 : 0); check('head masks survive copying', openMask(packMask(m)).join() === m.join() && openMask('*').every(v => v) && packMask(openMask('-')) === '-');
      S.gear = hat('cone'); $('headBtn').click(); openHead();
      const to = (x, y, more) => { const r = headView.getBoundingClientRect(), k = r.width / VIEW; return { clientX: r.left + (x - VIEW_X) * k, clientY: r.top + y * k, pointerId: 1, bubbles: true, button: 0, ...more }; };
      const send = (type, ...a) => headView.dispatchEvent(new PointerEvent(type, to(...a))), was = headOf('cone'), press = q => headPage.querySelector(q).click(); headView.setPointerCapture = () => {};
      press('[data-mode=skull]'); send('pointerdown', 60, 60); send('pointermove', 64, 57); send('pointerup', 64, 57); const moved = headOf('cone');
      check('dragging moves the skull', ED.id === 'cone' && moved.x === was.x + 4 && moved.y === was.y - 3 && moved.ix === was.ix);
      press('[data-mode=item]'); send('pointerdown', 60, 60); send('pointermove', 60, 65); send('pointerup', 60, 65); check('and the helmet', headOf('cone').iy === was.iy + 5 && headOf('cone').x === moved.x);
      const right = q => headPage.querySelector(q).dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true, button: 2 }));
      right('canvas'); const mid = headOf('cone'); right('[data-mode=skull]'); check('right click puts back just the helmet, then the skull', mid.iy === was.iy && mid.x === moved.x && headLine('x', headOf('cone')) === headLine('x', was));
      press('[data-lay=front]'); right('[data-lay=front]'); check('and the layer', headOf('cone').lay === was.lay);
      press('[data-all="-"]'); press('[data-mode=hide]'); send('pointerdown', 66, 60); send('pointermove', 74, 60); send('pointerup', 74, 60); const cut = openMask(headOf('cone').mask).reduce((n, v) => n + v, 0);
      send('pointerdown', 66, 60, { button: 2 }); send('pointermove', 74, 60); send('pointerup', 74, 60); check(`the brush hides (${cut} pixels), the right button shows again`, cut >= 30 && cut <= 36 && headOf('cone').mask === '-');
      let text = ''; const real = window.prompt; Object.defineProperty(navigator, 'clipboard', { configurable: true, value: { writeText: t => { text = t; return Promise.resolve(); } } }); press('[data-one]');
      check('Copy gives place and mask', readHead(text.split('\n')[1])?.[0] === 'cone' && headLine('cone', headOf('cone')) === text.split('\n')[1]); delete navigator.clipboard; window.prompt = real;
      press('[data-fresh]'); check('reset brings the old fit back', headLine('x', headOf('cone')) === headLine('x', was)); $('headBtn').click(); check('the button closes it again', devEl.hidden); devGo('fonts');
      S.gear = old; showHero();
    }
    {
      const cells = [...pickPage.querySelectorAll('[data-pick]')], one = cells[3], size = pickable.filter(k => { const g = PICK_GROUPS.find(g => k.startsWith(`l_${g[0]}_`)), b = atob(FILES[k].slice(0, 44)), px = g && g[0] === 'bigsword' ? 36 : 32; return !g || b.charCodeAt(19) !== px * g[2] || b.charCodeAt(23) !== px * g[3]; });      // straight from the PNG header
      const none = !pickPage.querySelector('img[src]'); devGo('items'); check('the dev items only load when their tab is opened', none && !pickPage.querySelector('img:not([src])') && !Object.keys(pics).some(k => k.startsWith('l_'))); devGo('fonts');
      one.click(); const on = picks.size === 1 && one.getAttribute('aria-pressed') === 'true' && JSON.parse(localStorage.getItem(PICKS_KEY)).picks[0] === one.dataset.pick; one.click();
      check(`${pickable.length} items to pick from, all the size of their cells, no two alike` + (size.length ? ': ' + size : ''), pickable.length > 1000 && PICK_GROUPS.every(g => pickable.filter(k => k.startsWith(`l_${g[0]}_`)).length >= 8) && cells.length === pickable.length && !size.length && new Set(pickable.map(k => FILES[k])).size === pickable.length);
      check('picking an item sticks, picking it again undoes it', on && !picks.size);
      const press = g => { pickPage.querySelector(`[data-only="${g}"]`).click(); return [...pickPage.querySelectorAll('.cells')].filter(e => !e.hidden).map(e => e.dataset.group).join(); };
      check('one kind of item at a time, or all', press('robe') === 'robe' && press('') === PICK_GROUPS.map(g => g[0]).join());
      {
        const was = pickBig, bag = getComputedStyle($('bag'), '::after'), look = [];
        devGo('items'); for (const n of [1, 2, 3]) {
          pickPage.querySelector(`[data-big="${n}"]`).click();
          const c = getComputedStyle(pickPage.querySelector('[data-pick^=l_robe_]')), i = getComputedStyle(pickPage.querySelector('[data-pick^=l_robe_] img')), size = n === 1 || cell === 40 ? cell : 32;
          look.push(c.width === size * 2 * n + 'px' && i.width === 64 * n + 'px' && i.height === 96 * n + 'px' && (n > 1 || c.backgroundImage === bag.backgroundImage && c.backgroundSize.split(' ')[0] === bag.backgroundSize.split(' ')[0] && i.scale === (cell === 24 ? '0.75' : i.scale)));
        }
        pickPage.querySelector(`[data-big="${was}"]`).click(); check(`the dev panel's cells are the bag's cells (${look})`, look.every(Boolean));
        const wrong = [], seen = (page, big, kind) => { page.querySelector(`[data-big="${big}"]`).click(); for (const b of page.querySelectorAll('[data-look]')) { const p = pic(kind + b.dataset.look), i = b.firstChild; if (i.style.width !== p.width * big + 'px' || i.style.height !== p.height * big + 'px' || i.dataset.is !== kind + b.dataset.look) wrong.push(b.dataset.look); } };
        const [r, d] = [rackBig, denBig]; seen(rackPage, 1, box); seen(rackPage, 2, 'chest'); seen(denPage, 1, box === 'small' ? 'wee' : 'mob'); seen(denPage, 2, 'mob');
        rackPage.querySelector(`[data-big="${r}"]`).click(); denPage.querySelector(`[data-big="${d}"]`).click(); devGo('fonts');
        check('chests and monsters in the dev panel are the ones on the screen, never stretched' + (wrong.length ? ': ' + wrong : ''), !wrong.length);
      }
    }
    {
      check(`ten rings, no two slots touch${slotClash().map(p => ' ' + p.join('-'))}`, Object.values(SLOTS).filter(s => s[1] === 'ring').length === 10 && !slotClash().length && Object.values(SLOTS).every(s => s[2] >= 0 && s[3] >= 0 && s[2] + s[4] <= DOLL_W && s[3] + s[5] <= DOLL_H));
      const old = S.gear, mk = r => makeGear(r, 1, 'zipt'); S.gear = {}; for (const s in SLOTS) if (SLOTS[s][1] === 'ring') S.gear[s] = mk(s === 'ring6' ? 1 : 3);
      const full = slotFor(mk(2)); delete S.gear.ring9; check('a new ring goes in a free slot, or in place of the most common one', full === 'ring6' && slotFor(mk(2)) === 'ring9'); S.gear = { ring3: mk(2) };
      devGo('slots'); toggleDev(true); drawSlots();
      const go = (type, dx, dy, more) => { const r = $('doll').getBoundingClientRect(), h = SLOTS.ring3; return slotEls.ring3.dispatchEvent(new PointerEvent(type, { clientX: r.left + (h[2] + 0.5 + dx) * unit, clientY: r.top + (h[3] + 0.5 + dy) * unit, bubbles: true, cancelable: true, button: 0, buttons: 1, pointerId: 1, ...more })); };
      const press = q => slotPage.querySelector(q).click(), where = () => slotNow('ring3').join(), home = where();
      go('pointerdown', 0, 0); go('pointermove', 1.1, 0.7); go('pointerup', 1.1, 0.7, { buttons: 0 }); const r = slotEls.ring3.getBoundingClientRect(), d = $('doll').getBoundingClientRect();
      check(`a slot can be dragged, the ring stays in it (${where()})`, where() === '2,2.75' && Math.abs(r.left - d.left - 2 * unit - 4 - slotGap / 2) < 1 && Math.abs(r.top - d.top - 2.75 * unit - 4 - slotGap / 2) < 1 && S.gear.ring3 && !held && JSON.parse(localStorage.getItem(SLOTS_KEY)).moved.length === 1);
      dispatchEvent(new KeyboardEvent('keydown', { key: 'ArrowLeft' })); check('arrow keys nudge it', where() === '1.75,2.75'); press('[data-undo]'); press('[data-undo]');
      {
        const off = [], pull = (s, dx, dy) => { const b = slotEls[s].getBoundingClientRect(), p = (t, x, y, n) => slotEls[s].dispatchEvent(new PointerEvent(t, { clientX: b.left + b.width / 2 + x * unit, clientY: b.top + b.height / 2 + y * unit, bubbles: true, cancelable: true, button: 0, buttons: n, pointerId: 1 })); p('pointerdown', 0, 0, 1); p('pointermove', dx, dy, 1); p('pointerup', dx, dy, 0); };
        const lined = v => Math.abs(v / SL.snap - Math.round(v / SL.snap)) < 1e-6;
        for (const snap of ['0.25', '0.5', '1']) for (const s in SLOTS) for (const [dx, dy] of [[0.2, 0], [-0.2, 0], [0, 0.2], [0, 3], [9, 9]]) { press(`[data-snap="${snap}"]`); const [hx, hy] = slotHome(s); moveSlot(s, hx + 0.1, hy - 0.15); pull(s, dx, dy); if (!slotNow(s).every(lined)) off.push(`${s} ${slotNow(s)} at ${snap}`); press('[data-fresh]'); }
        SL.sel = 'ring8'; press('[data-snap="0.25"]'); moveSlot('ring8', 6, 4.8); dispatchEvent(new KeyboardEvent('keydown', { key: 'ArrowUp' })); const up = slotNow('ring8').join(); press('[data-snap="0.05"]'); press('[data-fresh]'); pull('ring8', 0.2, 0); const free = slotNow('ring8').join();
        check(`every slot lands on the grid, also those that start beside it (${up}, free ${free})` + (off.length ? ': ' + off.slice(0, 6) : ''), !off.length && up === '6,4.75' && free === '8.2,2');
        press('[data-fresh]'); ['ring1', 'ring2', 'ring3', 'ring4', 'ring5', 'ring6'].forEach((s, i) => moveSlot(s, i % 2, Math.floor(i / 2))); moveSlot('body', 2, 0);
        const outer = all => { const r = all.map(s => slotEls[s].getBoundingClientRect()); return [Math.max(...r.map(a => a.right)) - Math.min(...r.map(a => a.left)), Math.max(...r.map(a => a.bottom)) - Math.min(...r.map(a => a.top))].map(v => v.toFixed(1)).join(' x '); };
        check(`6 ring slots are as big as a body slot (${outer(['ring1', 'ring2', 'ring3', 'ring4', 'ring5', 'ring6'])}, ${outer(['body'])})`, outer(['ring1', 'ring2', 'ring3', 'ring4', 'ring5', 'ring6']) === outer(['body']));
        press('[data-fresh]'); moveSlot('head', 4.5, 0); loadSlots(); const kept = slotNow('head').join(), home = SLOTS.weapon[2]; SLOTS.weapon[2] = 0; loadSlots(); SLOTS.weapon[2] = home; const gone = !Object.keys(slotEdits).length && !localStorage.getItem(SLOTS_KEY);
        localStorage.setItem('chestnut.slots2', '[["head",4.5,0,4,0],["feet",6.75,3.25,6,3]]'); loadSlots(); drawSlots(); check('moved slots are kept, but not on another layout', kept === '4.5,0' && gone && !Object.keys(slotEdits).length && !slotClash().length);
        press('[data-fresh]'); press('[data-snap="0.25"]'); SL.undo = []; SL.sel = 'ring3';
      } check('undo', where() === home && !Object.keys(slotEdits).length);
      go('pointerdown', 0, 0); go('pointermove', 90, 90); go('pointerup', 90, 90, { buttons: 0 }); check('it cannot leave the doll', where() === '9,5');
      let text = ''; Object.defineProperty(navigator, 'clipboard', { configurable: true, value: { writeText: t => { text = t; return Promise.resolve(); } } }); press('[data-every]'); delete navigator.clipboard;
      check('Copy gives every slot', text.split('\n').length === Object.keys(SLOTS).length + 1 && text.includes('\nring3 9,5\n') && text.includes('\nweapon 2,0\n'));
      slotEls.ring3.dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true, button: 2, clientX: slotEls.ring3.getBoundingClientRect().left + 5, clientY: slotEls.ring3.getBoundingClientRect().top + 5 })); check('right click puts it back and leaves the ring on', where() === home && S.gear.ring3);
      toggleDev(false); drawSlots(); go('pointerdown', 0, 0); check('with the panel closed the ring comes off as usual', held && !S.gear.ring3 && !$('doll').classList.contains('moving'));
      held = null; dragFrom = null; S.gear = old; devGo('fonts'); grown(); showBag(); showHero();
    }
    check('30 trinkets, no two look alike', ITEMS.length === 30 && new Set(ITEMS.map(i => FILES['i_' + i.id])).size === 30);
    check('gear fits its cells', BASES.every(b => { const a = artOf({ t: 'g', id: b.id }).img; return a.width === b.w * 32 && a.height === b.h * 32; }));
    check('every trinket is used by a piece', ITEMS.every(i => PIECES.some(p => p.cost[i.id])));
    check('every slot has gear', Object.values(SLOTS).every(s => BASES.some(b => b.kind === s[1] && b.w <= s[4] && b.h <= s[5])));
    check('starts with 100', S.wait === 100 && document.title.startsWith('(100)'));
    S.last -= 439 * CHEST_MS; tick();
    check('439 minutes makes (539)', S.wait === 539 && document.title.startsWith('(539)'));
    {
      const [g, m] = [S.gold, S.maxWait]; $('more').click(); showUI(performance.now());
      check(`+100 button adds 100 (${m} to ${S.maxWait}, ${$('num').textContent}, ${document.title}, saved ${JSON.parse(store.get(KEY)).wait})`, S.wait === 639 && document.title.startsWith('(639)') && $('num').textContent === '(639)' && S.maxWait === 639 && JSON.parse(store.get(KEY)).wait === 639);
      S.wait = 539; S.gold = g; S.maxWait = m;
      const skull = $('maw').getBoundingClientRect(), bar = document.querySelector('header').getBoundingClientRect(), hit = [...document.querySelectorAll('header button, #popAll')].filter(e => { const a = e.getBoundingClientRect(); return e.offsetWidth && [skull, $('maw2').getBoundingClientRect()].some(k => k.width && a.right > k.left && a.left < k.right && a.bottom > k.top + 8 && a.top < k.bottom); }).map(e => e.id || e.tagName);
      check(`the skull rises ${Math.round(bar.bottom - skull.top)} px over the top bar and covers no text` + (hit.length ? ': ' + hit : ''), skull.top >= 0 && bar.bottom - skull.top > 20 && !hit.length);
      const orn = $('crest').getBoundingClientRect(), near = Math.min(...[...document.querySelectorAll('.slot')].map(e => e.getBoundingClientRect().top - 4)); check(`the inventory's skull ends ${Math.round(near - orn.bottom)} px above the slots`, near - orn.bottom >= 3 && Math.abs(orn.top - document.body.getBoundingClientRect().top) < 1);
      const r = [...document.querySelectorAll('#levers > *')].filter(e => e.offsetWidth).map(e => e.getBoundingClientRect());
      check(`header fits (${r.map(a => [a.left, a.right, a.top, a.bottom].map(Math.round).join()).join(' ')})`, r.every((a, i) => a.right <= document.body.offsetWidth && r.every((b, j) => j <= i || a.right <= b.left || b.right <= a.left || a.bottom <= b.top || b.bottom <= a.top)));
    }
    {
      const strip = (y, h) => ux.getImageData(Math.round(TX * dpr), Math.round(y * dpr), Math.floor((W - TX) * dpr), Math.floor(h * dpr)).data.join();
      const look = n => { S.wait = n; stack.length = bits.length = 0; for (let i = 0; i < 90; i++) frame(0.03); return [strip(0, mouth), strip(mouth, 60)]; };
      const none = look(0), full = look(539);
      check(`chests only show below the skull's teeth (line at ${mouth})`, mouth > 40 && mouth < big('maw').height - LIFT && none[0] === full[0] && none[1] !== full[1]);
    }
    {
      const odd = CHEST_LOOKS.filter(l => [['chest', 'chest0'], ['small', 'small0']].some(([k, o]) => { const p = pic(k + l), q = pic(o); return p.width > q.width || p.width < q.width * 0.9 || Math.abs(p.height - q.height) > 1; }));
      check(`${CHEST_LOOKS.length} chests, all fit the tower at both sizes${odd.length ? ': ' + odd.map(l => `${l} ${pic('chest' + l).width}x${pic('chest' + l).height} ${pic('small' + l).width}x${pic('small' + l).height}`).join(', ') : ''}`, CHEST_LOOKS.length === 39 && new Set(CHEST_LOOKS.map(l => FILES['chest' + l])).size === 39 && !odd.length);
      check('every chest has bits to throw', CHEST_LOOKS.every(l => bitsOf(l).length > 8));
      S.wait = 539; S.gold = 3; stack = []; const seen = new Set(); let again = 0;
      for (let i = 0; i < 40; i++) { stack = []; fill(); stack.forEach((c, k) => { seen.add(c.pal); if (k && c.pal !== GOLDEN && stack.slice(Math.max(0, k - 6), k).some(d => d.pal === c.pal)) again++; }); }
      check(`the tower mixes them all (${seen.size} seen, ${again} repeats close by)`, seen.size >= CHEST_LOOKS.length - 1 && !again);
      const b = l => rackPage.querySelector(`[data-look="${l}"]`), hit = (l, type) => b(l).dispatchEvent(new MouseEvent(type, { bubbles: true, cancelable: true })), plain = () => new Set(stack.filter(c => c.pal !== GOLDEN).map(c => c.pal));
      hit('_coffin', 'click'); let ok = b('_coffin').classList.contains('off') && !plain().has('_coffin') && JSON.parse(localStorage.getItem(RACK_KEY)).off.join() === '_coffin';
      const solo = () => noteBox.querySelector('[data-solo]'); hit('_mimic', 'contextmenu'); solo().click(); ok &&= [...plain()].join() === '_mimic' && chestOff.size === CHEST_LOOKS.length - 2; solo().click(); ok &&= !chestOff.size && plain().size > 5;
      hit(GOLDEN, 'click'); hit(GOLDEN, 'contextmenu'); ok &&= noteBox.isConnected && solo().hidden; openNote(''); check('chests can be switched off, shown alone and back on, golden stays', ok && !chestOff.size);
      S.gold = 0; stack = []; fill();
    }
    // the monster column: the test window is resized by pretending the yard is wider
    if (scene === 'self') {
      const odd = MOB_LOOKS.filter(l => { const p = pic('mob' + l), q = pic('wee' + l), t = l === BOSS ? 192 : 106; return p.width > 91 || p.width < 84 || p.height > t || q.width > 61 || q.width < 55 || q.height > t * 0.67 || l === BOSS && p.height < 150; });
      check('the boss keeps its size when it cracks', ['mob', 'wee'].every(k => { const p = pic(k + BOSS), q = pic(k + 'hurt' + BOSS); return p.width === q.width && p.height === q.height && FILES[k + BOSS] !== FILES[k + 'hurt' + BOSS]; }));
      check(`${MOB_LOOKS.length} monsters, all fit the column at both sizes, no two alike${odd.length ? ': ' + odd.map(l => `${l} ${pic('mob' + l).width}x${pic('mob' + l).height} ${pic('wee' + l).width}x${pic('wee' + l).height}`).join(', ') : ''}`, MOB_LOOKS.length === 81 && new Set(MOB_LOOKS.map(l => FILES['mob' + l])).size === 81 && !odd.length);
      check(`${MOB_KINDS.length} monster categories (${MOB_KINDS.map(k => k.name + ' ' + k.looks.length).join(', ')}), every monster in exactly one`, MOB_KINDS.flatMap(k => k.looks).sort().join() === MOB_LOOKS.join() && !MOB_KINDS.some(k => k.name === 'Others' || !k.looks.length) && looksOf('Skeletons').length === 21 && looksOf('Insects').length === 20 && looksOf('Plants').length === 20);
      { const n = {}; for (let i = 0; i < 8000; i++) { const k = kindOfMob(newMob([])).name; n[k] = (n[k] || 0) + 1; } check(`the column mixes the categories evenly (${Object.values(n).join(' ')})`, Object.keys(n).length === 8 && Object.values(n).every(v => v > 800 && v < 1200)); }
      // How much of a monster (without its slab) looks the same in a mirror, laid over itself as well as possible: shape and shading. The most mirrored ones come first.
      const mirror = l => {
        const p = pic('mob' + l), c = document.createElement('canvas'), w = c.width = p.width, h = c.height = p.height, x = c.getContext('2d'); x.drawImage(p, 0, 0);
        const d = x.getImageData(0, 0, w, h).data, on = (i, j) => i >= 0 && i < w && d[(j * w + i) * 4 + 3] > 99, lum = (i, j) => { const o = (j * w + i) * 4; return d[o] * .3 + d[o + 1] * .6 + d[o + 2] * .1; }; let shape = 0, both = 0;
        for (let s = w - 13; s <= w + 11; s++) {
          let any = 0, two = 0, same = 0;
          for (let j = 0; j < h - 17; j++) for (let i = 0; i < w; i++) { const a = on(i, j), b = on(s - i, j); if (a || b) any++; if (a && b) { two++; if (Math.abs(lum(i, j) - lum(s - i, j)) < 32) same++; } }
          if (two / any > shape) { shape = two / any; both = same / any; }
        }
        return [Math.round(shape * 100), Math.round(both * 100)];
      };
      check('mirror, shape/with shading in %: ' + MOB_LOOKS.map(l => [l, ...mirror(l)]).sort((a, b) => b[1] + b[2] - a[1] - a[2]).map(([l, a, b]) => `${l.slice(1)} ${a}/${b}`).join(', '), true);
      const y = $('yard').style, real = [W, FL, FW], seen = [];
      { const tops =() => ['left', 'yard', 'right'].map(i => { const r = $(i).getBoundingClientRect(); return [r.left, r.top, r.width, r.height].map(Math.round).join(); }).join(' ');
        { const h = getComputedStyle(document.documentElement); check('html has no background, it would bury the frames', h.backgroundColor === 'rgba(0, 0, 0, 0)' && h.backgroundImage === 'none'); }
        const full = tops();document.documentElement.style.width = '700px'; const thin = tops(); document.documentElement.style.width = '';
        check(`a 700 px wide page keeps every window where it is (${thin})`, full === thin && document.body.offsetWidth >= 1280 && !!den && FW >= ROOM.small);
        { const cellWas = cell; $('frame720').click(); const b = document.body.getBoundingClientRect(), r = cv.getBoundingClientRect(), saved = localStorage.getItem(FRAME_KEY), rules = sizeRules.map(([m]) => m.mediaText).join();
          check(`720p button: a ${b.width} x ${b.height} box, bag cells ${cell}`, b.width === 1280 && b.height === 720 && cell === 32 && Math.round(r.height) === H && W === Math.round(r.width) && saved === '1' && FRAME.on && sizeRules.length === 4 && rules === 'not all,all,all,not all');
          $('frame720').click(); check('and back to the whole window', tops() === full && cell === cellWas && localStorage.getItem(FRAME_KEY) === '0' && sizeRules.every(([m, t]) => m.mediaText === t)); }
        const see = document.documentElement.clientWidth; scrollTo(9999, 0); const end = $('right').getBoundingClientRect().right, by = scrollX; scrollTo(0, 0);
        check(`a ${see} px window scrolls ${by} px sideways, up to the edge of the inventory (${end})`, see < 1280 && by === 1280 - see && Math.round(end) === see); }
      for (const w of [500, 560, 620, 700, 940]) {
        y.flex = 'none'; y.width = w + 'px'; resize(); for (let i = 0; i < 150; i++) frame(0.02); seen.push(`${w}: ${den ? den.kind : 'none'}`);
        let edge = den ? H - den.foot : 0; const stands = !den || dens.every(m => { const ok = Math.abs(edge - tallOf(m) - m.y) < 1; edge = m.y; return ok; });
        check(`column at ${w} px (${den && den.kind}): stands still, reaches the skull, ground ${FW} px, labels and props keep out`, den && stands && edge < den.mouth && FL === W - TX && $('maw').width === $('maw2').width && FW >= ROOM.small && TX === FL + FW && labelsOk() && props.every(p => p.x > FL && p.x < TX) && new Set(dens.map(m => m.pal)).size === dens.length);
        const m = dens[1], n = S.wait, g = G.length, p = at(cv, den.mid, m.y + tallOf(m) / 2); cv.dispatchEvent(new PointerEvent('pointerdown', p)); cv.dispatchEvent(new PointerEvent('pointerup', p));
        check('a hit monster bursts and drops nothing', !dens.includes(m) && bits.length > 5 && S.wait === n && G.length === g); mouse.x = -99;
        const b = dens.find(o => o.pal === BOSS), hits = []; let alone = dens.filter(o => o.pal === BOSS).length === 1; for (let i = 0; i < 100; i++) frame(0.02);
        for (let i = 0; b && dens.includes(b) && i < 40; i++) { const q = at(cv, den.mid, clamp(b.y + tallOf(b) / 2, den.mouth + 4, H - 4)); cv.dispatchEvent(new PointerEvent('pointerdown', q)); cv.dispatchEvent(new PointerEvent('pointerup', q)); hits.push(mobPic(b) === pic(den.kind + 'hurt' + BOSS)); frame(0.02); }
        check(`the boss takes ${hits.length} hits, cracks after ${hits.indexOf(true) + 1}, drops nothing`, alone && hits.length === BOSS_HITS && hits.indexOf(true) + 1 === BOSS_HITS / 2 && S.wait === n && G.length === g); mouse.x = -99;
      }
      devGo('mobs'); const col = denPage.querySelector('[data-column]'); col.click(); check('the column can be put away and comes back', !den && FL === 0 && $('maw2').hidden && JSON.parse(localStorage.getItem(DEN_KEY)).on === false); col.click(); check('and the switch puts it back', den && FL > 0);
      const one = denPage.querySelector('[data-look="_ghoul"]'), rc = el => el.dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true })), solo = () => denPage.querySelector('[data-solo]').click(); one.click(); let ok = mobOff.has('_ghoul') && !dens.some(m => m.pal === '_ghoul'); rc(one); solo(); ok &&= dens.every(m => m.pal === '_ghoul'); solo(); check('monsters can be switched off, shown alone and back on', ok && !mobOff.size);
      {
        const area = denPage.querySelector('textarea'), type = t => { area.value = t; area.dispatchEvent(new Event('input', { bubbles: true })); }, key = k => { const e = new KeyboardEvent('keydown', { key: k, code: k === ' ' ? 'Space' : k, bubbles: true, cancelable: true }); area.dispatchEvent(e); return e.defaultPrevented; }, press = q => denPage.querySelector(q).click(), waiting = S.wait, shut = devEl.hidden;
        toggleDev(true); openNote('mob_ghoul'); ok = one.nextSibling.contains(area) && document.activeElement === area && denPage.querySelector('[data-notecopy]').disabled; type('bigger claws\nless red'); ok &&= !key(' ') && S.wait === waiting && rc(area);
        check('right click opens a note under the monster, space types in it', ok); ok = key('Enter') && !area.isConnected && one.classList.contains('noted');
        rc(denPage.querySelector('[data-look="_fly"]')); type('one wing torn off'); rc(denPage.querySelector('[data-look="_fly"]')); ok &&= !area.isConnected; rc(one); ok &&= area.value === 'bigger claws\nless red'; openNote('');
        let text = ''; Object.defineProperty(navigator, 'clipboard', { configurable: true, value: { writeText: t => { text = t; return Promise.resolve(); } } }); press('[data-notecopy]'); delete navigator.clipboard;
        check('all notes are copied as one prompt', ok && text === 'Chest Nut changes (2), leave everything else as it is:\nMonsters\n- Ghoul (mob_ghoul): bigger claws\n  less red\n- Fly (mob_fly): one wing torn off' && Object.keys(JSON.parse(localStorage.getItem(NOTE_KEY))).length === 2);
        press('[data-noteclear]'); ok = !notesOf().length; press('[data-noteclear]'); ok &&= notesOf().length === 2; press('[data-noteclear]'); check('notes can be cleared and put back', ok && !notesOf().length && !denPage.querySelector('.noted'));
        devGo('ui'); const names = [...uiPage.querySelectorAll('[data-note]')].map(b => b.textContent), odd = uiArt.filter(k => uiName(k) === k || uiKindOf(k) === 'Other'), gone = UI_PARTS.filter(p => p[1] && !document.querySelector(p[1]));
        check(`the UI tab has ${names.length} things, all with a name and a place` + (odd.length || gone.length ? ': ' + odd + gone : ''), names.length === uiArt.length + UI_PARTS.length && !odd.length && !gone.length);
        const left = Object.keys(FILES).filter(k => !devEl.querySelector(`[data-note="${k}"]`) && !/^(small|wee|w_)|small$|^t_bag1/.test(k)); check('every picture can have a note' + (left.length ? ': ' + left : ''), !left.length);
        openNote('ui:Bag'); type('darker'); ok = !spotBox.hidden && Math.abs(spotBox.getBoundingClientRect().width - $('bag').getBoundingClientRect().width) < 1; openNote('');
        devGo('items'); openNote('l_helmet_dragon'); type('more teeth'); openNote(''); devGo('chests'); openNote('chest_mimic'); type('bigger tongue'); devEl.querySelector('[data-go=fonts]').click();
        check('items, chests and UI are in the same prompt, changing tabs closes the box', ok && !noteFor && spotBox.hidden && notePrompt() === 'Chest Nut changes (3), leave everything else as it is:\nItems\n- dragon (l_helmet_dragon): more teeth\nChests\n- Mimic (chest_mimic): bigger tongue\nUI\n- Bag: darker');
        localStorage.removeItem(NOTE_KEY); localStorage.setItem('chestnut.mobnotes', '{"_fly":"old note"}'); readNotes(); check('notes from before are still there', notePrompt().endsWith('- Fly (mob_fly): old note')); notes = {}; saveNotes(); toggleDev(!shut);
      }
      const chip = denPage.querySelector('[data-kind="Skeletons"]'), flip = denPage.querySelector('[data-flip="Skeletons"]'), only = () => chip.dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true })), bony = m => looksOf('Skeletons').includes(m.pal);
      chip.click(); ok = [...denPage.querySelectorAll('[data-of]')].filter(s => !s.hidden).map(s => s.dataset.of).join() === 'Skeletons'; only(); ok &&= dens.every(bony); only(); ok &&= !mobOff.size; flip.click(); ok &&= mobOff.size === 21 && !dens.some(bony); flip.click(); denPage.querySelector('[data-kind=""]').click();
      check('a category can be shown, switched off, stood in the column alone and brought back', ok && !mobOff.size && ![...denPage.querySelectorAll('[data-of]')].some(s => s.hidden));
      devGo('fonts'); y.flex = y.width = ''; resize(); check('back to the real size', real.join() === [W, FL, FW].join());
    }
    S.last += 1e7; tick(); check('clock going backwards is harmless', S.wait === 539);
    S.last = Date.now();
    step(200);
    check('tower settles, one chest wide', stack.every((c, i) => Math.abs(c.y - (H - FOOT - (i + 1) * CH)) < 1) && stack.length === Math.ceil(H / CH) + 3);
    {
      const was = JSON.stringify(props.map(p => [p.name, p.x, p.y])), keep = G; G = [];
      for (let i = 0; i < 300; i++) lay({ t: 'm', id: ITEMS[0].id, n: 1 }, 0, 0);
      check(`${props.length} props on the ground, loot lands beside them`, props.length > 8 && !G.some(g => inProp(FL + g.x * FW, g.y * H)));
      check('props stay inside the yard', props.every(p => MAP.now.props.some(q => q.name === p.name) &&p.x > FL && p.x < TX && p.y > 0 && p.y < H));
      G = keep; const t = performance.now(); drawBack(); check(`the ground is always laid out the same (${Math.round(performance.now() - t)} ms)`, was === JSON.stringify(props.map(p => [p.name, p.x, p.y])));
      const seen = new Set(), bad = []; toggleDev(true); devGo('maps');
      for (const m of MAPS) {                           // every map: its own ground and props, room for loot, colors from the palette
        mapPage.querySelector(`[data-map="${m.id}"]`).click(); G = [];
        for (let i = 0; i < 200; i++) lay({ t: 'm', id: ITEMS[0].id, n: 1 }, 0, 0);
        const pre = bare.join().length + ':' + bare.reduce((n, v, i) => (n * 31 + v + i) | 0, 0); seen.add(pre);
        if (MAP.now !== m || bare.includes(undefined) || props.length <= 6 || G.some(g => inProp(FL + g.x * FW, g.y * H)) || !props.every(p => m.props.some(q => q.name === p.name) && p.x > FL && p.x < TX && p.y > 0 && p.y < H) || m.props.some(p => mapName(p.name) === '' || !FILES[p.name])) bad.push(`${m.id} (${props.length})`);
      }
      G = keep; check(`${MAPS.length} maps with ${propCount} props, loot lands beside them` + (bad.length ? ': ' + bad : ''), !bad.length && seen.size === MAPS.length);
      const lost = Object.keys(FILES).filter(k => /^(p_|t_floor)/.test(k) && !mapOf(k)); check('every ground and prop is on a map' + (lost.length ? ': ' + lost : ''), !lost.length);
      {                                                // fog: only on its map, thick in places, clear in others
        fogs = null; goMap('forest'); drawFog(); const none = !fogs; goMap('mist'); drawFog();
        const part = fogs.map(f => { const d = f.getContext('2d').getImageData(0, 0, f.width, f.height).data; let n = 0; for (let i = 3; i < d.length; i += 4) n += d[i] > 60; return n / (d.length / 4); });
        check(`fog drifts over the graveyard only (${part.map(p => Math.round(p * 100) + '%')})`, none && part.every(p => p > 0.2 && p < 0.85));
      }
      goMap('snow'); const tap = q => mapPage.querySelector(q).click(), has = n => props.some(p => p.name === n); const some = props[0].name; let fine = has(some); tap(`[data-prop="${some}"]`); fine &&= !has(some) && JSON.parse(localStorage.getItem(MAP_KEY)).off.join() === some; tap(`[data-prop="${some}"]`); fine &&= has(some);
      openNote('p_desert_ribs'); tap('[data-solo]'); fine &&= MAP.now.id === 'desert' && props.length > 0 && props.every(p => p.name === 'p_desert_ribs'); tap('[data-solo]'); fine &&= !propOff.size;
      noteText.value = 'longer'; noteText.dispatchEvent(new Event('input', { bubbles: true })); openNote('t_floor_desert'); noteText.value = 'redder'; noteText.dispatchEvent(new Event('input', { bubbles: true })); openNote('');
      check('props can be switched off, shown alone and have notes, grounds too', fine && notePrompt() === 'Chest Nut changes (2), leave everything else as it is:\nMaps\n- Giant ribs (p_desert_ribs): longer\n- Desert ground (t_floor_desert): redder'); notes = {}; saveNotes();
      goMap('dungeon'); devGo('fonts'); toggleDev(false); check('back in the dungeon it looks like before', was === JSON.stringify(props.map(p => [p.name, p.x, p.y])));
    }
    $('popAll').click();
    let clean = true; const tall1 = rowH(), rows1 = rows.length;
    for (let i = 0; i < 4000 && S.wait; i++) { frame(0.016); if (i % 50 === 0) clean = clean && labelsOk(); }
    step(60);
    check('pop all empties it', S.wait === 0 && S.gold === 0 && !stack.length && S.popped === 539);
    check('drops are on the ground', G.length === 539);
    check('labels never overlap', clean && labelsOk());
    check(`a big pile keeps its text size (${tall1} px rows) and fills every row, the rest is buried`, rowH() === tall1 && rows.length === rows1 && rows.every(r => r.length));
    log.push(`     ${shown} labels showing, ${G.length - shown} buried, level ${S.lvl}`);
    const before = shown, g0 = rows.flat()[0], coins0 = S.coins;
    cv.dispatchEvent(new PointerEvent('pointerdown', at(cv, g0.lab.x + 5, g0.lab.y + 5))); cv.dispatchEvent(new PointerEvent('pointerup', at(cv, 0, 0))); step(20);
    check('clicking a label picks it up', !G.includes(g0) && (S.bag.length === 1 || S.coins > coins0));
    check('buried drops surface', shown >= before - 3 && labelsOk());
    showUI(2e9); const n = total(); $('grab').click(); step(3);
    check('grab loses nothing', total() === n && tidy(S.bag) && G.every(g => g.it.t === 'g'));
    S.filter = 2; relabel(); step(3); check('filter hides the rest', rows.flat().every(g => rarOf(g.it) >= 2)); S.filter = 0; relabel(); step(3);

    // labels close up around the items that are left
    {
      mouse.x = -99; G = []; relabel();
      for (let i = 0; i < 16; i++) { lay({ t: 'm', id: ITEMS[i].id, n: 1 }, 0, 0, true); const g = G[G.length - 1]; g.x = 0.5; g.y = 0.5; }
      step(3);
      const far = () => rows.flat().reduce((n, g) => n + strayed(g), 0), near = rows.flat().sort((a, b) => strayed(a) - strayed(b));
      check('the whole test pile is labelled', near.length === 16);     // a buried one would come up and skew the distances
      near.slice(0, 8).forEach(lift);
      const was = far(), left = shown; step(40);
      check(`labels move back to their items (${Math.round(was / left)} to ${Math.round(far() / left)} px away)`, shown === left && far() < was * 0.7 && labelsOk());
      const spots = () => rows.flat().map(g => [g.lab.x, g.lab.y]).join(' '), rest = spots(); settle(); check('then they stay put', spots() === rest);
      const pet = near[15]; mouse.x = pet.lab.x + 5; mouse.y = pet.lab.y + 5; const px = pet.lab.x, py = pet.lab.y;
      near.slice(8, 13).forEach(lift); step(40); check('the label under the mouse waits', pet.lab.x === px && pet.lab.y === py); mouse.x = -99;
    }

    // what lies nearer covers what lies behind it, whichever fell first, and crates cover what is behind them
    {
      G = []; relabel(); const put = (id, x, y) => { lay({ t: 'm', id, n: 1 }, 0, 0, true); const g = G[G.length - 1]; g.x = x; g.y = y; return g; };
      const near = put(ITEMS[0].id, 0.5, 0.6), back = put(ITEMS[1].id, 0.5, 0.58), mid = put(ITEMS[0].id, 0.51, 0.59); step(3);
      check('loot is drawn from back to front', lootOrder().filter(o => o.g).map(o => [near, back, mid].indexOf(o.g)).join() === '1,2,0');
      near.t = 0.3; check('what flies up is over everything', lootOrder().pop().g === near); near.t = 1;
      const p = props.find(p => p.solid && p.im.height > 40 && p.y > 150 && p.y < H * 0.9), seen = y => { G = []; relabel(); put(ITEMS[0].id, (p.x - FL) / FW, y / H); step(2); cx.clearRect(0, 0, W, H); drawDrops(); const d = cx.getImageData(0, 0, cv.width, cv.height).data; let n = 0; for (let i = 3; i < d.length; i += 4) if (d[i]) n++; return n; };
      const every = props; props = [p];                // alone, so no other prop stands in the way
      const full = seen(p.y + p.fr / 2 + 20), some = seen(p.y + p.fr / 2 - p.im.height * 0.6 - 10); props = every;
      check(`a ${p.name} hides loot behind it, not in front of it (${some} of ${full} pixels left)`, full > 100 && some < full * 0.8);
    }

    // labels hidden: nothing is buried and the items themselves can be clicked
    {
      S.bag = []; G = []; relabel(); for (let i = 0; i < 200; i++) lay({ t: 'm', id: ITEMS[i % 9].id, n: 1 }, 0, 0, true); step(3);
      const some = lootOrder().filter(o => o.g).length; $('names').click(); step(2);
      const all = lootOrder().filter(o => o.g), top = all[all.length - 1].g, px = FL + top.x * FW, py = top.y * H;
      check(`hiding the labels shows every item (${some}, then ${all.length})`, some < 200 && all.length === 200 && itemAt(px, py) === top && parse(packed()).bare === 1);
      cv.dispatchEvent(new PointerEvent('pointerdown', at(cv, px, py))); cv.dispatchEvent(new PointerEvent('pointerup', at(cv, 0, 0)));
      check('and a click picks it up', !G.includes(top) && G.length === 199); $('names').click(); step(2); check('labels come back', !S.bare && labelAt(...(l => [l.x + 5, l.y + 5])(rows.flat()[0].lab)) === rows.flat()[0]);
    }

    // the description sticks to the item, never covers it, and the item is marked
    {
      const over = (el, x, y) => { const r = el.getBoundingClientRect(); el.dispatchEvent(new PointerEvent('pointermove', { clientX: r.left + x, clientY: r.top + y, bubbles: true })); };
      const tip = $('tip'), spot = () => tip.style.left + ' ' + tip.style.top, marked = () => $('right').querySelectorAll('.hov').length, bad = [];
      S.gear = { head: makeGear(4, 20, 'cone') }; S.bag = []; cachedStats = null;
      for (const [x, y] of [[0, 0], [9, 0], [0, 8], [9, 8], [5, 3]]) S.bag.push(Object.assign(makeGear(4, 20, 'cone'), { x, y })); showBag();
      for (const it of S.bag) {
        over($('bag'), (it.x + 0.2) * cell, (it.y + 0.2) * cell); const a = spot(); over($('bag'), (it.x + 1.8) * cell, (it.y + 1.8) * cell);
        const t = tip.getBoundingClientRect(), r = $('bag').children[S.bag.indexOf(it)].getBoundingClientRect();
        if (tip.hidden || a !== spot() || marked() !== 1 || (t.left < r.right && t.right > r.left && t.top < r.bottom && t.bottom > r.top) || t.left < 0 || t.top < 0 || t.right > innerWidth || t.bottom > innerHeight) bad.push([it.x, it.y]);
      }
      check('descriptions stick to the item and never cover it' + (bad.length ? ': ' + bad.join(' ') : ''), !bad.length);
      showBag(); check('the marker survives the bag being drawn again', marked() === 1 && !tip.hidden); S.bag.pop(); showBag(); check('both go when the item is gone', !marked() && tip.hidden);
      { const cur = el => getComputedStyle(el).cursor, was = lastMove, b = $('bag').getBoundingClientRect(), all = [];
        over($('bag'), cell * 0.5, cell * 0.5); all.push(cur($('bag'))); over($('bag'), cell * 5.5, cell * 7.5); all.push(cur($('bag'))); over(slotEls.head, 9, 9); all.push(cur(slotEls.head)); hideTip();
        held = makeGear(0, 1, 'cone'); moveHeld({ clientX: b.left + 9, clientY: b.top + 9 }); all.push(cur($('bag')), cur(cv), cur($('mapBtn')), cur(document.body)); held = null; moveHeld({ clientX: 0, clientY: 0 }); all.push(cur($('mapBtn')), cur($('bag'))); lastMove = was;
        check(`a finger over items and buttons, a closed hand while carrying (${all.join(' ')})`, all.join(' ') === 'pointer auto pointer grabbing grabbing grabbing grabbing pointer auto'); }
      over(slotEls.head, 9, 9); check('worn gear too',slotEls.head.classList.contains('hov') && !tip.hidden); $('doll').dispatchEvent(new PointerEvent('pointerleave')); check('and off again', !marked() && tip.hidden);
      devGo('hover'); const all = [...hoverPage.querySelectorAll('.hovers button')], looks = new Set(all.map(b => { b.click(); const g = p => { const s = getComputedStyle(b.querySelector('.mark'), p); return [s.content, s.backgroundImage, s.borderImageSource.length, s.boxShadow].join(); }; return $('right').dataset.hover === b.dataset.look && g('::before') + g('::after') + getComputedStyle(b.querySelector('img')).filter; }));
      check(`10 hover markers, all different (${looks.size})`, all.length === 10 && looks.size === 10 && !looks.has(false));
      { const b = all.find(b => b.dataset.look === 'torch'), s = getComputedStyle(b.querySelector('.mark'), '::before'); check(`starts with torchlight, smooth and dim (${s.opacity})`, HOVER_START.look === 'torch' && s.maskImage === 'none' && +s.opacity < HV.strength * 0.8); }
      {
        const el = document.createElement('div'), glow = it => { el.className = ''; el.replaceChildren(); dressHover(el, it); const s = getComputedStyle(el.querySelector('.mark'), '::before').boxShadow; return s; }, was = HV.look; setHover({ look: 'torch' }); $('right').append(el);
        const all = [...RARITY.map((_, r) => ({ t: 'g', id: 'cone', n: 1, r, a: [] })), { t: 'o', id: ORBS[0].id, n: 1 }], rgb = c => `rgb(${[1, 3, 5].map(i => parseInt(c.slice(i, i + 2), 16)).join(', ')})`, bad = all.filter(it => !glow(it).startsWith(rgb(it.t === 'o' ? '#edf5f4' : colorOf(it))));
        el.remove(); setHover({ look: was }); check('gear glows in the color of its name, consumables white' + (bad.length ? ': not ' + bad.map(colorOf) : ''), HOVER_START.color === 'rarity' && !bad.length);
      }
      {
        const gear = S.gear, bag = S.bag, look = it => { S.gear = { head: { t: 'g', id: 'cone', n: 1, r: 2, a: [] } }; S.bag = []; stow(S.bag, it); openTab(tabOf(it)); showBag(); return $('bag').querySelector('.it').style.getPropertyValue('--rb'); };
        const hats = RARITY.map((r, i) => look({ t: 'g', id: 'cone', n: 1, r: i, a: [], s: 0, l: 1 }) === r.back), slot = slotEls.head.style.getPropertyValue('--rb') === RARITY[2].back, small = pickable.map(fromPick).filter(it => it.t === 'm' && sizeOf(it).join() === '1,1');
        const food = small.filter(it => tabOf(it) === 'food').concat({ t: 'o', id: ORBS[0].id, n: 1 }), rest = small.filter(it => tabOf(it) !== 'food');
        check(`gear has its color behind it, ${rest.length} small things are blue, ${food.length} consumables have nothing`, slot && hats.every(v => v) && rest.length > 100 && food.length > 20 && rest.every(it => backOf(it)[1] === '#26335e') && food.every(it => backOf(it)[1] === 'transparent') && look(rest[0]) === '#26335e' && look(food[0]) === 'transparent');
        S.gear = gear; S.bag = bag; openTab('gear'); showBag();
      }
      all[3].dispatchEvent(new MouseEvent('contextmenu', { bubbles: true, cancelable: true })); check('right click puts the marker back', HV.look === HOVER_START.look && JSON.parse(localStorage.getItem(HOVER_KEY)).look === HV.look); devGo('fonts');
    }

    // at 720p all text is 75% as big, and full size again after it
    {
      const all = ['#num', '#popAll', '#filter', '#who b', '.attr small', '#sheet', '.slot span'], px = () => all.map(q => parseFloat(getComputedStyle(document.querySelector(q)).fontSize)), sizes = () => [...px(), parseFloat(gameFont(24).match(/[\d.]+px/)[0])];
      const at = h => { FRAME.h = h; setFrame(true); resize(); return sizes(); }, full = at(900), low = at(720), again = at(900); FRAME.h = 720; setFrame(false); resize(); const off = all.concat('labels').filter((q, i) => Math.abs(low[i] / full[i] - 0.75) > 0.01);
      check('at 720p all text is 75% as big' + (off.length ? ': not ' + off : ''), !off.length && again.join() === full.join());
    }

    // moving things with the pointer
    S.bag = []; G = []; relabel(); S.gear = {}; cachedStats = null;
    const cone = makeGear(2, 5, 'cone'), ring = makeGear(1, 5, 'zipt'); stow(S.bag, cone); stow(S.bag, ring); showBag();
    const bag = $('bag'), down = (x, y, more) => bag.dispatchEvent(new PointerEvent('pointerdown', { ...at(bag, x * cell, y * cell), ...more }));
    down(1, 1); check('click lifts an item', held === cone && S.bag.length === 1);
    down(7, 5); check('click puts it down', !held && cone.x === 6 && cone.y === 4 && tidy(S.bag));
    down(ring.x + 0.5, ring.y + 0.5); down(6.5, 4.5); check('putting one on another swaps', held === cone && ring.x === 6);
    const hs = slotEls.head.getBoundingClientRect(), ev = { clientX: hs.left + 9, clientY: hs.top + 9, button: 0, bubbles: true };
    $('doll').dispatchEvent(new PointerEvent('pointerdown', ev)); check('gear goes on the doll', S.gear.head === cone && !held);
    const rs = slotEls.body.getBoundingClientRect(); down(6.5, 4.5);
    $('doll').dispatchEvent(new PointerEvent('pointerdown', { ...ev, clientX: rs.left + 9, clientY: rs.top + 9 })); check('wrong slot refuses', held === ring && !S.gear.body);
    down(3, 3); const c1 = S.coins; down(ring.x + 0.5, ring.y + 0.5, { ctrlKey: true }); check('ctrl click sells', S.coins > c1 && !S.bag.length);
    S.gear.head.a = [[0, 100], [1, 50]]; S.cm = 0; S.attr.girth = 0; cachedStats = null; check('gear grows the e-peen', Math.round(peen()) === 150);
    const orb = { t: 'o', id: 'more', n: 1 }; stow(S.bag, orb); applyOrb(orb, cone); check('orb upgrades gear', cone.r === 3 && cone.a.length === 3 && !S.bag.includes(orb));
    for (let i = 0; i < 200; i++) { const it = makeGear(4, 5); if (!stow(S.bag, it)) break; } check('bag fills without overlap', tidy(S.bag) && S.bag.length > 10);
    const full = S.bag.length; lay(makeGear(5, 5, 'robe'), 0, 0, true); check('full bag refuses', !pickUp(G[0]) && G.length === 1 && S.bag.length === full);

    S.bag = []; stow(S.bag, { t: 'm', id: 'fork', n: 12 }); smush(S.bag[0]); check('smush takes 5', have('fork') === 7 && S.bag.length === 2);
    S.bag = []; stuff(); const f = have('butt'), cm = S.cm; check('build', make(PIECE.pan) && have('butt') === f - 4 && S.cm > cm);
    check('locked piece refuses', !make(PIECE.nut));
    const rt = parse(atob(btoa(packed()))); check('save round trip', JSON.stringify(rt.bag.map(i => [i.id, i.n, i.x, i.y])) === JSON.stringify(S.bag.map(i => [i.id, i.n, i.x, i.y])) && rt.ground.length === G.length && rt.gear.head.id === 'cone' && rt.cm === S.cm);
    const old = parse('{"v":1,"wait":7,"tower":["pan"],"cm":3,"inv":{"fork":9,"duck":2,"nope":4},"found":{"fork":9}}');
    check('old saves carry over', old.wait === 7 && old.cm === 3 && old.bag.length === 2 && old.bag.find(i => i.id === 'fork').n === 9);
    const evil = parse('{"tower":[],"bag":[{"t":"g","id":"<b>","n":1},{"t":"m","id":"constructor","n":1},{"t":"m","id":"duck","n":"<i>"}],"gear":{"head":{"t":"g","id":"plng","n":1,"a":[]}}}');
    check('odd items dropped', !evil.bag.length && !evil.gear.head);
    let bad = 0; for (const t of ['null', '{}', '[]', 'x']) try { parse(t); } catch { bad++; } check('junk saves rejected', bad === 4);

    {
      // the bag's tabs
      const seen = () => [...$('bag').querySelectorAll('.it img')].map(i => i.src), tab = id => $('tabs').querySelector(`[data-bag=${id}]`), one = g => fromPick(pickable.find(k => k.startsWith(`l_${g}_`)));
      const want = { gear: 'sword amulet ring', mats: 'gem jewel mech monster body organic scrap ingot dust skull mat craft', food: 'food vial spice scroll', odd: 'doll card book cube coin' }, lost = [];
      S.bag = []; S.gear = {}; held = null;
      for (const t in want) for (const g of want[t].split(' ')) { const it = one(g); if (tabOf(it) !== t) lost.push(g); stow(S.bag, it); }
      showBag(); for (const t in want) { tab(t).click(); const n = want[t].split(' ').length; if (S.tab !== t || seen().length !== n || tab(t).getAttribute('aria-selected') !== 'true') lost.push(`${t} ${seen().length}`); }
      check('4 tabs, each shows only what belongs there' + (lost.length ? ': ' + lost : ''), !lost.length && $('tabs').children.length === 4 && tidy(S.bag));
      const b = $('bag').getBoundingClientRect(), t = $('tabs').getBoundingClientRect(), s = $('shelf').getBoundingClientRect(); const w = $('right').getBoundingClientRect(), T = [...$('tabs').children].map(e => e.getBoundingClientRect()); check('the tabs hang below the bag, which is in the middle of the window', t.top > b.bottom + 9 && t.bottom <= s.bottom && Math.abs(b.left - w.left - w.right + b.right) < 2 && Math.abs(T[0].left - b.left - b.right + T[3].right) < 2);
      { const f = getComputedStyle($('stash'), '::before'), all = f.boxSizing === 'border-box' ? 0 : 16, over = -parseFloat(f.top), under = parseFloat(f.height) + all - over - b.height; check(`the bag's frame is as far from the cells below (${under}) as above (${over}), the tabs start under it`, Math.abs(over - under) < 1 && t.top >= b.bottom + under + 3); }
      check('each tab is one cell and none touch', T.every((r, i) => Math.abs(r.width - cell) < 1 && Math.abs(r.height - cell) < 1 && (!i || r.left - T[i - 1].right >= 23)));
      held = one('gem'); S.bag = []; const r = tab('odd').getBoundingClientRect(), ev = { clientX: r.left + 9, clientY: r.top + 9, bubbles: true, button: 0 }; tab('odd').dispatchEvent(new MouseEvent('click', ev));
      check('an item let go on any tab goes to its own', !held && S.bag.length === 1 && S.tab === 'mats');
      const orb = { t: 'o', id: 'redo', n: 1 }; stow(S.bag, orb); quickUse(orb); check('using an orb opens the equipment', arm === orb && S.tab === 'gear'); setArm(null); $('toasts').innerHTML = '';
      const am = one('amulet'); stow(S.bag, am); quickUse(am); const rg = one('ring'), rings = Object.keys(SLOTS).filter(s => SLOTS[s][1] === 'ring'), h = slotEls.ring8.getBoundingClientRect(); quickUse(rg); held = one('amulet'); putDown({ clientX: h.left + 5, clientY: h.top + 5 });
      const kept = parse(packed()).gear, hat = one('amulet'), hd = slotEls.head.getBoundingClientRect(); held = hat; putDown({ clientX: hd.left + 5, clientY: hd.top + 5 }); const no = held === hat && !S.gear.head; held = null;
      check('ring slots take rings and amulets, also after a reload, a hat slot does not', no && S.gear.ring1 === am && S.gear.ring2 === rg && S.gear.ring8.id === am.id && kept.ring1.id === am.id && kept.ring8.id === am.id && rings.every(s => goesIn(am, s) && goesIn(rg, s)) && [...Array(3000)].some(() => BASE[anyBase()].kind === 'neck')); S.gear = {}; showBag(); $('toasts').innerHTML = '';
      const was = parse(JSON.stringify({ v: 2, tower: [], gear: { neck: { t: 'g', id: 'lany', n: 1, r: 2, a: [[0, 5]] }, head: { t: 'g', id: 'cone', n: 1, a: [] } }, bag: [{ t: 'g', id: 'robe', n: 1, a: [], x: 10, y: 5 }, { t: 'm', id: 'fork', n: 4, x: 11, y: 0 }, { t: 'm', id: 'duck', n: 2, x: 11, y: 1 }] }));
      check('an old bag is sorted into the tabs, the old amulet too', was.tab === 'gear' && was.bag.length === 4 && !was.ground.length && tidy(was.bag) && was.gear.head && was.bag.some(i => i.id === 'lany' && i.a[0][1] === 5));
      const label = () => getComputedStyle(slotEls.body.querySelector('span')).display !== 'none'; showBag(); const plain = label(); devGo('slots'); toggleDev(true); drawSlots(); const moving = label(); toggleDev(false); drawSlots(); devGo('fonts');
      check('slot names only show in the Slots tab', !plain && moving && !label());
    }
    {
      // pulling things out of the dev panel
      S.bag = []; S.gear = {}; G = []; relabel(); held = null; devGo('items'); toggleDev(true); showBag();
      const card = g => pickPage.querySelector(`[data-pick^="l_${g}_"]`), mid = el => { const r = el.getBoundingClientRect(); return [r.left + r.width / 2, r.top + r.height / 2]; };
      const fire = (el, type, [x, y], more) => el.dispatchEvent(new PointerEvent(type, { clientX: x, clientY: y, button: 0, buttons: type === 'pointerup' ? 0 : 1, bubbles: true, cancelable: true, pointerId: 1, ...more }));
      const start = g => { const b = card(g); b.scrollIntoView({ block: 'center' }); const p = mid(b); fire(b, 'pointerdown', p); fire(b, 'pointermove', [p[0] + 9, p[1]]); return [b, p]; };
      const drag = (g, to) => { start(g); fire(document.body, 'pointermove', to); fire(document.body, 'pointerup', to); return held; };
      const bagTo = (x, y) => { const r = $('bag').getBoundingClientRect(); return [r.left + x * cell, r.top + y * cell]; };
      const [b, p] = start('sword'); const seen = held && held.id === b.dataset.pick && +getComputedStyle($('held')).zIndex > +getComputedStyle(devEl).zIndex && !$('held').hidden;
      fire(b, 'pointerup', p); b.click(); check('a dev item comes along over the panel, letting go there drops it', seen && !held && !S.bag.length && !G.length && $('held').hidden && !picks.size);
      drag('sword', bagTo(5.5, 3.5)); const sw = S.bag[0]; check('dragging a dev item to the bag puts it there', !held && S.bag.length === 1 && sw.t === 'g' && sw.x === 5 && sw.y === 2 && !picks.size);
      drag('book', bagTo(8, 3)); drag('gem', bagTo(0.5, 0.5)); drag('gem', bagTo(0.5, 0.5)); check('books take 2 x 2, gems stack', S.bag.length === 3 && sizeOf(S.bag[1]).join() === '2,2' && S.bag[2].n === 2 && tidy(S.bag));
      const slots = { dagger: 'weapon', metal: 'body', helmet: 'head', ring: 'ring1', belt: 'belt', shoes: 'feet', largeshield: 'off' };
      for (const g in slots) drag(g, mid(slotEls[slots[g]])); check('dev gear can be worn', !held && Object.entries(slots).every(([g, s]) => S.gear[s]?.id === card(g).dataset.pick));
      drag('vial', mid(slotEls.head)); check('a vial is not a hat', held && held.t === 'm' && S.gear.head.t === 'g'); held = null;
      devEl.style.left = '-500px'; drag('skull', [cv.getBoundingClientRect().left + FL + FW * 0.9, 300]); devEl.style.left = ''; check('dev items can go on the ground', G.length === 1 && G[0].it.id === card('skull').dataset.pick);
      const n = S.bag.length; pickStill = false; fire(card('robe'), 'contextmenu', [0, 0]); noteBox.querySelector('[data-solo]').click(); check('the button in the note sends one straight to the bag', S.bag.length === n + 1);
      {
        const all = [...card('helmet').parentNode.children], one = all[1]; openNote(one.dataset.note); const next = noteBox.nextElementSibling, last = noteBox.previousElementSibling;
        check('a note on an item goes under its row', last.offsetTop === one.offsetTop && next.offsetTop > one.offsetTop && noteBox.offsetTop > one.offsetTop && noteBox.offsetWidth > 300); openNote('');
      }
      openTab('gear'); down(5.5, 2.5); const lifted = held === sw; dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape' })); check('once in the bag it is yours, Escape puts it back', lifted && !held && S.bag.includes(sw));
      const back = parse(packed()); check('dev items survive a reload', back.bag.length === S.bag.length && Object.keys(back.gear).length === 7 && back.ground.length === 1);
      check('every dev item has a name, size and picture', pickable.every(k => { const it = fromPick(k), g = PICK_GROUPS.find(g => k.startsWith(`l_${g[0]}_`)); return nameOf(it) && !nameOf(it).includes('undefined') && sizeOf(it).join() === g.slice(2).join() && cleanItem(it) && tipBody(it); }));
      check('chests still only drop the real loot', !BASES.some(b => b.id.startsWith('l_')) && !BY_RAR.flat().some(i => i.id.startsWith('l_')));
      $('toasts').innerHTML = ''; toggleDev(false); devGo('fonts');
    }

    // holding the button on the tower: however fast it pops, there is always a stack
    for (const [name, grip] of [['', 0], [' with 100 grip', 100]]) for (const [where, y] of [['bottom', () => H - FOOT - CH / 2], ['middle', () => H / 2], ['top', () => mouth + 20]]) for (const dt of [0.016, 0.033]) {
      S = fresh(); S.mute = true; S.wait = 5000; S.attr.grip = grip; cachedStats = null; G = []; relabel(); stack = []; rush = 0; mouse.mode = ''; mouse.x = -99; for (let i = 0; i < 90; i++) frame(0.03);
      Object.assign(mouse, { x: TX + 50, y: y(), mode: 'pop', t: 0, n: 0 }); let gap = 0, bare = 0; const had = S.wait;
      for (let t = 0; t < 9; t += dt) {
        frame(dt); if (G.length > 300) { G = []; relabel(); }
        let edge = H - FOOT; for (const c of stack) { gap = Math.max(gap, edge - c.y - CH); edge = c.y; } bare = Math.max(bare, edge - mouth);
      }
      const rate = holdRate(mouse.t); mouse.mode = ''; mouse.x = -99;
      check(`holding at the ${where}${name}, ${Math.round(1 / dt)} fps: ${rate.toFixed(0)} pops a second, ${had - S.wait} popped, biggest gap ${(gap / CH).toFixed(1)} chests`, gap < CH * 1.6 && bare <= 0 && had - S.wait > rate * 3);
    }
    rush = 0;

    {   // the world: zones, travel, loot tables and the two tabs that edit them
      worldBack(WORLD_CLEAN); S = fresh(); S.mute = true; S.wait = 500; S.gold = 0; G = []; cachedStats = null; restart();
      const near = (a, b, d) => Math.abs(a - b) < d, count = (n, f) => { const c = {}; for (let i = 0; i < n; i++) for (const k of f()) c[k] = (c[k] || 0) + 1; return c; };
      const lost = [], bad = readWorld(WORLD_START); WORLD_START.nodes.forEach((n, i) => { if (n.mobs.length !== bad.nodes[i].mobs.length || n.chests.length !== bad.nodes[i].chests.length || n.mobs.length < 6 || n.chests.length < 5) lost.push(n.name); });
      WORLD_START.sets.forEach((s, i) => { if (s.items.length !== bad.sets[i].items.length) lost.push(s.name); }); for (const l in WORLD_START.chests) if (bad.chests[l]?.sets.length !== WORLD_START.chests[l].sets.length) lost.push(l);
      const seen = new Set([homeNode()]); for (const n of seen) for (const o of roadsOf(n)) seen.add(o);
      check(`${WORLD.nodes.length} zones, all can be reached, every name in the lists exists` + (lost.length ? ': ' + lost : ''), !lost.length && seen.size === WORLD.nodes.length && new Set(WORLD.nodes.map(n => n.map)).size === WORLD.nodes.length);
      check('a new game starts at home', ZONE.now.id === 'cellar' && MAP.now.id === 'dungeon' && S.zone === 'cellar' && $('place').textContent === 'The Cellar');
      const fits = () => stack.every(c => c.pal === GOLDEN || ZONE.now.chests.includes(c.pal)) && dens.every(m => ZONE.now.mobs.includes(m.pal)) && stack.length > 5 && (!den || dens.length > 2);
      let ok = fits(); lay({ t: 'm', id: 'fork', n: 3 }, 0, 0, true); lay({ t: 'o', id: 'redo', n: 1 }, 0, 0, true); const x = G[0].x;
      openAtlas(true); const node = id => $('places').querySelector(`[data-node="${id}"]`); check('the map opens, far places are shut', !$('atlas').hidden && $('places').children.length === WORLD.nodes.length && node('jail').classList.contains('shut') && !node('woods').classList.contains('shut'));
      node('jail').click(); check('no road, no travel', S.zone === 'cellar' && ATLAS.open && $('chartHint').textContent.includes('next to it'));
      node('woods').click(); check('click a place to go there', ok && S.zone === 'woods' && !ATLAS.open && MAP.now.id === 'forest' && !G.length && S.left.cellar.length === 2 && fits());
      const back = parse(packed()); check('zone and loot left behind are saved', back.zone === 'woods' && back.been.cellar === 1 && back.left.cellar.length === 2 && back.left.cellar[0].n === 3);
      ok = !travel('jail') && travel('graves') && travel('jail') && travel('cellar'); check('been there: go back from anywhere, the loot is still there', ok && G.length === 2 && near(G[0].x, x, 0.002) && !S.left.cellar);
      for (const n of WORLD.nodes) { travel(n.id, true); for (let i = 0; i < 40; i++) { popAny(); frame(0.05); } if (!fits() || MAP.now.id !== n.map) lost.push(n.name); }
      check('every zone only has its own monsters and chests' + (lost.length ? ', not ' + lost : ''), !lost.length); travel('furnace', true); dens = []; denCount = 0; fillDen(); check('the boss waits in the Furnace', !den || dens.some(m => m.pal === BOSS)); travel('cellar', true); dens = []; denCount = 0; fillDen(); check('and nowhere else', !dens.some(m => m.pal === BOSS));
      { const boxes = []; openAtlas(true); for (const s of $('places').querySelectorAll('span, i')) boxes.push([s, s.getBoundingClientRect()]); const c = $('chart').getBoundingClientRect(), hit = boxes.filter(([s, r]) => r.left < c.left || r.right > c.right || r.top < c.top || r.bottom > c.bottom || boxes.some(([t, q]) => t.parentNode !== s.parentNode && r.left < q.right && q.left < r.right && r.top < q.bottom && q.top < r.bottom)).map(([s]) => s.parentNode.textContent);
        check('names on the map are inside the paper and off each other' + (hit.length ? ': ' + hit : ''), !hit.length); openAtlas(false); }

      // loot tables
      const n = 20000, day = count(n, () => openKeys('0')); check(`plain chests still drop what they did (${['m*', 'g*', 'o*', 'c'].map(k => (day[k] / n * 100).toFixed(1)).join(' ')})`, near(day['m*'] / n, 0.46, 0.02) && near(day['g*'] / n, 0.38, 0.02) && near(day['o*'] / n, 0.08, 0.01) && near(day.c / n, 0.08, 0.01));
      WORLD.sets.push({ id: 'a', name: 'A', how: 'pick', min: 2, max: 3, items: [['m:fork', 3], ['o:redo', 1], ['c', 1], ['g:plng', 1]] }, { id: 'b', name: 'B', how: 'each', min: 1, max: 1, items: [['l_gem_geode', 25], ['g*head', 60]] });
      const set = id => WORLD.sets.find(s => s.id === id), got = count(n, () => drawSet(set('a'))), said = oddsIn(set('a').items, 'pick', 2, 3), sum = Object.values(got).reduce((a, b) => a + b) / n;
      check(`picking 2 to 3 of 4: ${sum.toFixed(2)} each time, never twice, the chances on show are true (${said.map(v => v.toFixed(2))})`, near(sum, 2.5, 0.03) && set('a').items.every(([k], i) => near(got[k] / n, said[i], 0.03)) && [...Array(500)].every(() => { const d = drawSet(set('a')); return new Set(d).size === d.length && d.length > 1 && d.length < 4; }));
      const each = count(n, () => drawSet(set('b'))); check('every item on its own chance', near(each.l_gem_geode / n, 0.25, 0.015) && near(each['g*head'] / n, 0.6, 0.015));
      WORLD.chests['0'] = { how: 'pick', sets: [['a', 30], ['b', 10]] }; const sets = count(n, () => draw(chestLoot('0').sets, 'pick')); check('a chest picks its sets by chance', near(sets.a / n, 0.75, 0.02));
      WORLD.chests['0'] = { how: 'each', sets: [['a', 100], ['b', 100]] }; check('or rolls them all', openKeys('0').length >= 2); WORLD.chests['0'] = { how: 'pick', sets: [] }; G = []; relabel(); for (let i = 0; i < 12; i++) { stack[0].pal = '0'; pop(0); } haul.at = -1e9; frame(0.01); check('an empty chest drops nothing and breaks nothing', !G.length && $('away').textContent.includes('All empty'));
      const junk = []; for (const k in LOOT_KEYS) { const it = lootItem(k, false); if (!cleanItem(it) || !nameOf(it) || !FILES[LOOT_KEYS[k].pic]) junk.push(k); }
      check(`all ${Object.keys(LOOT_KEYS).length} things can be put in a loot set` + (junk.length ? ', not ' + junk : ''), !junk.length);
      check('broken worlds are mended', readWorld({ nodes: [{ id: 'q', name: '<b>x', x: 9, map: 'nope', to: ['q', 'zz'], mobs: ['nobody', 'rat'] }], sets: [{ id: 's', items: [['nothing', 5], ['c', -3]] }], chests: { _nope: {}, _keg: { sets: [['gone', 5], ['s', 5]] } } }).nodes[0].name === 'bx' && !readWorld({}) && !readWorld(null));

      // the World tab
      worldBack(WORLD_CLEAN); worldChanged(); WD.undo = []; toggleDev(true); devGo('world'); followDev(); const q = s => worldPage.querySelector(s), type = (el, v) => { el.value = v; el.dispatchEvent(new Event('input', { bubbles: true })); };
      const drag = (id, dx, dy) => { const e = node(id), r = e.getBoundingClientRect(), p = (t, x, y, b) => new PointerEvent(t, { bubbles: true, cancelable: true, clientX: r.left + 22 + x, clientY: r.top + 22 + y, button: 0, buttons: b, pointerId: 1 }); e.dispatchEvent(p('pointerdown', 0, 0, 1)); for (let i = 1; i <= 5; i++) dispatchEvent(p('pointermove', dx * i / 5, dy * i / 5, 1)); dispatchEvent(p('pointerup', dx, dy, 0)); };
      const w0 = nodeOf('woods').x; drag('woods', 40, -30); check('a node can be dragged, one step to undo', ATLAS.edit && WD.node === 'woods' && near(nodeOf('woods').x, w0 + 40 / (ATLAS.w - ATLAS_X * 2), 0.003) && WD.undo.length === 1 && S.zone === 'cellar');
      type(q('[data-name]'), 'Nice'); type(q('[data-name]'), 'Nicer <b>'); check('and renamed', nodeOf('woods').name === 'Nicer b' && node('woods').textContent === 'Nicer b' && WD.undo.length === 2);
      pickNode('cellar'); type(q('[data-ground]'), 'desert'); check('its background follows right away', MAP.now.id === 'desert' && nodeOf('cellar').map === 'desert');
      q('[data-mob="_king"]').click(); check('monsters are ticked', nodeOf('cellar').mobs.includes('_king') && q('[data-mob="_king"]').getAttribute('aria-pressed') === 'true'); q('[data-kindof="Plants"]').click(); ok = looksOf('Plants').every(l => nodeOf('cellar').mobs.includes(l)); q('[data-kindof="Plants"]').click(); ok &&= !nodeOf('cellar').mobs.some(l => looksOf('Plants').includes(l));
      q('[data-show="chests"]').click(); for (const l of [...nodeOf('cellar').chests]) if (l !== '0') q(`[data-chest="${l}"]`).click(); check('chests too, the tower follows', ok && nodeOf('cellar').chests.join() === '0' && stack.every(c => c.pal === '0' || c.pal === GOLDEN));
      q('[data-link]').click(); const road = () => roadsOf(nodeOf('cellar')).some(o => o.id === 'temple'), tap = id => node(id).dispatchEvent(new PointerEvent('pointerdown', { bubbles: true, cancelable: true, button: 0, buttons: 1 })); tap('temple'); ok = road(); tap('temple'); check('roads can be built and torn down', ok && !road()); q('[data-link]').click();
      const many = WORLD.nodes.length; q('[data-addnode]').click(); const made = WD.node; ok = WORLD.nodes.length === many + 1 && roadsOf(nodeOf(made)).length === 1; q('[data-goto]').click(); ok &&= S.zone === made; lay({ t: 'm', id: 'fork', n: 1 }, 0, 0, true); travel('woods', true); pickNode(made); q('[data-dropnode]').click(); check('places come and go, loot in a deleted one lands at your feet', ok && !nodeOf(made) && !S.left[made] && G.some(g => g.it.id === 'fork'));
      pickNode('woods'); q('[data-dropnode]').click(); check('delete the one you are in and you are home', S.zone === 'cellar' && ZONE.now.id === 'cellar'); q('[data-undo]').click(); check('undo brings it back', !!nodeOf('woods'));
      check('edits are kept', readWorld(JSON.parse(localStorage.getItem(WORLD_KEY))).nodes.length === many); let text = ''; Object.defineProperty(navigator, 'clipboard', { configurable: true, value: { writeText: t => { text = t; return Promise.resolve(); } } }); q('[data-out]').click(); check('Copy map gives all of it', text.startsWith('Chest Nut map\n{') && JSON.parse(text.slice(14)).nodes.length === many);
      q('[data-fresh]').click(); check('reset brings the first map back', worldText(WORLD) === WORLD_CLEAN && !localStorage.getItem(WORLD_KEY) && MAP.now.id === 'dungeon');

      // the Loot tab
      devGo('loot'); followDev(); check('the map closes with its tab', !ATLAS.open); const l = s => lootPage.querySelector(s); l('.side [data-chest="0"]').click(); check('a chest without a list of its own shows everyday loot', l('[data-part=chest]').textContent.includes('Everyday loot') && l('[data-odds=set0]').textContent === '100%');
      l('[data-attach]').value = 'gems'; l('[data-attach]').dispatchEvent(new Event('change', { bubbles: true })); type(l('[data-chance=set][data-id=gems]'), '300'); check('attach a second set and give it a chance', WORLD.chests['0'].sets.join('|') === 'everyday,100|gems,300' && l('[data-odds=set1]').textContent === '75%' && WD.set === 'gems');
      l('[data-newset]').click(); const mine = WD.set; type(l('[data-setname]'), 'Junk drawer'); type(l('[data-find]'), 'ruby round'); ok = l('.goods').children.length === 1; l('[data-good]').click(); type(l('[data-find]'), ''); l('[data-group=Orbs]').click(); l('[data-good="o:yolo"]').click();
      type(l('[data-chance=item][data-id="o:yolo"]'), '30'); const m = set(mine); check(`a new set takes items from the list (${l('[data-odds=item0]').textContent} ${l('[data-odds=item1]').textContent})`, ok && m.name === 'Junk drawer' && m.items.join('|') === 'l_gem_ruby_round,10|o:yolo,30' && l('[data-odds=item1]').textContent === '75%');
      type(l('[data-times=min]'), '2'); check('two of two is always both', m.min === 2 && m.max === 2 && l('[data-odds=item0]').textContent === '100%'); l('[data-how="set each"]').click(); check('or each by itself', m.how === 'each' && l('[data-odds=item0]').textContent === '10%' && !l('[data-times]'));
      l('[data-out-of=item][data-id="o:yolo"]').click(); ok = m.items.length === 1; l('[data-dropset]').click(); ok &&= !set(mine); WD.set = 'gems'; drawLoot(); l('[data-dropset]').click(); check('sets can be deleted, chests let go of them', ok && !set('gems') && !Object.values(WORLD.chests).some(c => c.sets.some(p => p[0] === 'gems')));
      l('[data-out]').click(); check('Copy loot gives all of it', !JSON.parse(text.slice(15)).sets.some(s => s.id === 'gems')); l('[data-fresh]').click(); check('reset brings the first tables back', worldText(WORLD) === WORLD_CLEAN);
      { const s = Object.assign(document.createElement('input'), { type: 'text' }); lootPage.append(s); const had = S.wait; s.dispatchEvent(new KeyboardEvent('keydown', { key: ' ', code: 'Space', bubbles: true, cancelable: true })); s.dispatchEvent(new KeyboardEvent('keydown', { key: 'm', code: 'KeyM', bubbles: true })); check('typing doesn\'t pop chests or open the map', S.wait === had && !ATLAS.open); s.remove(); }
      delete navigator.clipboard; devGo('fonts'); toggleDev(false); dispatchEvent(new KeyboardEvent('keydown', { code: 'KeyM', key: 'm' })); ok = ATLAS.open; dispatchEvent(new KeyboardEvent('keydown', { key: 'Escape' })); check('M opens the map, Escape closes it', ok && !ATLAS.open);
    }

    // pacing: tab open 8 hours a day, wears whatever makes the number go up
    S = fresh(); S.mute = true; G = []; cachedStats = null; const out = [];
    for (let day = 1; day <= 30; day++) {
      for (let i = (day === 1 ? 100 : 0) + 480; i--;) {
        gainXp(10);
        for (const it of rollLoot(Math.random() < GOLD_CHANCE ? GOLDEN : '0')) if (it.t === 'c') S.coins += it.n; else if (it.t === 'm') stow(S.bag, it);
        else if (it.t === 'g') { const s = slotFor(it), o = S.gear[s], a = peen(); S.gear[s] = it; cachedStats = null; if (peen() < a) { if (o) S.gear[s] = o; else delete S.gear[s]; cachedStats = null; } }
      }
      S.attr.girth += S.pts; S.pts = 0; cachedStats = null; S.top = Math.max(S.top, peen());
      for (let again = true; again;) { again = false; for (const p of [...PIECES].reverse()) if (canMake(p)) { make(p); again = true; } }
      if ([1, 2, 3, 7, 14, 30].includes(day)) out.push(`day ${day}: level ${S.lvl}, ${tall(peen())} (${RANKS[rankAt(peen())][1]}), monument ${tall(S.cm)}, ${fmt(S.coins)} gold`);
    }
    log.push(...out);
    const pre = document.createElement('pre'); pre.id = 'selftest'; pre.textContent = '\nSELFTEST\n' + log.join('\n') + '\nENDTEST\n'; document.body.append(pre);
  }
  console.log('SCENE DONE');      // tools/build.ps1 wants to see this, or the picture is of a page that wasn't up yet
});
