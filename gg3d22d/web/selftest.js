// Run by build.bat in off-screen windows, one per part, all at the same time: gg3d22d.exe --selftest=<part>
// Exercises both tabs end to end, saves screenshots of the UI, and reports pass/fail back to the exe.
import { $, S, api } from './state.js';
import { switchTab, loadBase, loadAnims, loadSample, loadWeapon, loadItems, loadSampleItems, addProc, runBake, settled, loadGear, loadSampleHead, loadSampleCrate, addFx, addSim, addExpr, setTouch, touchAt, savePreset, usePreset, runBatch } from './app.js';
import { writeEngines, packRects } from './engines.js';
import { cleanSpecks } from './pixels.js';
import { idTable, FX_IDS } from './maps.js';
import { EFFECTS, cleanFx } from './fx.js';
import { forgetTouch, loadTouch, touchCount } from './touch.js';
import { SETUPS } from './portrait.js';
import { THEMES, look, palette, contrast, setTheme, setFont, setSize, loadFontFile, capOffset, initLook } from './look.js';
import { PALETTES } from './palettes.js';
import { POST } from './post.js';
import { addItem, sampleItems } from './items.js';
import { handleAt, refreshLights, cleanLights } from './lights.js';
import { allow, ask, stopAi, openPanel, setupText, fillApps } from './ai.js';
import { controls, pace } from './control.js';

const lines = []; let fails = 0;
const ok = (cond, what) => { lines.push((cond ? 'ok    ' : 'FAIL  ') + what); if (!cond) fails++; };
const wait = ms => new Promise(r => setTimeout(r, ms));
const shot = async name => { await settled(); await wait(200); await api('test/shot?name=' + name); };
const set = async (id, v) => { const e = $(id); if (e.type === 'checkbox') e.checked = v; else e.value = v; e.dispatchEvent(new Event('input')); await settled(); };
const show = async name => { $('pvAnim').value = S.anims.find(a => a.name === name).id; $('pvAnim').dispatchEvent(new Event('change')); await settled(); };
const sample = async n => { const r = await fetch('/test/' + n); if (!r.ok) return null; const b = await r.blob(); return { name: n, arrayBuffer: () => b.arrayBuffer() }; };
const pixels = () => { const cv = S.P.finals[0]; return cv.getContext('2d').getImageData(0, 0, cv.width, cv.height).data; };
const opaque = () => { const d = pixels(); let n = 0, lum = 0; for (let i = 0; i < d.length; i += 4) if (d[i + 3] > 128) { n++; lum += d[i] + d[i + 1] + d[i + 2]; } return { cover: n / (d.length / 4), lum: n ? lum / n / 3 : 0 }; };
const hash = () => { const d = pixels(); let h = 7; for (let i = 0; i < d.length; i++) h = (h * 31 + d[i]) | 0; return h; };
const inBounds = m => m.animations.every(a => a.frames.length === a.frameCount * a.directionCount && a.frames.every(f => f.x + f.w <= a.sheetWidth && f.y + f.h <= a.sheetHeight));
const refused = async p => { try { await api('write?path=' + encodeURIComponent(p), 'x'); return false; } catch { return true; } };
const uiFits = () => { const shut = [...document.querySelectorAll('details:not([open])')]; shut.forEach(e => { e.open = true; }); fits2(); shut.forEach(e => { e.open = false; }); }; // folded groups count too
const fits2 = () => { for (const id of ['left', 'right']) ok($(id).scrollWidth <= $(id).clientWidth, `ui: ${S.id} tab, ${id} panel has no sideways overflow`);
  const flat = [...document.querySelectorAll('aside input,aside select,aside button')].filter(e => !e.closest('[hidden]') && getComputedStyle(e).display !== 'none' && e.parentElement.offsetWidth && (e.offsetHeight < 10 || e.offsetWidth < 10)).map(e => e.id); ok(!flat.length, `ui: ${S.id} tab, every control can be seen ${flat}`); };

