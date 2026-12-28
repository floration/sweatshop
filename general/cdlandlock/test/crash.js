// Puts function names to the addresses of a crash of the test server in a VM log.
// Usage: node crash.js <server> <log>...
const fs = require('fs');
const elf = fs.readFileSync(process.argv[2]);
const u64 = at => Number(elf.readBigUInt64LE(at)), shoff = u64(40), shnum = elf.readUInt16LE(60);
const section = i => { const s = shoff + i * 64; return { type: elf.readUInt32LE(s + 4), offset: u64(s + 24), size: u64(s + 32), link: elf.readUInt32LE(s + 40) }; };
const functions = [];
for (let i = 0; i < shnum; i++) {
	const s = section(i);
	if (s.type !== 2) continue;
	const names = section(s.link).offset;
	for (let at = s.offset; at < s.offset + s.size; at += 24) {
		if ((elf[at + 4] & 15) !== 2) continue;
		const n = names + elf.readUInt32LE(at);
		functions.push([u64(at + 8), u64(at + 16), elf.toString('utf8', n, elf.indexOf(0, n))]);
	}
}
for (const log of process.argv.slice(3)) {
	if (!fs.existsSync(log)) continue;
	for (const m of fs.readFileSync(log, 'utf8').matchAll(/CRASH (signal \d+ at|stack) ([0-9a-f]+)(.*)/g)) {
		const a = parseInt(m[2], 16), f = functions.find(f => a >= f[0] && a < f[0] + f[1]);
		if (f) console.log(`${m[1]} ${f[2]}+${(a - f[0]).toString(16)}${m[3]}`);
		else if (m[1] !== 'stack') console.log(m[0]);
	}
}
