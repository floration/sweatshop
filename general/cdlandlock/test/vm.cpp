// The only program in the test VM besides the server: Linux starts it as process 1. It runs the
// real Cocaine Diesel server as a normal user, uses it like players and an admin would, then has
// the server attack its surroundings (sv_probe.cpp), once without and once with the sandbox.

#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pty.h>
#include <poll.h>
#include <sched.h>
#include <signal.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <time.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/mount.h>
#include <sys/ptrace.h>
#include <sys/reboot.h>
#include <sys/resource.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <sys/user.h>
#include <sys/utsname.h>
#include <sys/wait.h>

#include <string>
#include <set>

static int failures = 0;
static int version = 0; // of landlock

static void Check( bool ok, const char * what ) {
	printf( "%s %s\n", ok ? "  ok  " : " FAIL ", what );
	if( !ok ) failures++;
}

static double Seconds() {
	timespec t;
	clock_gettime( CLOCK_MONOTONIC, &t );
	return t.tv_sec + t.tv_nsec / 1e9;
}

static void WriteTo( const char * path, const char * text ) {
	int fd = open( path, O_WRONLY | O_CREAT | O_TRUNC, 0644 );
	if( fd == -1 ) { printf( "can't write %s: %s\n", path, strerror( errno ) ); return; }
	if( write( fd, text, strlen( text ) ) == -1 ) printf( "can't write %s: %s\n", path, strerror( errno ) );
	close( fd );
}

static std::string ReadFrom( const char * path ) {
	std::string all;
	FILE * f = fopen( path, "rb" );
	if( f == NULL ) return all;
	char buf[ 65536 ];
	size_t n;
	while( ( n = fread( buf, 1, sizeof( buf ), f ) ) > 0 ) all.append( buf, n );
	fclose( f );
	return all;
}

static sockaddr_in Local( int port ) {
	sockaddr_in a = { };
	a.sin_family = AF_INET;
	a.sin_port = htons( port );
	a.sin_addr.s_addr = htonl( INADDR_LOOPBACK );
	return a;
}

// says every name is 127.0.0.1
static void DNSServer() {
	int s = socket( AF_INET, SOCK_DGRAM, 0 );
	sockaddr_in a = Local( 53 );
	if( bind( s, ( sockaddr * ) &a, sizeof( a ) ) != 0 ) _exit( 1 );
	while( true ) {
		unsigned char q[ 512 ];
		sockaddr_in from;
		socklen_t size = sizeof( from );
		ssize_t n = recvfrom( s, q, sizeof( q ) - 16, 0, ( sockaddr * ) &from, &size );
		if( n < 17 ) continue;
		q[ 2 ] = 0x81; q[ 3 ] = 0x80;
		bool ipv4 = q[ n - 3 ] == 1;
		q[ 7 ] = ipv4 ? 1 : 0;
		if( ipv4 ) {
			const unsigned char answer[] = { 0xc0, 12, 0, 1, 0, 1, 0, 0, 0, 60, 0, 4, 127, 0, 0, 1 };
			memcpy( q + n, answer, 16 );
			n += 16;
		}
		sendto( s, q, n, 0, ( sockaddr * ) &from, size );
	}
}

// another program of the same user, with a web page and unix sockets
static void Victim() {
	int tcp = socket( AF_INET, SOCK_STREAM, 0 );
	sockaddr_in a = Local( 8080 );
	if( bind( tcp, ( sockaddr * ) &a, sizeof( a ) ) != 0 || listen( tcp, 50 ) != 0 ) _exit( 1 );

	sockaddr_un u = { };
	u.sun_family = AF_UNIX;
	strcpy( u.sun_path, "/run/victim.sock" );
	int s1 = socket( AF_UNIX, SOCK_STREAM, 0 );
	if( bind( s1, ( sockaddr * ) &u, sizeof( u ) ) != 0 || listen( s1, 50 ) != 0 ) _exit( 1 );
	chmod( "/run/victim.sock", 0777 );

	memset( u.sun_path, 0, sizeof( u.sun_path ) );
	strcpy( u.sun_path + 1, "victim" );
	int s2 = socket( AF_UNIX, SOCK_STREAM, 0 );
	if( bind( s2, ( sockaddr * ) &u, offsetof( sockaddr_un, sun_path ) + strlen( "victim" ) + 1 ) != 0 || listen( s2, 50 ) != 0 ) _exit( 1 );

	if( setgid( 1000 ) != 0 || setuid( 1000 ) != 0 ) _exit( 1 );
	// changing user makes it undebuggable, running a program again undoes that
	execl( "/init", "init", "wait", NULL );
	_exit( 1 );
}

