// The Maps tab of the dev panel: every ground and what stands on it. Pick a map to go there, click a prop to keep it off
// the ground or let it back, right click anything to write a note (notes.js). The maps themselves are in art.js.
const MAP_KEY = 'chestnut.map', mapPage = devEl.querySelector('[data-page=maps]');
const PROP_NAMES = { p_smash: 'Smashed crate', p_dirt2: 'Dirt, small', p_snow_dead: 'Dead tree', p_snow_ice: 'Ice crystals', p_snow_grave: 'Knight\'s grave', p_snow_drift: 'Snowdrift', p_snow_ribs: 'Buried bones', p_snow_grass: 'Dry grass', p_forest_oak: 'Autumn oak', p_forest_tree: 'Green tree', p_forest_dead: 'Tree with a face', p_forest_log: 'Mossy log', p_forest_shrooms: 'Toadstools', p_forest_litter: 'Leaf pile',
  p_jungle_tree: 'Giant tree', p_jungle_banana: 'Banana plant', p_jungle_idol: 'Stone idol', p_jungle_column: 'Overgrown column', p_jungle_flower: 'Giant flower', p_jungle_slab: 'Mossy slab', p_swamp_dead: 'Dead tree', p_swamp_boat: 'Sunken boat', p_swamp_planks: 'Boardwalk', p_swamp_shrooms: 'Mushrooms', p_swamp_stake: 'Skulls on stakes', p_swamp_log: 'Rotten log', p_swamp_lilies: 'Lily pads',
  p_lava_basalt: 'Basalt columns', p_lava_pool: 'Lava pool', p_lava_vent: 'Small volcano', p_lava_glass: 'Obsidian', p_lava_rock: 'Molten rock', p_lava_pillar: 'Broken pillar', p_lava_demon: 'Demon skull', p_lava_ash: 'Ash heap', p_desert_cactus: 'Saguaro', p_desert_cacti: 'Barrel cacti', p_desert_skull: 'Horned skull', p_desert_ribs: 'Giant ribs', p_desert_tree: 'Dead tree', p_desert_bush: 'Dry bush',
  p_prison_maiden: 'Iron maiden', p_prison_wall: 'Broken cell', p_prison_block: 'Chopping block', p_prison_ball: 'Ball and chain', p_prison_straw: 'Straw bed',
  p_spider_web: 'Giant web', p_spider_mother: 'Giant spider', p_spider_eggs: 'Spider eggs', p_spider_shrooms: 'Glowcaps', p_spider_rocks: 'Webbed rocks', p_spider_silk: 'Web on the ground', p_spider_babies: 'Spiderlings', p_blood_tree: 'Bleeding tree', p_blood_stakes: 'Skulls on stakes', p_blood_eyes: 'Eye stalks', p_blood_font: 'Blood fountain', p_blood_heart: 'Giant heart', p_blood_ferry: 'Bone boat', p_blood_rocks: 'Bloody rocks', p_blood_pool: 'Blood pool',
  p_pyramid_jackal: 'Jackal statue', p_pyramid_brazier: 'Fire bowl', p_pyramid_stele: 'Stone tablet', p_pyramid_jars: 'Canopic jars', p_pyramid_scarab: 'Jade scarab', p_pyramid_blocks: 'Stone blocks', p_pyramid_sand: 'Sand heap', p_temple_fallen: 'Fallen column', p_temple_arch: 'Broken arch', p_temple_statue: 'Hooded statue', p_temple_candles: 'Candle tree', p_temple_basin: 'Holy water', p_temple_wax: 'Candles',
  p_oasis_palm: 'Date palm', p_oasis_palms: 'Two palms', p_oasis_camp: 'Rug and pillows', p_oasis_rocks: 'Mossy rocks', p_mist_tree: 'Hollow tree', p_mist_graves: 'Gravestones', p_mist_cross: 'Stone cross', p_mist_angel: 'Stone angel', p_mist_fence: 'Iron fence', p_mist_lamp: 'Lamp post', p_mist_coffin: 'Open coffin', p_mist_mound: 'Fresh grave', p_mist_grass: 'Dry grass' };
