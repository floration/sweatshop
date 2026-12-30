// pages.js - puts the pictures and the words together:  comic\book.html (the pages are drawn by the browser, see page.html)
const fs = require('fs'), path = require('path'), root = path.dirname(__dirname), { pages, text } = require('./text.js');
const rect = {}; for (const m of fs.readFileSync(path.join(__dirname, 'layout.py'), 'utf8').matchAll(/'(\d+[a-e]?)': \((-?\d+), (-?\d+), (\d+), (\d+)\)/g)) rect[m[1]] = m.slice(2).map(Number);
const img = {}, marks = {}, missing = [];
for (const id of pages.flat()) {
  const f = ['img/p' + id + '.jpg', 'obj/p' + id + '.png'].find(q => fs.existsSync(path.join(root, q))), j = [path.join(root, 'img', 'marks.json')].find(q => fs.existsSync(q)); if (f) img[id] = f; else if (id !== '2d') missing.push(id);
  const o = path.join(root, 'obj', 'p' + id + '.json'); if (fs.existsSync(o)) marks[id] = JSON.parse(fs.readFileSync(o, 'utf8')); else if (j) marks[id] = JSON.parse(fs.readFileSync(j, 'utf8'))[id] || {};
}
if (fs.existsSync(path.join(root, 'img'))) fs.writeFileSync(path.join(root, 'img', 'marks.json'), JSON.stringify(marks));
const fonts = { COMMA: '21-rounded/SlowSunday-Bold', SAY: '09-fighting/Brawlhaus-Condensed', LOUD: '09-fighting/Brawlhaus-Bold', HEAD: '09-fighting/Knockout-Bold' }; let h = fs.readFileSync(path.join(__dirname, 'page.html'), 'utf8').replace('/*BOOK*/null', () => JSON.stringify({ pages, text, rect, img, marks }));
for (const k in fonts) h = h.replace('FONT_' + k, () => 'data:font/ttf;base64,' + fs.readFileSync(path.join(root, '..', '..', 'fonts', 'ttf', fonts[k] + '.ttf')).toString('base64'));
fs.writeFileSync(path.join(root, 'book.html'), h); console.log('comic: ' + pages.length + ' pages, ' + Object.keys(img).length + ' pictures' + (missing.length ? ', MISSING ' + missing.join(' ') : ''));
