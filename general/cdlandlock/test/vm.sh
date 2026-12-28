#!/bin/sh
# Boots the test disk with four real kernels: Landlock 1, 4 and 8, and one with it switched off.
# Runs in WSL. Nothing gets installed: QEMU and the kernels come from Ubuntu's signed package
# archive and are unpacked into obj/. $1 is the archive's address, WSL often can't look up names.
cd "$(dirname "$0")/.." || exit 1
top=$PWD
. /etc/os-release

# fetches the packages printed by "$3" from release $2 into obj/vm/$1/debs
apt() {
  dir=$top/obj/vm/$1
  mkdir -p "$dir/lists/partial" "$dir/cache/archives/partial" "$dir/debs"
  echo "deb [signed-by=/usr/share/keyrings/ubuntu-archive-keyring.gpg] http://$ip/ubuntu $2 main universe" > "$dir/sources.list"
  opts="-o Dir::Etc::sourcelist=$dir/sources.list -o Dir::Etc::sourceparts=/dev/null -o Dir::State=$dir -o Dir::State::status=$3 -o Dir::Cache=$dir/cache -o Debug::NoLocking=1 -o APT::Sandbox::User=$(id -un)"
  apt-get $opts -qq update
}
ip=$1

unpack() { # deb, folder, only names starting with
  dpkg-deb --fsys-tarfile "$1" | python3 -I -c "
import sys, tarfile
t = tarfile.open(fileobj=sys.stdin.buffer, mode='r|')
for m in t:
    if m.name.startswith(sys.argv[2]): t.extract(m, sys.argv[1], filter='data')" "$2" "$3"
}

if [ ! -e obj/vm/qemu/done ]; then
  apt qemu "$VERSION_CODENAME" /var/lib/dpkg/status
  packages=$(apt-get $opts -s --no-install-recommends install qemu-system-x86 | awk '/^Inst/ {print $2}')
  echo "getting $packages"
  (cd "$dir/debs" && apt-get $opts -qq download $packages) || exit 1
  mkdir -p "$dir/root"
  for d in "$dir"/debs/*.deb; do unpack "$d" "$dir/root" . || exit 1; done
  touch "$dir/done"
fi
for release in jammy noble resolute; do
  [ -s "obj/vm/$release/vmlinuz" ] && continue
  : > obj/vm/empty
  apt $release $release "$top/obj/vm/empty"
  image=$(apt-cache $opts depends linux-image-virtual | awk '/Depends: linux-image-[0-9]/ {print $2; exit}')
  echo "getting $image"
  (cd "$dir/debs" && apt-get $opts -qq download "$image") || exit 1
  mkdir -p "$dir/root"
  unpack "$(ls "$dir"/debs/linux-image-*.deb | head -1)" "$dir/root" ./boot/vmlinuz || exit 1
  cp "$dir"/root/boot/vmlinuz-* "$dir/vmlinuz" || exit 1
done

root=$top/obj/vm/qemu/root
libs=$(find "$root" -name '*.so*' -printf '%h\n' | sort -u | tr '\n' ':')
export QEMU_MODULE_DIR=$(dirname "$(find "$root" -name 'accel-tcg-x86_64.so' | head -1)" 2>/dev/null)
boot() { # kernel, extra command line
  LD_LIBRARY_PATH=$libs nice -n 19 timeout 900 "$root/usr/bin/qemu-system-x86_64" -L "$root/usr/share/qemu" -L "$root/usr/share/seabios" \
    -M pc -accel tcg -cpu max -smp 2 -m 1024 -nodefaults -no-user-config -display none -serial stdio -no-reboot \
    -kernel "obj/vm/$1/vmlinuz" -initrd obj/disk.cpio -append "console=ttyS0 quiet panic=-1 $2" < /dev/null 2>&1 | tr -d '\r' | tee "obj/vm/$3.log"
}
check() {
  boot "$1" "$2" "$3" > /dev/null
  grep -h '^Linux\|FAIL\|^VM' "obj/vm/$3.log"
  grep -q '^VM OK' "obj/vm/$3.log" || exit 1
}
check jammy "" landlock1
check noble "" landlock4
check resolute "" landlock8
check resolute "lsm=yama" off
echo "landlock: all VM tests ok"