const mapName = k => { const m = mapOf(k), s = k.split('_').pop(); return m.floor === k ? m.name + ' ground' : PROP_NAMES[k] || s[0].toUpperCase() + s.slice(1); };
let mapShown = '', mapBig = 2;     // mapShown: the map on show, '' for all of them
try { const o = JSON.parse(localStorage.getItem(MAP_KEY)); if (o) { MAP.now = MAPS.find(m => m.id === o.map) || MAPS[0]; for (const k of [].concat(o.off)) if (MAPS.some(m => m.props.some(p => p.name === k))) propOff.add(k); if (o.big === 1 || o.big === 3) mapBig = o.big; } } catch {}
mapShown = MAP.now.id;
const propCount = MAPS.reduce((n, m) => n + m.props.length, 0);
mapPage.innerHTML = `<div class="caps"><button data-big="1">Real size</button><button data-big="2">Double</button><button data-big="3">Triple</button></div>
  <div class="kinds">${MAPS.map(m => `<button data-map="${m.id}">${m.name}</button>`).join('')}<button data-map="">Show all</button></div>
  <div class="list">${MAPS.map(m => `<section data-of="${m.id}"><h4>${m.name}</h4><div class="racks maps"><button class="ground" data-goto="${m.id}" data-note="${m.floor}"><img alt="" src="${url(m.floor)}"><small>${mapName(m.floor)}</small></button>${m.props.map(p => `<button data-prop="${p.name}" data-note="${p.name}"><img alt="" src="${url(p.name)}"><small>${mapName(p.name)}</small></button>`).join('')}</div></section>`).join('')}</div>
  <p></p><div class="caps"><button data-propsall>All on</button></div>${NOTE_FOOT}`;
function drawMaps() {              // not before the pictures are there
  mapPage.style.setProperty('--big', mapBig);
  for (const b of mapPage.querySelectorAll('[data-big]')) b.setAttribute('aria-pressed', +b.dataset.big === mapBig);
  for (const b of mapPage.querySelectorAll('[data-map]')) b.setAttribute('aria-pressed', b.dataset.map === mapShown);
  for (const s of mapPage.querySelectorAll('[data-of]')) s.hidden = mapShown !== '' && s.dataset.of !== mapShown;
  for (const b of mapPage.querySelectorAll('[data-prop]')) { const w = pic(b.dataset.prop).width; b.classList.toggle('off', propOff.has(b.dataset.prop)); b.classList.toggle('wide', w > 100); b.firstChild.style.width = w * mapBig + 'px'; }
  mapPage.querySelector('p').textContent = `${MAPS.length} maps, ${propCount} props, ${propOff.size ? propOff.size + ' off' : 'all on'}. You are in: ${MAP.now.name}. Right click a prop or the ground to write down a change, click a prop to switch it off or on.`;
}
function mapChange() {             // the ground follows right away
  try { localStorage.setItem(MAP_KEY, JSON.stringify({ map: MAP.now.id, off: [...propOff], big: mapBig })); } catch {}
  drawBack(); drawMaps();
}
function goMap(id) { MAP.now = MAPS.find(m => m.id === id); if (mapShown) mapShown = id; mapChange(); }
const aloneProp = k => !propOff.has(k) && mapOf(k).props.every(p => p.name === k || propOff.has(p.name));
function soloProp(k) {             // only this one on its map, or all of them again
  const back = aloneProp(k), m = mapOf(k);
  for (const p of m.props) back || p.name === k ? propOff.delete(p.name) : propOff.add(p.name);
  goMap(m.id);
}
mapPage.addEventListener('click', e => {
  const b = e.target.closest('button'), d = b && b.dataset;
  if (!d) return;
  if (d.big) { mapBig = +d.big; mapChange(); }
  if ('map' in d) { mapShown = d.map; if (d.map) goMap(d.map); else drawMaps(); mapPage.querySelector('.list').scrollTop = 0; }
  if (d.goto) goMap(d.goto);
  if (d.prop) { if (!propOff.delete(d.prop)) propOff.add(d.prop); if (mapOf(d.prop) === MAP.now) mapChange(); else goMap(mapOf(d.prop).id); }
  if ('propsall' in d) { propOff.clear(); mapChange(); }
});
drawNotes();      // all tabs but UI are there now
