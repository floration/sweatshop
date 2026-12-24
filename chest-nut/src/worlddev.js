// The World tab of the dev panel: the zones on the map, how they look and who lives there. The Loot tab: loot sets and which
// chests have them. Both change WORLD (world.js) and the running game right away, and stay in this browser.
const WD = { node: '', link: false, map: true, show: 'mobs', look: '0', set: EVERYDAY, group: 'Anything', find: '', undo: [], last: '' };
const worldPage = devEl.querySelector('[data-page=world]'), lootPage = devEl.querySelector('[data-page=loot]');
const worldOpen = () => !devEl.hidden && !worldPage.hidden, lootOpen = () => !devEl.hidden && !lootPage.hidden;
const plain = (v, n = 40) => v.replace(/[<>&"]/g, '').slice(0, n), nodeAt = () => nodeOf(WD.node) || ZONE.now, setAt = () => WORLD.sets.find(s => s.id === WD.set) || WORLD.sets[0];
const freeId = (word, all) => { let i = 1; while (all.some(a => a.id === word + i)) i++; return word + i; };
const flip = (list, v) => { const i = list.indexOf(v); if (i < 0) list.push(v); else list.splice(i, 1); };

worldPage.innerHTML = `<div class="caps"><button data-addnode>New place</button><button data-link>Roads</button><button data-dropnode>Delete</button><button data-goto>Go there</button></div>
  <label class="field">Name <input type="text" data-name maxlength="40"></label>
  <label class="field">Background <select data-ground>${MAPS.map(m => `<option value="${m.id}">${m.name}</option>`).join('')}</select></label>
  <div class="caps"><button data-home>Start here</button><button data-chart>Map</button></div>
  <div class="caps"><button data-show="mobs"></button><button data-show="chests"></button></div>
  <p data-count></p>
  <div class="list"><div data-in="mobs">${MOB_KINDS.map(k => `<h4>${k.name}<button data-kindof="${k.name}">All</button></h4><div class="racks mobs">${k.looks.map(l => `<button data-mob="${l}" aria-label="${mobName(l)}"><img alt="" src="${url('mob' + l)}"><small>${mobName(l)}</small></button>`).join('')}</div>`).join('')}</div>
  <div data-in="chests"><div class="racks">${CHEST_LOOKS.filter(l => l !== GOLDEN).map(l => `<button data-chest="${l}" aria-label="${chestName(l)}"><img alt="" src="${url('chest' + l)}"><small>${chestName(l)}</small></button>`).join('')}</div></div></div>
  <div class="caps"><button data-undo>Undo</button><button data-fresh="nodes">Reset map</button><button data-out="nodes">Copy map</button></div>`;
lootPage.innerHTML = `<div class="loot"><div class="list side">${CHEST_LOOKS.map(l => `<button data-chest="${l}"><img alt="" src="${url('small' + l)}"><span>${chestName(l)}<small></small></span></button>`).join('')}</div>
  <div class="list main"><section data-part="chest"></section><section data-part="sets"></section><section data-part="set"></section>
  <section><h4>Add items to it</h4><label class="field">Search <input type="text" data-find placeholder="sword, ruby, bread"></label><div class="kinds">${[...new Set(Object.values(LOOT_KEYS).map(k => k.group))].map(g => `<button data-group="${g}">${g}</button>`).join('')}</div><div class="goods"></div></section></div></div>
  <div class="caps"><button data-undo>Undo</button><button data-fresh="loot">Reset loot</button><button data-out="loot">Copy loot</button></div>`;

// ---- every change goes through here. word: what is being typed or dragged, so that is one step to undo and not fifty
function worldEdit(change, word = '') {
  const was = worldText(WORLD);
  change();
  if (worldText(WORLD) === was) return;
  if (!word || word !== WD.last) { WD.undo.push(was); if (WD.undo.length > 200) WD.undo.shift(); }
  WD.last = word;
  worldChanged(word);
}
function worldChanged(word) {
  const t = worldText(WORLD);
  try { if (t === WORLD_CLEAN) localStorage.removeItem(WORLD_KEY); else localStorage.setItem(WORLD_KEY, t); } catch {}
  for (const z in S.left) if (!nodeOf(z)) { for (const it of S.left[z]) { delete it.gx; delete it.gy; lay(it, 0, 0, true); } delete S.left[z]; }      // its zone is gone, so it lands here
  const now = nodeOf(S.zone);
  if (!now) travel(homeNode().id, true);
  else {
    ZONE.now = now;
    if (now.map !== ZONE.map) { arrive(); drawBack(); drawMaps(); relabel(); } else put($('place'), 'textContent', now.name);
    if (now.mobs.length) dens.forEach((m, i) => { if (!now.mobs.includes(m.pal)) { m.pal = newMob(dens.slice(0, i).map(o => o.pal)); m.hp = BOSS_HITS; } });
    if (now.chests.length) stack.forEach((c, i) => { if (c.pal !== GOLDEN && !now.chests.includes(c.pal)) c.pal = newLook(stack.slice(Math.max(0, i - 6), i).map(o => o.pal)); });
  }
  save(); drawAtlas(); drawWorld(); drawLoot(word);
}
function worldBack(t) { const w = readWorld(JSON.parse(t)); for (const k of ['nodes', 'sets', 'chests']) WORLD[k] = w[k]; }
function worldKeys(page) {       // the row at the bottom of both tabs
  page.addEventListener('focusout', () => { WD.last = ''; });
  page.addEventListener('click', e => {
    const b = e.target.closest('button'), d = b && b.dataset; if (!d) return;
    if ('undo' in d && WD.undo.length) { worldBack(WD.undo.pop()); WD.last = ''; worldChanged(); }
    if (d.fresh) worldEdit(() => { const w = JSON.parse(WORLD_CLEAN); if (d.fresh === 'nodes') WORLD.nodes = w.nodes; else { WORLD.sets = w.sets; WORLD.chests = w.chests; } });
    if (d.out) {
      const t = `Chest Nut ${d.out === 'nodes' ? 'map' : 'loot'}\n` + JSON.stringify(d.out === 'nodes' ? { nodes: WORLD.nodes } : { sets: WORLD.sets, chests: WORLD.chests }), old = b.textContent;
      const done = () => { b.textContent = 'Copied'; setTimeout(() => { b.textContent = old; }, 1500); };
      navigator.clipboard ? navigator.clipboard.writeText(t).then(done, () => prompt('Copy this:', t)) : prompt('Copy this:', t);
    }
  });
}
worldKeys(worldPage); worldKeys(lootPage);
const worldFoot = page => {
  const clean = JSON.parse(WORLD_CLEAN), same = page === worldPage ? JSON.stringify(WORLD.nodes) === JSON.stringify(clean.nodes) : JSON.stringify([WORLD.sets, WORLD.chests]) === JSON.stringify([clean.sets, clean.chests]);
  page.querySelector('[data-undo]').disabled = !WD.undo.length; page.querySelector('[data-fresh]').disabled = same;
};
const fillIn = (el, v) => { if (document.activeElement !== el || WD.last === '') { if (el.value !== String(v)) el.value = v; } };      // not under somebody's fingers

// ---- the World tab
function followDev() {           // the panel was opened, closed or turned to another tab
  const want = worldOpen() && WD.map;
  if (want && !ATLAS.edit) openAtlas(true, true); else if (!want && ATLAS.edit) openAtlas(false);
  drawWorld(); drawLoot();
}
function drawWorld() {
  if (!worldOpen()) return;
  const n = nodeAt(), q = s => worldPage.querySelector(s), list = n[WD.show]; WD.node = n.id;
  fillIn(q('[data-name]'), n.name); q('[data-ground]').value = n.map;
  q('[data-link]').setAttribute('aria-pressed', WD.link); q('[data-home]').setAttribute('aria-pressed', !!n.home); q('[data-chart]').setAttribute('aria-pressed', WD.map);
  q('[data-dropnode]').disabled = WORLD.nodes.length < 2; q('[data-goto]').disabled = n === ZONE.now;
  for (const [k, name] of [['mobs', 'Monsters'], ['chests', 'Chests']]) { const b = q(`[data-show="${k}"]`); b.setAttribute('aria-pressed', WD.show === k); b.textContent = `${name}: ${n[k].length || 'any'}`; q(`[data-in="${k}"]`).hidden = WD.show !== k; }
  q('[data-count]').textContent = list.length ? `Only these ${list.length} turn up here.` + (WD.show === 'chests' ? ' Golden ones always can.' : '') : `None picked, so any ${WD.show === 'mobs' ? 'monster' : 'chest'} can turn up here.`;
  for (const b of worldPage.querySelectorAll('[data-mob]')) { b.setAttribute('aria-pressed', n.mobs.includes(b.dataset.mob)); if (!b.firstChild.style.width) b.firstChild.style.width = pic('mob' + b.dataset.mob).width + 'px'; }
  for (const b of worldPage.querySelectorAll('[data-chest]')) b.setAttribute('aria-pressed', n.chests.includes(b.dataset.chest));
  for (const b of worldPage.querySelectorAll('[data-kindof]')) b.textContent = looksOf(b.dataset.kindof).every(l => n.mobs.includes(l)) ? 'None' : 'All';
  worldFoot(worldPage);
}
function pickNode(id) { WD.node = id; drawWorld(); drawAtlas(); }
worldPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset, n = nodeAt(); if (!d) return;
  if (d.show) { WD.show = d.show; worldPage.querySelector('.list').scrollTop = 0; drawWorld(); }
  if ('link' in d) { WD.link = !WD.link; drawWorld(); drawAtlas(); }
  if ('chart' in d) { WD.map = !WD.map; followDev(); }
  if ('goto' in d) { travel(n.id, true); drawWorld(); drawAtlas(); }
  if ('home' in d) worldEdit(() => { for (const o of WORLD.nodes) o.home = o === n ? 1 : 0; });
  if (d.mob) worldEdit(() => flip(n.mobs, d.mob));
  if (d.chest) worldEdit(() => flip(n.chests, d.chest));
  if (d.kindof) worldEdit(() => { const of = looksOf(d.kindof), all = of.every(l => n.mobs.includes(l)); n.mobs = n.mobs.filter(l => !of.includes(l)); if (!all) n.mobs.push(...of); });
  if ('addnode' in d) worldEdit(() => {      // next to the chosen one with a road to it, where there is room
    let at = [0.5, 0.5], far = -1;
    for (let i = 0; i < 48; i++) { const a = i / 16 * Math.PI * 2, r = 0.16 + Math.floor(i / 16) * 0.08, p = [n.x + Math.cos(a) * r, n.y + Math.sin(a) * r * 1.5]; if (p.some(v => v < 0.02 || v > 0.98)) continue; const f = Math.min(0.2, ...WORLD.nodes.map(o => Math.hypot(o.x - p[0], (o.y - p[1]) / 1.5))); if (f > far + 0.001) { far = f; at = p; } }
    const id = freeId('zone', WORLD.nodes); WORLD.nodes.push({ id, name: 'New place', x: +at[0].toFixed(3), y: +at[1].toFixed(3), map: n.map, home: 0, to: [n.id], mobs: [], chests: [] }); WD.node = id;
  });
  if ('dropnode' in d && WORLD.nodes.length > 1) worldEdit(() => {
    WORLD.nodes = WORLD.nodes.filter(o => o !== n); for (const o of WORLD.nodes) o.to = o.to.filter(t => t !== n.id);
    if (n.home) WORLD.nodes[0].home = 1; WD.node = '';
  });
});
worldPage.addEventListener('input', e => {
  const n = nodeAt();
  if ('name' in e.target.dataset) worldEdit(() => { n.name = plain(e.target.value).trim() || 'Nowhere'; }, 'name ' + n.id);
  if ('ground' in e.target.dataset) worldEdit(() => { n.map = e.target.value; });
});
let nodeDrag = null;             // on the map itself, only while the tab is open
$('chart').addEventListener('pointerdown', e => {
  if (!ATLAS.edit || e.button) return;
  const id = e.target.closest('[data-node]')?.dataset.node; if (!id) return;
  e.preventDefault();
  if (WD.link) {
    const a = nodeAt(), b = nodeOf(id);
    if (a === b) return;
    worldEdit(() => { if (roadsOf(a).includes(b)) { a.to = a.to.filter(t => t !== b.id); b.to = b.to.filter(t => t !== a.id); } else a.to.push(b.id); });
    return;
  }
  const n = nodeOf(id); nodeDrag = { id, x: e.clientX, y: e.clientY, from: [n.x, n.y], going: false, word: 'drag ' + performance.now() }; pickNode(id);
});
addEventListener('pointermove', e => {
  const d = nodeDrag; if (!d) return;
  if (!(e.buttons & 1) || !ATLAS.edit || !nodeOf(d.id)) { nodeDrag = null; return; }
  const dx = (e.clientX - d.x) / U, dy = (e.clientY - d.y) / U;
  if (!d.going && Math.hypot(dx, dy) < 4) return;
  d.going = true;
  worldEdit(() => { const n = nodeOf(d.id); n.x = +clamp(d.from[0] + dx / (ATLAS.w - ATLAS_X * 2), 0, 1).toFixed(3); n.y = +clamp(d.from[1] + dy / (ATLAS.h - ATLAS_Y * 2), 0, 1).toFixed(3); }, d.word);
});
for (const n of ['pointerup', 'pointercancel']) addEventListener(n, () => { nodeDrag = null; });