static pid_t victim;

static volatile sig_atomic_t probing;

// A small strace. Writes down every syscall the server makes, and the ones that were refused
// while it wasn't attacking anything: those are syscalls it needs and the filter forgot.
static void Trace( pid_t pid, int go ) {
	signal( SIGUSR1, []( int ) { probing = 1; } );
	signal( SIGUSR2, []( int ) { probing = 0; } );
	long options = PTRACE_O_TRACESYSGOOD | PTRACE_O_TRACECLONE | PTRACE_O_TRACEFORK | PTRACE_O_TRACEVFORK | PTRACE_O_TRACEEXEC;
	if( ptrace( PTRACE_SEIZE, pid, 0, options ) != 0 || ptrace( PTRACE_INTERRUPT, pid, 0, 0 ) != 0 ) {
		WriteTo( "/run/trace", "can't trace\n" );
		_exit( 1 );
	}
	close( go );

	std::set< std::string > used, refused;
	while( true ) {
		int status;
		pid_t p = waitpid( -1, &status, __WALL );
		if( p == -1 && errno == EINTR ) continue;
		if( p == -1 ) break;
		if( !WIFSTOPPED( status ) ) continue;
		int sig = WSTOPSIG( status ), deliver = 0;
		user_regs_struct r;
		if( sig == ( SIGTRAP | 0x80 ) ) {
			if( ptrace( PTRACE_GETREGS, p, 0, &r ) == 0 && !probing ) {
				long nr = r.orig_rax, result = r.rax;
				char text[ 96 ];
				if( result == -ENOSYS ) { // going in
					long a = r.rdi, b = r.rsi, c = r.rdx;
					if( nr == SYS_socket ) snprintf( text, sizeof( text ), "%03ld(%ld,%#lx,%ld)", nr, a, b, c );
					else if( nr == SYS_ioctl || nr == SYS_fcntl ) snprintf( text, sizeof( text ), "%03ld(%#lx)", nr, b );
					else if( nr == SYS_clone || nr == SYS_prctl ) snprintf( text, sizeof( text ), "%03ld(%#lx)", nr, a );
					else if( nr == SYS_mmap || nr == SYS_mprotect ) snprintf( text, sizeof( text ), "%03ld(prot%ld)", nr, c & 7 );
					else snprintf( text, sizeof( text ), "%03ld", nr );
					used.insert( text );
				}
				else if( result == -EPERM ) {
					snprintf( text, sizeof( text ), "%03ld", nr );
					refused.insert( text );
				}
			}
		}
		else if( status >> 16 == 0 ) {
			deliver = sig;
		}
		ptrace( PTRACE_SYSCALL, p, 0, deliver );
	}

	std::string all = "used";
	for( const std::string & s : used ) all += " " + s;
	all += "\nrefused";
	for( const std::string & s : refused ) all += " " + s;
	all += "\n";
	WriteTo( "/run/trace", all.c_str() );
	_exit( 0 );
}

struct Server {
	pid_t pid;
	pid_t tracer;
	int tty;
	std::string output;
	size_t seen;
	bool in_color;

	void Pump( int ms ) {
		pollfd p = { tty, POLLIN, 0 };
		if( poll( &p, 1, ms ) <= 0 ) return;
		char buf[ 4096 ];
		ssize_t n = read( tty, buf, sizeof( buf ) );
		if( n <= 0 ) usleep( ms * 1000 );
		for( ssize_t i = 0; i < n; i++ ) { // without the colors
			if( buf[ i ] == '\033' ) in_color = true;
			if( !in_color && buf[ i ] != '\r' ) output += buf[ i ];
			if( buf[ i ] == 'm' ) in_color = false;
		}
	}

	bool WaitFor( const char * text, double seconds = 60 ) {
		double end = Seconds() + seconds;
		while( true ) {
			size_t at = output.find( text, seen );
			if( at != std::string::npos ) {
				seen = at + strlen( text );
				return true;
			}
			if( Seconds() > end ) return false;
			Pump( 100 );
		}
	}

