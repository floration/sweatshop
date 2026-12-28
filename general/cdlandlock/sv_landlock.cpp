#include "server/server.h"
#include "qcommon/fs.h"

#if PLATFORM_LINUX

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/prctl.h>
#include <sys/stat.h>
#include <sys/syscall.h>

// from linux/landlock.h and linux/prctl.h, the ones zig 0.11 comes with are too old
static constexpr long LANDLOCK_CREATE_RULESET = 444;
static constexpr long LANDLOCK_ADD_RULE = 445;
static constexpr long LANDLOCK_RESTRICT_SELF = 446;
static constexpr u32 LANDLOCK_GET_VERSION = 1 << 0;
static constexpr u32 LANDLOCK_ALL_THREADS = 1 << 3; // v8

static constexpr int LANDLOCK_RULE_PATH = 1;
static constexpr int LANDLOCK_RULE_PORT = 2;

enum LandlockFS : u64 {
	LandlockFS_Execute = 1 << 0,
	LandlockFS_WriteFile = 1 << 1,
	LandlockFS_ReadFile = 1 << 2,
	LandlockFS_ReadDir = 1 << 3,
	LandlockFS_RemoveFile = 1 << 5,
	LandlockFS_MakeDir = 1 << 7,
	LandlockFS_MakeFile = 1 << 8,
	LandlockFS_AllV1 = ( 1 << 13 ) - 1,
	LandlockFS_MoveOrLink = 1 << 13, // v2
	LandlockFS_Truncate = 1 << 14, // v3
	LandlockFS_IoctlDevice = 1 << 15, // v5
	LandlockFS_ConnectUnixSocket = 1 << 16, // v9
};

enum LandlockTCP : u64 {
	LandlockTCP_Bind = 1 << 0,
	LandlockTCP_Connect = 1 << 1,
};

struct LandlockRuleset {
	u64 fs;
	u64 tcp; // v4
	u64 scoped; // v6, 1 = abstract unix sockets, 2 = signals
};

struct [[gnu::packed]] LandlockPathRule {
	u64 allow;
	s32 fd;
};

struct LandlockPortRule {
	u64 allow;
	u64 port;
};

static constexpr int MDWE_SET = 65;
static constexpr unsigned long MDWE_REFUSE_EXEC_GAIN = 1;

static constexpr u64 ReadOnly = LandlockFS_ReadFile | LandlockFS_ReadDir;
static constexpr u64 AppendOrOverwrite = LandlockFS_WriteFile | LandlockFS_Truncate;
static constexpr u64 ReadWrite = ReadOnly | AppendOrOverwrite | LandlockFS_MakeFile | LandlockFS_MakeDir | LandlockFS_RemoveFile;

static void AllowPath( int ruleset, const LandlockRuleset & handled, const char * path, u64 allow ) {
	int fd = open( path, O_PATH | O_CLOEXEC );
	if( fd == -1 ) {
		return; // it doesn't exist, so there's nothing to allow
	}
	defer { close( fd ); };

	struct stat info;
	if( fstat( fd, &info ) != 0 ) {
		FatalErrno( "fstat" );
	}
	if( !S_ISDIR( info.st_mode ) ) {
		allow &= LandlockFS_ReadFile | LandlockFS_WriteFile | LandlockFS_Truncate;
	}

	LandlockPathRule rule = { allow & handled.fs, fd };
	if( syscall( LANDLOCK_ADD_RULE, ruleset, LANDLOCK_RULE_PATH, &rule, 0 ) != 0 ) {
		FatalErrno( "landlock_add_rule" );
	}
}

static void AllowPort( int ruleset, const LandlockRuleset & handled, u16 port, u64 allow ) {
	if( handled.tcp == 0 ) {
		return;
	}

	LandlockPortRule rule = { allow, port };
	if( syscall( LANDLOCK_ADD_RULE, ruleset, LANDLOCK_RULE_PORT, &rule, 0 ) != 0 ) {
		FatalErrno( "landlock_add_rule" );
	}
}

static size_t CountThreads() {
	size_t n = 0;
	DIR * dir = opendir( "/proc/self/task" );
	if( dir != NULL ) {
		while( const dirent * entry = readdir( dir ) ) {
			n += entry->d_name[ 0 ] == '.' ? 0 : 1;
		}
		closedir( dir );
	}
	return n;
}