// visible box of preview picture i, as [left, top, right, bottom] margins in pixels
const margins = i => {
  const cv = S.P.finals[i], w = cv.width, h = cv.height, d = cv.getContext('2d').getImageData(0, 0, w, h).data; let x0 = w, y0 = h, x1 = -1, y1 = -1;
  for (let p = 0; p < w * h; p++) if (d[p * 4 + 3] > 8) { const x = p % w, y = (p - x) / w; x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y); }
  return [x0, y0, w - 1 - x1, h - 1 - y1];
};
// average brightness of the left and right half of the visible part of preview picture i
const halves = i => {
  const cv = S.P.finals[i], w = cv.width, d = cv.getContext('2d').getImageData(0, 0, w, cv.height).data, m = margins(i), mid = (m[0] + w - 1 - m[2]) / 2, s = [0, 0], n = [0, 0];
  for (let p = 0; p < d.length / 4; p++) if (d[p * 4 + 3] > 200) { const k = p % w < mid ? 0 : 1; s[k] += d[p * 4] + d[p * 4 + 1] + d[p * 4 + 2]; n[k] += 3; }
  return [s[0] / n[0], s[1] / n[1]];
};
// numbers about the solid pixels of the first preview picture (a canvas rounds the colors of see-through ones)
const stats = () => {
  const d = pixels(), cols = new Set(); let n = 0, s = 0, s2 = 0, chroma = 0, warm = 0;
  for (let i = 0; i < d.length; i += 4) if (d[i + 3] === 255) { const [r, g, b] = [d[i], d[i + 1], d[i + 2]], l = r * 0.213 + g * 0.715 + b * 0.072; n++; s += l; s2 += l * l; chroma += Math.max(r, g, b) - Math.min(r, g, b); warm += r - b; cols.add(r << 16 | g << 8 | b); }
  return { mean: s / n, dev: Math.sqrt(s2 / n - s * s / n / n) / (s / n), chroma: chroma / n, warm: warm / n, cols };
};
const grab = i => { const cv = S.P.finals[i]; return cv.getContext('2d').getImageData(0, 0, cv.width, cv.height); };
const colorsOf = im => { const s = new Map(); for (let i = 0; i < im.data.length; i += 4) if (im.data[i + 3] === 255) { const k = im.data[i] << 16 | im.data[i + 1] << 8 | im.data[i + 2]; s.set(k, (s.get(k) || 0) + 1); } return s; };
const visible = im => { let n = 0; for (let i = 3; i < im.data.length; i += 4) if (im.data[i]) n++; return n; };
const sameAlpha = (a, b) => { for (let i = 3; i < a.data.length; i += 4) if (a.data[i] !== b.data[i]) return false; return true; };
const see = async v => { $('pvMap').value = v; $('pvMap').onchange(); await settled(); return grab(0); };
const memory = () => { const m = new Map(); return { m, async write(p, d) { m.set(p, d); } }; };
const cv2 = (w, h, f) => { const c = document.createElement('canvas'); c.width = w; c.height = h; f(c.getContext('2d')); return c; };
const pick = async (id, v) => { $(id).value = v; $(id).dispatchEvent(new Event('change')); await settled(); };
const PARTS = {
  async ai() { // the AI connector, used from outside through a real "--mcp" process and real HTTP requests
    const J = JSON.stringify, body = async (p, b) => await (await api(p, b)).text(), info = async () => (await api('ai/info', null, 'GET')).json(); pace.ms = 0;
    const mcp = async (msgs, want) => (await body('test/mcp?want=' + want, msgs.map(m => J({ jsonrpc: '2.0', ...m }) + '\n').join(''))).trim().split('\n').map(l => { try { return JSON.parse(l); } catch { return { bad: l }; } });
    const http = async (method, path, headers, b = '', cut = 0) => { const t = await body('test/raw?cut=' + cut, `${method} ${path} HTTP/1.1\r\nHost: 127.0.0.1:${(await info()).port}\r\n${Object.entries(headers).map(([k, v]) => `${k}: ${v}\r\n`).join('')}Content-Length: ${new TextEncoder().encode(b).length}\r\n\r\n${b}`), i = t.indexOf('\r\n\r\n'); return { code: +t.slice(9, 12), head: t.slice(0, i), body: t.slice(i + 4) }; };
    ok(!(await info()).on && !(await info()).port, 'ai: off until somebody turns it on'); ok(await body('test/raw', 'x') === 'refused', 'ai: no port is open while it is off');
    const init = { id: 1, method: 'initialize', params: { protocolVersion: '2025-06-18', capabilities: {}, clientInfo: { name: 'claude-ai', version: '1' } } }, tool = (id, name, a = {}, meta) => ({ id, method: 'tools/call', params: { name, arguments: a, ...(meta ? { _meta: meta } : {}) } }), said = m => m && m.result && m.result.content.map(c => c.text || '').join('');
    let r = await mcp([init, tool(2, 'get_state')], 2); ok(r[0].result.protocolVersion === '2025-06-18' && r[1].result.isError && /switched off/.test(said(r[1])), 'ai: while it is off a program is told how to get it switched on');
    await allow(true); const { port, key } = await info(); ok(port >= 43322 && key.length === 32 && $('aiOn').checked, `ai: switched on, port ${port}`);
    // stdio, old and new handshake
    r = await mcp([init, { method: 'notifications/initialized' }, { id: 2, method: 'tools/list' }, { id: 'x', method: 'ping' }, { id: 4, method: 'nope/nope' }], 4); const T = r.find(m => m.id === 2).result.tools; ok(!r.some(m => m.bad) && T.length === 13 && r.find(m => m.id === 'x').result && r.find(m => m.id === 4).error.code === -32601 && /six tabs/.test(r[0].result.instructions), `ai: stdio handshake, ${T.length} tools`);
    const P = 'io.modelcontextprotocol/', M = { [P + 'protocolVersion']: '2026-07-28', [P + 'clientCapabilities']: {}, [P + 'clientInfo']: { name: 'NewClient', version: '1' } };
    r = await mcp([{ id: 1, method: 'server/discover', params: { _meta: M } }, { id: 2, method: 'tools/list', params: { _meta: M } }, { id: 3, method: 'server/discover', params: { _meta: { ...M, [P + 'protocolVersion']: '1900-01-01' } } }], 3); ok(r[0].result.supportedVersions.includes('2026-07-28') && r[0].result.resultType === 'complete' && r[1].result.ttlMs && r[1].result.tools.length === 13 && r[2].error.code === -32022, 'ai: 2026 handshake without initialize');
    // a whole job over stdio, with progress; the window must really change
    let L = null; r = await mcp([init, tool(2, 'switch_tab', { tab: 'vm' }), tool(3, 'click', { control: 'sample' }), tool(4, 'set_controls', { changes: [{ control: 'vmFov', value: '80' }, { control: 'pixel', value: 'true' }, { control: 'palette', value: 'PICO-8' }, { control: 'nonsense', value: '1' }, { control: 'vmFov', value: '999' }] }, { progressToken: 'p1' })], 9);
    ok($('vmFov').value === '140' || $('vmFov').value === '120', `ai: numbers are limited (${$('vmFov').value})`); const res = r.find(m => m.id === 4); ok(S.id === 'vm' && S.model && $('pixel').checked && $('palette').value === 'pico-8', 'ai: a program outside opens a tab, loads the sample and changes settings');
    const pr = r.filter(m => m.method === 'notifications/progress'); ok(pr.length >= 4 && pr.every((m, i) => m.params.progressToken === 'p1' && m.params.progress === i + 1) && /FOV/.test(pr[0].params.message), `ai: ${pr.length} progress messages while it works`); ok(res && /nonsense/.test(said(res)) && !res.result.isError && JSON.parse(said(res)).now.length === 4, 'ai: a wrong name is reported, the rest is still done');
    ok([...$('aiFeed').querySelectorAll('.step.ok')].length >= 3 && /Claude Desktop/.test($('aiFeed').innerText) && /FOV: 65 to 80/.test($('aiFeed').innerText) && document.body.classList.contains('aiopen'), 'ai: the panel opened by itself and lists every step'); const say = (await info(), $('aiFeed').innerText);
    // HTTP: key, origin, host, versions, headers
    const auth = { Authorization: 'Bearer ' + key, 'Content-Type': 'application/json', Accept: 'application/json, text/event-stream' }, rpc = o => J({ jsonrpc: '2.0', ...o });
    ok((await http('POST', '/mcp', {}, rpc(init))).code === 401 && (await http('POST', '/mcp', { ...auth, Origin: 'https://evil.example' }, rpc(init))).code === 403 && (await http('POST', '/mcp', { ...auth, Authorization: 'Bearer ' + '0'.repeat(32) }, rpc(init))).code === 401, 'ai: no key, a wrong key or a web page gets nowhere'); ok((await http('GET', '/mcp', auth)).code === 405 && (await http('POST', '/mcp?key=' + key, {}, rpc(init))).code === 200, 'ai: the address with the key works, GET is refused');
    let h = await http('POST', '/mcp', auth, rpc(init)); ok(/Mcp-Session-Id: \S{20}/.test(h.head) && JSON.parse(h.body).result.serverInfo.name === 'gg3d22d', 'ai: HTTP handshake'); ok((await http('POST', '/mcp', auth, rpc({ method: 'notifications/initialized' }))).code === 202, 'ai: notifications are accepted');
    h = await http('POST', '/mcp', auth, rpc(tool(5, 'get_state', {}, M))); ok(h.code === 400 && JSON.parse(h.body).error.code === -32020, 'ai: 2026 requests need matching headers'); h = await http('POST', '/mcp', { ...auth, 'MCP-Protocol-Version': '2026-07-28', 'Mcp-Method': 'tools/call', 'Mcp-Name': 'get_state' }, rpc(tool(5, 'get_state', {}, M))); const ev = JSON.parse(h.body.split('data: ').pop()); ok(/event-stream/.test(h.head) && ev.result.resultType === 'complete' && JSON.parse(ev.result.content[0].text).tab === 'vm', 'ai: 2026 call over HTTP');
    // plain API
    const call = async (name, a = {}) => { const q = await http('POST', '/v1/call/' + name, { Authorization: 'Bearer ' + key }, J(a)); try { return JSON.parse(q.body); } catch { return { ok: false, text: 'HTTP ' + q.code + ' ' + q.body }; } }, js = x => { try { return JSON.parse(x.text); } catch { return {}; } };
    h = JSON.parse((await http('GET', '/v1/tools', { Authorization: 'Bearer ' + key })).body); ok(h.tools.length === 13 && h.tools.every(t => t.function.parameters.type === 'object'), 'ai: plain API lists the tools as functions');
    // every control of every tab can be found by its name, names are unique, and the AI panel is off limits
    const lost = []; let n = 0; for (const tab of ['main', 'inv', 'por', 'fx', 'dst', 'vm']) { await call('switch_tab', { tab }); if (S.id !== tab) lost.push('tab ' + tab); if (tab === 'inv') await call('click', { control: 'sampleItems' }); if (tab === 'por') await call('click', { control: 'sampleHead' }); if (tab === 'dst') await call('click', { control: 'sampleCrate' }); await call('click', { control: 'light_box/point' }); const l = controls(), refs = l.map(c => c.ref); n += l.length; if (new Set(refs).size !== refs.length) lost.push(tab + ' has names twice'); for (const c of l) if (!c.ref || !c.label || c.e.closest('#ai') || /undefined|\/x$|^x$/.test(c.ref)) lost.push(tab + ' ' + c.ref); const seen = [...document.querySelectorAll('aside:not(#ai) :is(input,select,button),main :is(input,select,button)')].filter(e => e.offsetWidth && !(/R$/.test(e.id) && e.type === 'range') && !l.some(c => c.e === e)); if (seen.length) lost.push(tab + ' misses ' + seen.map(e => e.id || e.textContent)); if (S.lights.length !== 1) lost.push(tab + ' light'); }
    ok(!lost.length, `ai: all ${n} controls of the six tabs can be used by name ${lost.join(', ')}`); ok(!(await call('click', { control: 'aiNewKey' })).ok && !(await call('set_controls', { changes: [{ control: 'aiKey', value: 'x' }] })).ok, 'ai: it cannot touch its own panel');
    let x = await call('list_controls'); ok(/vmFov = \d+  \(FOV; number; 10 to 140\)/.test(x.text) && !/theme\/slate/.test(x.text), 'ai: control list is readable'); lines.push(`info  control list of the viewmodels tab: ${x.text.length} characters`); x = await call('list_controls', { search: 'settings' }); ok(/theme\/slate/.test(x.text) && /lkFont/.test(x.text), 'ai: the look of the app can be listed too');
    // table rows, lights, sliders with a paired box, options by their text
    x = js(await call('set_controls', { changes: [{ control: 'vmFov', value: '65' }, { control: 'animBody/2/frames', value: '7' }, { control: 'animBody/2/name', value: 'bang' }, { control: 'animBody/1/export', value: 'false' }, { control: 'lightList/1/color', value: '#f80' }, { control: 'ltPower', value: '9' }, { control: 'vmFollow', value: 'Move only' }, { control: 'group/post_process', value: 'open' }, { control: 'ppContrast', value: '20' }] })); ok(!x.failed && S.anims[1].frames === 7 && S.anims[1].name === 'bang' && !S.anims[0].include && S.lights[0].color === '#ff8800' && S.lights[0].power === 9 && $('ltPowerR').value === '9' && $('vmFollow').value === 'pos' && $('gPost').open && $('ppContrastR').value === '20', 'ai: table rows, lights, lists and groups ' + J(x.failed || ''));
    ok(/no option/.test((await call('set_controls', { changes: [{ control: 'shading', value: 'shiny' }] })).text) && /number/.test((await call('set_controls', { changes: [{ control: 'vmFov', value: 'wide' }] })).text) && /Close matches: .*vmFov/.test((await call('set_controls', { changes: [{ control: 'camera fov', value: '1' }] })).text), 'ai: mistakes get useful answers');
    // mouse and paint
    const was = $('vmX').value; x = await call('mouse', { on: 'preview', x: 0.5, y: 0.5, to_x: 0.6, to_y: 0.5 }); ok(+$('vmX').value > +was && 'vmX' in js(x).changed, 'ai: drags the gun in the preview'); await call('mouse', { on: 'preview', x: 0.5, y: 0.5, wheel: 3 }); ok($('vmZ').value === '6', 'ai: turns the wheel'); const z = S.lights[0].x, br = $('lbox').getBoundingClientRect(), hp = handleAt(0); await call('mouse', { on: 'light_box', x: (hp.x - br.left) / br.width, y: (hp.y - br.top) / br.height, to_x: 0.2, to_y: 0.4 }); ok(S.lights[0].x !== z, 'ai: drags a light');
    await call('set_controls', { changes: [{ control: 'palette', value: '0' }, { control: 'ps', value: '1' }] }); x = await call('paint', { strokes: [[[10, 10], [20, 10], [20, 14]], [[5, 5]]], color: '#ff00ff', size: 1 }); { const g = grab(0), px = (a, b) => [...g.data.slice((b * g.width + a) * 4, (b * g.width + a) * 4 + 3)].join(); ok(x.ok && [[10, 10], [15, 10], [20, 10], [20, 12], [20, 14], [5, 5]].every(p => px(...p) === '255,0,255') && px(22, 10) !== '255,0,255', 'ai: paints exactly the pixels it names'); } x = await call('screenshot', { what: 'sprite' }); ok(x.ok && x.images.length === 1 && /640x480/.test(x.text), 'ai: gets a picture of the sprite'); await call('click', { control: 'tuUndo' }); await call('click', { control: 'touchOn' }); ok(!$('touchOn').classList.contains('on'), 'ai: leaves touch up');
    for (const w of ['preview', 'light_box', 'window']) { x = await call('screenshot', { what: w }); let bm = null; try { bm = await createImageBitmap(await (await fetch(`data:${x.images[0].mime};base64,${x.images[0].base64}`)).blob()); } catch { /* checked below */ } ok(bm && bm.width > 100, `ai: screenshot of ${w} (${bm && bm.width}x${bm && bm.height}) ${x.ok ? '' : x.text}`); }
    // files
    const base = (await (await api('info', null, 'GET')).json()).outRoot, up = base.replace(/\\gg3d22d\\obj\\test_bake$/, ''); x = js(await call('list_files', { path: up + '\\re\\models' })); const has = x.files && x.files.includes('hydraulic_spreader_etx_1.glb'); ok(js(await call('list_files')).start_here.length > 1 && x.files && x.files.every(f => /\.(fbx|glb|gltf|bin|png|jpe?g|webp|bmp|tga|gif|[ot]tf|woff2?)$/i.test(f)), 'ai: looks into folders, sees only files it can open');
    if (has) { x = await call('load_files', { into: 'weapon', paths: [x.path + 'hydraulic_spreader_etx_1.glb'] }); ok(x.ok && S.weapon, 'ai: loads a model file from the disk ' + (x.ok ? '' : x.text)); await call('click', { control: 'wpRemove' }); ok(!S.weapon, 'ai: and takes it out again'); } else lines.push('skip  no model file to load');
    ok(!(await call('load_files', { into: 'model', paths: [base + '\\nothing.glb'] })).ok && !(await call('load_files', { into: 'model', paths: ['C:\\Windows\\win.ini'] })).ok && !(await call('load_files', { into: 'items', paths: ['C:\\a.glb'] })).ok && await (async () => { try { await api('ai/read?path=' + encodeURIComponent('C:\\Windows\\win.ini')); return false; } catch { return true; } })(), 'ai: missing files, other kinds of files and the wrong tab are refused');
    // bake
    await call('set_controls', { changes: [{ control: 'charName', value: 'ai_rifle' }, { control: 'wGifs', value: 'off' }, { control: 'animBody/3/export', value: 'no' }] }); x = await call('set_output_folder', { path: base }); ok(x.ok && js(x).output_folder === base, 'ai: sets the output folder'); x = js(await call('bake')); ok(x.ok && /ai_rifle/.test(x.folder) && x.sheets.length === 3 && !x.quality.errors.length, `ai: bakes and gets the report ${J(x)}`);
    // stop, cancel
    await switchTab('vm'); stopAi(true); x = await call('set_controls', { changes: [{ control: 'vmFov', value: '70' }] }); ok(!x.ok && /pressed Stop/.test(x.text) && $('vmFov').value === '65', 'ai: Stop keeps everything out'); stopAi(false); pace.ms = 400; const many = Array.from({ length: 12 }, (_, i) => ({ control: 'vmFov', value: String(66 + i) })); await http('POST', '/v1/call/set_controls', { Authorization: 'Bearer ' + key }, J({ changes: many }), 1500); await wait(2500); const v = $('vmFov').value; ok(+v > 65 && +v < 77 && !$('aiFeed').querySelector('.run'), `ai: a program that hangs up is cancelled (got to ${v} of 77)`);
    // what it looks like while it works
    pace.ms = 700; const slow = call('set_controls', { changes: [{ control: 'ambient', value: '1.8' }, { control: 'keyI', value: '4' }, { control: 'reflect', value: '1.5' }] }); await wait(1000); await api('test/shot?name=ui_ai'); ok($('aiCursor').matches(':popover-open') && document.querySelector('.aihit') && $('aiFeed').querySelector('.run'), 'ai: the pointer and the running step are visible'); await slow; pace.ms = 0;
    // one-click setup
    await api('test/home'); await fillApps(); const btn = a => $('aiApps').querySelector(`[data-app=${a}]`), cfgOf = async a => (await api('ai/config?app=' + a, null, 'GET')).text(); ok($('aiApps').children.length === 3, 'ai: finds the programs on this PC'); for (const a of ['claude', 'codex', 'cursor']) { await btn(a).onclick(); await wait(150); }
    let c = JSON.parse(await cfgOf('claude')), t = await cfgOf('codex'); ok(c.theme === 'dark' && c.mcpServers.other.command === 'x.exe' && /gg3d22d\.exe$/.test(c.mcpServers.gg3d22d.command) && c.mcpServers.gg3d22d.args[0] === '--mcp' && btn('claude').classList.contains('on'), 'ai: adds itself to Claude Desktop, keeps the rest'); ok(/model = "m"/.test(t) && /\[mcp_servers\.other\]\ncommand = "x"/.test(t) && /\[mcp_servers\.gg3d22d\]\ncommand = ".*gg3d22d\.exe"\nargs = \["--mcp"\]/.test(t), 'ai: adds itself to Codex, keeps the rest'); ok(await cfgOf('cursor') === '{ // mine\n}' && /by hand/.test($('aiAppHint').textContent), 'ai: a settings file it cannot read is left alone');
    await btn('claude').onclick(); await wait(150); c = JSON.parse(await cfgOf('claude')); ok(!c.mcpServers.gg3d22d && c.mcpServers.other, 'ai: and can be taken out again'); ok(setupText('codex', setupText('codex', t, 'x', true), 'x', false) === setupText('codex', t, 'x', false) && !/gg3d22d/.test(setupText('codex', t, 'x', false)), 'ai: setup twice changes nothing');
    // the chat, with a stand-in model
    const sse = l => l.map(o => `data: ${J(o)}\n\n`).join('') + 'data: [DONE]\n\n', d = o => ({ choices: [{ delta: o }] }); $('aiWho').value = 'other'; $('aiWho').onchange(); $('aiUrl').value = location.origin + '/test/llm'; $('aiUrl').onchange(); $('aiKey').value = 'sk-test-123'; await $('aiKeySave').onclick(); ok($('aiKey').value === '' && $('aiKey').placeholder === 'saved', 'ai: the key is stored and not shown again'); await $('aiFind').onclick(); ok($('aiModel').value === 'big' && $('aiModels').children.length === 2, 'ai: finds the models'); $('aiSee').checked = true; $('aiSee').onchange();
    await api('test/answers', sse([d({ content: 'On ' }), d({ content: 'it.' }), d({ tool_calls: [{ index: 0, id: 'a1', function: { name: 'set_controls', arguments: '{"changes":[{"control":"vmFov",' } }] }), d({ tool_calls: [{ index: 0, function: { arguments: '"value":"90"}]}' } }, { index: 1, id: 'a2', function: { name: 'screenshot', arguments: '{"what":"preview"}' } }] })])); await api('test/answers', sse([d({ content: 'Done, the view is wider.' })])); await ask('Make the view wider');
    const asked = await (await api('test/asked')).text(), q = JSON.parse(asked.slice(asked.indexOf('\n') + 1)); ok($('vmFov').value === '90' && /On it\./.test($('aiFeed').innerText) && /Done, the view is wider/.test($('aiFeed').innerText), 'ai: the chat model changes the app and answers'); ok(asked.startsWith('Bearer sk-test-123\n') && q.tools.length === 13 && q.messages.map(m => m.role).join() === 'system,user,assistant,tool,tool,user' && q.messages[5].content[1].type === 'image_url', 'ai: the conversation goes back in the right shape');
    await ask('again'); ok(/out of answers/.test($('aiFeed').innerText) && !$('aiSend').disabled, 'ai: errors of the model are shown'); $('aiNew').onclick();
    { // the same with the Claude API's own format, thinking included
      $('aiWho').value = 'claude'; $('aiWho').onchange(); $('aiKey').value = 'sk-ant-test'; await $('aiKeySave').onclick(); const ce = l => l.map(o => `event: ${o.type}\ndata: ${J(o)}\n\n`).join(''), blk = (i, start, ...ds) => [{ type: 'content_block_start', index: i, content_block: start }, ...ds.map(x => ({ type: 'content_block_delta', index: i, delta: x })), { type: 'content_block_stop', index: i }], stop = w => [{ type: 'message_delta', delta: { stop_reason: w } }, { type: 'message_stop' }];
      await api('test/answers', ce([{ type: 'message_start', message: {} }, ...blk(0, { type: 'thinking', thinking: '', signature: '' }, { type: 'thinking_delta', thinking: 'hm' }, { type: 'signature_delta', signature: 'sig1' }), ...blk(1, { type: 'text', text: '' }, { type: 'text_delta', text: 'Making it ' }, { type: 'text_delta', text: 'narrower.' }), ...blk(2, { type: 'tool_use', id: 'tu1', name: 'set_controls', input: {} }, { type: 'input_json_delta', partial_json: '{"changes":[{"control":"vmFov",' }, { type: 'input_json_delta', partial_json: '"value":"50"}]}' }), ...blk(3, { type: 'tool_use', id: 'tu2', name: 'screenshot', input: {} }), ...stop('tool_use')])); await api('test/answers', ce([...blk(0, { type: 'text', text: '' }, { type: 'text_delta', text: 'Narrow now.' }), ...stop('end_turn')])); await ask('Narrower please');
      const a = await (await api('test/asked')).text(), c = JSON.parse(a.slice(a.indexOf('\n') + 1)), as = c.messages[1].content, tr = c.messages[2].content; ok($('vmFov').value === '50' && /Making it narrower\./.test($('aiFeed').innerText) && /Narrow now\./.test($('aiFeed').innerText), 'ai: a Claude model changes the app and answers'); ok(a.startsWith('/test/llm/messages sk-ant-test 2026-10-21\n') && c.model === 'claude-opus-5-6' && c.tools.every(t => t.input_schema) && !('temperature' in c) && !('tool_choice' in c), 'ai: Claude API request'); ok(J(as[0]) === J({ type: 'thinking', thinking: 'hm', signature: 'sig1' }) && as[2].input.changes[0].value === '50' && !('json' in as[2]) && J(as[3].input) === '{}' && c.messages.length === 3 && tr.length === 2 && tr.every((t, i) => t.type === 'tool_result' && t.tool_use_id === 'tu' + (i + 1)) && tr[1].content[0].type === 'image', 'ai: its blocks go back unchanged, results in one message');
      $('aiNew').onclick(); $('aiWho').value = 'other'; $('aiWho').onchange(); await wait(150);
    }
    openPanel(true); await api('test/size?w=1100&h=760'); await wait(600); ok(innerWidth < 1240 && $('ai').getBoundingClientRect().top > $('viewWrap').getBoundingClientRect().bottom - 1 && $('viewWrap').clientHeight > 130 && $('aiFeed').clientHeight > 50 && $('aiFeed').getBoundingClientRect().bottom <= $('aiTalk').getBoundingClientRect().top && ['ai', 'left', 'right'].every(i => $(i).scrollWidth <= $(i).clientWidth), `ai: in a small window the panel sits under the preview (preview ${$('viewWrap').clientHeight} high)`); await shot('ui_ai_small'); await api('test/size?w=1440&h=900'); await wait(600);
    $('gAiModel').open = true; for (const id of ['ai', 'left', 'right']) ok($(id).scrollWidth <= $(id).clientWidth, `ai: ${id} panel has no sideways overflow`); ok($('viewWrap').clientHeight > 200 && $('viewWrap').clientWidth > 300, 'ai: the preview keeps its room'); await shot('ui_ai_model'); $('gAiModel').open = false; $('aiFeed').scrollTop = 0; await shot('ui_ai_feed');
    const key2 = (await api('ai/newkey'), (await info()).key); ok(key2 !== key && (await http('GET', '/v1/tools', { Authorization: 'Bearer ' + key })).code === 401, 'ai: a new key shuts out the old one'); r = await mcp([init, tool(2, 'get_state')], 2); ok(!r[1].result.isError, 'ai: programs set up with a click keep working'); await allow(false); ok(await body('test/raw', 'x') === 'refused', 'ai: switching off closes the port'); ok(say.length > 50, 'ai: feed text');
  },
  async maps() { // extra sheets, shadows, layers, gear
    const pal = await sample('Paladin_J_Nordstrom.fbx'), gun = await sample('weapon.glb');
    if (!pal || !gun) lines.push('skip  character models are missing, only the rifle is checked'); else {
      await loadBase(pal); await loadAnims([await sample('sword_and_shield_attack.fbx')]); await settled(); S.anims.forEach(a => { a.frames = 3; }); await set('dirs', '4'); await settled();
      const hc = hash(); await settled(); const twice = hash() === hc ? 'same' : 'different'; const col = grab(0); let bad = []; for (const m of ['n', 'd', 'e', 'id']) { const im = await see(m); if (!sameAlpha(im, col)) bad.push(m); if (m === 'n') await shot('ui_map_normal'); }
      ok(!bad.length, 'maps: every extra sheet covers exactly the pixels of the sprite ' + bad);
      const n = await see('n'); let len = 0, cnt = 0, up = 0; for (let i = 0; i < n.data.length; i += 4) if (n.data[i + 3] === 255) { const v = [0, 1, 2].map(k => n.data[i + k] / 127.5 - 1); len += Math.hypot(...v); cnt++; if (v[2] > -0.1) up++; } ok(Math.abs(len / cnt - 1) < 0.03 && up / cnt > 0.97, `maps: normals have length 1 and face the camera (${(len / cnt).toFixed(3)}, ${(up / cnt * 100).toFixed(1)}%)`);
      const d = colorsOf(await see('d')), v = [...d.keys()].map(k => k & 255); ok(d.size > 15 && Math.max(...v) < 255 && Math.min(...v) > 0, `maps: depth uses ${d.size} steps (${Math.min(...v)} to ${Math.max(...v)}), none cut off`);
      const own = new Set(idTable().map(t => t.color[0] << 16 | t.color[1] << 8 | t.color[2])), id = colorsOf(await see('id')); ok(own.size === idTable().length && [...id.keys()].every(k => own.has(k)), `maps: IDs only use the ${own.size} material colors`); await shot('ui_map_id');
      await see(''); const c2 = grab(0); let dif = 0, big = 0; for (let i = 0; i < col.data.length; i++) if (c2.data[i] !== col.data[i]) { dif++; big = Math.max(big, Math.abs(c2.data[i] - col.data[i])); } ok(!dif, `maps: the color picture is unchanged by them (${dif} values differ, by up to ${big}; drawn twice in a row before: ${twice})`);
      // shadows
      const cover = visible(col); for (const t of ['blob', 'cast', 'drop']) {
        await set('shType', t); await set('shOut', 'under'); const a = visible(grab(0)); await set('shOut', 'own'); const b = grab(0), s = await see('shadow'); await see('');
        ok(a > visible(b) * 1.03 && visible(s) > 30, `shadow: ${t} shows under the sprite (${cover} to ${a} pixels) and can be a sheet of its own (${visible(s)})`); await set('shOut', 'under'); await shot('ui_shadow_' + t);
        const m = [0, 1, 2, 3].map(margins); ok(m.every(k => Math.min(...k) >= 0) && (t !== 'cast' || m.some(k => Math.min(...k) >= 1)), `shadow: ${t} fits in the frame`);
      }
      await set('shType', 'off'); const h0 = hash(); await set('selfSh', true); ok(hash() !== h0, 'shadow: self-shadow changes the picture'); await shot('ui_selfshadow'); await set('selfSh', false); ok(hash() === h0, 'shadow: and comes off again');
      // layers and gear
      await loadGear([gun]); await settled(); const g = S.gear[0]; ok(g && g.holder.parent.isBone, `gear: hangs on ${g && g.holder.parent.name}`); ok(hash() !== h0, 'gear: shows on the character'); $('gGear').open = true; $('gGear').scrollIntoView(); uiFits(); await shot('ui_gear');
      const names = [...$('pvMap').querySelectorAll('optgroup option')].map(o => o.value); ok(names.length >= 2, 'layers: listed in the preview: ' + names.join(' '));
      const all = grab(0), parts = []; for (const l of names) parts.push(await see(l)); await see(''); let miss = 0, extra = 0; for (let i = 3; i < all.data.length; i += 4) { const any = parts.some(p => p.data[i] > 60); if (all.data[i] > 200 && !any) miss++; if (!all.data[i] && any) extra++; }
      ok(miss < 4 && !extra, `layers: laid over each other they cover the whole sprite (${miss} missing, ${extra} extra)`);
      const worn = $('gearList').querySelector('input'); worn.checked = false; worn.onchange(); await settled(); const bare = grab(0), rest = parts.filter((_, i) => !names[i].endsWith(g.name)); let stray = 0; for (let i = 3; i < bare.data.length; i += 4) if (bare.data[i] > 60 && !rest.some(p => p.data[i])) stray++; ok(rest.length === parts.length - 1 && stray < 4 && visible(bare) < visible(all) && visible(await see('layer:' + g.name)) > 10, `gear: not worn = out of the picture, still a layer (${visible(all)} to ${visible(bare)} pixels, ${stray} stray)`); await see('');
      for (const [k, x] of [['mapN', true], ['mapD', true], ['mapI', true], ['wLayers', true], ['shType', 'cast'], ['shOut', 'both'], ['enAtlas', true], ['enGodot', true], ['enUnity', true], ['enAse', true], ['charName', 'paladin_layers'], ['pixel', true], ['palette', '32']]) await set(k, x);
      const r = await runBake(false), a = r && r.meta.animations[0]; ok(a && ['normal', 'depth', 'id', 'shadow', 'layer_body', 'layer_' + g.name, `layer_${g.name}_normal`].every(k => a.extraSheets[k]), 'bake: writes a sheet for every map and layer'); ok(r && r.meta.engineFiles.length >= 5 && r.meta.materialIds.length === own.size + idTable().length - own.size && !r.meta.qc.errors.length, `bake: engine files ${r && r.meta.engineFiles.join(' ')} ${r ? r.meta.qc.errors : ''}`);
      $('gearList').querySelector('button:last-child').onclick(); await wait(100); await settled(); ok(!S.gear.length, 'gear: can be removed');
    }
    await switchTab('vm'); await loadSample(); await settled(); const c = grab(0); ok(sameAlpha(await see('n'), c) && sameAlpha(await see('d'), c), 'maps: viewmodels too'); await see(''); for (const k of ['mapN', 'wFrames']) await set(k, k === 'mapN'); await set('shType', 'drop'); await set('charName', 'rifle_maps'); const r = await runBake(false); ok(r && r.meta.animations.every(a => a.extraSheets.normal) && inBounds(r.meta), 'maps: trimmed viewmodel sheets');
    await switchTab('inv'); await loadSampleItems(); await settled(); const i0 = grab(0); ok(sameAlpha(await see('n'), i0) && sameAlpha(await see('id'), i0), 'maps: items too'); await see(''); await set('mapN', true); await set('charName', 'items_maps'); const q = await runBake(false); ok(q && q.meta.extraSheets.normal, 'maps: item sheet');
  },
  async engines() { // the packed atlas and the files for other programs, read back
    const rnd = (s => () => (s = s * 16807 % 2147483647) / 2147483647)(7), rects = Array.from({ length: 300 }, () => ({ w: 3 + Math.floor(rnd() * 40), h: 3 + Math.floor(rnd() * 40) })), rest = packRects(rects, 512, 512), on = rects.filter(r => !rest.includes(r));
    ok(on.length > 200 && on.every(a => a.x + a.w <= 512 && a.y + a.h <= 512 && on.every(b => a === b || a.x + a.w <= b.x || b.x + b.w <= a.x || a.y + a.h <= b.y || b.y + b.h <= a.y)), `atlas: ${on.length} of 300 boxes packed, none overlap`);
    const F = Array.from({ length: 12 }, (_, i) => { const draw = (c1, k) => cv2(64, 48, x => { x.fillStyle = c1; x.fillRect(5 + i % 6, 7, 20 + k, 9 + i % 6); x.fillStyle = '#fff'; x.fillRect(6 + i % 6, 8, 3, 3); }); return { name: 'run_' + i, tag: i < 6 ? 'run' : 'hit', loop: i < 6, ms: i < 6 ? 100 : 50, cv: draw(`rgb(${(i % 6) * 40},90,30)`, i % 6), maps: { normal: draw('#8080ff', i % 6) }, sheet: i < 6 ? 'run.png' : 'hit.png', normalSheet: i < 6 ? 'run_normal.png' : 'hit_normal.png', x: i % 6 * 64, y: 0, w: 64, h: 48, pivot: { x: 32, y: 40 } }; });
    const out = memory(), files = await writeEngines(out, '', 'hero', { engines: { atlas: true, godot: true, unity: true, ase: true }, pixel: true }, F); ok(files.length === 5, 'engines: files are ' + files.join(' '));
    const at = JSON.parse(out.m.get('hero_atlas.json')), bmp = await createImageBitmap(out.m.get('hero_atlas.png')), A = cv2(bmp.width, bmp.height, x => x.drawImage(bmp, 0, 0)); let wrong = 0;
    for (const f of F) { const a = at.frames[f.name], back = cv2(64, 48, x => x.drawImage(A, a.frame.x, a.frame.y, a.frame.w, a.frame.h, a.spriteSourceSize.x, a.spriteSourceSize.y, a.frame.w, a.frame.h)), p = back.getContext('2d').getImageData(0, 0, 64, 48).data, q = f.cv.getContext('2d').getImageData(0, 0, 64, 48).data; if (p.some((v, i) => v !== q[i])) wrong++; }
    ok(!wrong && Object.keys(at.frames).length === 12, 'atlas: every frame comes back out exactly'); ok(out.m.has('hero_atlas_normal.png') && at.meta.frameTags.length === 2, 'atlas: maps share the layout, tags are there');
    const g = out.m.get('hero.tres'); ok((g.match(/\[sub_resource/g) || []).length === 12 && (g.match(/\[ext_resource/g) || []).length === 2 && /"name": &"run",\n"speed": 10/.test(g) && /"loop": false/.test(g), 'godot: 12 frames, 2 sheets, 2 animations');
    const u = JSON.parse(out.m.get('hero_unity.json')); ok(u.sheets.length === 2 && u.clips[1].fps === 20 && Math.abs(u.sheets[0].sprites[0].py - 8 / 48) < 1e-6 && out.m.get('Editor/GG3D22DImporter.cs').includes("Replace('\\\\', '/')"), 'unity: slices, clips and the script');
    const b = new Uint8Array(await out.m.get('hero.aseprite').arrayBuffer()), v = new DataView(b.buffer); let p = 128, frames = 0, okPix = true; ok(v.getUint32(0, true) === b.length && v.getUint16(4, true) === 0xA5E0 && v.getUint16(6, true) === 12 && v.getUint16(8, true) === 64, 'aseprite: header');
    while (p < b.length) { const end = p + v.getUint32(p, true), chunks = v.getUint32(p + 12, true); let q = p + 16, n = 0; while (q < end) { const size = v.getUint32(q, true); if (v.getUint16(q + 4, true) === 0x2005 && v.getUint16(q + 6, true) === 0) { const X = v.getInt16(q + 8, true), Y = v.getInt16(q + 10, true), w = v.getUint16(q + 22, true), h = v.getUint16(q + 24, true), px = new Uint8Array(await new Response(new Blob([b.subarray(q + 26, q + size)]).stream().pipeThrough(new DecompressionStream('deflate'))).arrayBuffer()), src = F[frames].cv.getContext('2d').getImageData(X, Y, w, h).data; if (px.length !== src.length || px.some((z, i) => z !== src[i])) okPix = false; } q += size; n++; } if (q !== end || n !== chunks) okPix = false; p = end; frames++; }
    ok(frames === 12 && okPix, 'aseprite: every frame unpacks to the right pixels');
  },
  async touch() { // pixel cleanup, touch-ups, look presets, batch
    const im = new ImageData(16, 16), put = (x, y, r) => im.data.set([r, 0, 0, 255], (y * 16 + x) * 4); for (let y = 4; y < 12; y++) for (let x = 4; x < 12; x++) put(x, y, 100); put(6, 6, 200); put(1, 1, 100); cleanSpecks(im, 1, true); ok(im.data[(6 * 16 + 6) * 4] === 100 && !im.data[(16 + 1) * 4 + 3] && visible(im) === 64, 'clean: loose pixels go, specks take the color around them');
    await switchTab('vm'); await loadSample(); await set('vmPreset', '320x200'); await wait(80); for (const [k, v] of [['pixel', true], ['ps', '1'], ['palette', '16']]) await set(k, v);
    const h0 = hash(); await set('inner', '70'); ok(hash() !== h0, 'clean: inner lines show'); await shot('ui_inner'); await set('inner', '0'); await set('outline', true); const seen = new Set(); for (const k of ['out', 'sel', 'in', 'insel']) { await set('outlineKind', k); seen.add(hash()); } ok(seen.size === 4, 'clean: four kinds of outline'); await set('outline', false);
    const flick = async () => { const f = []; await show('idle'); S.P.playing = false; const a = S.anims.find(x => x.name === 'idle'); const r = []; for (let i = 0; i < Math.min(8, a.frames); i++) { S.P.playing = true; S.P.frame = i; await settled(); r.push(grab(0)); } S.P.playing = false; let n = 0; for (let i = 1; i < r.length; i++) for (let k = 0; k < r[i].data.length; k += 4) if (r[i].data[k + 3] && r[i - 1].data[k + 3] && (r[i].data[k] !== r[i - 1].data[k] || r[i].data[k + 1] !== r[i - 1].data[k + 1] || r[i].data[k + 2] !== r[i - 1].data[k + 2])) n++; return n; };
    const f0 = await flick(); await set('steady', '60'); const f1 = await flick(); await set('steady', '0'); ok(f1 < f0 * 0.8, `clean: stop flicker lowers color changes between frames (${f0} to ${f1})`);
    // paint, change the light, bake: the paint must still be there
    await show('idle'); S.P.frame = 0; await settled(); setTouch(true); await settled(); const cv = $('view'); cv.setPointerCapture = () => {}; const c = S.P.c, at = (px, py) => { const r = cv.getBoundingClientRect(), q = touchAt({ clientX: r.left, clientY: r.top }), e = touchAt({ clientX: r.left + r.width, clientY: r.top + r.height }), sx = r.width / (e[0] - q[0]), sy = r.height / (e[1] - q[1]); let X = r.left + (px - q[0]) * sx, Y = r.top + (py - q[1]) * sy; for (let i = 0; i < 40; i++) { const [a, b] = touchAt({ clientX: X, clientY: Y }); if (a === px && b === py) break; X += Math.sign(px - a); Y += Math.sign(py - b); } return [X, Y]; };
    const ev = (t, p, o) => cv.dispatchEvent(new PointerEvent(t, { clientX: p[0], clientY: p[1], pointerId: 1, button: 0, ...o })), px = (x, y) => { const g = grab(0), i = (y * g.width + x) * 4; return [...g.data.slice(i, i + 4)].join(); };
    $('tuColor').value = '#ff00ff'; const before = px(20, 20), h1 = hash(); ev('pointerdown', at(20, 20)); ev('pointermove', at(30, 20)); ev('pointerup', at(30, 20)); await settled(); ok(px(20, 20) === '255,0,255,255' && px(25, 20) === '255,0,255,255' && px(30, 20) === '255,0,255,255' && px(31, 20) === before, 'touch: a stroke paints exactly the pixels under the pointer'); await shot('ui_touch');
    cv.dispatchEvent(new WheelEvent('wheel', { deltaY: -100, clientX: at(25, 20)[0], clientY: at(25, 20)[1], cancelable: true })); ok(touchAt({ clientX: at(25, 20)[0], clientY: at(25, 20)[1] }).join() === '25,20', 'touch: zoom keeps pointer and pixel together');
    await set('keyI', '6'); ok(px(25, 20) === '255,0,255,255' && hash() !== h1, 'touch: survives a change of light'); S.P.frame = 1; await settled(); ok(px(25, 20) !== '255,0,255,255', 'touch: belongs to one frame only'); S.P.frame = 0; await settled();
    await set('charName', 'weapon'); ok(px(25, 20) === '255,0,255,255', 'touch: survives a new output name'); const nm = $('animBody').querySelector('input[type=text]'); nm.value = 'rest'; nm.onchange(); await settled(); ok(S.anims[0].name === 'rest' && px(25, 20) === '255,0,255,255', 'touch: survives a new animation name'); nm.value = 'idle'; nm.onchange(); await settled(); await wait(700); forgetTouch(); await settled(); ok(px(25, 20) !== '255,0,255,255', 'touch: (forgotten for the test)'); await loadTouch(); await settled(); ok(touchCount() === 1 && px(25, 20) === '255,0,255,255', 'touch: comes back after a restart');
    for (const a of S.anims) a.include = a.name === 'idle'; const r = await runBake(false), f = r && r.meta.animations[0].frames[0]; ok(f && f.screenX <= 20 && f.screenY <= 20, 'touch: painted pixels are inside the trimmed bake'); if (f) { await settled(); }
    $('tuClear').onclick(); await settled(); ok(px(25, 20) !== '255,0,255,255' && !touchCount(), 'touch: clear frame'); $('tuUndo').onclick(); await settled(); ok(px(25, 20) === '255,0,255,255', 'touch: undo'); $('tuClear').onclick(); setTouch(false);
    // presets
    const l0 = S.lights.length; document.querySelector('[data-light=sun]').click(); await settled(); await savePreset('My look'); const h2 = hash(); await set('keyI', '1'); await set('palette', '4'); S.lights.length = 0; await settled(); ok(hash() !== h2, 'presets: (look changed)'); usePreset('My look'); await wait(100); await settled(); ok(hash() === h2 && S.lights.length === l0 + 1, 'presets: brings back the exact look, lights included');
    ok(JSON.parse(await (await api('store?name=presets', null, 'GET')).text())[0].name === 'My look', 'presets: saved to disk'); let no = 0; for (const n of ['..', 'a/b', '', 'x.json']) try { await api('store?name=' + encodeURIComponent(n), '1'); } catch { no++; } ok(no === 4, 'files: odd store names are refused');
    // batch
    await switchTab('main'); const gun = await sample('weapon.glb'), man = await sample('Paladin_J_Nordstrom.fbx'); if (!gun || !man) { lines.push('skip  no models for the batch'); return; } usePreset('My look'); await set('dirs', '4'); await wait(100); await settled();
    const loud = console.error; console.error = () => {}; // the broken file is meant to fail
    const d = await runBatch([{ ...gun, name: 'spreader.glb' }, { name: 'broken.glb', arrayBuffer: async () => new ArrayBuffer(8) }, { ...man, name: 'paladin_batch.fbx' }]); console.error = loud; ok(d.length === 3 && d[0].ok && !d[1].ok && d[2].ok && d[0].root !== d[2].root, `batch: ${d.map(x => x.file + (x.ok ? ' ok' : ' refused')).join(', ')}`); $('gBatch').open = true; $('gBatch').scrollIntoView(); uiFits(); await shot('ui_batch');
  },
  async fx() { // the effects tab
    await switchTab('fx'); await settled(); ok(S.anims.length === 5 && S.P.finals.length === 1 && opaque, 'fx: opens with 5 effects and no model'); uiFits(); for (const k of Object.keys(EFFECTS)) if (!S.anims.some(a => a.fx.kind === k)) addFx(k); await settled(); ok(S.anims.length === Object.keys(EFFECTS).length, 'fx: every kind can be added');
    for (const a of S.anims) { // something to see in the middle; loops close
      await show(a.name); S.P.frame = Math.floor(a.frames * 0.3); await settled(); const n = visible(grab(0)); ok(n > 60, `fx: ${a.name} shows (${n} pixels)`); await shot('ui_fx_' + a.name);
    }
    await show('explosion'); S.P.frame = 4; await settled(); const h0 = hash(), dead = []; for (const id of ['size', 'amount', 'speed', 'spread', 'grav', 'swirl', 'fire', 'smoke', 'sparks', 'seed', 'c1', 'c2', 'c3']) { const e = $('fx_' + id), was = e.value; e.value = id[0] === 'c' ? '#20ff80' : id === 'seed' ? 7 : id === 'swirl' ? 120 : 30; e.dispatchEvent(new Event('input')); await settled(); if (hash() === h0) dead.push(id); e.value = was; e.dispatchEvent(new Event('input')); await settled(); if (hash() !== h0) dead.push(id + ' (stuck)'); } ok(!dead.length, 'fx: every slider and color does something and can be put back ' + dead);
    const col = grab(0), own = new Set(FX_IDS.map(([, c]) => c[0] << 16 | c[1] << 8 | c[2])); ok(sameAlpha(await see('n'), col) && [...colorsOf(await see('id')).keys()].every(k => own.has(k)), 'fx: maps work on particles'); await see('e'); ok(stats().mean > 20, 'fx: fire is in the glow sheet'); await see(''); await set('shType', 'cast'); ok(visible(grab(0)) > visible(col), 'fx: smoke throws a shadow'); await set('shType', 'off');
    await set('mapE', true); const r = await runBake(false); ok(r && r.meta.type === 'effects' && r.meta.animations.length === S.anims.length && inBounds(r.meta), 'fx: bake writes every sheet'); ok(r && !r.meta.qc.errors.length, 'fx: QC has no errors ' + (r ? r.meta.qc.errors.join(' / ') : ''));
    for (const [k, v] of [['pixel', true], ['palette', '16'], ['charName', 'effects_pixel']]) await set(k, v); await show('fire'); await shot('ui_fx_pixel'); ok(await runBake(false), 'fx: pixel-art bake'); await wait(700); const s = await (await api('settings', null, 'GET')).json(); ok(s.effects.length === S.anims.length && s.effects.every(e => cleanFx(e.fx)) && !cleanFx({ kind: 'nope' }), 'fx: the list is saved');
  },
  async debris() { // the destruction tab
    await switchTab('dst'); await shot('ui_dst_empty'); await loadSampleCrate(); await settled(); ok(S.pieces.length > 8 && S.anims.length === 2, `break: crate falls into ${S.pieces.length} pieces, 2 ways`);
    const open = () => { // every piece must be a closed surface: each edge used as often one way as the other
      let bad = 0; for (const p of S.pieces) { const a = p.mesh.geometry.attributes.position, k = Math.max(p.r, 1e-6) * 2e-4, m = new Map(), at = i => [0, 1, 2].map(j => Math.round(a.getComponent(i, j) / k)).join(); let area = [0, 0, 0], tot = 0; for (let i = 0; i < a.count; i += 3) { const v = [0, 1, 2].map(j => [a.getX(i + j), a.getY(i + j), a.getZ(i + j)]), e = v[1].map((x, j) => x - v[0][j]), f = v[2].map((x, j) => x - v[0][j]), n = [e[1] * f[2] - e[2] * f[1], e[2] * f[0] - e[0] * f[2], e[0] * f[1] - e[1] * f[0]]; n.forEach((x, j) => { area[j] += x; }); tot += Math.hypot(...n); } if (Math.hypot(...area) > tot * 0.02) bad++; } return bad; };
    ok(!open(), `break: every chunk is closed (${open()} open)`); await show('(whole)'.slice(0, 0) || S.anims[0].name); const rest = []; for (const f of [0, 4, 9, S.anims[0].frames - 1]) { S.P.frame = f; await settled(); rest.push(hash()); await shot('ui_dst_' + f); } ok(new Set(rest).size === 4, 'break: the pieces move');
    const low = Math.min(...S.pieces.map(p => Math.min(...p.pts.map(v => v.clone().applyMatrix4(p.mesh.matrixWorld).y)))); ok(low > -0.03, `break: nothing falls through the ground (${low.toFixed(3)})`); uiFits();
    const n = S.pieces.length; for (const m of ['hit', 'splinters', 'parts', 'chunks']) { await set('dsMode', m); await wait(80); await settled(); ok(S.pieces.length > 3 && (m === 'parts' || !open()), `break: ${m} gives ${S.pieces.length} pieces, ${open()} open`); S.P.frame = 6; await settled(); await shot('ui_dst_' + m); } ok(S.pieces.length === n, 'break: same settings, same pieces');
    await set('dsCount', '60'); await wait(80); await settled(); ok(S.pieces.length > n, 'break: more pieces'); await set('dsCount', '24'); for (const e of ['shrink', 'sink', 'blink', 'stay']) { await set('dsEnd', e); await wait(80); let h = 0; for (const f of [4, 3, 2, 1]) { S.P.frame = S.anims[0].frames - f; await settled(); h = h * 31 + hash() | 0; } rest.push(h); } ok(new Set(rest.slice(4)).size === 4, 'break: four endings');
    addSim(); await set('mapN', true); await set('dirs', '4'); await set('shType', 'cast'); await wait(80); await settled(); await shot('ui_dst_dirs'); const r = await runBake(false); ok(r && r.meta.animations.length === 3 && r.meta.debris && r.meta.debris.pieces.length > 5 && inBounds(r.meta), `break: bake writes 3 blasts and ${r && r.meta.debris.pieces.length} single pieces`); ok(r && !r.meta.qc.errors.length, 'break: QC has no errors ' + (r ? r.meta.qc.errors.join(' / ') : ''));
    const pal = await sample('Paladin_J_Nordstrom.fbx'); if (!pal) { lines.push('skip  no character'); return; } const t = performance.now(); await set('dirs', '1'); await set('dsMode', 'limbs'); await loadBase(pal); await loadAnims([await sample('sword_and_shield_attack.fbx')]); await settled(); ok(S.pieces.length > 5 && S.pieces.length < 40, `break: a character comes apart into ${S.pieces.length} body parts (${(performance.now() - t).toFixed(0)} ms)`); S.P.frame = 5; await settled(); await shot('ui_dst_limbs'); await set('dsMode', 'chunks'); await wait(80); await settled(); S.P.frame = 5; await settled(); await shot('ui_dst_character'); await set('charName', 'paladin_gibs'); ok(await runBake(false), 'break: character bake');
  },
  async face() { // the portraits tab
    await switchTab('por'); await shot('ui_por_empty'); await loadSampleHead(); await settled(); ok(S.P.finals.length === 6 && /own face shapes/.test(S.faceInfo), 'face: robot shows 6 expressions with its own face shapes'); uiFits(); const all = () => S.P.finals.map((_, i) => { let h = 7; for (const x of grab(i).data) h = (h * 31 + x) | 0; return h; }); ok(new Set(all()).size === 6, 'face: all look different'); await shot('ui_por');
    const a0 = all(); await set('poTalk', true); ok(S.P.finals.length === 24, 'face: talk and blink frames'); await shot('ui_por_talk'); await set('poTalk', false); ok(all().join() === a0.join(), 'face: rendering leaves no trace in the model');
    for (const [id, v] of [['smile', 60], ['brow', -60], ['open', 80], ['blink', 100], ['yaw', 30], ['pitch', 15], ['roll', 15]]) { const h = hash(), e = $('ex_' + id); e.value = v; e.dispatchEvent(new Event('input')); await settled(); ok(hash() !== h, `face: ${id} slider`); e.value = 0; e.dispatchEvent(new Event('input')); await settled(); } ok(all().join() === a0.join(), 'face: neutral again');
    const seen = new Set(); for (const b of $('setups').children) { b.onclick(); await wait(80); await settled(); seen.add(hash()); await shot('ui_por_' + b.textContent); } ok(seen.size === Object.keys(SETUPS).length, 'face: light setups'); $('setups').children[0].onclick(); await set('bdType', 'fade'); await wait(80); await settled(); ok(visible(grab(0)) === 128 * 128, 'face: backdrop fills the picture'); addExpr('asleep'); await settled(); ok(S.P.finals.length === 7, 'face: expressions can be added');
    await set('ivPreset', '96x128'); await wait(80); for (const [k, v] of [['mapN', true], ['pixel', true], ['ps', '2'], ['palette', '32']]) await set(k, v); await shot('ui_por_pixel'); const r = await runBake(false); ok(r && r.meta.type === 'portraits' && r.meta.portraits.length === 7 && r.meta.extraSheets.normal, 'face: bake');
    const pal = await sample('Paladin_J_Nordstrom.fbx'); if (!pal) { lines.push('skip  no character'); return; } for (const [k, v] of [['mapN', false], ['pixel', false], ['palette', '0'], ['bdType', 'none'], ['ivPreset', '128x128']]) await set(k, v); await wait(80); await loadBase(pal); await settled(); ok(/head/i.test($('poHead').value), `face: head found (${$('poHead').value})`); ok(new Set(all()).size === 7, 'face: a model without face shapes gets expressions too'); $('gMarks').open = true; await set('poCrop', 'face'); await set('poFacing', '0'); await wait(80); await settled(); await shot('ui_por_character'); const m = margins(0); ok(m[1] >= 0 && opaque().cover > 0.25, `face: the head fills the picture (${(opaque().cover * 100).toFixed(0)}%)`); await set('poCrop', 'bust'); await wait(80); await settled(); await shot('ui_por_bust');
  },
  async post() { // the post process sliders, in every tab
    const load = { main: async () => { const f = await sample('weapon.glb'); if (f) await loadBase(f); }, vm: loadSample, inv: loadSampleItems };
    const slide = async (id, v) => { const e = $(id + 'R'); e.value = v; e.dispatchEvent(new Event('input')); await settled(); }; // move the slider itself, not the number
    const reset = async () => { $('ppReset').onclick(); await settled(); };
    for (const tab of ['main', 'vm', 'inv']) {
      await switchTab(tab); await load[tab](); await settled(); if (!S.P.finals) { lines.push('skip  no sample model for ' + tab); continue; }
      const h0 = hash(), a = stats(), dead = [], stuck = [];
      for (const [id, , min, max, def] of POST.slice(0, 10)) for (const v of [min, max]) { if (v === def) continue; await slide(id, id === 'ppHue' ? v / 2 : id === 'ppPoster' ? 4 : v); if (hash() === h0) dead.push(id + v); await reset(); if (hash() !== h0) stuck.push(id + v); }
      ok(!dead.length, `post: ${tab}, every slider changes the picture both ways ${dead}`); ok(!stuck.length, `post: ${tab}, reset gives the untouched picture ${stuck}`);
      const at = async (id, v) => { await slide(id, v); const r = stats(); await reset(); return r; };
      ok((await at('ppContrast', -50)).dev < a.dev && (await at('ppContrast', 30)).dev > a.dev, `post: ${tab}, contrast`);
      ok((await at('ppBright', 40)).mean > a.mean && (await at('ppBright', -40)).mean < a.mean && (await at('ppMid', 50)).mean > a.mean, `post: ${tab}, brightness and midtones`);
      ok((await at('ppSat', -100)).chroma < 1 && (await at('ppSat', 60)).chroma > a.chroma, `post: ${tab}, saturation`); ok((await at('ppWarm', 80)).warm > a.warm && (await at('ppWarm', -80)).warm < a.warm, `post: ${tab}, warmth`);
      ok(Math.abs((await at('ppHue', 120)).mean - a.mean) < 12, `post: ${tab}, hue shift keeps the brightness`);
      await slide('ppPoster', 3); await slide('ppDither', 100); const po = [...stats().cols]; ok(po.length <= 27 && po.every(v => [v >> 16, v >> 8 & 255, v & 255].every(k => k === 0 || k === 255 || Math.abs(k - 127.5) < 1)), `post: ${tab}, posterize leaves 3 shades per channel`); await reset();
      // palette sliders
      await set('palette', 'db32'); const own = new Set(PALETTES.find(p => p.id === 'db32').colors.map(([r, g, b]) => r << 16 | g << 8 | b)), h1 = hash(), only = () => [...stats().cols].every(v => own.has(v));
      await slide('ppMix', 0); ok(hash() === h0, `post: ${tab}, palette strength 0 = no palette`); await slide('ppMix', 50); ok(hash() !== h0 && hash() !== h1, `post: ${tab}, palette strength 50 is in between`); await reset(); ok(hash() === h1 && only(), `post: ${tab}, full strength uses only palette colors`);
      await slide('ppDither', 60); ok(hash() !== h1 && only(), `post: ${tab}, dither stays inside the palette`); await reset();
      await slide('ppMax', 5); let c = stats().cols; ok(c.size > 1 && c.size <= 5 && only(), `post: ${tab}, max colors limits a ready-made palette`); await set('palette', '32'); c = stats().cols; ok(c.size > 1 && c.size <= 5, `post: ${tab}, max colors limits an automatic palette`); await reset(); await set('palette', '0');
      await slide('ppContrast', 35); await slide('ppSat', 40); await slide('ppWarm', 30); const h2 = hash(); await set('ppOn', false); ok(hash() === h0, `post: ${tab}, unticking Enabled shows the original`); await set('ppOn', true); ok(hash() === h2, `post: ${tab}, ticking it brings the settings back`);
      if (tab !== 'main') { await set('palette', 'db32'); await slide('ppDither', 50); }
      $('gPost').open = true; uiFits(); $('gPost').scrollIntoView(); await shot('ui_post_' + tab);
      if (tab === 'vm') for (const x of S.anims) x.include = x.name === 'fire'; if (tab === 'main') { addProc('still'); S.anims.forEach(x => { x.include = !!x.proc; }); await settled(); }
      const r = await runBake(false); ok(r && r.meta.settings.postProcess.Contrast === 35 && r.meta.settings.postProcess.Sat === 40, `post: ${tab}, bake uses and records it`);
      if (tab === 'inv' && r) { // the saved icon is exactly the preview
        await settled(); ok(r.meta.palette.length === 32 && only(), 'post: baked icons keep to the palette');
      }
    }
    await wait(700); const s = await (await api('settings', null, 'GET')).json(); ok(s.inv.ppDither === '50' && s.main.ppDither === '0' && s.main.ppContrast === '35', 'post: saved separately for each tab');
  },
  async lights() { // the light box, in every tab
    const box = $('lbox'); box.setPointerCapture = () => {};
    const ev = (t, x, y, o) => box.dispatchEvent(new PointerEvent(t, { clientX: x, clientY: y, pointerId: 1, ...o }));
    const dragBy = async (id, dx, dy, o) => { const p = handleAt(id); ev('pointerdown', p.x, p.y, o); ev('pointermove', p.x + dx / 2, p.y + dy / 2, o); ev('pointermove', p.x + dx, p.y + dy, o); ev('pointerup', p.x + dx, p.y + dy, o); await settled(); return p; };
    const load = { main: async () => { const f = await sample('Paladin_J_Nordstrom.fbx') || await sample('weapon.glb'); if (f) await loadBase(f); }, vm: loadSample, inv: loadSampleItems };
    for (const tab of ['main', 'vm', 'inv']) {
      await switchTab(tab); ok(!S.lights.length, `lights: ${tab} starts with its own empty set`); await load[tab](); await settled(); if (!S.P.finals) { lines.push('skip  no sample model for ' + tab); continue; }
      const h0 = hash(); for (const t of ['point', 'spot', 'sun']) {
        document.querySelector(`[data-light=${t}]`).click(); await settled(); const h1 = hash(); ok(h1 !== h0, `lights: ${tab}, a ${t} light shows`);
        S.lights[0].on = false; await settled(); ok(hash() === h0, `lights: ${tab}, switching the ${t} light off restores the picture`);
        document.querySelector('#lightList .row button:last-child').click(); await settled(); ok(!S.lights.length && $('lightProps').hidden, `lights: ${tab}, the ${t} light can be removed`);
      }
      // only one light, dragged from the right side to the left in the front view
      await set('ambient', '0'); await set('keyI', '0'); await set('reflect', '0'); document.querySelector('[data-view="0,0"]').click(); document.querySelector('[data-light=point]').click(); await set('ltZ', '30'); await set('ltY', '0'); await set('ltX', '80');
      const R = halves(0), p = handleAt(0), before = { ...S.lights[0] }; await dragBy(0, -120, 0); const L = halves(0), q = handleAt(0), l = S.lights[0];
      // a first-person gun only shows its left side, so there the left light must simply reach more of it
      ok(tab === 'vm' ? L[0] + L[1] > (R[0] + R[1]) * 1.1 : R[1] > R[0] && L[0] > L[1], `lights: ${tab}, dragging moves the light side (right ${R.map(v => v.toFixed(0))}, left ${L.map(v => v.toFixed(0))})`);
      ok(Math.abs(q.x - p.x + 120) < 2 && Math.abs(q.y - p.y) < 2 && Math.abs(l.z - before.z) < 0.2, `lights: ${tab}, the handle stays under the pointer`);
      await dragBy(0, 0, 40, { shiftKey: true }); ok(S.lights[0].z > before.z + 5, `lights: ${tab}, Shift+drag changes depth`);
      for (const [k, v] of [['ambient', '1'], ['keyI', '3'], ['reflect', '1']]) await set(k, v);
      S.lights[0].color = '#ff3010'; document.querySelector('[data-light=spot]').click(); S.lights[1].color = '#3080ff'; document.querySelector('[data-view="-32,22"]').click(); refreshLights(); await settled();
      $('gLights').scrollIntoView(); uiFits(); await shot('ui_lights_' + tab);
    }
    // same light, same picture, whatever units the model was made in
    await switchTab('inv'); $('itClear').onclick(); await wait(80); for (const k of [1, 0.01, 100]) { const o = sampleItems()[0][1]; o.scale.setScalar(k); addItem(o, 'x' + k); } await set('ivFit', 'fill'); await settled();
    const h = [0, 1, 2].map(i => halves(i)[0]); ok(Math.max(...h) - Math.min(...h) < 1.5, `lights: brightness does not depend on model units (${h.map(v => v.toFixed(1))})`);
    const a0 = $('keyAngle').value; document.querySelector('[data-view="0,90"]').click(); await dragBy('key', 60, 0); ok($('keyAngle').value !== a0, 'lights: the key light can be dragged too');
    const y0 = handleAt(0).x; ev('pointerdown', box.getBoundingClientRect().left + 4, box.getBoundingClientRect().top + 4); ev('pointermove', box.getBoundingClientRect().left + 60, box.getBoundingClientRect().top - 40); ev('pointerup', 0, 0); ok(Math.abs(handleAt(0).x - y0) > 2, 'lights: dragging empty space turns the box');
    const keep = { ...S.lights[0] }, br = box.getBoundingClientRect(); let out = 0; // every corner of the box can be reached from every fixed view
    for (const v of ['-32,22', '0,0', '90,0', '0,90']) { document.querySelector(`[data-view="${v}"]`).click(); for (let i = 0; i < 8; i++) { Object.assign(S.lights[0], { x: i & 1 ? 100 : -100, y: i & 2 ? 100 : -100, z: i & 4 ? 100 : -100 }); const q = handleAt(0); if (q.x < br.left || q.x > br.right || q.y < br.top || q.y > br.bottom) out++; } }
    Object.assign(S.lights[0], keep); await settled(); ok(!out, 'lights: no corner of the box is out of view ' + (out || ''));
    const r = await runBake(false); ok(r && r.meta.settings.lights.length === 2 && r.meta.settings.lights[0].color === '#ff3010', 'lights: bake uses and records them');
    await wait(700); const sv = await (await api('settings', null, 'GET')).json(); ok(sv.lights.inv.length === 2 && sv.lights.vm.length === 2 && JSON.stringify(cleanLights(sv.lights.inv)) === JSON.stringify(S.lights), 'lights: saved for every tab');
    ok(cleanLights([{ type: 'nope' }, null, { type: 'spot', x: 'a', power: 1e9 }]).length === 1 && !cleanLights('x').length, 'lights: damaged settings are ignored');
    S.lights.pop(); $('ltShare').onclick(); await settled(); await switchTab('vm'); await settled(); ok(S.lights.length === 1, 'lights: can be shared with the other tabs'); S.lights[0].x = 1; await switchTab('inv'); ok(S.lights[0].x !== 1, 'lights: shared ones stay independent');
    while (S.lights.length < 12) document.querySelector('[data-light=point]').click(); document.querySelector('[data-light=point]').click(); await settled(); ok(S.lights.length === 12 && opaque().cover > 0.02, 'lights: 12 at once work, more are refused');
  },
  async items() { // the inventory tab
    ok([...document.querySelectorAll('body *')].every(e => getComputedStyle(e).borderRadius === '0px'), 'ui: no rounded corners');
    const edged = [...document.querySelectorAll('body *')].filter(e => getComputedStyle(e).borderWidth !== '0px' && e.tagName !== 'OPTGROUP' && e.tagName !== 'OPTION').map(e => e.id || e.tagName); ok(!edged.length, 'ui: no borders on anything ' + edged.slice(0, 5));
    ok([...document.querySelectorAll('input:not([type=file]),select,button:not(.tab)')].every(e => getComputedStyle(e).boxShadow.includes('1px 1px 0px 0px')), 'ui: every control has the hard 1px shadow');
    ok([...document.querySelectorAll('details')].every(e => { const s = getComputedStyle(e); return s.borderWidth === '0px' && s.boxShadow === 'rgb(0, 0, 0) 1px 1px 0px 0px' && (!e.offsetWidth || e.getBoundingClientRect().right + 1 <= e.parentElement.getBoundingClientRect().left + e.parentElement.clientLeft + e.parentElement.clientWidth); }), 'ui: groups have a hard 1px shadow, not cut off, and no border');
    await switchTab('inv'); await shot('ui_items_empty'); await loadSampleItems(); await settled(); const n = S.items.length;
    ok(n === 6 && S.P.finals.length === n, 'items: every sample item gets a picture'); uiFits();
    const real = (await Promise.all(['weapon.glb', 'Paladin_J_Nordstrom.fbx', 'weapon.glb'].map(sample))).filter(Boolean);
    await loadItems([...real, { name: 'broken.glb', arrayBuffer: async () => new ArrayBuffer(8) }]); await settled();
    ok(S.items.length === n + real.length && new Set(S.items.map(i => i.name)).size === S.items.length, `items: ${real.length} model files added in one go, a broken one is skipped`);
    const fits = () => S.P.finals.every((_, i) => { const m = margins(i), px = 128 * 0.06; return Math.min(...m) >= px - 1 && Math.min(...m) <= px + 3 && Math.abs(m[0] - m[2]) <= 2 && Math.abs(m[1] - m[3]) <= 2; });
    ok(fits(), 'items: each fills its slot, centered, inside the padding'); await shot('ui_items');
    // selftest.ps1 looks these rows up in the screenshot: one accent-colored pixel each
    for (const e of document.querySelectorAll('input[type=range]')) { const r = e.getBoundingClientRect(), k = devicePixelRatio; if (r.width && r.bottom < innerHeight && document.elementFromPoint(r.left + r.width / 2, r.top + r.height / 2) === e && !e.closest('.sh')) lines.push(`slider ui_items ${e.id} ${Math.ceil(r.left * k + 2 * k)} ${Math.floor(r.right * k - 2 * k)} ${Math.round((r.top + r.height / 2) * k)}`); }
    for (const r of ['0,90,45', '90,0,0']) for (const f of ['0', '60']) { document.querySelector(`[data-r="${r}"]`).click(); await set('ivFov', f); await wait(80); await settled(); ok(fits(), `items: still fits when turned to ${r}, perspective ${f}`); }
    const all = () => S.P.finals.map((_, i) => margins(i).join()); document.querySelector('[data-r="0,0,0"]').click(); await set('ivFov', '0'); await wait(80); await settled(); const a = all();
    await set('ivX', '10'); const b = all(); ok(a.every((s, i) => { const [l, , r] = s.split(',').map(Number), [L, , R] = b[i].split(',').map(Number); return Math.abs(L - l - 13) <= 1 && (r < 13 || Math.abs(r - R - 13) <= 1); }), 'items: moving moves every item by the same amount'); await set('ivX', '0');
    const h0 = hash(), cv = $('view'), ev = (t, x, y, o) => cv.dispatchEvent(new PointerEvent(t, { clientX: x, clientY: y, pointerId: 1, ...o })); cv.setPointerCapture = () => {};
    ev('pointerdown', 700, 300); ev('pointermove', 740, 300); ev('pointerup', 740, 300); await settled(); ok(+$('ivRY').value > 5 && hash() !== h0, 'items: dragging turns them');
    cv.dispatchEvent(new WheelEvent('wheel', { deltaY: 100, cancelable: true })); await settled(); ok($('ivZoom').value === '95', 'items: the wheel zooms');
    $('ivReset').onclick(); await wait(80); await settled(); ok($('ivRX').value === '20' && $('ivZoom').value === '100', 'items: reset');
    await set('ivFit', 'same'); const small = S.items.reduce((m, it, i) => it.size < S.items[m].size ? i : m, 0), mm = margins(small); ok(Math.min(...mm) > 12, 'items: true relative size keeps small things small'); await set('ivFit', 'fill');
    await set('ivPreset', '256x128'); ok(S.P.finals.every(f => f.width === 256 && f.height === 128), 'items: wide icons'); await set('ivPreset', '64x64');
    S.items[1].include = false; for (const [k, v] of [['pixel', true], ['outline', true], ['palette', 'db32']]) await set(k, v); await shot('ui_items_pixel');
    const r = await runBake(false), m = r && r.meta; ok(m && m.items.length === S.items.length - 1 && !m.items.some(i => i.name === S.items[1].name) && new Set(m.items.map(i => i.x + ',' + i.y)).size === m.items.length && m.items.every(i => i.x + 64 <= m.sheetWidth && i.y + 64 <= m.sheetHeight), 'items: bake writes every ticked item into the sheet');
    ok(m && !m.qc.warnings.length, 'items: nothing cut off ' + (m ? m.qc.warnings : '')); ok(await runBake(true), 'items: ZIP bake');
    await wait(700); const sv = await (await api('settings', null, 'GET')).json(); ok(sv.inv.ivW === '64' && sv.main.pixel === false && sv.tab === 'inv', 'items: settings are saved for this tab only');
    await switchTab('vm'); await loadSample(); await settled(); ok(S.anims.length === 5 && opaque().cover > 0.03, 'items: the viewmodels tab still works next to it'); await switchTab('inv'); await settled(); ok(S.P.finals.length === S.items.length - 1, 'items: items survive switching tabs');
    let k = 0; await set('pixel', false); await set('ivPreset', '128x128'); while (S.items.length < 60) { await loadSampleItems(); k++; } await settled(); const t = performance.now(); await settled(); lines.push(`info  preview of ${S.items.length} items: ${(performance.now() - t).toFixed(0)} ms`); uiFits(); await shot('ui_items_many');
    $('itClear').onclick(); await wait(80); await settled(); ok(!S.items.length && !S.P.finals && !S.origMat.size && !$('itemEmpty').hidden, 'items: remove all');
  },
  async res() { // the game resolution picker
    await switchTab('vm'); await loadSample(); await settled();
    const pick = async v => { await set('vmPreset', v); await wait(100); await settled(); };
    ok($('vmPreset').value === '640x480', 'res: picker shows the current resolution'); await shot('ui_res_640x480');
    await set('vmX', '10'); await pick('1920x1080');
    const cv = S.P.finals[0]; ok(cv.width === 1920 && cv.height === 1080 && $('vmW').value === '1920', 'res: preview renders at the picked resolution');
    ok($('vmX').value === '10', 'res: a new resolution starts from the current placement');
    await set('vmX', '-12'); await set('vmY', '14'); await set('vmFov', '80'); uiFits(); await shot('ui_res_1920x1080'); const h = hash();
    await pick('640x480'); ok($('vmX').value === '10' && $('vmXR').value === '10' && $('vmY').value === '0' && $('vmFov').value === '65', 'res: going back restores that placement');
    await pick('1920x1080'); ok($('vmX').value === '-12' && $('vmY').value === '14' && $('vmFov').value === '80' && hash() === h, 'res: each resolution keeps its own placement');
    $('vmW').value = '1000'; $('vmW').dispatchEvent(new Event('input')); $('vmW').dispatchEvent(new Event('change')); await wait(100); await settled();
    ok($('vmPreset').value === '' && S.P.finals[0].width === 1000 && $('vmX').value === '-12', 'res: a typed size works');
    await switchTab('main'); await switchTab('vm'); await pick('640x480'); ok($('vmX').value === '10', 'res: placements survive switching tabs');
    const bad = []; for (const o of [...$('vmPreset').options]) if (o.value) { await pick(o.value); const f = S.P.finals[0]; if (`${f.width}x${f.height}` !== o.value || opaque().cover < 0.02 || $('vmPreset').value !== o.value) bad.push(o.value); }
    ok(!bad.length, 'res: every listed resolution renders ' + bad.join(', '));
    await loadSample(); await pick('640x480'); ok($('vmX').value === '0', 'res: a new model starts fresh');
    await switchTab('main'); ok(!$('resBar').offsetParent && $('viewWrap').clientHeight > 200, 'res: the picker is only in the viewmodels tab');
  },
  async hd() { // speed and a full bake at 1080p
    await switchTab('vm'); await loadSample(); await set('vmPreset', '1920x1080'); await wait(100); await settled();
    let t = performance.now(); await settled(); const full = performance.now() - t;
    S.P.playing = true; t = performance.now(); await settled(); const quick = performance.now() - t; S.P.playing = false; lines.push(`info  1080p preview: ${full.toFixed(0)} ms, ${quick.toFixed(0)} ms while moving`);
    await set('charName', 'rifle_1080'); await set('wFrames', false); t = performance.now(); const r = await runBake(false);
    ok(r && r.meta.settings.screenWidth === 1920 && r.meta.animations.length === 5 && inBounds(r.meta) && !r.meta.qc.errors.length, `res: 1080p bake (${((performance.now() - t) / 1000).toFixed(1)}s)`);
    ok(r && r.meta.animations.every(a => a.frames.every(f => f.screenX >= 0 && f.screenX + f.w <= 1920 && f.screenY + f.h <= 1080)), 'res: 1080p cells stay on the screen');
  },
  async look() { // the Settings window
    const css = n => getComputedStyle(document.documentElement).getPropertyValue(n).trim();
    for (const [id, t] of Object.entries(THEMES)) {
      const p = palette(t), low = Math.min(contrast(p.fg, p.panel), contrast(p.fg, p.box), contrast(p.fg, p.field), contrast(p.fg, p.btn), contrast(p.dim, p.box), contrast(p.dim, p.panel), contrast(p.dim, p.bg), contrast(p.acct, p.panel), contrast(p.onacc, p.acc), contrast(p.err, p.field), contrast(p.ok, p.field), contrast(p.warn, p.field));
      ok(low >= 4.5, `look: ${id} text is readable (lowest contrast ${low.toFixed(1)})`);
    }
    await switchTab('vm'); await loadSample();
    ok($('animPanel').scrollWidth <= $('animPanel').clientWidth, 'ui: the animation table fits'); $('openLook').onclick(); ok($('lkFile').offsetHeight > 15 && $('look').open, 'look: Settings opens'); await shot('ui_look');
    ok($('lkFont').options.length > 10 && [...$('lkFont').options].some(o => o.value === 'Arial'), `look: lists installed fonts (${$('lkFont').options.length})`);
    document.querySelector('#themes [data-t=light]').click(); ok(css('--panel') === THEMES.light.panel && css('color-scheme') === 'light', 'look: light theme applies'); await shot('ui_look_light');
    $('lk_acc').value = '#c03080'; $('lk_acc').oninput(); ok(look.theme === 'custom' && css('--acc') === '#c03080', 'look: changing a color makes a custom theme');
    // theme color: a swatch and the tint recolor everything and stay readable
    { const p0 = css('--panel'); $('lkSwatches').children[6].click(); ok(css('--acc') === '#5b8def' && css('--panel') === p0, 'look: a theme color changes the accent'); $('lkTint').value = 100; $('lkTint').oninput(); ok(css('--panel') !== p0, 'look: tint colors the panels'); await shot('ui_look_tint_light');
      const low = []; for (const id of Object.keys(THEMES)) for (const b of $('lkSwatches').children) { setTheme(id); b.click(); $('lkTint').value = 100; $('lkTint').oninput(); const p = palette(look.colors), m = Math.min(contrast(p.fg, p.panel), contrast(p.fg, p.btn), contrast(p.dim, p.panel), contrast(p.dim, p.bg), contrast(p.acct, p.panel), contrast(p.acct, p.bg), contrast(p.onacc, p.acc)); if (m < 4.5) low.push(`${id} ${b.dataset.c} ${m.toFixed(1)}`); } ok(!low.length, 'look: every theme color stays readable in every theme ' + low.join(', '));
      setTheme('slate'); $('lkSwatches').children[4].click(); $('lkTint').value = 100; $('lkTint').oninput(); await shot('ui_look_tint'); setTheme('paper'); await shot('ui_look_paper'); setTheme('light'); $('lk_acc').value = '#c03080'; $('lk_acc').oninput(); }
    await wait(700); const s = (await (await api('settings', null, 'GET')).json()).look; ok(s.theme === 'custom' && s.colors.acc === '#c03080', 'look: choices are saved');
    ok(!await loadFontFile(new File(['nope'], 'bad.ttf')) && look.font === 'Determination', 'look: a broken font file is refused');
    ok(await loadFontFile(new File([await (await fetch('/minecraftia.ttf')).arrayBuffer()], 'My Font.ttf')) && look.font === 'user' && $('lkFont').selectedOptions[0].text === 'My Font' && (await (await api('font', null, 'GET')).arrayBuffer()).byteLength > 1000, 'look: a font file loads and is kept');
    ok(Math.abs(capOffset('UserFont').off) < 0.13, 'look: a loaded font file is centered too');
    $('look').close();
    for (const [f, n, t] of [['W95font', 12, 'win95'], ['MS Sans Serif Pixel', 13, 'jungle'], ['Minecraftia', 8, 'midnight'], ['Arial', 18, 'black']]) {
      setTheme(t); setFont(f); setSize(n); await wait(100); await settled();
      ok(document.fonts.check(`${n}px "${f}"`), `look: ${f} is available`); const co = capOffset(f).off; ok(Math.abs(co) < 0.13, `look: ${f} sits in the middle of its line (off by ${co.toFixed(2)} em)`); uiFits(); ok(document.documentElement.scrollHeight <= innerHeight && $('viewWrap').clientHeight > 200, `look: layout holds at ${n}px`); await shot('ui_look_' + t);
    }
    await switchTab('main'); await settled(); uiFits(); ok(!$('pvLabel').textContent, 'tabs: an empty tab shows no frame info'); await shot('ui_look_main_big');
    // what a restart does: start from the default look, then hand it the saved one
    $('lk_acc').value = '#c03080'; $('lk_acc').oninput(); $('lkTint').value = 40; $('lkTint').oninput(); $('gPost').open = false; $('gPost').querySelector('summary').click(); const tone = css('--panel'); setFont('user'); setSize(14); await wait(700);
    const kept = (await (await api('settings', null, 'GET')).json()).look; $('lkReset').onclick(); look.userFont = '';
    for (const o of [...document.fonts]) if (o.family.replace(/"/g, '') === 'UserFont') document.fonts.delete(o);
    $('gPost').open = false; look.folds = {}; await initLook(kept, () => {}, () => {});
    ok(look.tint === 40 && css('--panel') === tone && $('gPost').open, 'look: tint and unfolded groups come back after a restart');
    ok(look.theme === 'custom' && css('--acc') === '#c03080' && look.size === 14 && look.font === 'user' && look.userFont === 'My Font' && $('lkFont').value === 'user' && [...document.fonts].some(o => o.family.replace(/"/g, '') === 'UserFont'), 'look: colors, size and font file come back after a restart');
    await initLook({ theme: 'nope', font: 'No Such Font', size: 'x', colors: 5 }, () => {}, () => {}); ok(look.font === 'Determination' && look.size === 12, 'look: a missing font or damaged settings fall back safely');
    $('lkReset').onclick(); ok(look.theme === 'slate' && look.font === 'Determination' && look.size === 12, 'look: reset goes back to the default');
  },
  async main() { // the original baker, with the paladin from experiments\uploads
    await shot('ui_main_empty');
    ok(await refused('../x.txt') && await refused('a/../../x.txt') && await refused('C:/x.txt') && await refused('a\\b.txt'), 'files: writes outside the output folder are refused');
    ok((await fetch('/api/info')).status === 403, 'files: requests without the token are refused');
    const pal = await sample('Paladin_J_Nordstrom.fbx'); if (!pal) { lines.push('skip  no sample character in ..\\experiments\\uploads'); return; }
    await loadBase(pal); ok(S.model && S.rootBone, 'main: FBX character loads with a skeleton');
    const an = []; for (const n of ['sword_and_shield_idle_2.fbx', 'sword_and_shield_crouch.fbx', 'sword_and_shield_attack.fbx']) { const f = await sample(n); if (f) an.push(f); }
    await loadAnims(an); await settled();
    const good = S.anims.filter(a => a.include); ok(good.length === an.length && good.every(a => a.bound > 0), 'main: animation files bind to the skeleton');
    for (const a of good) a.frames = 6;
    ok(S.P.finals.length === 8 && opaque().cover > 0.02, 'main: preview draws 8 directions');
    await shot('ui_main'); uiFits();
    const r = await runBake(false);
    ok(r && r.meta.animations.length === an.length && inBounds(r.meta), 'main: bake writes every sheet');
    ok(r && r.meta.animations.every(a => a.sheetWidth === 6 * 128 && a.sheetHeight === 8 * 128), 'main: rows are directions, columns are frames');
    ok(r && !r.meta.qc.errors.length, 'main: QC has no errors');
    await switchTab('vm'); ok(S.id === 'vm' && !S.model, 'tabs: viewmodels tab has its own empty workspace'); await shot('ui_vm_empty');
    await loadSample(); await set('pixel', true);
    await switchTab('main'); await settled(); ok(S.model && S.anims.length === 4 && !$('pixel').checked && S.P.finals.length === 8, 'tabs: main tab kept its model and settings');
  },
  async rifle() { // viewmodel tab with the built-in rifle
    await switchTab('vm'); await loadSample(); await settled();
    ok(S.anims.length === 5 && S.anims.every(a => a.bound === a.total), 'vm: sample rifle loads with 5 animations');
    let o = opaque(); ok(o.cover > 0.03 && o.cover < 0.6, `vm: gun covers ${(o.cover * 100).toFixed(1)}% of the screen`);
    ok(o.lum > 25, `vm: gun is lit (average brightness ${o.lum.toFixed(0)})`);
    const mz = S.P.mark.muzzle; ok(mz && mz.x > 320 && mz.x < 520 && mz.y > 240 && mz.y < 420, `vm: muzzle lands right of and below center (${mz && mz.x}, ${mz && mz.y})`);
    await set('mzNode', ''); const au = S.P.mark.muzzle; ok(au && Math.hypot(au.x - mz.x, au.y - mz.y) < 8, `vm: auto muzzle finds the barrel tip (${au && au.x}, ${au && au.y})`);
    await set('mzNode', 'Muzzle'); await shot('ui_vm'); uiFits();
    await set('vmMirror', true); const ml = S.P.mark.muzzle; ok(Math.abs(ml.x + mz.x - 640) < 1 && Math.abs(ml.y - mz.y) < 1, 'vm: left-handed is an exact mirror'); await set('vmMirror', false);
    const h0 = hash(); $('view').dispatchEvent(new WheelEvent('wheel', { deltaY: -100, cancelable: true })); await settled(); ok(+$('vmZ').value === 2 && hash() !== h0, 'vm: mouse wheel pushes the gun away');
    await wait(700); const saved = await (await api('settings', null, 'GET')).json(); ok(saved.vm.vmZ === '2' && saved.main.vmZ === '0', 'settings: saved separately for each tab');
    $('vmReset').onclick(); await wait(100); await settled(); ok(hash() === h0, 'vm: reset puts it back');
    await set('vmCam', ''); await set('vmFollow', 'none'); $('vmAuto').onclick(); await wait(100); await settled(); const ap = S.P.mark.muzzle, ac = opaque().cover;
    ok(ap && ap.x > 320 && ap.x < 560 && ap.y > 240 && ap.y < 440 && ac > 0.03 && ac < 0.6, `vm: auto place puts a rifle bottom right (muzzle ${ap && ap.x}, ${ap && ap.y}, covers ${(ac * 100).toFixed(1)}%)`); await shot('ui_vm_autoplace');
    await set('vmCam', 'Camera'); $('vmReset').onclick(); await wait(100); await settled();
    await show('fire'); await set('mzFlash', 'off'); o = opaque(); await set('mzFlash', 'light'); const lit = opaque(); ok(lit.lum > o.lum + 3, `vm: flash lights the gun (${o.lum.toFixed(0)} to ${lit.lum.toFixed(0)})`);
    await set('mzFlash', 'full'); ok(opaque().cover > lit.cover + 0.002, 'vm: flash is drawn at the muzzle'); await shot('ui_vm_fire');
    const r = await runBake(false);
    ok(r && r.meta.animations.length === 5 && inBounds(r.meta), 'vm: bake writes every sheet');
    ok(r && r.meta.animations.every(a => a.frames.every(f => f.screenX >= 0 && f.screenX + f.w <= 640 && f.screenY + f.h <= 480)), 'vm: trimmed cells stay on the screen');
    ok(r && r.meta.animations.find(a => a.name === 'fire').frames[0].muzzleFlash === true, 'vm: metadata marks flash frames');
    ok(r && !r.meta.qc.errors.length, 'vm: QC has no errors');
  },
  async pixel() { // classic resolution, palette, outline, ZIP, built-in moves
    await switchTab('vm'); await loadSample();
    await set('vmPreset', '320x200'); ok($('vmAspect').value === '43', 'vm: 320x200 preset turns on the 4:3 stretch');
    for (const [k, v] of [['pixel', true], ['ps', '1'], ['palette', '32'], ['outline', true], ['mzFlash', 'full'], ['charName', 'rifle_320'], ['vmTrim', 'shared']]) await set(k, v);
    await show('fire'); await shot('ui_vm_pixel');
    let r = await runBake(false); const cells = r && new Set(r.meta.animations.map(a => a.frameWidth + 'x' + a.frameHeight));
    ok(r && cells.size === 1 && r.meta.palette.length <= 32 && inBounds(r.meta), 'vm: pixel-art bake, one shared cell, 32 colors');
    ok(r && r.meta.palette.some(p => { const v = parseInt(p.slice(1), 16); return (v >> 16) > 220 && (v >> 16) - (v & 255) > 90; }), 'vm: shared palette keeps the flash colors');
    ok(r && new Set(r.meta.palette).size === r.meta.palette.length, 'vm: no wasted palette entries');
    ok(PALETTES.length >= 64 && [...$('palette').options].length === PALETTES.length + 8, `palettes: ${PALETTES.length} ready-made ones are listed`);
    const off = []; await set('outlineColor', '#ff00aa');
    for (const p of PALETTES) {
      await set('palette', p.id); const own = new Set(p.colors.map(([r, g, b]) => r << 16 | g << 8 | b)), d = pixels();
      let bad = own.size !== p.colors.length || $('swatches').children.length !== p.colors.length || $('swatches').hidden; for (let i = 0; i < d.length; i += 4) if (d[i + 3] && !own.has(d[i] << 16 | d[i + 1] << 8 | d[i + 2])) bad = true;
      if (bad) off.push(p.id);
    }
    ok(!off.length, 'palettes: every pixel, outline included, uses only the chosen palette ' + off.join(', '));
    await set('outlineColor', '#140c1c'); $('palette').scrollIntoView({ block: 'center' });
    for (const n of ['pico-8', 'gameboy', 'vga-13h']) { await set('palette', n); uiFits(); await shot('ui_pal_' + n); }
    await set('charName', 'rifle_gameboy'); await set('palette', 'gameboy'); r = await runBake(false);
    ok(r && r.meta.palette.join() === '#9bbc0f,#8bac0f,#306230,#0f380f' && r.meta.settings.paletteName === 'Game Boy' && r.meta.palette.includes(r.meta.settings.outline), 'palettes: bake uses the ready-made palette');
    await set('palette', '32'); ok($('swatches').hidden, 'palettes: automatic ones still work');
    ok(await runBake(true), 'vm: ZIP bake');
    S.anims = []; for (const k of ['still', 'sway', 'bob', 'fire', 'draw', 'holster']) addProc(k);
    await settled(); await set('charName', 'rifle_moves');
    r = await runBake(false); ok(r && r.meta.animations.length === 6 && !r.meta.qc.errors.length, 'vm: built-in moves bake');
  },
  async character() { // a whole character as first-person arms, then holding a separate gun; then a lone prop
    await switchTab('vm'); const pal = await sample('Paladin_J_Nordstrom.fbx'); if (!pal) { lines.push('skip  no sample character in ..\\experiments\\uploads'); return; }
    await loadBase(pal);
    ok(/head/i.test($('vmCam').value) && $('vmHideCam').checked, `vm: eye found at ${$('vmCam').value} and head hidden`);
    ok(/right.?hand$/i.test($('wpNode').value), `vm: right hand found (${$('wpNode').value})`);
    await loadAnims([await sample('sword_and_shield_idle_2.fbx')]); await settled();
    ok($('pvAnim').selectedOptions[0].text === 'idle', 'vm: preview skips the T-pose clip');
    const armed = opaque().cover; ok($('vmArms').checked, 'vm: whole character starts as arms only');
    $('vmArms').checked = false; $('vmArms').onchange(); await wait(150); await settled(); const whole = opaque().cover; ok(whole > armed * 1.2, `vm: unticking arms only brings the body back (${(armed * 100).toFixed(1)}% to ${(whole * 100).toFixed(1)}%)`);
    $('vmArms').checked = true; $('vmArms').onchange(); await wait(150); await settled(); ok(opaque().cover === armed, 'vm: ticking it again removes the body');
    const c0 = opaque().cover; ok(c0 > 0.005, `vm: arms are in view (${(c0 * 100).toFixed(1)}%)`); await shot('ui_vm_character');
    const gun = await sample('weapon.glb'); if (!gun) return;
    await loadWeapon(gun); $('vmAuto').onclick(); await wait(100); await settled(); $('pvGuides').checked = false;
    const c1 = opaque().cover;
    ok(S.weapon && S.hold.parent === S.nodeNames.get($('wpNode').value), 'vm: separate weapon attaches to the hand'); ok(Math.abs(c1 - c0) > 0.001, `vm: weapon shows up in the picture (${(c1 * 100).toFixed(1)}%)`);
    $('gWeapon').open = $('gParts').open = true; $('gWeapon').scrollIntoView(); await shot('ui_vm_weapon'); uiFits();
    $('wpRemove').onclick(); await wait(200); $('vmAuto').onclick(); await wait(100); await settled(); ok(!S.weapon && Math.abs(opaque().cover - c0) < 0.001, 'vm: removing the weapon restores the picture');
    S.anims = []; await loadBase(gun); addProc('still'); await settled(); const o = opaque();
    ok(o.cover > 0.02 && o.cover < 0.8, `vm: a prop with no camera is auto placed in view (${(o.cover * 100).toFixed(1)}%)`); await shot('ui_vm_prop');
  },
};
export async function run(part) {
  const errs = []; addEventListener('error', e => errs.push(e.message)); addEventListener('unhandledrejection', e => errs.push(String(e.reason && e.reason.stack || e.reason)));
  const ce = console.error; console.error = (...a) => { errs.push(a.map(x => x && x.stack || String(x)).join(' ')); ce(...a); };
  const t = performance.now();
  try { await PARTS[part](); } catch (e) { ok(false, 'crashed: ' + e.stack); }
  ok(!errs.length, 'no script errors ' + errs.join('\n'));
  await api('test/done?fails=' + fails, `[${part}] ${((performance.now() - t) / 1000).toFixed(1)}s\n${lines.join('\n')}\n${fails ? fails + ' FAILED\n---- log ----\n' + $('log').innerText : 'passed'}\n`);
}