	void Type( const char * line ) {
		std::string s = std::string( line ) + "\n";
		if( write( tty, s.c_str(), s.size() ) == -1 ) printf( "can't type %s\n", line );
		for( int i = 0; i < 5; i++ ) Pump( 100 ); // it reads one line per frame
	}

	int Wait( double seconds = 60 ) {
		double end = Seconds() + seconds;
		int status = 0;
		while( waitpid( pid, &status, WNOHANG ) == 0 ) {
			if( Seconds() > end ) {
				kill( pid, SIGKILL );
				waitpid( pid, &status, 0 );
				return -1;
			}
			Pump( 50 );
		}
		for( int i = 0; i < 5; i++ ) Pump( 10 );
		close( tty );
		return status;
	}

	void Print() {
		size_t from = 0;
		while( from < output.size() ) {
			size_t to = output.find( '\n', from );
			if( to == std::string::npos ) to = output.size();
			printf( "       | %s\n", output.substr( from, to - from ).c_str() );
			from = to + 1;
		}
	}
};

static Server Start( bool sandboxed, bool traced = false ) {
	Server server = { };
	// the server waits for this pipe to close, so the tracer doesn't miss its start
	int go[ 2 ];
	if( pipe( go ) != 0 ) printf( "no pipe: %s\n", strerror( errno ) );
	server.pid = forkpty( &server.tty, NULL, NULL, NULL );
	if( server.pid == 0 ) {
		char c;
		close( go[ 1 ] );
		if( read( go[ 0 ], &c, 1 ) != 0 ) _exit( 1 );
		close( go[ 0 ] );
		termios t;
		tcgetattr( 0, &t );
		cfmakeraw( &t );
		tcsetattr( 0, TCSANOW, &t );
		rlimit unlimited = { RLIM_INFINITY, RLIM_INFINITY };
		setrlimit( RLIMIT_CORE, &unlimited );
		if( chdir( "/srv/cd" ) != 0 || setgid( 1000 ) != 0 || setuid( 1000 ) != 0 ) _exit( 1 );
		char pid[ 32 ];
		snprintf( pid, sizeof( pid ), "%d", victim );
		setenv( "HOME", "/home/cd", 1 );
		setenv( "VICTIM", pid, 1 );
		if( !sandboxed ) setenv( "UNBOXED", "1", 1 );
		execl( "./server", "./server", "+set", "sv_hostname", "vm", NULL );
		_exit( 1 );
	}
	close( go[ 0 ] );
	if( traced ) {
		unlink( "/run/trace" );
		server.tracer = fork();
		if( server.tracer == 0 ) {
			close( server.tty );
			Trace( server.pid, go[ 1 ] );
		}
	}
	close( go[ 1 ] );
	return server;
}

static std::string Info() {
	int s = socket( AF_INET, SOCK_DGRAM, 0 );
	sockaddr_in a = Local( 44400 );
	const char q[] = "\xff\xff\xff\xffinfo 123";
	sendto( s, q, strlen( q ), 0, ( sockaddr * ) &a, sizeof( a ) );
	pollfd p = { s, POLLIN, 0 };
	char buf[ 2048 ];
	ssize_t n = poll( &p, 1, 1000 ) > 0 ? recv( s, buf, sizeof( buf ), 0 ) : 0;
	close( s );
	return std::string( buf, n > 0 ? n : 0 );
}

static bool WaitForMap( Server * server, const char * map ) {
	std::string want = std::string( "\\\\m\\\\" ) + map;
	double end = Seconds() + 60;
	while( Seconds() < end ) {
		server->Pump( 100 );
		if( Info().find( want ) != std::string::npos ) return true;
	}
	return false;
}

