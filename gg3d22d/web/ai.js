// The AI panel: connecting programs (MCP), the live list of steps, and a chat with a local or API model.
// All three end up in control.js, which operates the window.
import { $, api, log } from './state.js';
import { runTool, pace, hideCursor } from './control.js';

let DEF = null, info = { on: false, port: 0, key: '', exe: '' }, stopped = false, running = 0, talk = null;
const J = 'application/json', sleep = ms => new Promise(r => setTimeout(r, ms));
const conf = { open: false, pace: '250', who: 'ollama', urls: {}, models: {}, see: {} };
let saveT = 0; const keep = () => { clearTimeout(saveT); saveT = setTimeout(() => api('store?name=ai', JSON.stringify(conf)).catch(() => {}), 400); };

// ---------------------------------------------------------------- the live list of steps
const el = (tag, cls, txt) => { const e = document.createElement(tag); if (cls) e.className = cls; if (txt !== undefined) e.textContent = txt; return e; };
const near = () => { const f = $('aiFeed'); return f.scrollHeight - f.scrollTop - f.clientHeight < 40; };
function put(e) { const f = $('aiFeed'), at = near(); f.append(e); while (f.children.length > 400) f.firstChild.remove(); if (at) f.scrollTop = 1e9; return e; }
const grow = fn => { const at = near(); fn(); if (at) $('aiFeed').scrollTop = 1e9; };
let lastWho = '';
const view = {
  begin(who, title) {
    if (!conf.open) openPanel(true); // whoever is at the PC should see it
    if (who !== lastWho) { put(el('div', 'who', who)); lastWho = who; }
    const box = el('div', 'step run'), b = el('b'); b.append(el('span', '', title), el('i', '', '...')); box.append(b); running++; const t0 = performance.now();
    const tick = setInterval(() => { b.lastChild.textContent = ((performance.now() - t0) / 1000).toFixed(0) + ' s'; }, 1000); showState(title); return Object.assign(put(box), { t0, tick, title });
  },
  line(step, text, bad) { grow(() => { const last = step.lastChild; if (!bad && last.dataset.p && /%|frame|\.\.\.|\d+ of \d+/.test(text)) last.textContent = text; else { const d = el('div', bad ? 'bad' : '', text); if (/%|frame \d|\.\.\.$/.test(text)) d.dataset.p = 1; step.append(d); } }); if (!bad) showState(`${step.title}: ${text}`); },
  end(step, ok) { clearInterval(step.tick); running--; step.className = 'step ' + (ok ? 'ok' : 'err'); const s = (performance.now() - step.t0) / 1000; step.querySelector('b>i').textContent = ok ? s.toFixed(1) + ' s' : 'failed'; showState(); },
};
function showState(doing) {
  const s = $('aiState'); s.textContent = s.title = doing || (stopped ? 'Stopped' : talk ? 'Thinking ...' : lastSeen ? lastSeen + ' is connected' : info.on ? 'Waiting for a program' : 'Off'); s.classList.toggle('work', !!doing || !!talk && !stopped);
  $('openAi').classList.toggle('on', conf.open || running > 0); $('aiStop').hidden = !(stopped || running || talk || info.on); $('aiStop').textContent = stopped ? 'Let the AI continue' : 'Stop the AI'; $('aiSend').disabled = !!talk;
}
export function stopAi(on) { stopped = on; if (on) { hideCursor(); if (talk) talk.abort(); for (const c of calls.values()) c.abort(); put(el('div', 'who', 'Stopped by you')); lastWho = ''; } showState(); }
export function openPanel(on) { conf.open = on; document.body.classList.toggle('aiopen', on); showState(); keep(); }

// ---------------------------------------------------------------- MCP and the plain API (the exe hands the requests over)
const MODERN = '2026-07-28', OLD = ['2025-11-25', '2025-06-18', '2025-03-26', '2024-11-05'], ME = { name: 'gg3d22d', version: '1.0.0' }, P = 'io.modelcontextprotocol/';
const calls = new Map(), names = new Map(); // running calls; who belongs to a session
let lastSeen = '', loop = 0;
const NICE = { 'claude-ai': 'Claude Desktop', 'claude-code': 'Claude Code', 'codex-mcp-client': 'Codex', 'cursor-vscode': 'Cursor', 'lmstudio-mcp-client': 'LM Studio' };
const nice = n => n ? NICE[n] || String(n).slice(0, 60) : '';
function seen(who) { if (who === lastSeen) return; lastSeen = who; put(el('div', 'who', `${who} connected`)); lastWho = ''; showState(); }
const send = (id, body, o = {}) => api(`ai/out?id=${id}&code=${o.code || 200}&type=${encodeURIComponent(o.type || J)}&session=${o.session || ''}&more=${o.more ? 1 : 0}`, body);

