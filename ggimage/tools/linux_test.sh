#!/bin/sh
# Runs the self test of the Linux version inside WSL. build.bat starts it when obj\autotest contains the word linux.
# Nothing gets installed: an X server without a screen and a window manager are unpacked into obj/xvfb.
# $1: address of Ubuntu's package server, because WSL often can't look up names
cd "$(dirname "$0")/.." || exit 1
top=$PWD
[ -x ../ggcrop/obj/ffmpeg/ffmpeg ] && PATH="$(cd ../ggcrop/obj/ffmpeg && pwd):$PATH"
export PATH

echo "== formats"
nice -n 19 timeout 600 obj/ggimage_test_linux "formats speed damage"
echo "exit code $?"
grep -v 'exactly the same, 0 unread' test_results/linux.log

box=$top/obj/xvfb
if [ ! -e "$box/ready" ]; then
  mkdir -p "$box/state/lists/partial" "$box/cache/archives/partial" "$box/debs" "$box/root"
  . /etc/os-release
  echo "deb [signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] http://$1/ubuntu $VERSION_CODENAME main universe" > "$box/sources.list"
  opts="-o Dir::Etc::sourcelist=$box/sources.list -o Dir::Etc::sourceparts=/dev/null -o Dir::State=$box/state -o Dir::State::status=/var/lib/dpkg/status -o Dir::Cache=$box/cache -o Debug::NoLocking=1 -o APT::Sandbox::User=$(id -un)"
  apt-get $opts -qq update
  packages=$(apt-get $opts -s --no-install-recommends install xvfb openbox | awk '/^Inst/ {print $2}')
  echo "unpacking" $packages
  [ -n "$packages" ] && (cd "$box/debs" && apt-get $opts -qq download $packages)
  # not with dpkg -x: tar makes system calls that WSL 1 does not have
  for d in "$box"/debs/*.deb; do
    dpkg-deb --fsys-tarfile "$d" | python3 -I -c "import sys, tarfile; tarfile.open(fileobj=sys.stdin.buffer, mode='r|').extractall(sys.argv[1], filter='data')" "$box/root"
  done
  # it looks for its keyboard compiler in /usr/bin, that has to be ours
  sed 's|/usr/bin|././././|g' "$box/root/usr/bin/Xvfb" > "$box/root/usr/bin/Xvfb_here"
  chmod +x "$box/root/usr/bin/Xvfb_here"
  [ -s "$box/root/usr/bin/Xvfb_here" ] && [ -s "$box/root/usr/bin/openbox" ] && touch "$box/ready"
fi
root=$box/root
xkb=$root/usr/share/X11/xkb
[ -d "$xkb" ] || xkb=/usr/share/X11/xkb
libs=$(find "$root" -name '*.so*' -printf '%h\n' | sort -u | tr '\n' ':')
(cd "$root/usr/bin" && LD_LIBRARY_PATH=$libs exec ./Xvfb_here :78 -screen 0 1600x900x24 -nolisten tcp -xkbdir "$xkb" > "$box/log.txt" 2>&1) &
for i in 1 2 3 4 5 6 7 8 9 10; do [ -e /tmp/.X11-unix/X78 ] && break; sleep 1; done
export DISPLAY=:78

echo "== window, no window manager"
nice -n 19 timeout 120 obj/ggimage_test_linux window
echo "exit code $?"
cat test_results/linux_window.log
echo "== window, openbox"
LD_LIBRARY_PATH=$libs XDG_DATA_DIRS=$root/usr/share XDG_CONFIG_DIRS=$root/etc/xdg "$root/usr/bin/openbox" --config-file "$root/etc/xdg/openbox/rc.xml" > "$box/openbox.txt" 2>&1 &
wm=$!
sleep 3
nice -n 19 timeout 120 obj/ggimage_test_linux window
echo "exit code $?"
cat test_results/linux_window.log

echo "== the program itself, with a stand-in for the folder dialog"
mkdir -p obj/fake obj/odd_linux/empty
printf '#!/bin/sh\necho "$1" >> "$ASKED"\n[ "$1" = --info ] && exit 0\nn=$(grep -c file-selection "$ASKED")\nset -- $ANSWERS\nshift $((n - 1))\n[ -z "$1" ] && exit 1\n[ "$1" = - ] && exit 1\necho "$1"\n' > obj/fake/zenity
chmod +x obj/fake/zenity
export ASKED="$top/obj/fake/asked.txt"
start() { : > "$ASKED"; PATH="$top/obj/fake:$PATH" ANSWERS="$1" timeout 4 ./ggimage_linux; echo "$2: exit code $? after asking $(tr '\n' ' ' < "$ASKED")"; }
start "-" "cancelled (should be 0)"
start "$top/obj/images" "picked images (should be 124, still open)"
start "$top/obj/odd_linux/empty -" "picked an empty folder, then cancelled (should be 0)"
timeout 4 ./ggimage_linux obj/images; echo "folder as argument (should be 124): $?"
timeout 4 ./ggimage_linux obj/images/; echo "with a slash (should be 124): $?"
DISPLAY= timeout 4 ./ggimage_linux obj/images; echo "no X server (should be 1): $?"
kill $wm
pkill -f 'Xvfb_here :78'
tail -3 "$box/openbox.txt"
exit 0