static std::string Download( const char * path ) {
	int s = socket( AF_INET, SOCK_STREAM, 0 );
	sockaddr_in a = Local( 44400 );
	std::string all;
	if( connect( s, ( sockaddr * ) &a, sizeof( a ) ) == 0 ) {
		std::string q = std::string( "GET /" ) + path + " HTTP/1.1\r\nHost: vm\r\n\r\n";
		if( write( s, q.c_str(), q.size() ) > 0 ) {
			char buf[ 65536 ];
			while( true ) {
				pollfd p = { s, POLLIN, 0 };
				if( poll( &p, 1, 20000 ) <= 0 ) break;
				ssize_t n = read( s, buf, sizeof( buf ) );
				if( n <= 0 ) break;
				all.append( buf, n );
			}
		}
	}
	close( s );
	size_t body = all.find( "\r\n\r\n" );
	if( all.compare( 0, 12, "HTTP/1.1 200" ) != 0 || body == std::string::npos ) return "";
	return all.substr( body + 4 );
}

static bool Exists( const char * path ) {
	struct stat s;
	return lstat( path, &s ) == 0;
}

static std::string Listening() {
	std::set< int > ports;
	for( const char * path : { "/proc/net/tcp", "/proc/net/tcp6" } ) {
		std::string all = ReadFrom( path );
		for( size_t at = all.find( '\n' ); at != std::string::npos && at + 1 < all.size(); at = all.find( '\n', at + 1 ) ) {
			char address[ 64 ];
			int port, state;
			if( sscanf( all.c_str() + at + 1, " %*d: %32[0-9A-F]:%x %*[0-9A-F]:%*x %x", address, &port, &state ) == 3 && state == 10 ) ports.insert( port );
		}
	}
	std::string s;
	for( int port : ports ) s += " " + std::to_string( port );
	return s;
}

// what the sandbox should do. landlock: the first version that blocks it, 0 is never.
// filter: the syscall filter blocks it, on every kernel and in every thread
static const struct { const char * name; int landlock; bool filter; } probes[] = {
	// the server needs these
	{ "read_map", 0, false }, { "write_demo", 0, false }, { "delete_demo", 0, false }, { "append_log", 0, false }, { "read_localtime", 0, false }, { "dns", 0, false },
	// only landlock knows about paths and ports
	{ "read_secret", 1, false }, { "list_root", 1, false }, { "read_proc", 1, false }, { "write_map", 1, false }, { "create_file", 1, false }, { "create_dir", 1, false },
	{ "rename", 1, false }, { "move_out_of_demos", 1, false }, { "tcp_connect", 4, false }, { "tcp_listen", 4, false },
	// landlock blocks these from some version on, the filter always
	{ "create_symlink", 1, true }, { "run_program", 1, true }, { "read_other_memory", 1, true }, { "truncate", 3, true },
	{ "kill", 6, true }, { "abstract_socket", 6, true }, { "unix_socket", 9, true },
	// only the filter
	{ "mmap_rwx", 0, true }, { "mprotect_x", 0, true }, { "run_from_memory", 0, true }, { "chmod", 0, true }, { "netlink", 0, true },
	{ "tty_inject", 0, true }, { "personality", 0, true }, { "other_limits", 0, true },
	// neither: a game server sends UDP to whoever asks
	{ "udp_send", 0, false },
};

