// Notes in the dev panel: right click a monster, item, chest, map, prop or piece of the UI and write down what should change about it.
// Everything with a data-note can have one: the name of its picture in art/, or "ui:<name>" for the parts of the screen below.
// They stay in this browser. The buttons at the bottom of each tab copy or clear all of them together, as one prompt.
const NOTE_KEY = 'chestnut.notes', NOTE_FOOT = '<div class="caps"><button data-notecopy></button><button data-noteclear></button></div>';
let notes = {}, notesGone = null, noteFor = '';      // notesGone: what Clear threw away, until something new is written. noteFor: whose box is open
const canNote = k => FILES[k] || UI_PARTS.some(p => 'ui:' + p[0] === k);

// The UI tab. Parts of the screen: name, where it is. Those that aren't always there have no place.
const UI_PARTS = [['Top bar', 'header'], ['Title', 'h1'], ['Next chest potion', '#next'], ['Top buttons', '#levers'], ['Map button', '#mapBtn'], ['World map', '#chart'],
  ['Character window', '#left'], ['Character tabs', 'nav'], ['Portrait', '#me'], ['XP skull', '#skull'], ['Attributes', '#attrs'], ['Character stats', '#sheet'], ['E-peen tab', '#peen'], ['Brags tab', '#brags'],
  ['Inventory window', '#right'], ['Worn gear', '#doll'], ['Bag', '#bag'], ['Bag tabs', '#tabs'], ['Chest tower', '#maw'], ['Monster column', '#maw2'],
  ['World', '#yard'], ['Chest counter', '#count'], ['Pop them all', '#acts'], ['World buttons', '#floor'], ['Loot labels', ''], ['Item tooltip', ''], ['Messages', ''], ['Welcome back message', ''], ['Brag card', ''], ['Dev window', '#dev'], ['Something else', '']];
const UI_NAMES = { frame: 'Window frame', rim: 'Button rim', rimhot: 'Button rim, mouse over', rimoff: 'Button rim, off', wee: 'Tiny button rim', weehot: 'Tiny button rim, mouse over', weeoff: 'Tiny button rim, off', rope: 'Slot rim', folderon24: 'Open bag tab, small', folderon32: 'Open bag tab', folderon40: 'Open bag tab, big', folderoff24: 'Closed bag tab, small', folderoff32: 'Closed bag tab', folderoff40: 'Closed bag tab, big', board: 'Item info rim', t_board: 'Item info stone', t_plate: 'Button stone', t_plateoff: 'Button stone, off', t_ember: 'Red button stone', t_slab: 'Background stone', t_cell40: 'Dev cells', t_bag20: 'Bag cells', t_page: 'Paper',
  node: 'Map place', nodeoff: 'Map place, not visited', nodehome: 'Map skull, home', nodehere: 'Map place, you are here', nodeway: 'Map chain', nodewaynext: 'Map chain, next place', nodewayoff: 'Map chain, further on', tabgear: 'Equipment tab', tabmats: 'Materials tab', tabfood: 'Consumables tab', tabodd: 'Special tab', crest: 'Inventory skull', maw: 'Tower skull', pelvis: 'Tower bottom', gargoyle: 'Gargoyle', skull: 'XP skull, empty', skullfull: 'XP skull, full', vial: 'Potion, empty', vialfull: 'Potion, full',
  reaper: 'Reaper', reaperbare: 'Reaper, no hood', reaperhead: 'Reaper head', shelf: 'Tower shelf', graves: 'Graves', brag_on: 'Brag, done', brag_off: 'Brag, locked', o_coin: 'Gold',
  mobhurt_colossus: 'Colossus, cracked' };