async function mcp(job, h, body, ac) {
  let m; const fail = (code, message, http, data) => send(job, JSON.stringify({ jsonrpc: '2.0', id: m && m.id !== undefined ? m.id : null, error: { code, message, ...(data ? { data } : {}) } }), { code: http });
  if (h.method !== 'POST') return send(job, 'Only POST is used here', { code: 405, type: 'text/plain' });
  try { m = JSON.parse(body); } catch { return fail(-32700, 'Not valid JSON', 400); }
  if (!m || typeof m !== 'object' || Array.isArray(m) || typeof m.method !== 'string') return Array.isArray(m) || !m || m.method !== undefined || m.id === undefined ? fail(-32600, 'Send one JSON-RPC message at a time', 400) : send(job, '', { code: 202 });
  const p = m.params || {}, meta = p._meta || {}, ver = meta[P + 'protocolVersion'], modern = ver !== undefined || h.version === MODERN;
  if (m.method === 'notifications/cancelled') { const c = calls.get(`${h.session}|${JSON.stringify(p.requestId)}`); if (c) c.abort(); }
  if (m.id === undefined) return send(job, '', { code: 202 });
  if (modern && !h.bridge) {
    if (ver === undefined || meta[P + 'clientCapabilities'] === undefined) return fail(-32602, `_meta needs ${P}protocolVersion and ${P}clientCapabilities`, 400);
    if (ver !== MODERN) return fail(-32022, 'Unsupported protocol version', 400, { supported: [MODERN, ...OLD], requested: ver });
    if (h.version !== ver || h.mcpMethod !== m.method || m.method === 'tools/call' && h.mcpName !== p.name) return fail(-32020, 'The MCP-Protocol-Version, Mcp-Method and Mcp-Name headers must match the message', 400);
  } else if (!modern && h.version && !OLD.includes(h.version)) return fail(-32602, 'Unsupported protocol version', 400, { supported: [MODERN, ...OLD], requested: h.version });
  const mine = nice((meta[P + 'clientInfo'] || {}).name || (p.clientInfo || {}).name) || names.get(h.session) || nice(h.client) || 'AI program', cache = { ttlMs: 3600000, cacheScope: 'public' };
  const wrap = r => JSON.stringify({ jsonrpc: '2.0', id: m.id, result: modern ? { resultType: 'complete', ...r, _meta: { [P + 'serverInfo']: ME } } : r }); seen(mine);
  switch (m.method) {
    case 'initialize': { const session = crypto.randomUUID(); names.set(session, mine); return send(job, wrap({ protocolVersion: OLD.includes(p.protocolVersion) ? p.protocolVersion : OLD[0], capabilities: { tools: {} }, serverInfo: ME, instructions: DEF.instructions }), { session }); }
    case 'server/discover': return send(job, wrap({ supportedVersions: [MODERN, ...OLD], capabilities: { tools: {} }, instructions: DEF.instructions, ...cache }));
    case 'ping': return send(job, wrap({}));
    case 'tools/list': return send(job, wrap({ tools: DEF.tools, ...(modern ? cache : {}) }));
    case 'tools/call': {
      if (!DEF.tools.some(t => t.name === p.name)) return fail(-32602, `Unknown tool: ${p.name}`, modern ? 400 : 200);
      const id = `${h.session}|${JSON.stringify(m.id)}`, sse = /text\/event-stream/.test(h.accept), type = 'text/event-stream', token = meta.progressToken; let n = 0, last = Promise.resolve(); calls.set(id, ac);
      try {
        if (sse) await send(job, ': started\n\n', { type, more: true });
        const onLine = sse && token !== undefined ? s => { const x = `data: ${JSON.stringify({ jsonrpc: '2.0', method: 'notifications/progress', params: { progressToken: token, progress: ++n, message: s } })}\n\n`; last = last.then(() => send(job, x, { type, more: true })).catch(() => {}); } : null;
        const r = wrap(await runTool(p.name, p.arguments, { who: mine, view, stopped: () => stopped, signal: ac.signal, onLine })); await last;
        return await send(job, sse ? `data: ${r}\n\n` : r, { type: sse ? type : J });
      } finally { calls.delete(id); }
    }
  }
  return fail(-32601, 'Method not found', modern ? 404 : 200);
}
const asFunctions = () => DEF.tools.map(t => ({ type: 'function', function: { name: t.name, description: t.description, parameters: t.inputSchema } }));
async function handle(job, h, body, ac) {
  if (h.path === '/mcp') return mcp(job, h, body, ac);
  if (h.path === '/hello') { seen(nice(h.client) || 'AI program'); return send(job, '{}'); }
  if (h.path === '/v1/tools') return send(job, JSON.stringify({ instructions: DEF.instructions, tools: asFunctions() }));
  const c = /^\/v1\/call\/(\w+)$/.exec(h.path);
  if (c) {
    if (h.method !== 'POST') return send(job, 'POST the arguments as JSON', { code: 405, type: 'text/plain' }); let a; try { a = body.trim() ? JSON.parse(body) : {}; } catch { return send(job, '{"ok":false,"text":"The body is not valid JSON"}', { code: 400 }); }
    seen(nice(h.client) || 'API script'); calls.set('api' + job, ac);
    try { const r = await runTool(c[1], a, { who: nice(h.client) || 'API script', view, stopped: () => stopped, signal: ac.signal }); return await send(job, JSON.stringify({ ok: !r.isError, text: r.content.filter(x => x.type === 'text').map(x => x.text).join('\n'), images: r.content.filter(x => x.type === 'image').map(x => ({ mime: x.mimeType, base64: x.data })) })); } finally { calls.delete('api' + job); }
  }
  if (h.path === '/') return send(job, 'gg3d22d\n\nPOST /mcp               MCP (Streamable HTTP)\nGET  /v1/tools          the tools as function definitions\nPOST /v1/call/<tool>    runs one tool, body = its arguments as JSON\n', { type: 'text/plain; charset=utf-8' });
  return send(job, 'Not found', { code: 404, type: 'text/plain' });
}
const jobs = new Map();
async function listen(my) { // picks up requests for as long as the switch is on
  while (my === loop) {
    let t; try { t = await (await api('ai/next', null, 'GET')).text(); } catch { await sleep(1000); continue; }
    if (!t) continue; const [kind, id] = t.split('\n', 2);
    if (kind === 'cancel') { const c = jobs.get(id); if (c) c.abort(); continue; }
    const rest = t.slice(kind.length + id.length + 2), f = rest.split('\n', 9), body = rest.slice(f.reduce((s, x) => s + x.length + 1, 0) + 1), ac = new AbortController(); jobs.set(id, ac);
    const h = { method: f[0], path: f[1], accept: f[2], client: f[3], session: f[4], version: f[5], mcpMethod: f[6], mcpName: f[7], bridge: f[8] === '1' };
    handle(id, h, body, ac).catch(e => { if (!/^gone$/.test(e.message)) { console.warn(e); send(id, 'Error: ' + e.message, { code: 500, type: 'text/plain' }).catch(() => {}); } }).finally(() => jobs.delete(id));
  }
}
export async function allow(on) {
  try { await api('ai/on?v=' + (on ? 1 : 0)); } catch (e) { log(e.message, 'err'); }
  info = await (await api('ai/info', null, 'GET')).json(); if (!info.on) { lastSeen = ''; for (const c of calls.values()) c.abort(); }
  loop++; if (info.on) listen(loop); $('aiOn').checked = info.on; showState();
}

