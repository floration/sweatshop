// Applies the game's half of the change to copies of its files in obj\patched
// and writes the difference to cocainediesel.patch.
// Usage: node patch.js <cocainediesel folder> <obj folder> <patch file>
const fs = require('fs'), path = require('path'), { spawnSync } = require('child_process');
const [game, obj, patchFile] = process.argv.slice(2);

const edits = {};
const file = (name, fn) => {
	const before = fs.readFileSync(path.join(game, name), 'utf8');
	const crlf = before.includes('\r\n');
	let s = before.replace(/\r\n/g, '\n');
	const need = (i, what) => { if (i < 0) throw new Error(name + ': not found: ' + what); return i; };
	fn({
		swap(a, b) {
			const i = need(s.indexOf(a), a);
			if (s.indexOf(a, i + 1) >= 0) throw new Error(name + ': more than once: ' + a);
			s = s.slice(0, i) + b + s.slice(i + a.length);
		},
		cut(from, to, b = '') { // removes from "from" up to, not including, "to"
			const i = need(s.indexOf(from), from), j = need(s.indexOf(to, i), to);
			s = s.slice(0, i) + b + s.slice(j);
		},
	});
	edits[name] = [before, crlf ? s.replace(/\n/g, '\r\n') : s];
};

file('source/gameshared/q_comref.h', f => {
	f.swap('constexpr const char * MASTER_SERVERS[] = { "dpmaster.deathmask.net", "excalibur.nvg.ntnu.no" };',
		'#define MASTER_SERVER_URL "http://master.example.com:27950" // TODO: the real one');
});
file('source/qcommon/qcommon.h', f => f.swap('constexpr u16 PORT_MASTER = 27950;\n', ''));
// sizeof( *ai_addr ) is 16, which cuts IPv6 addresses in half
file('source/qcommon/net.cpp', f => f.swap('sizeof( *addresses->ai_addr )', 'addresses->ai_addrlen'));

file('source/server/server.h', f => {
	f.swap('\tTime lastMasterResolve;\n', '');
	f.swap('void SV_MasterHeartbeat();\n\n', '');
	f.swap('void SV_InitMaster();\nvoid SV_UpdateMaster();\n', '\n//\n// sv_master.cpp\n//\nvoid SV_MasterHeartbeat();\n');
});
file('source/server/sv_main.cpp', f => f.swap('\t//init the master servers list\n\tSV_InitMaster();\n\n', ''));
file('source/server/sv_ccmds.cpp', f => f.swap('\tSV_UpdateMaster();\n', ''));
file('source/server/sv_oob.cpp', f => {
	f.cut('struct SvMasterServer {', 'extern Cvar * sv_iplimit;');
	f.cut('//============================================================================\n//\n//MASTER SERVERS MANAGEMENT'.replace(/^\/\/=+/, m => m + '=='),
		'//============================================================================\n\n/*\n* SV_LongInfoString');
});
edits['source/server/sv_master.cpp'] = [null, fs.readFileSync(path.join(__dirname, 'sv_master.cpp'), 'utf8').replace(/\r\n/g, '\n')];

file('source/client/cl_main.cpp', f => {
	f.cut('\tif( StartsWith( s, "getserversResponse" ) ) {', '\tTempAllocator temp = cls.frame_arena.temp();\n\tTokenized args = Tokenize( &temp, MakeSpan( s ) );');
	f.swap('\tServerBrowserFrame();\n\n', '');
});
file('source/client/server_browser.h', f => {
	f.swap('void ServerBrowserFrame();\n\n', '');
	f.swap('void ParseMasterServerResponse( msg_t * msg, bool allow_ipv6 );\n', '');
});
file('source/client/server_browser.cpp', f => {
	f.swap('#include "qcommon/locked.h"\n#include "qcommon/threads.h"\n', '');
	f.swap('#include "client/client.h"\n', '#include "client/client.h"\n#include "client/downloads.h"\n');
	f.swap('#include "nanosort/nanosort.hpp"\n\n', '');
	f.cut('struct MasterServer {', 'static NonRAIIDynamicArray< ServerBrowserEntry > servers;');
	f.swap('\tlocked_master_servers.data = { };\n\tInitMutex( &locked_master_servers.mutex );\n\n', '');
	f.swap('\n\t// leak the mutex and resolver threads because we can\'t shut them down\n\t// quickly and reliably\n', '');
	f.cut('static void GetMasterServerAddress(', 'void RefreshServerBrowser() {', `static void OnServerListDone( int http_status, Span< const u8 > data ) {
	if( http_status / 100 != 2 ) {
		Com_Printf( "Couldn't get the server list from the master server (%d)\\n", http_status );
		return;
	}

	TempAllocator temp = cls.frame_arena.temp();
	const char * list = temp( "{}", data.cast< const char >() );
	const char * query = temp( "info {}", cls.monotonicTime.flicks );

	// one "ip port" per line
	char ip[ 64 ];
	u16 port;
	int len;
	while( sscanf( list, "%63s %hu%n", ip, &port, &len ) == 2 ) {
		list += len;

		NetAddress address;
		if( DNS( ip, &address ) ) {
			address.port = port;
			Netchan_OutOfBandPrint( cls.socket, address, "%s", query );
		}
	}
}

`);
	f.cut('\t// query master servers\n', 'void ParseGameServerResponse(', `	// get the rest from the master server. there's only one download at a time
	// so leave it alone if we're joining a server and might be fetching a map
	if( cls.state == CA_DISCONNECTED ) {
		TempAllocator temp = cls.frame_arena.temp();
		CancelDownload();
		StartDownload( temp( "{}/servers?protocol={}", MASTER_SERVER_URL, s32( APP_PROTOCOL_VERSION ) ), OnServerListDone, NULL, 0 );
	}
}

`);
});
file('make.lua', f => {
	f.swap('\t\t"picohttpparser",\n\t\t"tracy",\n\t\t"zstd",\n\t},\n', '\t\t"picohttpparser",\n\t\t"tracy",\n\t\t"zstd",\n\t\tplatform_curl_libs,\n\t},\n');
	f.swap('\tlinux_ldflags = "-lm -lpthread",\n', '\tmacos_ldflags = "-lcurl",\n\tlinux_ldflags = "-lm -lpthread",\n');
});

const put = (dir, name, text) => {
	const p = path.join(obj, dir, name);
	fs.mkdirSync(path.dirname(p), { recursive: true });
	fs.writeFileSync(p, text);
};
let patch = '';
for (const dir of ['a', 'b']) fs.rmSync(path.join(obj, dir), { recursive: true, force: true });
for (const [name, [before, after]] of Object.entries(edits)) {
	if (before !== null) put('a', name, before);
	put('b', name, after);
}
const r = spawnSync('git', ['-c', 'core.autocrlf=false', '-c', 'core.safecrlf=false', 'diff', '--no-index', '--no-prefix', '--no-color', 'a', 'b'], { cwd: obj, encoding: 'utf8' });
if (r.status !== 1) throw new Error('git diff: ' + r.status + ' ' + r.stderr);
patch = r.stdout;
fs.writeFileSync(patchFile, patch);
// only for the compile check, the game's build writes the real one
put('b', 'source/qcommon/gitversion.h', '#define APP_VERSION "v0.0.0.0"\n#define APP_VERSION_A 0\n#define APP_VERSION_B 0\n#define APP_VERSION_C 0\n#define APP_VERSION_D 0\n');
const count = c => patch.split('\n').filter(l => l[0] === c && !l.startsWith(c + c + c)).length;
console.log(`patch: ${Object.keys(edits).length} files, +${count('+')} -${count('-')}`);
