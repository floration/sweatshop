// Makes landlock.patch for the game and checks that it compiles for Linux.
// With --vm also builds the whole dedicated server with it and packs the disk of the test VM.
// Usage: node make.js <cocainediesel folder> <zig.exe> [--vm]
const fs = require('fs'), path = require('path'), os = require('os'), crypto = require('crypto');
const { spawnSync, spawn } = require('child_process');
os.setPriority(os.constants.priority.PRIORITY_LOW);
const [game, zig] = process.argv.slice(2).map(p => path.resolve(p));
const vm = process.argv.includes('--vm');
const obj = path.join(__dirname, 'obj'), src = path.join(obj, 'src');
const read = f => fs.readFileSync(f, 'utf8').replace(/\r\n/g, '\n');
const write = (f, s) => { fs.mkdirSync(path.dirname(f), { recursive: true }); fs.writeFileSync(f, s); };
const swap = (s, a, b) => {
	if (s.split(a).length !== 2) throw new Error('not there exactly once: ' + a);
	return s.replace(a, () => b);
};

// the patch
const header = read(path.join(game, 'source/server/server.h')), main = read(path.join(game, 'source/server/sv_main.cpp'));
const tracy = read(path.join(game, 'source/qcommon/tracy.h'));
const landlock = read(path.join(__dirname, 'sv_landlock.cpp'));
const patched = {
	'source/server/server.h': swap(header, '//\n// sv_demos.c\n//\n', '//\n// sv_landlock.cpp\n//\nvoid SV_Landlock();\n\n//\n// sv_demos.c\n//\n'),
	// dev builds don't get it, they have Tracy and want to write wherever
	'source/server/sv_main.cpp': swap(main, '\tif( is_dedicated_server ) {\n\t\tif( !SV_Map(',
		'\tif( is_dedicated_server ) {\n\t\tif( is_public_build ) {\n\t\t\tSV_Landlock();\n\t\t}\n\n\t\tif( !SV_Map('),
	'source/server/sv_landlock.cpp': landlock,
	'source/qcommon/tracy.h': swap(tracy, '#define TracyPlotSample( label, value ) ( void ) sizeof( value )\n',
		'#define TracyPlotSample( label, value ) ( void ) sizeof( value )\n\n// TracyC.h defines this one with or without TRACY_ENABLE\n#undef TracyCSetThreadName\n#define TracyCSetThreadName( name )\n'),
};
for (const dir of ['a', 'b']) fs.rmSync(path.join(obj, dir), { recursive: true, force: true });
write(path.join(obj, 'a/source/server/server.h'), header);
write(path.join(obj, 'a/source/server/sv_main.cpp'), main);
write(path.join(obj, 'a/source/qcommon/tracy.h'), tracy);
for (const [f, s] of Object.entries(patched)) write(path.join(obj, 'b', f), s);
const diff = spawnSync('git', ['-c', 'core.autocrlf=false', '-c', 'core.safecrlf=false', 'diff', '--no-index', '--no-prefix', '--no-color', 'a', 'b'], { cwd: obj, encoding: 'utf8' });
if (diff.status !== 1) throw new Error('git diff: ' + diff.stderr);
fs.writeFileSync(path.join(__dirname, 'landlock.patch'), diff.stdout);

if (!fs.existsSync(zig)) { console.log('landlock: no Zig here, the patch is made but not compiled'); process.exit(0); }

