SANDBOX FOR THE COCAINE DIESEL SERVER: LANDLOCK + SECCOMP-BPF
=============================================================

The server sandboxes itself when it starts. No systemd, no root, nothing to configure.
Landlock does everything it can do. A syscall filter (seccomp-bpf) fills the gaps.

sandbox.patch   git apply sandbox.patch, in the game's folder
sv_sandbox.cpp  the new file in it, for reading

Release builds on Linux only. It prints "Sandboxed with Landlock v8 and a syscall filter", or
yellow warnings for the parts the kernel can't do, and then runs like before.


WHO DOES WHAT

Landlock, because only it knows about paths and ports:
  read         its own folder, ~/.local/share/Cocaine Diesel, /etc/hosts, /etc/localtime
               and the folder resolv.conf is in
  write        demos/ and the log
  TCP listen   sv_port
  TCP connect  53 (DNS) and 27950 (the http master server)
  and from 6.12 on no signals and no abstract unix sockets to other processes

The syscall filter, an allow list of about 90 syscalls. Everything else fails with EPERM:
  - no running programs at all: no fork, no exec, not from a file and not from memory
  - no sockets other than IPv4/IPv6 TCP and UDP: no netlink, no unix sockets, no raw sockets
  - no chmod, chown, symlinks, links, truncate, mount, ptrace, bpf, io_uring, namespaces
  - no looking at or changing other processes (kill, process_vm_readv, prlimit)
  - no executable memory that wasn't there at the start (mmap and mprotect with PROT_EXEC,
    personality). From Linux 6.3 on a prctl (MDWE) says the same again
  - ioctl only does what the server uses, so it can't type into the terminal it was
    started in (TIOCSTI). Landlock has no say there, that terminal was open before it
  - threads yes, processes no: clone only with CLONE_THREAD
  - 32 bit syscalls (int 0x80) end the server
  - the kernel is a much smaller target: what isn't on the list can't be reached

What the filter makes up for on kernels and threads where Landlock falls short:
  kernel                 Landlock alone                 with the filter
  no Landlock at all     nothing                        everything in the list above
  before 6.2             truncate() works               blocked
  before 6.3             executable memory works        blocked
  before 6.12            signals, abstract sockets      blocked
  before 7.0             threads that were already      the filter is on every thread
                         running are not covered
  before 7.1             other unix sockets             blocked

WHAT NEITHER CAN DO
  - UDP goes anywhere. That is what a game server does, players come from anywhere
  - without Landlock (before 5.13, or switched off) files and TCP ports are not restricted.
    The server says so in yellow
  - TCP ports need Landlock from 6.7. Before that it can connect and listen anywhere

GOOD TO KNOW
  - Don't run it as root. Any normal user will do:  while ! ./server; do sleep 1; done
  - Core dumps get written by the crashing process, so a plain "core" is blocked now.
    sysctl kernel.core_pattern=demos/core  works.
  - Rotate the log with copytruncate. A new file with the same name isn't the allowed one.
  - A denied syscall fails with EPERM, it doesn't kill the server. So a newer libc that starts
    using a syscall that isn't on the list costs that one call and not the server. The list is
    in SyscallFilter() in sv_sandbox.cpp, for the static musl build the game ships.


TESTING
check.bat makes the patch and compiles it with the Zig from ../../ggcrop. If obj\autotest exists it
also builds the whole server and boots it in QEMU on Linux 5.15, 6.8, 7.0 and 7.0 with Landlock
off. There it changes maps, serves downloads, records and deletes demos, looks up names after
resolv.conf got replaced, and quits. A small strace in the test (test\vm.cpp) writes down every
syscall the server makes while doing that and fails if the filter refused one of them.
Then the server attacks its surroundings from inside (test\sv_probe.cpp), with the sandbox and
without it, so a blocked attack is known to work otherwise. Each attack runs in the main thread, in
a thread started after the sandbox and in one started before it.
