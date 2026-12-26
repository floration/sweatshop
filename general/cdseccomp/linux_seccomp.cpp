// Seccomp filter for the Cocaine Diesel dedicated server (x86_64, static musl release build).
//
// Goes in source/server/platform/linux_seccomp.cpp. In server.cpp, declare
//     void InstallSeccompFilter();
// and call it first thing in main, under the same #if as the hang detector:
//     #if PUBLIC_BUILD && PLATFORM_LINUX
//     	InstallSeccompFilter();
//     #endif
// It has to run before any thread exists, so that every thread inherits it. Release builds
// only: Tracy starts its own threads before main and needs a lot more than this.
//
// The list comes from reading the source, it has NOT been run. Start with CD_SECCOMP=log in
// the environment: nothing gets blocked, and the kernel logs what would have been
// (journalctl -k | grep SECCOMP, or the audit log). When that stays quiet through map changes,
// demo recording, demo and map downloads, the daily master server lookup, a crash and a clean
// quit, drop the variable. A blocked call then kills the server with SIGSYS and a core dump.

#include "qcommon/platform.h"

#if PLATFORM_LINUX

#include "qcommon/base.h"

#include <errno.h>
#include <sched.h>
#include <stddef.h>
#include <stdlib.h>
#include <sys/mman.h>
#include <sys/prctl.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <linux/audit.h>
#include <linux/filter.h>
#include <linux/seccomp.h>

#if !defined( __x86_64__ )
#error "the syscall list is for x86_64"
#endif

// the low half of a syscall argument, which is where all the flags we look at are
#define LOAD_ARG( n ) BPF_STMT( BPF_LD | BPF_W | BPF_ABS, offsetof( seccomp_data, args ) + ( n ) * 8 )
#define RETURN( action ) BPF_STMT( BPF_RET | BPF_K, action )
#define ALLOW( name ) \
	BPF_JUMP( BPF_JMP | BPF_JEQ | BPF_K, SYS_##name, 0, 1 ), \
	RETURN( SECCOMP_RET_ALLOW )

// memory may never be executable, so injected code has nowhere to run
#define ALLOW_IF_NOT_EXEC( name ) \
	BPF_JUMP( BPF_JMP | BPF_JEQ | BPF_K, SYS_##name, 0, 4 ), \
	LOAD_ARG( 2 ), \
	BPF_JUMP( BPF_JMP | BPF_JSET | BPF_K, PROT_EXEC, 1, 0 ), \
	RETURN( SECCOMP_RET_ALLOW ), \
	RETURN( deny )

void InstallSeccompFilter() {
	const char * mode = getenv( "CD_SECCOMP" );
	bool only_log = mode != NULL && strcmp( mode, "log" ) == 0;
	u32 deny = only_log ? SECCOMP_RET_LOG : SECCOMP_RET_KILL_PROCESS;

	sock_filter filter[] = {
		// syscall numbers mean something else on other ABIs, so refuse 32 bit and x32 outright
		BPF_STMT( BPF_LD | BPF_W | BPF_ABS, offsetof( seccomp_data, arch ) ),
		BPF_JUMP( BPF_JMP | BPF_JEQ | BPF_K, AUDIT_ARCH_X86_64, 1, 0 ),
		RETURN( SECCOMP_RET_KILL_PROCESS ),
		BPF_STMT( BPF_LD | BPF_W | BPF_ABS, offsetof( seccomp_data, nr ) ),
		BPF_JUMP( BPF_JMP | BPF_JGE | BPF_K, 0x40000000, 0, 1 ),
		RETURN( SECCOMP_RET_KILL_PROCESS ),

		// every frame, so first
		ALLOW( poll ),
		ALLOW( select ),
		ALLOW( recvfrom ),
		ALLOW( sendto ),
		ALLOW( clock_gettime ),
		ALLOW( futex ),

		// files: maps, configs, demos, the log, /etc/localtime, /etc/resolv.conf
		ALLOW( read ),
		ALLOW( readv ),
		ALLOW( write ),
		ALLOW( writev ),
		ALLOW( open ),
		ALLOW( close ),
		ALLOW( lseek ),
		ALLOW( fstat ),
		ALLOW( newfstatat ),
		ALLOW( fcntl ),
		ALLOW( ioctl ),
		ALLOW( getdents64 ),
		ALLOW( mkdir ),
		ALLOW( unlink ),
		ALLOW( readlink ),

		// sockets. connect, getsockname, sendmsg and recvmsg are only for getaddrinfo
		ALLOW( bind ),
		ALLOW( listen ),
		ALLOW( accept ),
		ALLOW( setsockopt ),
		ALLOW( connect ),
		ALLOW( getsockname ),
		ALLOW( sendmsg ),
		ALLOW( recvmsg ),

		// memory
		ALLOW( brk ),
		ALLOW( munmap ),
		ALLOW( mremap ),
		ALLOW( madvise ),

		// threads, time, random, signals, dying
		ALLOW( set_robust_list ),
		ALLOW( set_tid_address ),
		ALLOW( gettid ),
		ALLOW( sched_yield ),
		ALLOW( nanosleep ),
		ALLOW( clock_nanosleep ),
		ALLOW( restart_syscall ),
		ALLOW( getrandom ),
		ALLOW( rt_sigaction ),
		ALLOW( rt_sigprocmask ),
		ALLOW( rt_sigreturn ),
		ALLOW( tkill ),
		ALLOW( exit ),
		ALLOW( exit_group ),

		ALLOW_IF_NOT_EXEC( mmap ),
		ALLOW_IF_NOT_EXEC( mprotect ),

		// new threads yes, new processes no
		BPF_JUMP( BPF_JMP | BPF_JEQ | BPF_K, SYS_clone, 0, 4 ),
		LOAD_ARG( 0 ),
		BPF_JUMP( BPF_JMP | BPF_JSET | BPF_K, CLONE_THREAD, 0, 1 ),
		RETURN( SECCOMP_RET_ALLOW ),
		RETURN( deny ),

		// internet sockets only: no unix sockets to other services, no netlink
		BPF_JUMP( BPF_JMP | BPF_JEQ | BPF_K, SYS_socket, 0, 5 ),
		LOAD_ARG( 0 ),
		BPF_JUMP( BPF_JMP | BPF_JEQ | BPF_K, AF_INET, 1, 0 ),
		BPF_JUMP( BPF_JMP | BPF_JEQ | BPF_K, AF_INET6, 0, 1 ),
		RETURN( SECCOMP_RET_ALLOW ),
		RETURN( deny ),

		// no execve, fork, ptrace, io_uring, bpf, chmod, rename, kill, ...
		RETURN( deny ),
	};

	sock_fprog program = { };
	program.len = ARRAY_COUNT( filter );
	program.filter = filter;

	// without this only root may install a filter
	if( prctl( PR_SET_NO_NEW_PRIVS, 1, 0, 0, 0 ) != 0 ) {
		FatalErrno( "PR_SET_NO_NEW_PRIVS" );
	}

	if( prctl( PR_SET_SECCOMP, SECCOMP_MODE_FILTER, &program, 0, 0 ) != 0 ) {
		FatalErrno( "PR_SET_SECCOMP" );
	}

	if( only_log ) {
		printf( "Seccomp is only logging, nothing is blocked\n" );
	}
}

#endif // #if PLATFORM_LINUX