/*
 * Gives up access to everything the server doesn't need, for good. Before v8
 * landlock only applies to the calling thread and the threads it starts later,
 * so call it before the first NewThread and after sv_port etc have been set.
 */
void SV_Landlock() {
	int version = syscall( LANDLOCK_CREATE_RULESET, NULL, 0, LANDLOCK_GET_VERSION );
	if( version <= 0 ) {
		Com_Printf( S_COLOR_YELLOW "Landlock isn't available, the server is NOT sandboxed: %s\n", strerror( errno ) );
		return;
	}

	LandlockRuleset handled = { };
	handled.fs = LandlockFS_AllV1;
	if( version >= 2 ) handled.fs |= LandlockFS_MoveOrLink;
	if( version >= 3 ) handled.fs |= LandlockFS_Truncate;
	if( version >= 4 ) handled.tcp = LandlockTCP_Bind | LandlockTCP_Connect;
	if( version >= 5 ) handled.fs |= LandlockFS_IoctlDevice;
	if( version >= 6 ) handled.scoped = 1 | 2;
	if( version >= 9 ) handled.fs |= LandlockFS_ConnectUnixSocket;

	int ruleset = syscall( LANDLOCK_CREATE_RULESET, &handled, sizeof( handled ), 0 );
	if( ruleset == -1 ) {
		FatalErrno( "landlock_create_ruleset" );
	}
	defer { close( ruleset ); };

	TempAllocator temp = svs.frame_arena.temp();

	// base and the configs
	AllowPath( ruleset, handled, temp( "{}", RootDirPath() ), ReadOnly );
	AllowPath( ruleset, handled, temp( "{}", HomeDirPath() ), ReadOnly );
	AllowPath( ruleset, handled, ".", ReadOnly );

	// demos and the log are the only things we write. rules go on files that
	// exist, so make them now
	CreatePathForFile( &temp, "demos/" );
	AllowPath( ruleset, handled, "demos", ReadWrite );

	Span< const char > log = Cvar_String( "logconsole" );
	if( log != "" ) {
		const char * log_path = temp( "{}", log );
		int fd = open( log_path, O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644 );
		if( fd != -1 ) {
			close( fd );
		}
		AllowPath( ruleset, handled, log_path, AppendOrOverwrite );
	}

	// DNS and timestamps. resolv.conf gets replaced when the network changes and
	// a rule on the file would stick to the old one, so allow the directory it's in
	AllowPath( ruleset, handled, "/etc/hosts", ReadOnly );
	AllowPath( ruleset, handled, "/etc/localtime", ReadOnly );
	char resolv_conf[ PATH_MAX ];
	if( realpath( "/etc/resolv.conf", resolv_conf ) != NULL ) {
		*strrchr( resolv_conf, '/' ) = '\0';
		AllowPath( ruleset, handled, resolv_conf, LandlockFS_ReadFile );
	}

	AllowPort( ruleset, handled, checked_cast< u16 >( sv_port->integer ), LandlockTCP_Bind ); // web server
	AllowPort( ruleset, handled, 53, LandlockTCP_Connect ); // DNS replies that don't fit in a UDP packet
	AllowPort( ruleset, handled, 27950, LandlockTCP_Connect ); // http master server

	// not landlock, but it's one line: no memory that's writeable and executable,
	// and none that becomes executable later. fails before linux 6.3, that's ok
	prctl( MDWE_SET, MDWE_REFUSE_EXEC_GAIN, 0, 0, 0 );

	// landlock needs this unless you're root. setuid binaries stop working
	if( prctl( PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0 ) != 0 ) {
		FatalErrno( "PR_SET_NO_NEW_PRIVS" );
	}

	size_t threads = CountThreads();
	if( syscall( LANDLOCK_RESTRICT_SELF, ruleset, version >= 8 ? LANDLOCK_ALL_THREADS : 0 ) != 0 ) {
		FatalErrno( "landlock_restrict_self" );
	}
	if( threads > 1 && version < 8 ) {
		Com_Printf( S_COLOR_YELLOW "%zu threads were already running and are NOT sandboxed\n", threads - 1 );
	}

	Com_Printf( "Sandboxed with Landlock v%d\n", version );
}

#else

void SV_Landlock() { }

#endif // #if PLATFORM_LINUX