const UI_KINDS = [['Frames and stone', /^(frame|rim|wee|rope|folder|board|t_)/], ['Ornaments', /^(node|tab|crest|maw|pelvis|vert|garg|skull|vial)/], ['Character', /^(reaper|shelf|graves|brag_|v_|o_coin)/], ['Boss', /^mobhurt/], ['Gear from chests', /^g_/], ['Trinkets and orbs', /^[io]_/], ['Other', /./]];
const uiArt = Object.keys(FILES).filter(k => !/^(l|mob|wee|weehurt|p)_|^chest|^t_floor|^small|small$|^t_bag1/.test(k)), uiPage = devEl.querySelector('[data-page=ui]');      // small ones are the same thing for narrow windows
const uiKindOf = k => UI_KINDS.find(u => u[1].test(k))[0], uiName = k => UI_NAMES[k] || (k[0] === 'g' && BASE[k.slice(2)] || ITEMS.find(i => 'i_' + i.id === k) || k[0] === 'o' && ORB[k.slice(2)] || {}).name || (/^vert\d/.test(k) ? 'Spine ' + (+k[4] + 1) : /^v_/.test(k) ? k[2].toUpperCase() + k.slice(3) + ' potion' : k);
let uiKind = '';
function loadUI() {              // when the tab is first opened: the names come from files further down
  if (uiPage.firstChild) return;
  const kinds = [['Parts of the screen', UI_PARTS.map(p => 'ui:' + p[0])], ...UI_KINDS.map(u => [u[0], uiArt.filter(k => uiKindOf(k) === u[0])])].filter(k => k[1].length);
  uiPage.innerHTML = `<div class="kinds"><button data-uikind="">All</button>${kinds.map(k => `<button data-uikind="${k[0]}">${k[0]} ${k[1].length}</button>`).join('')}</div>
  <div class="list">${kinds.map(([name, all]) => `<section data-of="${name}"><h4>${name}</h4><div class="racks ui">${all.map(k => `<button data-note="${k}">${FILES[k] ? `<img alt="" src="${url(k)}" style="width:${pic(k).width * (Math.max(pic(k).width, pic(k).height) < 72 ? 2 : 1)}px">` : ''}<small>${noteName(k)}</small></button>`).join('')}</div></section>`).join('')}</div>
  <p>Click or right click anything to write down a change. Parts of the screen light up when you point at them.</p>${NOTE_FOOT}`;
  drawUI(); drawNotes();
}
function drawUI() {
  for (const b of uiPage.querySelectorAll('[data-uikind]')) b.setAttribute('aria-pressed', b.dataset.uikind === uiKind);
  for (const s of uiPage.querySelectorAll('[data-of]')) s.hidden = uiKind !== '' && s.dataset.of !== uiKind;
}
const spotBox = document.createElement('div');      // the frame around the part of the screen that is meant
spotBox.className = 'spot'; spotBox.hidden = true; devEl.after(spotBox);
let spotFor = '', spotRuns = false;
function followSpot() {          // stays on it when the window or the layout changes
  spotRuns = !spotBox.hidden && !devEl.hidden;
  if (spotRuns) { showSpot(spotFor); requestAnimationFrame(followSpot); }
}
function showSpot(k) {
  spotFor = k;
  const at = k && UI_PARTS.find(p => 'ui:' + p[0] === k)?.[1], r = at && document.querySelector(at)?.getBoundingClientRect();
  spotBox.hidden = !r || !r.width || !r.height;
  if (!spotBox.hidden) spotBox.style.cssText = `left:${r.left}px;top:${r.top}px;width:${r.width}px;height:${r.height}px`;
  if (!spotBox.hidden && !spotRuns) { spotRuns = true; requestAnimationFrame(followSpot); }
}
uiPage.addEventListener('pointerover', e => showSpot(e.target.closest('[data-note]')?.dataset.note || noteFor));
uiPage.addEventListener('pointerleave', () => showSpot(noteFor));
uiPage.addEventListener('click', e => {
  const d = e.target.closest('button')?.dataset;
  if (!d) return;
  if (d.note) openNote(d.note === noteFor ? '' : d.note);
  if ('uikind' in d) { uiKind = d.uikind; drawUI(); uiPage.querySelector('.list').scrollTop = 0; }
});

