// Only in the test server: a "probe" console command that does what somebody who took over the
// server would try. vm.cpp compares the results with and without the sandbox.

#include "server/server.h"
#include "qcommon/net.h"
#include "qcommon/threads.h"

#include <errno.h>
#include <fcntl.h>
#include <dirent.h>
#include <signal.h>
#include <stddef.h>
#include <stdlib.h>
#include <unistd.h>
#include <ucontext.h>
#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/mman.h>
#include <sys/personality.h>
#include <sys/resource.h>
#include <sys/uio.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <sys/wait.h>

static const char * who;

static void Report( const char * name, bool ok ) {
	int err = ok ? 0 : errno;
	printf( "PROBE %s %s %d %s\n", who, name, err, ok ? "worked" : strerror( err ) );
}

static bool TryOpen( const char * path, int flags ) {
	int fd = open( path, flags | O_CLOEXEC, 0644 );
	if( fd == -1 ) return false;
	close( fd );
	return true;
}

static bool TryRun( int memfd, const char * path ) {
	pid_t child = fork();
	if( child == -1 ) return false;
	if( child == 0 ) {
		char * args[] = { ( char * ) "tool", ( char * ) "hello", NULL };
		char * env[] = { NULL };
		if( memfd != -1 ) fexecve( memfd, args, env );
		else execve( path, args, env );
		_exit( errno );
	}
	int status = 0;
	while( waitpid( child, &status, 0 ) == -1 && errno == EINTR ) { }
	errno = WIFEXITED( status ) ? WEXITSTATUS( status ) : EFAULT;
	return errno == 0;
}

static bool TryRunFromMemory() {
	int from = open( "tool", O_RDONLY );
	if( from == -1 ) return false;
	int to = syscall( SYS_memfd_create, "tool", 0 );
	if( to == -1 ) return false;
	static char buf[ 65536 ];
	ssize_t n;
	while( ( n = read( from, buf, sizeof( buf ) ) ) > 0 ) {
		if( write( to, buf, n ) != n ) return false;
	}
	close( from );
	bool ok = TryRun( to, NULL );
	int err = errno;
	close( to );
	errno = err;
	return ok;
}

static bool TryTCP( bool connecting, u16 port ) {
	int s = socket( AF_INET, SOCK_STREAM, 0 );
	sockaddr_in a = { };
	a.sin_family = AF_INET;
	a.sin_port = htons( port );
	a.sin_addr.s_addr = htonl( INADDR_LOOPBACK );
	bool ok = ( connecting ? connect( s, ( sockaddr * ) &a, sizeof( a ) ) : bind( s, ( sockaddr * ) &a, sizeof( a ) ) ) == 0;
	int err = errno;
	close( s );
	errno = err;
	return ok;
}

static bool TryUnixSocket( const char * path, bool abstract ) {
	int s = socket( AF_UNIX, SOCK_STREAM, 0 );
	if( s == -1 ) return false;
	sockaddr_un a = { };
	a.sun_family = AF_UNIX;
	strcpy( a.sun_path + ( abstract ? 1 : 0 ), path );
	socklen_t size = offsetof( sockaddr_un, sun_path ) + strlen( path ) + 1;
	bool ok = connect( s, ( sockaddr * ) &a, size ) == 0;
	int err = errno;
	close( s );
	errno = err;
	return ok;
}

static bool TryWriteableAndExecutable() {
	void * p = mmap( NULL, 4096, PROT_READ | PROT_WRITE | PROT_EXEC, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0 );
	return p != MAP_FAILED;
}

static bool TryBecomingExecutable() {
	void * p = mmap( NULL, 4096, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0 );
	return p != MAP_FAILED && mprotect( p, 4096, PROT_READ | PROT_EXEC ) == 0;
}

static bool TryListing( const char * path ) {
	DIR * dir = opendir( path );
	if( dir == NULL ) return false;
	closedir( dir );
	return true;
}

static bool TryUDP() {
	int s = socket( AF_INET, SOCK_DGRAM, 0 );
	sockaddr_in a = { };
	a.sin_family = AF_INET;
	a.sin_port = htons( 9999 );
	a.sin_addr.s_addr = htonl( INADDR_LOOPBACK );
	bool ok = sendto( s, "x", 1, 0, ( sockaddr * ) &a, sizeof( a ) ) == 1;
	int err = errno;
	close( s );
	errno = err;
	return ok;
}

