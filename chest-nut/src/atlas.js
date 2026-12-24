// Going from zone to zone, and the map you do it on. What the zones are is in world.js, the World tab (worlddev.js) moves
// them around on this same map. What you leave on the ground stays in its zone (S.left) until you come back.
const ATLAS = { open: false, edit: false, w: 0, h: 0, hot: '' }, ATLAS_X = 62, ATLAS_Y = 54;      // the margin around the outermost nodes

const canGo = n => n === ZONE.now || !!S.been[n.id] || roadsOf(n).some(o => S.been[o.id]);
function arrive() {              // the save says where you are, or it is a new one
  const n = nodeOf(S.zone) || homeNode();
  ZONE.now = n; ZONE.map = n.map; S.zone = n.id; S.been[n.id] = 1;
  MAP.now = MAPS.find(m => m.id === n.map); if (mapShown) mapShown = MAP.now.id;
  put($('place'), 'textContent', n.name);
}
function crowd() {               // new chests and monsters come down
  stack = []; dens = []; bits.length = 0; denCount = denShake = 0; fill(); fillDen();
}
function travel(id, free) {      // free: the dev panel goes anywhere
  const n = nodeOf(id);
  if (!n || n === ZONE.now || !(free || canGo(n))) return false;
  chain.on = false; letGo(); mouse.x = -99; hideTip(); haul = newHaul();
  const rest = G.map(g => ({ ...g.it, gx: +g.x.toFixed(3), gy: +g.y.toFixed(3) }));
  if (rest.length) S.left[S.zone] = rest; else delete S.left[S.zone];
  S.zone = n.id; arrive();
  drawBack(); drawMaps();
  G = []; for (const it of S.left[n.id] || []) lay(it, 0, 0, true);
  delete S.left[n.id];
  relabel(); crowd(); dirty = true; save();
  note(120, 60, 0.35, 0.4, 'sawtooth'); note(330, 495, 0.4, 0.12, 'triangle', 0.12);
  banner(n.name, 3500);
  return true;
}