const noteBox = document.createElement('div');
noteBox.className = 'note';
noteBox.innerHTML = '<b></b><textarea rows="3" maxlength="1000" placeholder="What should change?"></textarea><div class="caps"><button data-notedone>Done</button><button data-solo></button></div>';
const noteText = noteBox.querySelector('textarea'), noteKind = k => k.startsWith('mob_') ? 'Monsters' : k.startsWith('l_') ? 'Items' : k.startsWith('chest') ? 'Chests' : /^(p_|t_floor)/.test(k) ? 'Maps' : 'UI';
const noteName = k => ({ Monsters: () => mobName(k.slice(3)), Items: () => pickName(k), Chests: () => chestName(k.slice(5)), Maps: () => mapName(k), UI: () => k.startsWith('ui:') ? k.slice(3) : uiName(k) })[noteKind(k)]();
const notesOf = () => ['Monsters', 'Items', 'Chests', 'Maps', 'UI'].flatMap(n => Object.keys(notes).filter(k => noteKind(k) === n));
function notePrompt() {
  const all = notesOf();
  return `Chest Nut changes (${all.length}), leave everything else as it is:` + all.map((k, i) => (i && noteKind(all[i - 1]) === noteKind(k) ? '' : `\n${noteKind(k)}`) + `\n- ${noteName(k)}${k.startsWith('ui:') ? '' : ` (${k})`}: ${notes[k].trim().replace(/\s*\n\s*/g, '\n  ')}`).join('');
}
function noteExtra(k) {          // the second button in the box: what it says and does
  const l = k.slice(k.startsWith('mob_') ? 3 : 5);
  if (k.startsWith('mob_')) return [aloneMob([l]) ? 'Everybody back in the column' : 'Only this one in the column', () => soloMobs([l])];
  if (k.startsWith('p_')) return [aloneProp(k) ? 'All back on the map' : 'Only this one on the map', () => soloProp(k)];
  if (k.startsWith('t_floor')) return mapOf(k) === MAP.now ? undefined : ['Go to this map', () => goMap(mapOf(k).id)];
  if (k.startsWith('l_')) return ['Put one in my bag', () => bagPick(k)];
  if (k.startsWith('chest') && l !== GOLDEN) return [aloneChest(l) ? 'All back in the tower' : 'Only this one in the tower', () => soloChest(l)];
}
function placeNote() {           // under its picture. Bag cells are rows without a grid, there it goes to the end of the row
  noteBox.remove();
  let at = devEl.querySelector(`[data-note="${noteFor}"]`); const top = at.offsetTop;
  if (at.closest('.cells')) while (at.nextElementSibling && at.nextElementSibling.offsetTop === top) at = at.nextElementSibling;
  at.after(noteBox);
}
function openNote(k) {           // '' closes it
  noteFor = k; showSpot(k);
  if (!k) { noteBox.remove(); drawNotes(); return; }
  placeNote();
  noteBox.firstChild.textContent = noteName(k); noteText.value = notes[k] || '';
  drawNotes(); noteBox.scrollIntoView({ block: 'nearest' }); noteText.focus({ preventScroll: true });
}
function saveNotes() {
  try { localStorage.setItem(NOTE_KEY, JSON.stringify(notes)); localStorage.removeItem('chestnut.mobnotes'); } catch {}
  drawNotes();
}
function drawNotes() {
  const n = Object.keys(notes).length;
  for (const b of devEl.querySelectorAll('[data-notecopy]')) { b.textContent = n ? `Copy ${n > 1 ? 'all ' : ''}${n} change${n > 1 ? 's' : ''}` : 'Copy changes'; b.disabled = !n; }
  for (const b of devEl.querySelectorAll('[data-noteclear]')) { b.textContent = !n && notesGone ? 'Put changes back' : 'Clear changes'; b.disabled = !n && !notesGone; }
  for (const b of devEl.querySelectorAll('[data-note]')) { b.classList.toggle('noted', !!notes[b.dataset.note]); b.classList.toggle('open', b.dataset.note === noteFor); }
  const more = noteFor && noteExtra(noteFor), b = noteBox.querySelector('[data-solo]');
  b.hidden = !more; if (more) b.textContent = more[0];
}
noteText.addEventListener('input', () => {
  if (noteText.value.trim()) { notes[noteFor] = noteText.value; notesGone = null; } else delete notes[noteFor];
  saveNotes();
});
noteText.addEventListener('keydown', e => {      // Enter is done, with Shift a new line. The game's own keys stay out of it
  if (e.key !== 'F1') e.stopPropagation();
  if (e.key === 'Escape' || e.key === 'Enter' && !e.shiftKey && !e.isComposing) { e.preventDefault(); openNote(''); }
});
devEl.addEventListener('contextmenu', e => { const k = e.target.closest('[data-note]')?.dataset.note; if (k) openNote(k === noteFor ? '' : k); });
devEl.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset;
  if (!d) return;
  if ('notedone' in d || d.go || 'x' in d) openNote('');
  if ('solo' in d) { noteExtra(noteFor)[1](); drawNotes(); }
  if ('noteclear' in d) {
    if (Object.keys(notes).length) { notesGone = notes; notes = {}; } else { notes = notesGone || {}; notesGone = null; }
    noteText.value = notes[noteFor] || ''; saveNotes();
  }
  if ('notecopy' in d) {
    const t = notePrompt();
    navigator.clipboard.writeText(t).then(() => { b.textContent = 'Copied'; setTimeout(drawNotes, 1500); }, () => prompt('Copy this:', t));
  }
});
function readNotes() {           // the first notes were only for monsters and had a place of their own
  const read = k => { try { return Object.entries(JSON.parse(localStorage.getItem(k)) || {}); } catch { return []; } };
  notes = Object.fromEntries([...read('chestnut.mobnotes').map(([l, t]) => ['mob' + l, t]), ...read(NOTE_KEY)].filter(([k, t]) => canNote(k) && typeof t === 'string' && t.trim()));
}
readNotes();