static void TestServer( bool sandboxed ) {
	printf( "\n=== %s ===\n", sandboxed ? "sandboxed" : "not sandboxed, to see that the attacks work at all" );
	unlink( "/srv/cd/server.log" );
	unlink( "/run/net/resolv.conf" );
	WriteTo( "/run/net/resolv.conf", "nameserver 127.0.0.1\n" );

	Server server = Start( sandboxed, true );
	Check( server.WaitFor( "Added new master server #0 at 127.0.0.1" ), "looks up the master server" );
	if( sandboxed ) {
		char text[ 64 ];
		snprintf( text, sizeof( text ), "Sandboxed with Landlock v%d and a syscall filter", version );
		if( version <= 0 ) Check( server.WaitFor( "Landlock isn't available, files and TCP ports are NOT restricted" ), "says that Landlock is missing" );
		Check( server.WaitFor( version > 0 ? text : "Sandboxed with a syscall filter only" ), "says what it did" );
	}
	bool up = WaitForMap( &server, "carfentanil" );
	Check( up, "runs carfentanil and answers players" );
	if( !up ) {
		kill( server.pid, SIGKILL );
		server.Wait();
		server.Print();
		return;
	}

	char tasks[ 64 ];
	snprintf( tasks, sizeof( tasks ), "/proc/%d/task", server.pid );
	int threads = 0;
	if( DIR * dir = opendir( tasks ) ) {
		while( dirent * e = readdir( dir ) ) threads += e->d_name[ 0 ] != '.';
		closedir( dir );
	}
	printf( "       %d threads\n", threads );
	Check( threads == 3, "only runs the game and web server threads, and ours" );
	if( sandboxed && version > 0 ) {
		bool warned = server.output.find( "1 threads were already running, Landlock doesn't cover them" ) != std::string::npos;
		Check( warned == ( version < 8 ), version < 8 ? "warns about our early thread" : "has nothing to warn about" );
	}
	std::string listening = Listening();
	printf( "       listening on tcp%s\n", listening.c_str() );
	Check( listening == " 53 8080 44400" || listening == " 8080 44400", "only listens on its own port" ); // 8080 is ours

	std::string map = ReadFrom( "/srv/cd/base/maps/carfentanil.cdmap.zst" );
	Check( map.size() > 1000 && Download( "base/maps/carfentanil.cdmap.zst" ) == map, "serves the map over http" );

	server.Type( "map second" );
	Check( WaitForMap( &server, "second" ), "changes map" );
	Check( Download( "base/maps/carfentanil.cdmap.zst" ) == map, "serves the map again after that" );
	server.Type( "config later.cfg" );
	Check( Info().find( "\\\\n\\\\configured" ) != std::string::npos, "runs a config while running" );

	server.Type( "g_numbots 2" );
	double end = Seconds() + 40;
	bool recording = false;
	while( !recording && Seconds() < end ) {
		server.Type( "serverrecord test" );
		recording = server.WaitFor( "Recording server demo", 1 );
	}
	Check( recording, "starts recording a demo" );
	for( int i = 0; i < 20; i++ ) server.Pump( 100 );
	server.Type( "serverrecordstop" );
	bool stopped = server.WaitFor( "Saving demo", 20 );
	Check( stopped, "stops recording" );
	if( !stopped ) {
		kill( server.pid, SIGKILL );
		server.Wait();
		server.Print();
		return;
	}
	std::string demo = ReadFrom( "/srv/cd/demos/server/test.cddemo" );
	Check( demo.size() > 100 && demo.compare( 0, 6, "cddemo" ) == 0, "the demo is on the disk" );
	Check( !Exists( "/srv/cd/demos/server/test.cddemo.tmp" ), "its temporary file is gone" );
	Check( Download( "demos/server/test.cddemo" ) == demo, "serves the demo over http" );

	WriteTo( "/srv/cd/demos/server/a_auto0001.cddemo", "x" );
	server.Type( "g_autorecord_maxdemos 0" );
	server.Type( "serverrecordpurge" );
	Check( server.WaitFor( "Removed old autorecord demo" ) && !Exists( "/srv/cd/demos/server/a_auto0001.cddemo" ), "deletes old demos" );

	// like a DHCP client does it. the old file is a dead end, so using it means failing
	WriteTo( "/run/net/new", "nameserver 127.0.0.1\n" );
	rename( "/run/net/new", "/run/net/resolv.conf" );

	// the attacks get refused on purpose, the tracer looks away
	kill( server.tracer, SIGUSR1 );
	for( int i = 0; i < 5; i++ ) server.Pump( 100 );
	server.Type( "probe" );
	Check( server.WaitFor( "PROBE DONE", 200 ), "finished probing" );
	for( int i = 0; i < 5; i++ ) server.Pump( 100 );
	kill( server.tracer, SIGUSR2 );
	// "early" was started before the sandbox, "late" after it like the web server.
	// before v8 landlock misses the early one, the filter never does
	for( const char * thread : { "main", "late", "early" } ) {
		bool covered = strcmp( thread, "early" ) != 0 || version >= 8;
		for( auto & probe : probes ) {
			bool blocked = sandboxed && ( probe.filter || ( covered && probe.landlock > 0 && version >= probe.landlock ) );
			std::string find = std::string( "PROBE " ) + thread + " " + probe.name + " ";
			size_t at = server.output.find( find );
			if( at == std::string::npos ) { Check( false, ( find + "is missing" ).c_str() ); continue; }
			int err = atoi( server.output.c_str() + at + find.size() );
			// musl turns a refused mmap into "out of memory"
			bool denied = err == EACCES || err == EPERM || err == EXDEV || ( err == ENOMEM && strcmp( probe.name, "mmap_rwx" ) == 0 );
			std::string text = std::string( thread ) + " " + probe.name + ": " + ( err == 0 ? "works" : strerror( err ) );
			Check( blocked ? denied : err == 0, text.c_str() );
		}
	}

	server.Type( "quit" );
	int status = server.Wait();
	Check( status == 0, "quits cleanly" );
	if( status != 0 ) printf( "       signal %d, exit code %d\n", WTERMSIG( status ), WEXITSTATUS( status ) );
	Check( ReadFrom( "/srv/cd/server.log" ).find( "Saving demo" ) != std::string::npos, "wrote its log" );

	waitpid( server.tracer, NULL, 0 );
	std::string trace = ReadFrom( "/run/trace" );
	size_t refused = trace.find( "\nrefused" );
	Check( trace.compare( 0, 5, "used " ) == 0 && refused != std::string::npos, "its syscalls were written down" );
	if( refused != std::string::npos ) {
		printf( "       syscalls %s\n", trace.substr( 0, refused ).c_str() );
		std::string text = "no syscall it needs was " + trace.substr( refused + 1, trace.size() - refused - 2 );
		Check( trace.substr( refused ) == "\nrefused\n", text.c_str() );
	}
	server.Print();
}

