#!/bin/sh
# Runs the self test of the Linux version inside WSL. build.bat starts it when obj\autotest_linux exists.
# Nothing gets installed: ffmpeg and an X server without a screen are unpacked into obj/.
cd "$(dirname "$0")/.." || exit 1
top=$PWD
if [ ! -x obj/ffmpeg/ffmpeg ]; then
  (cd obj/ffmpeg && tar xf ffmpeg.tar.xz --strip-components=2 --wildcards '*/bin/ffmpeg') || exit 1
fi
export PATH="$top/obj/ffmpeg:$PATH"

if [ "$(head -c 1 obj/autotest_linux)" != x ]; then
  nice -n 19 timeout 1500 obj/ggcrop_test_linux
  echo "exit code $?"
  cat test_results/test.log
fi

# the window, on Xvfb
if [ ! -s obj/xvfb/root/usr/bin/Xvfb_here ]; then
  mkdir -p obj/xvfb/state/lists/partial obj/xvfb/cache/archives/partial obj/xvfb/debs obj/xvfb/root
  . /etc/os-release
  echo "deb [signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] http://$1/ubuntu $VERSION_CODENAME main universe" > obj/xvfb/sources.list
  opts="-o Dir::Etc::sourcelist=$top/obj/xvfb/sources.list -o Dir::Etc::sourceparts=/dev/null -o Dir::State=$top/obj/xvfb/state -o Dir::State::status=/var/lib/dpkg/status -o Dir::Cache=$top/obj/xvfb/cache -o Debug::NoLocking=1 -o APT::Sandbox::User=$(id -un)"
  apt-get $opts -qq update
  packages=$(apt-get $opts -s --no-install-recommends install xvfb | awk '/^Inst/ {print $2}')
  echo "unpacking $packages"
  [ -n "$packages" ] && (cd obj/xvfb/debs && apt-get $opts -qq download $packages)
  # not with dpkg -x: tar makes system calls that WSL 1 does not have
  for d in obj/xvfb/debs/*.deb; do
    dpkg-deb --fsys-tarfile "$d" | python3 -I -c "import sys, tarfile; tarfile.open(fileobj=sys.stdin.buffer, mode='r|').extractall(sys.argv[1], filter='data')" obj/xvfb/root
  done
  # it looks for its keyboard compiler in /usr/bin, that has to be ours
  sed 's|/usr/bin|././././|g' obj/xvfb/root/usr/bin/Xvfb > obj/xvfb/root/usr/bin/Xvfb_here
  chmod +x obj/xvfb/root/usr/bin/Xvfb_here
fi
root=$top/obj/xvfb/root
xkb=$root/usr/share/X11/xkb
[ -d "$xkb" ] || xkb=/usr/share/X11/xkb
libs=$(find "$root" -name '*.so*' -printf '%h\n' | sort -u | tr '\n' ':')
(cd "$root/usr/bin" && LD_LIBRARY_PATH=$libs exec ./Xvfb_here :77 -screen 0 1600x900x24 -nolisten tcp -xkbdir "$xkb" > "$top/obj/xvfb/log.txt" 2>&1) &
for i in 1 2 3 4 5 6 7 8 9 10; do [ -e /tmp/.X11-unix/X77 ] && break; sleep 1; done
# stands in for the sound system: takes sound as fast as it would play, and keeps it
mkdir -p obj/fake
printf '#!/bin/sh\nexec ffmpeg -v error -re -f s16le -ar 48000 -ac 2 -probesize 32 -i pipe:0 -f s16le -y test_results/heard.pcm\n' > obj/fake/pacat
chmod +x obj/fake/pacat
export PATH="$top/obj/fake:$PATH"
DISPLAY=:77 nice -n 19 timeout 120 obj/ggcrop_test_linux window
echo "exit code $?"
cat test_results/xwindow.log
tail -5 obj/xvfb/log.txt
pkill -f 'Xvfb_here :77'
