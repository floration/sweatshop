// Only bundled into obj/test.html, never into the game. The scene comes from the #hash.
fontReady.then(ok => {
  const scene = location.hash.slice(1), log = [], check = (n, c) => log.push((c ? 'ok   ' : 'FAIL ') + n);
  const click = t => document.querySelector(`[data-tab=${t}]`).click();
  const give = n => { for (const it of ITEMS) { S.inv[it.id] = Math.ceil(n / [1, 2, 4, 10, 40, 200][it.rar]); S.found[it.id] = 1; } dirty = true; };
  S.mute = true;
  if (scene === 'many') { S.wait = 539; S.gold = 11; }
  if (scene === 'huge') { S.wait = 2600; S.gold = 50; }
  if (scene === 'pop') { S.wait = 539; S.gold = 11; setTimeout(() => $('popAll').click(), 2500); }
  if (scene === 'haul') setTimeout(() => $('popAll').click(), 1500);
  if (scene === 'stash') { give(60); S.shiny = { duck: 1, crwn: 1 }; sel = ITEM.duck; }
  if (scene === 'peen') { give(60); S.cm = 700; S.tower = ['pan', 'bou', 'tot', 'col', 'pyr', 'pil', 'obe', 'jud', 'lav', 'cin', 'moo', 'tab', 'pai', 'nut', 'pan', 'bou', 'tot', 'pyr']; click('peen'); }
  if (scene === 'brags') { give(60); S.popped = 1234; checkBrags(); click('brags'); banner('+439 chests while you were busy', 60000); }
  if (scene === 'card') { give(1); S.cm = 72000; S.popped = 4210; S.maxWait = 539; S.bestOpen = 9e7; S.tower = ['pil', 'obe', 'jud', 'lav', 'cin', 'moo', 'tab', 'nut'];
    const c = drawCard(); c.style.cssText = 'position:fixed;left:0;top:0;z-index:9'; document.body.append(c); }
  if (scene === 'font') {
    const d = document.createElement('div');
    d.style.cssText = 'position:fixed;inset:0;z-index:9;background:#2b130e;padding:20px;font-size:48px;line-height:60px';
    d.textContent = 'ABCDEFGHIJKLM NOPQRSTUVWXYZ 0123456789 (539) .,:!?\'"-+/%&#=<>*_ \u00d7\u2605\u2713 The quick brown fox jumps over the lazy dog'; document.body.append(d);
  }
  if (scene === 'sprites') {
    const d = document.createElement('div');
    d.style.cssText = 'position:fixed;inset:0;z-index:9;background:#3d1d14;padding:10px';
    d.innerHTML = ITEMS.map(i => `<img src="${i.url}" style="width:112px;height:112px;margin:8px">`).join(''); document.body.append(d);
  }
  if (scene === 'self') {
    check('font loads', ok && document.fonts.check('24px Conker'));
    check('30 items, art fits', ITEMS.length === 30 && ITEMS.every(i => i.art.length <= 12 && i.art.every(r => r.length <= 12)));
    check('chest art is square', CHEST_ART.every(r => r.length === 20) && CHEST_SMALL.every(r => r.length === 10));
    check('every item is used by a piece', ITEMS.every(i => PIECES.some(p => p.cost[i.id])));
    check('starts with 100', S.wait === 100 && document.title.startsWith('(100)'));
    S.last -= 439 * CHEST_MS; tick();
    check('439 minutes makes (539)', S.wait === 539 && document.title.startsWith('(539)'));
    S.last += 1e7; tick(); check('clock going backwards is harmless', S.wait === 539);
    S.last = Date.now();
    resize(); rebuild(bestMode());
    for (let i = 0; i < 300; i++) frame(0.03);
    check('pile holds all 539', onField() === 539);
    check('golds all on the pile', cols.flat().filter(b => b.pal === 4).length === S.gold);
    $('popAll').click();
    for (let i = 0; i < 900 && S.wait; i++) frame(0.016);
    check('pop all empties it', S.wait === 0 && S.gold === 0 && onField() === 0);
    check('539 chests = 539 items', Object.values(S.inv).reduce((a, b) => a + b, 0) === 539 && S.popped === 539);
    const n = S.inv.fork = 12; smush(ITEM.fork, Infinity); check('smush keeps the remainder', S.inv.fork === n - 10);
    give(60); const f = S.inv.butt, cm = S.cm; check('build', make(PIECE.pan) && S.inv.butt === f - 4 && S.cm > cm);
    check('locked piece refuses', !make(PIECE.nut));
    const rt = parse(atob(btoa(JSON.stringify(S)))); check('save round trip', JSON.stringify(rt) === JSON.stringify(S));
    let bad = 0; for (const t of ['null', '{}', '[]', 'x']) try { parse(t); } catch { bad++; } check('junk saves rejected', bad === 4);
    // pacing: a greedy player with the tab open 8 hours a day
    S = fresh(); let out = [];
    for (let day = 1; day <= 60; day++) {
      const c = (day === 1 ? 100 : 0) + 480;
      for (let i = 0; i < c; i++) { const g = Math.random() < GOLD_CHANCE; gain(pick(BY_RAR[roll(g ? GOLD_WEIGHTS : WEIGHTS)])); }
      for (let again = true; again;) {
        again = false;
        for (const p of [...PIECES].reverse()) if (canMake(p)) { for (const [it, k] of priceOf(p)) S.inv[it.id] -= k; S.cm += heightOf(p); S.made[p.id] = (S.made[p.id] || 0) + 1; again = true; }
      }
      if ([1, 2, 3, 5, 7, 14, 30, 60].includes(day)) out.push(`day ${day}: ${tall(S.cm)} (${RANKS[rankAt(S.cm)][1]}), ${ITEMS.filter(i => S.found[i.id]).length}/30, ${Object.keys(S.shiny).length} shiny`);
    }
    log.push(...out);
    const pre = document.createElement('pre'); pre.id = 'selftest'; pre.textContent = '\nSELFTEST\n' + log.join('\n') + '\nENDTEST\n'; document.body.append(pre);
  }
});