// ---- the Loot tab
const percent = v => v <= 0 ? '0%' : v < 0.001 ? '<0.1%' : v < 0.0995 ? (v * 100).toFixed(1) + '%' : Math.round(v * 100) + '%';
const chanceRow = (kind, id, pic, name, chance, i) => `<div class="row"${kind === 'item' ? ` title="${name}"` : ''}>${pic ? `<img alt="" src="${url(pic)}">` : ''}<${kind === 'set' ? `button data-set="${id}"` : 'span'}>${name}</${kind === 'set' ? 'button' : 'span'}><input type="number" min="0" max="1000" step="any" data-chance="${kind}" data-id="${id}" value="${chance}" aria-label="Chance of ${name}"><output data-odds="${kind}${i}"></output><button data-out-of="${kind}" data-id="${id}" aria-label="Take out ${name}">x</button></div>`;
const howRow = (kind, how, one, each) => `<div class="caps"><button data-how="${kind} pick" aria-pressed="${how === 'pick'}">${one}</button><button data-how="${kind} each" aria-pressed="${how === 'each'}">${each}</button></div>`;
function drawOdds() {            // only the numbers, so typing a chance isn't interrupted
  const c = chestLoot(WD.look), s = setAt(), show = (kind, all) => all.forEach((v, i) => { const o = lootPage.querySelector(`[data-odds="${kind}${i}"]`); if (o) o.textContent = percent(v); });
  show('set', oddsIn(c.sets, c.how)); show('item', oddsIn(s.items, s.how, s.min, s.max));
}
function drawLoot(word = '') {
  if (!lootOpen()) return;
  const c = chestLoot(WD.look), s = setAt(), part = n => lootPage.querySelector(`[data-part=${n}]`); WD.set = s.id;
  for (const b of lootPage.querySelectorAll('.side [data-chest]')) {
    const of = chestLoot(b.dataset.chest).sets.map(p => WORLD.sets.find(x => x.id === p[0]).name);
    b.setAttribute('aria-pressed', b.dataset.chest === WD.look); put(b.querySelector('small'), 'textContent', of.length ? of.join(', ') : 'Empty');
  }
  worldFoot(lootPage);
  if (/^(chance|setname|times)/.test(word)) { drawOdds(); if (word.startsWith('setname')) for (const b of lootPage.querySelectorAll(`[data-set="${s.id}"]`)) b.textContent = s.name; return; }
  part('chest').innerHTML = `<h4>${chestName(WD.look)} chest</h4>${howRow('chest', c.how, 'Pick one set', 'Roll every set')}
    ${c.sets.map(([id, n], i) => chanceRow('set', id, '', WORLD.sets.find(x => x.id === id).name, n, i)).join('') || '<p>No loot sets, so it is always empty.</p>'}
    <div class="caps"><select data-attach aria-label="Attach a loot set"><option value="">Attach a loot set</option>${WORLD.sets.filter(x => !c.sets.some(p => p[0] === x.id)).map(x => `<option value="${x.id}">${x.name}</option>`).join('')}</select><button data-usual${WORLD.chests[WD.look] ? '' : ' disabled'}>Only everyday loot</button></div>`;
  part('sets').innerHTML = `<h4>Loot sets</h4><div class="kinds">${WORLD.sets.map(x => `<button data-set="${x.id}" aria-pressed="${x === s}">${x.name}</button>`).join('')}<button data-newset>+ New</button></div>`;
  const used = CHEST_LOOKS.filter(l => chestLoot(l).sets.some(p => p[0] === s.id));
  part('set').innerHTML = `<label class="field">Name <input type="text" data-setname maxlength="40" value="${s.name}"></label>${howRow('set', s.how, 'Pick some items', 'Roll every item')}
    ${s.how === 'pick' ? `<label class="field times">Picks <span><input type="number" min="0" max="10" data-times="min" value="${s.min}" aria-label="At least"> to <input type="number" min="0" max="10" data-times="max" value="${s.max}" aria-label="At most"> different items</span></label>` : '<p>Every item has its own percent chance to drop. That can be several, or none.</p>'}
    ${s.items.map(([k, n], i) => chanceRow('item', k, LOOT_KEYS[k].pic, LOOT_KEYS[k].name, n, i)).join('') || '<p>Nothing in it yet. Click items below to add them.</p>'}
    <p>In ${used.length === CHEST_LOOKS.length ? 'every chest' : used.length ? used.length + ` chest${used.length > 1 ? 's' : ''}: ` + used.slice(0, 8).map(chestName).join(', ') + (used.length > 8 ? '...' : '') : 'no chest yet'}.</p>
    <div class="caps"><button data-copyset>Duplicate set</button><button data-dropset${s.id === EVERYDAY ? ' disabled' : ''}>Delete set</button></div>`;
  drawGoods(); drawOdds();
}
function drawGoods() {
  const words = WD.find.toLowerCase().split(/\s+/).filter(Boolean), has = new Set(setAt().items.map(p => p[0])), most = 140;
  const all = Object.entries(LOOT_KEYS).filter(([, k]) => words.length ? words.every(w => (k.name + ' ' + k.group).toLowerCase().includes(w)) : k.group === WD.group);
  for (const b of lootPage.querySelectorAll('[data-group]')) b.setAttribute('aria-pressed', !words.length && b.dataset.group === WD.group);
  lootPage.querySelector('.goods').innerHTML = all.slice(0, most).map(([k, v]) => `<button data-good="${k}" aria-pressed="${has.has(k)}"><img alt="" src="${url(v.pic)}"><small>${v.name}</small></button>`).join('') + (all.length > most ? `<p>And ${all.length - most} more, search for something narrower.</p>` : all.length ? '' : '<p>Nothing is called that.</p>');
}
const ownChest = () => WORLD.chests[WD.look] ||= structuredClone(chestLoot(WD.look));      // the first change gives a chest a list of its own
lootPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset, s = setAt(); if (!d) return;
  if (d.chest) { WD.look = d.chest; drawLoot(); lootPage.querySelector('.main').scrollTop = 0; }
  if (d.set) { WD.set = d.set; drawLoot(); }
  if (d.group) { WD.group = d.group; WD.find = lootPage.querySelector('[data-find]').value = ''; drawGoods(); }
  if (d.how) { const [what, how] = d.how.split(' '); worldEdit(() => { (what === 'chest' ? ownChest() : s).how = how; }); }
  if (d.outOf === 'set') worldEdit(() => { const c = ownChest(); c.sets = c.sets.filter(p => p[0] !== d.id); });
  if (d.outOf === 'item') worldEdit(() => { s.items = s.items.filter(p => p[0] !== d.id); });
  if (d.good) worldEdit(() => { if (s.items.some(p => p[0] === d.good)) s.items = s.items.filter(p => p[0] !== d.good); else s.items.push([d.good, 10]); });
  if ('usual' in d) worldEdit(() => { delete WORLD.chests[WD.look]; });
  if ('newset' in d) worldEdit(() => { const id = freeId('set', WORLD.sets); WORLD.sets.push({ id, name: 'New set', how: 'pick', min: 1, max: 1, items: [] }); WD.set = id; });
  if ('copyset' in d) worldEdit(() => { const id = freeId('set', WORLD.sets); WORLD.sets.push({ ...structuredClone(s), id, name: plain(s.name.slice(0, 35) + ' copy') }); WD.set = id; });
  if ('dropset' in d && s.id !== EVERYDAY) worldEdit(() => {
    WORLD.sets = WORLD.sets.filter(x => x !== s); WD.set = EVERYDAY;
    for (const l in WORLD.chests) { const c = WORLD.chests[l], had = c.sets.length; c.sets = c.sets.filter(p => p[0] !== s.id); if (had && !c.sets.length) delete WORLD.chests[l]; }      // it had nothing else: back to everyday loot
  });
});
lootPage.addEventListener('input', e => {
  const t = e.target, d = t.dataset, s = setAt(), num = (a, b) => clamp(parseFloat(t.value) || 0, a, b);
  if ('find' in d) { WD.find = t.value; drawGoods(); }
  if (d.chance === 'set') worldEdit(() => { const p = ownChest().sets.find(p => p[0] === d.id); if (p) p[1] = num(0, 1000); }, `chance ${WD.look} ${d.id}`);
  if (d.chance === 'item') worldEdit(() => { const p = s.items.find(p => p[0] === d.id); if (p) p[1] = num(0, 1000); }, `chance ${s.id} ${d.id}`);
  if ('setname' in d) worldEdit(() => { s.name = plain(t.value).trim() || 'Loot'; }, 'setname ' + s.id);
  if (d.times) worldEdit(() => { s[d.times] = Math.round(num(0, 10)); if (d.times === 'min') s.max = Math.max(s.min, s.max); else s.min = Math.min(s.min, s.max); }, `times ${s.id} ${d.times}`);
  if (d.times) lootPage.querySelector(`[data-times="${d.times === 'min' ? 'max' : 'min'}"]`).value = s[d.times === 'min' ? 'max' : 'min'];
});
lootPage.addEventListener('change', e => { if ('attach' in e.target.dataset && e.target.value) { const id = e.target.value; worldEdit(() => { ownChest().sets.push([id, 25]); }); WD.set = id; drawLoot(); } });