// ---------------------------------------------------------------- one-click setup of the programs on this PC
const APPS = [['claude', 'Claude Desktop'], ['codex', 'Codex'], ['cursor', 'Cursor'], ['lmstudio', 'LM Studio'], ['windsurf', 'Windsurf'], ['gemini', 'Gemini CLI']];
const entry = () => ({ command: info.exe, args: ['--mcp'] }), TOML = /^\[mcp_servers\.gg3d22d\][^\n]*\n(?:(?!\[)[^\n]*(?:\n|$))*/m;
export function setupText(app, old, exe, on) { // the program's settings file with our entry added or removed; everything else stays
  if (app === 'codex') { let t = old.replace(/\r\n/g, '\n').replace(TOML, ''); if (on) t = (t.trim() ? t.replace(/\n*$/, '\n\n') : '') + `[mcp_servers.gg3d22d]\ncommand = ${JSON.stringify(exe)}\nargs = ["--mcp"]\n`; return t; }
  const o = old.trim() ? JSON.parse(old.replace(/^\ufeff/, '')) : {}; if (!o || typeof o !== 'object' || Array.isArray(o)) throw new Error('not an object');
  if (on) { if (!o.mcpServers || typeof o.mcpServers !== 'object') o.mcpServers = {}; o.mcpServers.gg3d22d = { command: exe, args: ['--mcp'] }; } else if (o.mcpServers) delete o.mcpServers.gg3d22d; return JSON.stringify(o, null, 2) + '\n';
}
const isSet = (app, t) => app === 'codex' ? TOML.test(t.replace(/\r\n/g, '\n')) : /"gg3d22d"\s*:/.test(t);
export async function fillApps() {
  const rows = []; for (const [id, name] of APPS) {
    let t; try { t = await (await api('ai/config?app=' + id, null, 'GET')).text(); } catch { continue; } // not on this PC
    const b = el('button', isSet(id, t) ? 'on' : '', name), on = !isSet(id, t); b.title = on ? `Adds gg3d22d to ${name}` : `Added to ${name}. Click to take it out again`; b.dataset.app = id;
    b.onclick = async () => {
      try { const now = await (await api('ai/config?app=' + id, null, 'GET')).text(); let n; try { n = setupText(id, now, info.exe, on); } catch { throw new Error(`The settings file of ${name} could not be read, so it was left alone. Use "MCP config" and add it by hand.`); } await api('ai/config?app=' + id, n); if (on && !info.on) await allow(true); $('aiAppHint').textContent = on ? `Added to ${name}. Restart ${name}, then ask it to use gg3d22d.` : `Taken out of ${name}.`; } catch (e) { $('aiAppHint').textContent = e.message; }
      fillApps();
    }; rows.push(b);
  }
  $('aiApps').replaceChildren(...rows); if (!rows.length) $('aiAppHint').textContent = 'No known AI program found. Use one of these:';
}
async function copy(t, what) { try { await navigator.clipboard.writeText(t); $('aiAppHint').textContent = what + ' copied.'; } catch { $('aiAppHint').textContent = t; } if (!info.on) await allow(true); }

// ---------------------------------------------------------------- the chat: a model of your own operates the window
const WHO = { ollama: { label: 'Ollama (this PC)', url: 'http://127.0.0.1:11434/v1' }, lmstudio: { label: 'LM Studio (this PC)', url: 'http://127.0.0.1:1234/v1' }, claude: { label: 'Claude API', key: true, model: 'claude-opus-5-6', see: true }, openai: { label: 'OpenAI API', key: true, see: true }, other: { label: 'Other (OpenAI style)', key: true, url: '' } };
const who = () => conf.who, urlOf = () => conf.urls[who()] || WHO[who()].url || '', modelOf = () => conf.models[who()] || WHO[who()].model || '', sees = () => conf.see[who()] ?? !!WHO[who()].see;
const llm = (path, body, signal) => fetchLlm(`ai/llm?who=${who()}&url=${encodeURIComponent(urlOf())}&path=${encodeURIComponent(path)}`, body, signal);
async function fetchLlm(path, body, signal) { try { return await api(path, body ? JSON.stringify(body) : null, body ? 'POST' : 'GET', signal); } catch (e) { let m = e.message; try { const j = JSON.parse(m); m = (j.error && (j.error.message || j.error)) || m; } catch { /* plain text */ } throw Object.assign(new Error(String(m).slice(0, 600)), { name: e.name }); } }
let history = [], fresh = false; // fresh: forget everything as soon as the running answer is over
const forget = () => { history = []; fresh = !!talk; if (talk) talk.abort(); };
async function showModel() {
  const w = WHO[who()]; $('aiWho').value = who(); $('aiUrlRow').hidden = w.url === undefined; $('aiUrl').value = urlOf(); $('aiModel').value = modelOf(); $('aiKeyRow').hidden = !w.key; $('aiKey').value = ''; $('aiSee').checked = sees(); $('aiModels').replaceChildren();
  let has = false; if (w.key) try { has = await (await api('ai/key?who=' + who(), null, 'GET')).text() === '1'; } catch { /* shown as missing */ }
  $('aiKey').placeholder = has ? 'saved' : 'paste it here'; $('aiModelHint').textContent = w.key ? 'The key is stored encrypted on this PC and only sent to this service. Chats are billed to it.' : 'Pick a model that can use tools. Turn on pictures only if it can see.';
}
async function findModels() {
  $('aiModelHint').textContent = 'Asking ...';
  try { const j = await (await llm(who() === 'claude' ? '/models?limit=100' : '/models')).json(), l = (j.data || []).map(m => m.id).sort(); $('aiModels').replaceChildren(...l.map(i => new Option(i))); if (l.length && !modelOf()) { conf.models[who()] = $('aiModel').value = l[0]; keep(); } $('aiModelHint').textContent = l.length ? `${l.length} model(s): ${l.slice(0, 12).join(', ')}${l.length > 12 ? ' ...' : ''}` : 'It has no models yet.'; } catch (e) { $('aiModelHint').textContent = e.message; }
}
async function* events(res) { // server-sent events, or one plain JSON answer from servers that do not stream
  if (!/event-stream/.test(res.headers.get('content-type') || '')) { yield await res.json(); return; }
  const rd = res.body.pipeThrough(new TextDecoderStream()).getReader(); let b = '';
  for (;;) { const { done, value } = await rd.read(); if (done) break; b += value; let e; while ((e = b.search(/\r?\n/)) >= 0) { const l = b.slice(0, e); b = b.slice(e + (b[e] === '\r' ? 2 : 1)); if (l.startsWith('data:')) { const d = l.slice(5).trim(); if (d && d !== '[DONE]') yield JSON.parse(d); } } }
}
function speech() { let d = null; return s => { if (!s) return; if (!d) { if (!s.trim()) return; put(d = el('div', 'say', '')); lastWho = ''; } grow(() => { d.textContent += s; }); }; }
const args = s => { try { return s.trim() ? JSON.parse(s) : {}; } catch { return null; } };
const RULES = () => DEF.instructions + ' You are the chat inside the app. Do the work with the tools, look at the result, and finish with one or two plain sentences. No markdown.';
async function askOpenAI(signal) { // one turn; returns the tool calls it wants
  const res = await llm('/chat/completions', { model: modelOf(), stream: true, messages: [{ role: 'system', content: RULES() }, ...history], tools: asFunctions() }, signal), say = speech(); let txt = '', why = ''; const tc = [];
  for await (const j of events(res)) {
    if (j.error) throw new Error(j.error.message || String(j.error)); const c = j.choices && j.choices[0]; if (!c) continue; const d = c.delta || c.message || {}; if (c.finish_reason) why = c.finish_reason;
    if (typeof d.content === 'string') { txt += d.content; say(d.content); }
    for (const [i, x] of (d.tool_calls || []).entries()) { const k = x.index ?? (c.message ? i : x.id ? tc.length : tc.length - 1), t = tc[k] = tc[k] || { id: '', name: '', a: '' }; if (x.id) t.id = x.id; const f = x.function || {}; if (f.name) t.name = f.name; if (f.arguments) t.a += typeof f.arguments === 'string' ? f.arguments : JSON.stringify(f.arguments); }
  }
  const l = tc.filter(Boolean); l.forEach(t => { t.id = t.id || 'call_' + crypto.randomUUID().slice(0, 8); });
  history.push({ role: 'assistant', content: txt || (l.length ? null : ''), ...(l.length ? { tool_calls: l.map(t => ({ id: t.id, type: 'function', function: { name: t.name, arguments: args(t.a) ? t.a || '{}' : '{}' } })) } : {}) });
  if (why === 'length' && !l.length) put(el('div', 'who', 'The answer was cut off by the length limit.'));
  return { calls: l.map(t => ({ id: t.id, name: t.name, args: args(t.a) })), empty: !txt && !l.length };
}
async function askClaude(signal) {
  const res = await llm('/messages', { model: modelOf(), max_tokens: 16000, stream: true, cache_control: { type: 'ephemeral' }, system: RULES(), messages: history, tools: DEF.tools.map(t => ({ name: t.name, description: t.description, input_schema: t.inputSchema })) }, signal), say = speech(), B = []; let why = '';
  for await (const j of events(res)) {
    if (j.type === 'error') throw new Error(j.error.message);
    if (j.type === 'content_block_start') B[j.index] = { ...j.content_block, ...(j.content_block.type === 'tool_use' ? { json: '' } : {}) };
    else if (j.type === 'content_block_delta') { const b = B[j.index], d = j.delta; if (d.type === 'text_delta') { b.text += d.text; say(d.text); } else if (d.type === 'input_json_delta') b.json += d.partial_json; else if (d.type === 'thinking_delta') b.thinking += d.thinking; else if (d.type === 'signature_delta') b.signature = (b.signature || '') + d.signature; }
    else if (j.type === 'message_delta') why = j.delta.stop_reason || why;
  }
  const want = [], blocks = B.filter(Boolean).map(b => { if (b.type !== 'tool_use') return b; const { json, ...r } = b, a = args(json); want.push({ id: b.id, name: b.name, args: why === 'max_tokens' ? null : a }); return { ...r, input: a || {} }; }).filter(b => b.type !== 'text' || b.text);
  if (why === 'refusal') { put(el('div', 'who', 'The model declined to answer this.')); history = []; return { calls: [] }; }
  if (blocks.length) history.push({ role: 'assistant', content: blocks }); if (why === 'max_tokens' && !want.length) put(el('div', 'who', 'The answer was cut off by the length limit.')); return { calls: want, empty: !blocks.length };
}
function results(list) { // hand the tool results back in the shape the service wants; pictures only to models that see
  const see = sees(), txt = r => r.content.filter(c => c.type === 'text').map(c => c.text).join('\n') + (!see && r.content.some(c => c.type === 'image') ? '\n(You cannot see pictures. Judge from get_state instead.)' : ''), img = r => see ? r.content.filter(c => c.type === 'image') : [];
  if (who() === 'claude') { history.push({ role: 'user', content: list.map(([c, r]) => ({ type: 'tool_result', tool_use_id: c.id, ...(r.isError ? { is_error: true } : {}), content: [...img(r).map(i => ({ type: 'image', source: { type: 'base64', media_type: i.mimeType, data: i.data } })), { type: 'text', text: txt(r) || 'ok' }] })) }); return; }
  for (const [c, r] of list) history.push({ role: 'tool', tool_call_id: c.id, content: (r.isError ? 'Error: ' : '') + txt(r) }); const pics = list.flatMap(([, r]) => img(r));
  if (pics.length) history.push({ role: 'user', content: [{ type: 'text', text: 'The picture from the screenshot:' }, ...pics.map(i => ({ type: 'image_url', image_url: { url: `data:${i.mimeType};base64,${i.data}` } }))] });
}
function dropPictures() { // old screenshots cost a lot and no longer show how things are
  const all = []; const walk = c => { if (Array.isArray(c)) c.forEach((b, i) => { if (b.type === 'image' || b.type === 'image_url') all.push([c, i]); else if (b.type === 'tool_result') walk(b.content); }); }; history.forEach(m => walk(m.content));
  if (all.length > 8) for (const [c, i] of all.slice(0, -2)) c[i] = { type: 'text', text: '(an older picture)' };
}
export async function ask(text) {
  if (talk || !text.trim()) return; if (!modelOf()) { $('gAiModel').open = true; put(el('div', 'who', 'Pick a model first: open "Model for the chat".')); return; }
  stopped = false; const ac = talk = new AbortController(), name = modelOf(); put(el('div', 'you', text)); lastWho = ''; $('aiFeed').scrollTop = 1e9; history.push({ role: 'user', content: text }); showState();
  try {
    for (let turn = 0, tries = 0, blank = 0; ; turn++) {
      if (turn >= 80) { put(el('div', 'who', 'That was 80 rounds, so it stops here. Write "go on" to continue.')); break; }
      dropPictures(); let r; showState(); try { r = await (who() === 'claude' ? askClaude : askOpenAI)(ac.signal); } catch (e) { if (ac.signal.aborted || ++tries > 2 || !/overload|rate limit|too many requests|timed? ?out|temporar/i.test(e.message)) throw e; put(el('div', 'who', `${e.message} Trying again ...`)); for (let i = 0; i < tries * 40 && !ac.signal.aborted; i++) await sleep(100); if (ac.signal.aborted) throw e; continue; }
      if (r.empty && !blank++) continue; if (!r.calls.length) break; const done = [];
      for (const c of r.calls) done.push([c, ac.signal.aborted ? { isError: true, content: [{ type: 'text', text: 'Stopped by the person.' }] } : c.args === null ? { isError: true, content: [{ type: 'text', text: 'The arguments were cut off or not valid JSON. Try again.' }] } : await runTool(c.name, c.args, { who: name, view, stopped: () => stopped, signal: ac.signal })]);
      results(done); if (ac.signal.aborted) break;
    }
  } catch (e) { if (!ac.signal.aborted) put(el('div', 'step err')).append(Object.assign(el('b'), { textContent: e.message })); }
  talk = null; if (fresh) forget(); showState();
}

// ---------------------------------------------------------------- start
export async function initAi(test) {
  DEF = await (await fetch('/tools.json')).json(); info = await (await api('ai/info', null, 'GET')).json();
  if (!test) try { const c = JSON.parse(await (await api('store?name=ai', null, 'GET')).text() || '{}'); for (const k of Object.keys(conf)) if (typeof c[k] === typeof conf[k]) conf[k] = c[k]; } catch { /* defaults */ }
  if (!WHO[conf.who]) conf.who = 'ollama'; if (![...$('aiPace').options].some(o => o.value === conf.pace)) conf.pace = '250';
  $('aiWho').append(...Object.entries(WHO).map(([k, w]) => new Option(w.label, k))); $('aiPace').value = conf.pace; pace.ms = +conf.pace;
  $('openAi').onclick = () => { openPanel(!conf.open); if (conf.open) { fillApps(); if (!info.on) $('gAiLink').scrollIntoView(); } }; $('aiOn').onchange = () => allow($('aiOn').checked);
  $('aiPace').onchange = () => { conf.pace = $('aiPace').value; pace.ms = +conf.pace; keep(); }; $('aiClear').onclick = () => { for (const e of [...$('aiFeed').children]) if (!e.classList.contains('run')) e.remove(); lastWho = ''; };
  $('aiCopyCfg').onclick = () => copy(JSON.stringify({ mcpServers: { gg3d22d: entry() } }, null, 2), 'MCP config'); $('aiCopyCmd').onclick = () => copy(`claude mcp add --scope user gg3d22d -- "${info.exe}" --mcp`, 'Command for the terminal');
  $('aiCopyUrl').onclick = async () => { if (!info.on) await allow(true); copy(`http://127.0.0.1:${info.port}/mcp?key=${info.key}`, 'Web address'); };
  $('aiNewKey').onclick = async () => { await api('ai/newkey'); info = await (await api('ai/info', null, 'GET')).json(); $('aiAppHint').textContent = 'New key made. Programs added above keep working; copied addresses do not.'; };
  $('aiWho').onchange = () => { conf.who = $('aiWho').value; forget(); keep(); showModel(); }; $('aiUrl').onchange = () => { conf.urls[who()] = $('aiUrl').value.trim(); keep(); }; $('aiModel').onchange = () => { conf.models[who()] = $('aiModel').value.trim(); keep(); };
  $('aiSee').onchange = () => { conf.see[who()] = $('aiSee').checked; keep(); }; $('aiKeySave').onclick = async () => { try { await api('ai/key?who=' + who(), $('aiKey').value.trim()); await showModel(); } catch (e) { $('aiModelHint').textContent = e.message; } }; $('aiFind').onclick = findModels;
  const go = () => { const t = $('aiAsk').value; if (talk || !t.trim()) return; $('aiAsk').value = ''; ask(t); }; $('aiSend').onclick = go; $('aiAsk').onkeydown = e => { if (e.key === 'Enter' && !e.shiftKey) { e.preventDefault(); go(); } };
  $('aiNew').onclick = () => { forget(); put(el('div', 'who', 'New chat')); lastWho = ''; }; $('aiStop').onclick = () => stopAi(!stopped);
  new ResizeObserver(() => { $('aiFeed').scrollTop = 1e9; }).observe($('aiFeed')); // stay at the newest step
  await showModel(); await allow(info.on); openPanel(conf.open); if (conf.open) fillApps();
}
