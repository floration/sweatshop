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
		'#define MASTER_SERVER_URL "http://master.example.com:27950" // TODO: the real one\nconstexpr u8 MASTER_SERVER_GAME = 0; // u6');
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
	f.swap('\tint ping;\n', '\tint ping; // -1 until it answers us\n');
	f.swap('\tint max_players;\n', '\tint max_players;\n\tbool has_password;\n');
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
	const char * query = temp( "info {}", cls.monotonicTime.flicks );

	size_t n = Min2( data.n, size_t( MAX_MSGLEN ) ); // always room for 150 servers, normally more like 500
	msg_t msg = NewMSGReader( const_cast< u8 * >( data.ptr ), n, n );
	while( msg.readcount < msg.cursize ) {
		ServerBrowserEntry server = { };

		u8 family = MSG_ReadUint8( &msg );
		if( family == 4 ) {
			server.address.family = AddressFamily_IPv4;
			MSG_ReadData( &msg, &server.address.ipv4, sizeof( server.address.ipv4 ) );
		}
		else if( family == 6 ) {
			server.address.family = AddressFamily_IPv6;
			MSG_ReadData( &msg, &server.address.ipv6, sizeof( server.address.ipv6 ) );
		}
		else {
			Com_Printf( "Bad address in master server response\\n" );
			break;
		}
		server.address.port = MSG_ReadUint16( &msg );

		SafeStrCpy( server.name, MSG_ReadString( &msg ), sizeof( server.name ) );
		SafeStrCpy( server.map, MSG_ReadString( &msg ), sizeof( server.map ) );
		server.num_players = MSG_ReadUint8( &msg );
		server.max_players = MSG_ReadUint8( &msg );
		server.has_password = MSG_ReadUint8( &msg ) != 0;
		server.ping = -1;

		if( msg.readcount > msg.cursize ) {
			break;
		}

		// it might be on our LAN too and have answered already
		if( FindServer( server.address ) == NULL ) {
			servers.add( server );
			Netchan_OutOfBandPrint( cls.socket, server.address, "%s", query );
		}
	}
}

`);
	f.swap('static void OnServerListDone(', `static ServerBrowserEntry * FindServer( const NetAddress & address ) {
	for( ServerBrowserEntry & server : servers ) {
		if( server.address == address ) {
			return &server;
		}
	}
	return NULL;
}

static void OnServerListDone(`);
	f.cut('\t// query master servers\n', 'void ParseGameServerResponse(', `	// get the rest from the master server. there's only one download at a time
	// so leave it alone if we're joining a server and might be fetching a map
	if( cls.state == CA_DISCONNECTED ) {
		TempAllocator temp = cls.frame_arena.temp();
		CancelDownload();
		StartDownload( temp( "{}/servers?version={}&game={}&ipv4={}&ipv6={}", MASTER_SERVER_URL,
			APP_PROTOCOL_VERSION, MASTER_SERVER_GAME, cls.socket.ipv4 == 0 ? 0 : 1, cls.socket.ipv6 == 0 ? 0 : 1 ),
			OnServerListDone, NULL, 0 );
	}
}

`);
	f.cut('\t// dedupe by address and also', '\tserver.address = address;', `	ServerBrowserEntry * known = FindServer( address );
	if( known != NULL && known->ping != -1 ) {
		return;
	}

	// the same server can be here with its IPv4 and IPv6 addresses, keep whichever answered first
	for( const ServerBrowserEntry & other : servers ) {
		if( other.ping != -1 && other.id == server_id ) {
			if( known != NULL ) {
				servers.remove_swap( known );
			}
			return;
		}
	}

	ServerBrowserEntry server = { };
`);
	f.swap('\tserver.max_players = max_players;\n\n\tservers.add( server );\n', `	server.max_players = max_players;
	server.has_password = strstr( info, "\\\\\\\\p\\\\\\\\1\\\\\\\\EOT" ) != NULL;

	if( known != NULL ) {
		*known = server;
	}
	else {
		servers.add( server );
	}
`);
});
file('source/client/cl_menus.cpp', f => {
	f.swap('ImGui::Selectable( servers[ i ].name, i == selected_server,',
		'ImGui::Selectable( temp( "{}{}", servers[ i ].name, servers[ i ].has_password ? " (password)" : "" ), i == selected_server,');
	f.swap('ImGui::Text( "%d", servers[ i ].ping );', 'ImGui::Text( "%s", servers[ i ].ping == -1 ? "-" : temp( "{}", servers[ i ].ping ) );');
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