// a copy of the source with the patch in it, the game's folder stays as it is
fs.rmSync(src, { recursive: true, force: true });
for (const d of ['game', 'gameshared', 'qcommon', 'server', 'client']) fs.cpSync(path.join(game, 'source', d), path.join(src, 'source', d), { recursive: true });
for (const [f, s] of Object.entries(patched)) write(path.join(src, f), s);
write(path.join(src, 'source/qcommon/gitversion.h'), '#define APP_VERSION "v0.0.0.0"\n#define APP_VERSION_A 0\n#define APP_VERSION_B 0\n#define APP_VERSION_C 0\n#define APP_VERSION_D 0\n');
if (vm) {
	fs.copyFileSync(path.join(__dirname, 'test/sv_probe.cpp'), path.join(src, 'source/server/sv_probe.cpp'));
	// these pass a whole struct to %s, which only works on Windows. not part of the patch
	const bomb = path.join(src, 'source/game/gt_bomb.cpp');
	write(bomb, read(bomb).replace(/(G_DebugPrint\( .*gameState\.players\[ (?:PLAYERNUM\( ent \)|player_num) \])/g, '$1.name'));
	const f = path.join(src, 'source/server/sv_main.cpp');
	write(f, swap(swap(read(f), '\t\t\tSV_Landlock();\n', '\t\t\tvoid InitProbe();\n\t\t\tInitProbe();\n\t\t\tif( getenv( "UNBOXED" ) == NULL ) SV_Landlock();\n'), '#include "server/server.h"\n', '#include "server/server.h"\n#include <stdlib.h>\n'));
}

// what make.lua uses for a release build, minus the debug info
const flags = ['-target', 'x86_64-linux-musl', '-O2', '-DNDEBUG', '-DPUBLIC_BUILD', '-I' + path.join(src, 'source'), '-I' + path.join(game, 'libs'), '-std=c++20', '-fno-exceptions', '-fno-rtti', '-fno-strict-aliasing',
	'-fno-strict-overflow', '-fno-math-errno', '-fvisibility=hidden', '-msse4.2', '-mpopcnt', '-D_LIBCPP_REMOVE_TRANSITIVE_INCLUDES'];
const strict = ['-Wall', '-Wextra', '-Wcast-align', '-Wvla', '-Wformat-security', '-Wimplicit-fallthrough', '-Wno-unused-parameter', '-Wno-missing-field-initializers', '-Wno-switch', '-Werror', '-Wno-error=sign-compare', '-Wno-error=dynamic-class-memaccess'];
const env = { ...process.env, ZIG_GLOBAL_CACHE_DIR: path.join(obj, 'zigcache'), ZIG_LOCAL_CACHE_DIR: path.join(obj, 'zigcache') };
const run = args => new Promise((resolve, reject) => {
	const p = spawn(zig, ['c++', ...args], { env });
	let out = '';
	p.stdout.on('data', d => out += d);
	p.stderr.on('data', d => out += d);
	p.on('close', code => code === 0 ? resolve(out) : reject(new Error(args[args.length - 1] + '\n' + out)));
});

const walk = d => fs.readdirSync(d, { withFileTypes: true }).flatMap(e => e.isDirectory() ? walk(path.join(d, e.name)) : [path.join(d, e.name)]);
async function build() {
	fs.mkdirSync(path.join(obj, 'o'), { recursive: true });
	await run([...flags, ...strict, '-c', '-o', path.join(obj, 'o/landlock_check.o'), path.join(src, 'source/server/sv_landlock.cpp')]);
	await run([...flags, ...strict, '-c', '-o', path.join(obj, 'o/main_check.o'), path.join(obj, 'src/source/server/sv_main.cpp')]);
	console.log('landlock: patch made, compiles for Linux');
	if (!vm) return;

	const files = [...['game', 'gameshared', 'qcommon', 'server'].flatMap(d => walk(path.join(src, 'source', d))).filter(f => f.endsWith('.cpp')),
		...['gg/ggentropy', 'gg/ggformat', 'gg/ggtime', 'monocypher/monocypher', 'picohttpparser/picohttpparser', 'cgltf/cgltf'].map(f => path.join(game, 'libs', f + '.cpp'))];
	const headers = crypto.createHash('sha1');
	for (const f of walk(src).filter(f => !f.endsWith('.cpp')).sort()) headers.update(fs.readFileSync(f));
	const common = headers.digest('hex') + flags.join(' ');
	const objects = [], todo = [];
	for (const f of files) {
		const o = path.join(obj, 'o', path.relative(f.startsWith(src) ? src : game, f).replace(/[\\/]/g, '_') + '.o');
		const hash = crypto.createHash('sha1').update(common).update(fs.readFileSync(f)).digest('hex');
		objects.push(o);
		if (!fs.existsSync(o) || !fs.existsSync(o + '.sha') || fs.readFileSync(o + '.sha', 'utf8') !== hash) todo.push([f, o, hash]);
	}
	console.log(`landlock: compiling ${todo.length} of ${files.length} files of the server`);
	await Promise.all(Array.from({ length: 6 }, async () => {
		while (todo.length) {
			const [f, o, hash] = todo.shift();
			await run([...flags, '-w', '-c', '-o', o, f]);
			fs.writeFileSync(o + '.sha', hash);
		}
	}));
	await run(['-target', 'x86_64-linux-musl', '-static', '-o', path.join(obj, 'server'), ...objects, path.join(game, 'libs/tracy/linux-release/libTracyClient.a'), path.join(game, 'libs/zstd/linux-release/libzstd.a')]);
	await run(['-target', 'x86_64-linux-musl', '-static', '-s', '-O2', '-Wall', '-std=c++20', '-o', path.join(obj, 'init'), path.join(__dirname, 'test/vm.cpp')]);

	// the disk: a cpio archive, which Linux unpacks into memory
	const parts = [];
	let ino = 1;
	const add = (name, mode, data = Buffer.alloc(0), uid = 0, device = [0, 0]) => {
		const n = Buffer.from(name + '\0');
		const h = '070701' + [ino++, mode, uid, uid, 1, 0, data.length, 0, 0, ...device, n.length, 0].map(v => v.toString(16).padStart(8, '0')).join('');
		const pad = len => Buffer.alloc((4 - len % 4) % 4);
		parts.push(Buffer.from(h), n, pad(h.length + n.length), data, pad(data.length));
	};
	const dir = (name, uid) => add(name, 0o40755, undefined, uid), file = (name, data, mode = 0o100644, uid = 0) => add(name, mode, Buffer.from(data), uid);
	for (const d of ['dev', 'proc', 'sys', 'etc', 'run', 'run/net', 'srv', 'home']) dir(d);
	add('dev/console', 0o20600, undefined, 0, [5, 1]);
	const init = fs.readFileSync(path.join(obj, 'init'));
	file('init', init, 0o100755);
	file('secret.txt', 'other people\'s stuff\n');
	file('etc/hosts', '127.0.0.1 localhost\n');
	file('etc/localtime', '');
	add('etc/resolv.conf', 0o120777, Buffer.from('../run/net/resolv.conf'));
	dir('home/cd', 1000);
	dir('srv/cd', 1000);
	file('srv/cd/server', fs.readFileSync(path.join(obj, 'server')), 0o100755, 1000);
	file('srv/cd/tool', init, 0o100755, 1000);
	file('srv/cd/scratch', 'x', undefined, 1000);
	file('srv/cd/later.cfg', 'sv_hostname configured\n', undefined, 1000);
	file('srv/cd/dedicated_autoexec.cfg', 'set g_autorecord 1\n', undefined, 1000);
	const pack = (from, to) => {
		dir(to, 1000);
		for (const e of fs.readdirSync(from, { withFileTypes: true })) {
			if (e.isDirectory()) { if (!['textures', 'sounds'].includes(e.name)) pack(path.join(from, e.name), to + '/' + e.name); }
			else file(to + '/' + e.name, fs.readFileSync(path.join(from, e.name)), undefined, 1000);
		}
	};
	pack(path.join(game, 'base'), 'srv/cd/base');
	file('srv/cd/base/maps/second.cdmap.zst', fs.readFileSync(path.join(game, 'base/maps/carfentanil.cdmap.zst')), undefined, 1000);
	add('TRAILER!!!', 0);
	fs.writeFileSync(path.join(obj, 'disk.cpio'), Buffer.concat(parts));
	console.log('landlock: test server built');
}
build().catch(e => { console.log(e.message); process.exit(1); });
