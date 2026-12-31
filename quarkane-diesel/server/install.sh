#!/bin/sh
# Installs or updates a quarkane-diesel server on Ubuntu/Debian. Run as root:
#   sh install.sh [--port N] [--name S] [--bots N] [--mode M] [--map M]
# Uses quarkane-diesel_prebuilt.exe and cf.raw.gz next to this script, or the exe one folder up.
# Run it again with other options to change them. Only touches its own service, user and folders.
set -eu
[ "$(id -u)" = 0 ] || { echo "run as root"; exit 1; }
here=$(cd "$(dirname "$0")" && pwd)
exe=$here/quarkane-diesel_prebuilt.exe
[ -f "$exe" ] || exe=$here/../quarkane-diesel_prebuilt.exe
[ -f "$exe" ] && [ -f "$here/cf.raw.gz" ] || { echo "quarkane-diesel_prebuilt.exe or cf.raw.gz missing"; exit 1; }
port=27977; prev=; args=
for a in "$@"; do
  [ "$prev" = --port ] && port=$a
  prev=$a
  case $a in *[!A-Za-z0-9\ ._:\[\]-]*) echo "bad character in: $a"; exit 1;; esac
  args="$args \"$a\""
done
W=/usr/lib/wine/wine64
if [ ! -x $W ]; then
  # list mode: never let needrestart restart other services
  export DEBIAN_FRONTEND=noninteractive NEEDRESTART_MODE=l NEEDRESTART_SUSPEND=1
  apt-get update -q
  apt-get install -y -q --no-upgrade --no-remove --no-install-recommends wine64
fi
id quarkane >/dev/null 2>&1 || useradd --system --home-dir /var/lib/quarkane --shell /usr/sbin/nologin quarkane
u=$(id -u quarkane)
install -d -m755 /opt/quarkane
install -d -o quarkane -g quarkane -m750 /var/lib/quarkane
systemctl stop quarkane 2>/dev/null || true
install -m644 "$exe" /opt/quarkane/quarkane-diesel.exe
gzip -dc "$here/cf.raw.gz" > /opt/quarkane/cf.raw
ln -sfn /opt/quarkane/cf.raw /var/lib/quarkane/cf.raw
cat > /etc/systemd/system/quarkane.service <<U
[Unit]
Description=quarkane-diesel game server
After=network-online.target
Wants=network-online.target

[Service]
User=quarkane
WorkingDirectory=/var/lib/quarkane
Environment=HOME=/var/lib/quarkane WINEPREFIX=/var/lib/quarkane/wine WINEDEBUG=-all "WINEDLLOVERRIDES=mscoree,mshtml,winemenubuilder.exe="
# wine aborts at start without this folder
ExecStartPre=+/usr/bin/install -d -o quarkane -g quarkane -m700 /run/user/$u
ExecStart=$W /opt/quarkane/quarkane-diesel.exe --server$args
Restart=always
RestartSec=5
KillMode=control-group
TimeoutStopSec=10
Nice=5
CPUQuota=100%
MemoryMax=700M
TasksMax=200
NoNewPrivileges=yes
ProtectSystem=strict
ReadWritePaths=/var/lib/quarkane -/run/user/$u
InaccessiblePaths=/home /root
PrivateTmp=yes
PrivateDevices=yes
ProtectKernelTunables=yes
ProtectKernelModules=yes
ProtectControlGroups=yes
CapabilityBoundingSet=
RestrictAddressFamilies=AF_UNIX AF_INET AF_INET6 AF_NETLINK

[Install]
WantedBy=multi-user.target
U
if command -v ufw >/dev/null && ufw status | grep -q '^Status: active'; then ufw allow "$port/udp"; fi
systemctl daemon-reload
systemctl enable quarkane
systemctl restart quarkane
sleep 12
systemctl --no-pager --lines=15 status quarkane
