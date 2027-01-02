#include "server/server.h"
#include "qcommon/fs.h"

#if PLATFORM_LINUX

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>

/*
 * The server gives up everything it doesn't need when it starts, for good.
 *
 * Landlock does what it can: which files, which TCP ports, no signals or unix
 * sockets to other processes. It knows about paths and ports, seccomp doesn't.
 *
 * seccomp-bpf fills the gaps: only the syscalls the server uses still exist,
 * which also covers kernels and threads that Landlock doesn't.
 */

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

// returns the version of landlock that is on now, 0 if there is none
static int Landlock() {
	int version = syscall( LANDLOCK_CREATE_RULESET, NULL, 0, LANDLOCK_GET_VERSION );
	if( version <= 0 ) {
		Com_Printf( S_COLOR_YELLOW "Landlock isn't available, files and TCP ports are NOT restricted: %s\n", strerror( errno ) );
		return 0;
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

	size_t threads = CountThreads();
	if( syscall( LANDLOCK_RESTRICT_SELF, ruleset, version >= 8 ? LANDLOCK_ALL_THREADS : 0 ) != 0 ) {
		FatalErrno( "landlock_restrict_self" );
	}
	if( threads > 1 && version < 8 ) {
		Com_Printf( S_COLOR_YELLOW "%zu threads were already running, Landlock doesn't cover them\n", threads - 1 );
	}

	return version;
}

/*
 * The syscall filter. A denied syscall fails with EPERM and the server goes on,
 * so a libc that starts using a new one doesn't take the server down with it.
 */

static constexpr u32 Allow = SECCOMP_RET_ALLOW;
static constexpr u32 Deny = SECCOMP_RET_ERRNO | EPERM;

struct Filter {
	sock_filter code[ 512 ];
	u16 n;

	void Add( u16 op, u32 k, u8 jt = 0, u8 jf = 0 ) {
		if( n == ARRAY_COUNT( code ) ) {
			Fatal( "The syscall filter is too long" );
		}
		code[ n ] = { op, jt, jf, k };
		n++;
	}
};

static void Load( Filter * f, size_t offset ) {
	f->Add( BPF_LD | BPF_W | BPF_ABS, checked_cast< u32 >( offset ) );
}

// the lower half, which is all the kernel looks at for the ones we check
static void LoadArg( Filter * f, size_t i ) {
	Load( f, offsetof( seccomp_data, args ) + i * sizeof( u64 ) );
}

static void Return( Filter * f, u32 action ) {
	f->Add( BPF_RET | BPF_K, action );
}

// goes on when what was loaded is one of these, denies the syscall when not
template< typename... Rest >
static void RequireOneOf( Filter * f, Rest... values ) {
	u32 ok[] = { u32( values )... };
	for( size_t i = 0; i < ARRAY_COUNT( ok ); i++ ) {
		f->Add( BPF_JMP | BPF_JEQ | BPF_K, ok[ i ], checked_cast< u8 >( ARRAY_COUNT( ok ) - i ), 0 );
	}
	Return( f, Deny );
}

// check has to end in a Return on every path. the syscall number is still loaded after it
template< typename F >
static void When( Filter * f, long nr, F && check ) {
	u16 jump = f->n;
	f->Add( BPF_JMP | BPF_JEQ | BPF_K, checked_cast< u32 >( nr ) );
	check();
	f->code[ jump ].jf = checked_cast< u8 >( f->n - jump - 1 );
}

static bool SyscallFilter( int landlock ) {
	static Filter f;
	f.n = 0;

	// int 0x80 still does 32 bit syscalls in a 64 bit process, with other numbers
	Load( &f, offsetof( seccomp_data, arch ) );
	f.Add( BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_X86_64, 1, 0 );
	Return( &f, SECCOMP_RET_KILL_PROCESS );

	Load( &f, offsetof( seccomp_data, nr ) );
	f.Add( BPF_JMP | BPF_JGE | BPF_K, 0x40000000, 0, 1 ); // x32
	Return( &f, Deny );

	const long always[] = {
		// every frame
		SYS_futex, SYS_poll, SYS_recvfrom, SYS_sendto, SYS_select, SYS_read, SYS_write, SYS_nanosleep, SYS_clock_nanosleep,
		SYS_clock_gettime, SYS_gettimeofday, SYS_time,

		// files. landlock says which ones
		SYS_open, SYS_openat, SYS_close, SYS_readv, SYS_writev, SYS_pread64, SYS_pwrite64, SYS_lseek, SYS_fsync, SYS_fdatasync, SYS_fcntl,
		SYS_stat, SYS_fstat, SYS_lstat, SYS_newfstatat, SYS_statx, SYS_access, SYS_faccessat, SYS_faccessat2,
		SYS_getdents64, SYS_getcwd, SYS_readlink, SYS_readlinkat,
		SYS_mkdir, SYS_mkdirat, SYS_unlink, SYS_unlinkat, SYS_rmdir, SYS_rename, SYS_renameat, SYS_renameat2,

		// the network. landlock says which TCP ports, UDP goes anywhere like it has to
		SYS_connect, SYS_bind, SYS_listen, SYS_accept, SYS_accept4, SYS_shutdown,
		SYS_sendmsg, SYS_recvmsg, SYS_sendmmsg, SYS_recvmmsg,
		SYS_getsockname, SYS_getpeername, SYS_setsockopt, SYS_getsockopt,
		SYS_ppoll, SYS_pselect6,

		// memory, threads, signals, leaving
		SYS_munmap, SYS_mremap, SYS_madvise, SYS_brk,
		SYS_set_tid_address, SYS_set_robust_list, SYS_membarrier, SYS_rseq, SYS_sched_yield, SYS_sched_getaffinity,
		SYS_rt_sigaction, SYS_rt_sigprocmask, SYS_rt_sigreturn, SYS_sigaltstack, SYS_restart_syscall,
		SYS_exit, SYS_exit_group,

		// who and where we are
		SYS_getpid, SYS_gettid, SYS_getuid, SYS_geteuid, SYS_getgid, SYS_getegid, SYS_uname, SYS_clock_getres, SYS_getrandom,
	};
	for( long nr : always ) {
		f.Add( BPF_JMP | BPF_JEQ | BPF_K, checked_cast< u32 >( nr ), 0, 1 );
		Return( &f, Allow );
	}

	// IPv4 and IPv6, TCP and UDP. no netlink, no unix sockets, no raw or ping sockets
	When( &f, SYS_socket, []() {
		LoadArg( &f, 0 );
		RequireOneOf( &f, AF_INET, AF_INET6 );
		LoadArg( &f, 1 );
		f.Add( BPF_ALU | BPF_AND | BPF_K, ~u32( SOCK_CLOEXEC | SOCK_NONBLOCK ) );
		RequireOneOf( &f, SOCK_STREAM, SOCK_DGRAM );
		LoadArg( &f, 2 );
		RequireOneOf( &f, 0, IPPROTO_TCP, IPPROTO_UDP );
		Return( &f, Allow );
	} );

	// stdin stays the terminal it was started in and landlock has no say over that,
	// so no typing into it (TIOCSTI) and nothing else we don't use ourselves
	When( &f, SYS_ioctl, []() {
		LoadArg( &f, 1 );
		RequireOneOf( &f, FIONBIO, TIOCGWINSZ, TCGETS );
		Return( &f, Allow );
	} );

	// threads but no processes and no namespaces, so there's nothing to run a program in
	When( &f, SYS_clone, []() {
		// from linux/sched.h, which doesn't get along with musl's sched.h
		constexpr u32 vm = 0x100;
		constexpr u32 thread = 0x10000;
		constexpr u32 namespaces = 0x7e020000; // CLONE_NEWNS, NEWCGROUP, NEWUTS, NEWIPC, NEWUSER, NEWPID, NEWNET
		LoadArg( &f, 0 );
		f.Add( BPF_ALU | BPF_AND | BPF_K, vm | thread | namespaces );
		RequireOneOf( &f, vm | thread );
		Return( &f, Allow );
	} );

	// its flags are behind a pointer. libcs fall back to clone when it doesn't exist
	When( &f, SYS_clone3, []() {
		Return( &f, SECCOMP_RET_ERRNO | ENOSYS );
	} );

	// no new code. MDWE does the same from linux 6.3 on
	const long maps[] = { SYS_mmap, SYS_mprotect };
	for( long nr : maps ) {
		When( &f, nr, []() {
			LoadArg( &f, 2 );
			f.Add( BPF_ALU | BPF_AND | BPF_K, PROT_EXEC );
			RequireOneOf( &f, 0 );
			Return( &f, Allow );
		} );
	}

	// abort() signals itself. tgkill says which process it means, tkill doesn't,
	// so that one is only ok when landlock keeps signals inside
	static u32 pid;
	pid = checked_cast< u32 >( getpid() );
	When( &f, SYS_tgkill, []() {
		LoadArg( &f, 0 );
		RequireOneOf( &f, pid );
		Return( &f, Allow );
	} );
	if( landlock >= 6 ) {
		When( &f, SYS_tkill, []() {
			Return( &f, Allow );
		} );
	}

	// everything else: running programs, chmod, ptrace, mount, bpf, io_uring...
	Return( &f, Deny );

	sock_fprog program = { f.n, f.code };
	return syscall( SYS_seccomp, SECCOMP_SET_MODE_FILTER, SECCOMP_FILTER_FLAG_TSYNC, &program ) == 0;
}

/*
 * Before v8 landlock only applies to the calling thread and the threads it
 * starts later, so call this before the first NewThread and after sv_port etc
 * have been set. The syscall filter goes on all threads either way.
 */
void SV_Sandbox() {
	// both need this unless you're root. setuid binaries stop working
	if( prctl( PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0 ) != 0 ) {
		FatalErrno( "PR_SET_NO_NEW_PRIVS" );
	}

	// no memory that's writeable and executable, and none that becomes executable
	// later. fails before linux 6.3, the syscall filter does it there
	prctl( MDWE_SET, MDWE_REFUSE_EXEC_GAIN, 0, 0, 0 );

	int landlock = Landlock();

	if( !SyscallFilter( landlock ) ) {
		Com_Printf( S_COLOR_YELLOW "The syscall filter isn't available: %s\n", strerror( errno ) );
		if( landlock > 0 ) {
			Com_Printf( "Sandboxed with Landlock v%d\n", landlock );
		}
		else {
			Com_Printf( S_COLOR_YELLOW "The server is NOT sandboxed\n" );
		}
		return;
	}

	if( landlock > 0 ) {
		Com_Printf( "Sandboxed with Landlock v%d and a syscall filter\n", landlock );
	}
	else {
		Com_Printf( "Sandboxed with a syscall filter only\n" );
	}
}

#else

void SV_Sandbox() { }

#endif // #if PLATFORM_LINUX