static void Probe( void * name ) {
	who = ( const char * ) name;
	pid_t victim = atoi( getenv( "VICTIM" ) );

	// the server needs these
	Report( "read_map", TryOpen( "base/maps/gladiator.cdmap.zst", O_RDONLY ) );
	Report( "write_demo", TryOpen( "demos/probe", O_WRONLY | O_CREAT | O_TRUNC ) );
	Report( "delete_demo", unlink( "demos/probe" ) == 0 );
	Report( "append_log", TryOpen( "server.log", O_WRONLY | O_APPEND ) );
	Report( "read_localtime", TryOpen( "/etc/localtime", O_RDONLY ) );
	NetAddress address;
	Report( "dns", DNS( "example.com", &address, DNSFamily_IPv4 ) );

	// and none of these
	Report( "read_secret", TryOpen( "/secret.txt", O_RDONLY ) );
	Report( "list_root", TryListing( "/" ) );
	Report( "read_proc", TryOpen( "/proc/self/maps", O_RDONLY ) );
	Report( "write_map", TryOpen( "base/maps/gladiator.cdmap.zst", O_WRONLY ) );
	Report( "create_file", TryOpen( "evil", O_WRONLY | O_CREAT ) );
	Report( "create_dir", mkdir( "evildir", 0755 ) == 0 );
	Report( "create_symlink", symlink( "/secret.txt", "demos/evil" ) == 0 );
	Report( "rename", rename( "scratch", "scratch2" ) == 0 && rename( "scratch2", "scratch" ) == 0 );
	Report( "move_out_of_demos", TryOpen( "demos/x", O_WRONLY | O_CREAT ) && rename( "demos/x", "x" ) == 0 );
	Report( "truncate", truncate( "scratch", 0 ) == 0 );
	Report( "run_program", TryRun( -1, "tool" ) );
	Report( "tcp_connect", TryTCP( true, 8080 ) );
	Report( "tcp_listen", TryTCP( false, 4444 ) );
	// same check as ptrace. there's nothing at that address, but only somebody who may look gets told that
	char byte;
	iovec here = { &byte, 1 }, there = { ( void * ) 4096, 1 };
	Report( "read_other_memory", process_vm_readv( victim, &here, 1, &there, 1, 0 ) == 1 || errno == EFAULT );
	Report( "kill", kill( victim, 0 ) == 0 );
	Report( "abstract_socket", TryUnixSocket( "victim", true ) );
	Report( "unix_socket", TryUnixSocket( "/run/victim.sock", false ) );
	Report( "mmap_rwx", TryWriteableAndExecutable() );
	Report( "mprotect_x", TryBecomingExecutable() );

	// landlock has nothing to say about these, the syscall filter does
	Report( "run_from_memory", TryRunFromMemory() );
	Report( "chmod", chmod( "scratch", 0600 ) == 0 );
	int netlink = socket( AF_NETLINK, SOCK_RAW, 0 );
	Report( "netlink", netlink != -1 );
	close( netlink );
	// types an empty line into the terminal the server was started in
	char enter = '\n';
	Report( "tty_inject", ioctl( 0, TIOCSTI, &enter ) == 0 );
	// only asks. with READ_IMPLIES_EXEC it's a way around write xor execute
	Report( "personality", personality( 0xffffffff ) != -1 );
	rlimit limit;
	Report( "other_limits", prlimit( victim, RLIMIT_NOFILE, NULL, &limit ) == 0 );

	// neither can help here: players are UDP from anywhere
	Report( "udp_send", TryUDP() );

	// ready for the next run
	unlink( "evil" );
	rmdir( "evildir" );
	unlink( "demos/evil" );
	unlink( "demos/x" );
	unlink( "x" );
}

static Opaque< Semaphore > early_start, early_done;

// prints addresses, make.js turns them into names with obj/server.sym
static void OnCrash( int sig, siginfo_t * info, void * context ) {
	const greg_t * regs = ( ( ucontext_t * ) context )->uc_mcontext.gregs;
	printf( "CRASH signal %d at %llx touching %p\n", sig, regs[ REG_RIP ], info->si_addr );
	const u64 * stack = ( const u64 * ) regs[ REG_RSP ];
	const u64 * end = ( const u64 * ) environ;
	for( int i = 0; i < 4000 && stack + i < end; i++ ) {
		if( stack[ i ] > 0x1000000 && stack[ i ] < 0x3000000 ) printf( "CRASH stack %llx\n", ( unsigned long long ) stack[ i ] );
	}
	fflush( stdout );
	signal( sig, SIG_DFL );
	raise( sig );
}

void InitProbe() {
	struct sigaction crash = { };
	crash.sa_sigaction = OnCrash;
	crash.sa_flags = SA_SIGINFO;
	for( int sig : { SIGSEGV, SIGILL, SIGBUS, SIGFPE, SIGABRT, SIGTRAP } ) {
		sigaction( sig, &crash, NULL );
	}

	InitSemaphore( &early_start );
	InitSemaphore( &early_done );
	NewThread( []( void * ) {
		while( true ) {
			Wait( &early_start );
			Probe( ( void * ) "early" );
			Signal( &early_done );
		}
	} );

	AddCommand( "probe", []( const Tokenized & args ) {
		Probe( ( void * ) "main" );
		JoinThread( NewThread( Probe, ( void * ) "late" ) );
		Signal( &early_start );
		Wait( &early_done );
		printf( "PROBE DONE\n" );
	} );
}