const atlasSpot = n => [Math.round(ATLAS_X + n.x * (ATLAS.w - ATLAS_X * 2)), Math.round(ATLAS_Y + n.y * (ATLAS.h - ATLAS_Y * 2))];
// The name goes beside, under or over its node, wherever it covers the least: roads, other places and names that are there already.
// Gives the middle of the text, measured from the node.
function nameSpot(n, wide, roads, names) {
  const [x, y] = atlasSpot(n), tall = 24, here = n === ZONE.now, side = here ? 60 : 35, out = here ? 38 : 30, roof = out + (n.home ? 20 : 0), w = wide / 2;
  let best = null, least = 1e9;
  for (const [dx, dy, dislike] of [[side + w, 0, 0], [-side - w, 0, 1], [0, out + 12, 2], [0, -roof - 12, 3], [w - 22, out + 12, 4], [22 - w, out + 12, 4], [w - 22, -roof - 12, 5], [22 - w, -roof - 12, 5], [w + 14, out + 12, 6], [-w - 14, out + 12, 6], [w + 14, -roof - 12, 7], [-w - 14, -roof - 12, 7]]) {
    const l = x + dx - w - 4, r = x + dx + w + 4, t = y + dy - tall / 2, b = y + dy + tall / 2; let bad = dislike;
    if (l < 24 || r > ATLAS.w - 24 || t < 24 || b > ATLAS.h - 40) bad += 1000;
    for (const [a, c, u, v] of roads) for (let i = 0; i <= 60; i++) { const px = a + (u - a) * i / 60, py = c + (v - c) * i / 60; if (px > l && px < r && py > t - 4 && py < b + 4) bad += 8; }
    for (const o of WORLD.nodes) { const [u, v] = atlasSpot(o), wd = o === ZONE.now ? 80 : 54, ht = o === ZONE.now ? 38 : 30; if (o !== n && u + wd > l && u - wd < r && v + ht > t && v - ht - (o.home ? 20 : 0) < b) bad += u + wd - 24 > l && u - wd + 24 < r ? 150 : 40; }
    for (const [q, s, k, m] of names) if (q < r && k > l && s < b && m > t) bad += 200;
    if (bad < least) { least = bad; best = [dx, dy, [l, t, r, b]]; }
  }
  names.push(best[2]);
  return best;
}
const atlasFont = document.createElement('canvas').getContext('2d');
function drawAtlas() {
  if (!ATLAS.open) return;
  const c = $('atlasPaper'), w = $('chart').clientWidth, h = $('chart').clientHeight;
  if (c.width !== w || c.height !== h) drawPage(c, w, h);
  ATLAS.w = w; ATLAS.h = h;
  const known = n => ATLAS.edit || !!S.been[n.id], lines = [];
  for (const [i, n] of WORLD.nodes.entries()) for (const o of WORLD.nodes.slice(i + 1)) if (roadsOf(n).includes(o)) lines.push([...atlasSpot(n), ...atlasSpot(o), known(n) && known(o) ? 'known' : known(n) || known(o) ? 'next' : 'dark']);
  // each road is a chain, always drawn from left to right so the light stays on top; the ones you know lie over the others
  $('roads').innerHTML = ['dark', 'next', 'known'].flatMap(k => lines.filter(l => l[4] === k).map(([x, y, u, v]) => {
    if (u < x) [x, y, u, v] = [u, v, x, y];
    return `<b><i class="${k}" style="left:${x}px;top:${y}px;width:${Math.round(Math.hypot(u - x, v - y))}px;transform:rotate(${Math.atan2(v - y, u - x).toFixed(4)}rad)"></i></b>`;
  })).join('');
  atlasFont.font = gameFont(24); atlasFont.letterSpacing = DEV.space + 'px';
  const focus = document.activeElement?.dataset?.node, names = [];
  $('places').innerHTML = WORLD.nodes.map(n => {
    const [x, y] = atlasSpot(n), here = n === ZONE.now, go = ATLAS.edit || canGo(n), art = here ? 'nodehere' : known(n) ? 'node' : 'nodeoff', [dx, dy] = nameSpot(n, atlasFont.measureText(cased(n.name)).width, lines, names);
    return `<button data-node="${n.id}" class="${here ? ' here' : ''}${go ? '' : ' shut'}${ATLAS.edit && n.id === WD.node ? ' chosen' : ''}" style="left:${x}px;top:${y}px;--orb:var(--${art})"${here ? ' aria-current="location"' : ''}><i></i>${n.home ? '<b></b>' : ''}<span style="left:${Math.round(28 + dx)}px;top:${Math.round(28 + dy)}px">${n.name}</span></button>`;
  }).join('');
  if (focus) $('places').querySelector(`[data-node="${focus}"]`)?.focus();
  hintAtlas();
}
function hintAtlas(id = ATLAS.hot) {
  ATLAS.hot = id;
  const n = nodeOf(id), rest = n && n !== ZONE.now && S.left[id]?.length;
  put($('chartHint'), 'textContent', ATLAS.edit ? WD.link ? 'Click a place to build or tear down a road.' : 'Drag the places around.' : !n ? 'Click a place to go there.' : n === ZONE.now ? 'You are here.' : !canGo(n) ? 'You have to go somewhere next to it first.' : rest ? `You left ${rest} thing${rest > 1 ? 's' : ''} on the ground there.` : S.been[id] ? 'You have been there.' : 'You have never been there.');
}
function openAtlas(on = !ATLAS.open, edit = false) {
  ATLAS.open = on; ATLAS.edit = on && edit; ATLAS.hot = '';
  $('atlas').hidden = !on; $('atlas').classList.toggle('edit', ATLAS.edit); $('mapBtn').setAttribute('aria-pressed', on);
  hideTip();
  if (on) { chain.on = false; letGo(); drawAtlas(); }
}
$('mapBtn').onclick = e => { openAtlas(!ATLAS.open); if (e.detail) e.currentTarget.blur(); };
$('chartClose').onclick = () => { if (ATLAS.edit) WD.map = false; openAtlas(false); if (WD.map === false) drawWorld(); };
$('atlasVeil').onclick = () => openAtlas(false);
$('places').addEventListener('click', e => {
  const id = e.target.closest('[data-node]')?.dataset.node;
  if (!id || ATLAS.edit) return;
  if (id === ZONE.now.id) return openAtlas(false);
  if (travel(id)) openAtlas(false); else { hintAtlas(id); note(160, 120, 0.12, 0.2, 'square'); }
});
$('places').addEventListener('pointerover', e => hintAtlas(e.target.closest('[data-node]')?.dataset.node || ''));
$('places').addEventListener('focusin', e => hintAtlas(e.target.closest('[data-node]')?.dataset.node || ''));
new ResizeObserver(() => drawAtlas()).observe($('chart'));
addEventListener('keydown', e => {
  if (e.target.matches?.('input, textarea, select') || e.ctrlKey || e.metaKey || e.altKey || !active) return;
  if (e.key === 'Escape' && ATLAS.open && !ATLAS.edit) openAtlas(false);
  if (e.code === 'KeyM' && !e.repeat && !ATLAS.edit) openAtlas();
});
