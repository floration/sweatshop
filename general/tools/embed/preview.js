// Tests the bot's embed code (embeds.js next to bot.js) and writes a Discord-like page of status.md.
// usage: node preview.js <embeds.js> <status.md> <out.html>
const fs = require('fs');
const path = require('path');
const assert = require('assert');
const [mod, src, out] = process.argv.slice(2).map(p => path.resolve(p));
if (!fs.existsSync(mod)) { console.log('embed preview: no bot next to this repo, skipped'); process.exit(0); }
const { extractEmbeds, embedToText, drawBar } = require(mod);

const warn = console.warn;
console.warn = () => {};
assert.strictEqual(drawBar(0), `[${'·'.repeat(20)}]   0%`);
assert.strictEqual(drawBar(50), `[${'█'.repeat(10)}${'·'.repeat(10)}]  50%`);
assert.strictEqual(drawBar(99), `[${'█'.repeat(19)}·]  99%`);
assert.strictEqual(drawBar(250), `[${'█'.repeat(20)}] 100%`);
const wrap = o => '```embed\n' + (typeof o === 'string' ? o : JSON.stringify(o)) + '\n```';
let r = extractEmbeds(wrap('{ broken'));
assert(r.embeds.length === 0 && r.text.includes('{ broken'), 'bad JSON must stay as text');
r = extractEmbeds('hi\n\n```js\nlet a;\n```\nbye');
assert(r.embeds.length === 0 && r.text === 'hi\n\n```js\nlet a;\n```\nbye', 'normal code must be left alone');
r = extractEmbeds('a\r\n' + wrap({ title: 'x', color: '#ff0000' }).replace(/\n/g, '\r\n') + '\r\nb');
assert(r.embeds.length === 1 && r.embeds[0].color === 0xff0000 && !r.text.includes('embed'), 'CRLF');
r = extractEmbeds(wrap({ title: 'x'.repeat(999), fields: Array.from({ length: 40 }, () => ({ name: 'n', bar: 3, value: 'v' })) }));
assert(r.embeds[0].title.length === 256 && r.embeds[0].fields.length === 25, 'limits');
r = extractEmbeds(wrap({ title: 'x', fields: [{ name: 'n', bar: 3, side: 'z'.repeat(99), value: 'v'.repeat(3000) }] }));
assert(r.embeds[0].fields[0].value.length <= 1024, 'field length');
r = extractEmbeds(Array(7).fill(wrap({ title: 'x' })).join('\n'));
assert(r.embeds.length === 5 && r.text.includes('```embed'), 'too many');
console.warn = warn;

const msg = extractEmbeds(fs.readFileSync(src, 'utf8'));
assert(msg.embeds.length === 1, 'status.md must give one embed');
assert(embedToText(msg.embeds[0]).length > 50);

const esc = s => s.replace(/&/g, '&amp;').replace(/</g, '&lt;');
const md = s => esc(s).replace(/```\n?([\s\S]*?)\n?```/g, '<pre>$1</pre>').replace(/\*\*(.+?)\*\*/g, '<b>$1</b>').replace(/\n/g, '<br>');
const card = e => `<div class="card" style="border-color:#${e.color.toString(16).padStart(6, '0')}">`
  + (e.title ? `<div class="title">${md(e.title)}</div>` : '') + (e.description ? `<div class="val">${md(e.description)}</div>` : '')
  + (e.fields || []).map(f => `<div class="name">${md(f.name)}</div><div class="val">${md(f.value)}</div>`).join('')
  + (e.footer ? `<div class="foot">${md(e.footer.text)}</div>` : '') + '</div>';
fs.writeFileSync(out, `<!doctype html><meta charset="utf-8"><style>
body{margin:0;background:#313338;color:#dbdee1;font:16px/22px "gg sans","Segoe UI",Arial,sans-serif;padding:20px 24px}
.card{background:#2b2d31;border-left:4px solid;border-radius:4px;padding:10px 16px 14px 14px;margin-top:8px;width:480px;font-size:14px;line-height:18px}
.title{font-size:16px;font-weight:600;color:#f2f3f5;margin:4px 0}
.name{font-weight:600;color:#f2f3f5;margin-top:10px}.val{margin-top:2px}
pre{font:14px/18px Consolas,monospace;background:#1e1f22;border:1px solid #1a1b1e;border-radius:4px;padding:7px;margin:4px 0}
.foot{font-size:12px;line-height:16px;margin-top:10px;color:#b5bac1}
</style><div>${md(msg.text)}</div>${msg.embeds.map(card).join('')}`);
console.log('embed tests: PASS');