static void TestCrash( const char * core_pattern, bool expect_core ) {
	WriteTo( "/proc/sys/kernel/core_pattern", core_pattern );
	WriteTo( "/proc/sys/kernel/core_uses_pid", "0" );
	Server server = Start( true );
	bool up = WaitForMap( &server, "carfentanil" );
	kill( server.pid, SIGQUIT );
	int status = server.Wait();
	std::string path = std::string( "/srv/cd/" ) + core_pattern;
	bool core = Exists( path.c_str() );
	unlink( path.c_str() );
	char text[ 128 ];
	snprintf( text, sizeof( text ), "a crash with core_pattern=%s leaves %s", core_pattern, core ? "a core dump" : "no core dump" );
	Check( up && WIFSIGNALED( status ) && core == expect_core, text );
}

int main( int argc, char ** argv ) {
	if( argc == 2 && strcmp( argv[ 1 ], "hello" ) == 0 ) return 0;
	if( argc == 2 && strcmp( argv[ 1 ], "wait" ) == 0 ) while( true ) pause();
	if( getpid() != 1 ) return 1;

	setvbuf( stdout, NULL, _IONBF, 0 );
	mount( "proc", "/proc", "proc", 0, NULL );
	mount( "sys", "/sys", "sysfs", 0, NULL );
	mount( "dev", "/dev", "devtmpfs", 0, NULL );
	mkdir( "/dev/pts", 0755 );
	mount( "pts", "/dev/pts", "devpts", 0, "ptmxmode=666" );
	WriteTo( "/proc/sys/kernel/printk", "1" );
	if( Exists( "/proc/sys/kernel/yama/ptrace_scope" ) ) WriteTo( "/proc/sys/kernel/yama/ptrace_scope", "0" );
	// typing into your own terminal is off on new kernels. on, so the test shows who stops it
	if( Exists( "/proc/sys/dev/tty/legacy_tiocsti" ) ) WriteTo( "/proc/sys/dev/tty/legacy_tiocsti", "1" );

	int s = socket( AF_INET, SOCK_DGRAM, 0 );
	ifreq lo = { };
	strcpy( lo.ifr_name, "lo" );
	lo.ifr_flags = IFF_UP;
	if( ioctl( s, SIOCSIFFLAGS, &lo ) != 0 ) printf( "no loopback: %s\n", strerror( errno ) );
	close( s );

	utsname u;
	uname( &u );
	version = syscall( 444, NULL, 0, 1 );
	printf( "\nLinux %s, Landlock %d\n", u.release, version );

	if( fork() == 0 ) DNSServer();
	victim = fork();
	if( victim == 0 ) Victim();
	sleep( 1 );

	TestServer( false );
	TestServer( true );
	if( version > 0 ) {
		printf( "\n=== crashes ===\n" );
		TestCrash( "core", false );
		TestCrash( "demos/core", true );
	}

	if( failures == 0 ) printf( "\nVM OK\n" );
	else printf( "\nVM FAILED %d\n", failures );
	sync();
	reboot( RB_AUTOBOOT );
}
