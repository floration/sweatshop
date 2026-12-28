LANDLOCK SANDBOX FOR THE COCAINE DIESEL SERVER
==============================================

The server sandboxes itself when it starts. No systemd, no BPF, no root, nothing to configure.

landlock.patch   git apply landlock.patch, in the game's folder
sv_landlock.cpp  the new file in it, for reading

Release builds on Linux only. It prints "Sandboxed with Landlock v8", or a yellow warning if the
kernel can't do it, and then runs like before.


WHAT THE SERVER CAN STILL DO
  read         its own folder, ~/.local/share/Cocaine Diesel, /etc/hosts, /etc/localtime
               and the folder resolv.conf is in
  write        demos/ and the log
  TCP listen   sv_port
  TCP connect  53 (DNS) and 27950 (the http master server)

WHAT NEEDS WHICH KERNEL
  5.13  files, running programs, looking into other processes
  6.2   truncate()
  6.3   no executable memory (a prctl, not Landlock)
  6.7   TCP
  6.12  signals to other processes, abstract unix sockets
  7.0   covers threads that were already running
  7.1   other unix sockets (this one is not tested)

WHAT IT CAN'T DO, and a syscall filter could
  - UDP to anywhere, raw netlink and other odd sockets
  - running a program straight from memory. That program is in the same sandbox though
  - chmod and the like on files the user owns
  - it doesn't make the kernel itself a smaller target: every syscall can still be made

GOOD TO KNOW
  - Don't run it as root. Any normal user will do:  while ! ./server; do sleep 1; done
  - Core dumps get written by the crashing process, so a plain "core" is blocked now.
    sysctl kernel.core_pattern=demos/core  works.
  - Rotate the log with copytruncate. A new file with the same name isn't the allowed one.


TESTING
check.bat makes the patch and compiles it with the Zig from ../../ggcrop. If obj\autotest exists it
also builds the whole server and boots it in QEMU on Linux 5.15, 6.8, 7.0 and 7.0 with Landlock
off. There it changes maps, serves downloads, records and deletes demos, looks up names after
resolv.conf got replaced, and quits. Then it attacks its surroundings from inside (test\sv_probe.cpp),
with the sandbox and without it, so a blocked attack is known to work otherwise.
