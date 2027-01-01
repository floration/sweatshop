#!/bin/bash
# Puts a MOLES Archipelago server on a Linux VPS (Ubuntu or Debian, 64 bit Intel/AMD). Run it as root:
#   bash install.sh                                the maps take turns, 20 kills to win, 3 bots
#   bash install.sh --map 2 --kills 30 --bots 7    the settings are explained at the top of src/server.h
# Run it again after every new version of the game, or to change the settings.
# Remove it all:  systemctl disable --now moles; rm -r /opt/moles /etc/systemd/system/moles.service; userdel moles
set -euo pipefail
URL=https://raw.githubusercontent.com/floration/sweatshop/main/moles/moles_prebuilt.exe
DIR=/opt/moles

if [ "$(id -u)" != 0 ]; then echo "Please run this as root (sudo)."; exit 1; fi
if [ "$(uname -m)" != x86_64 ]; then echo "This needs a 64 bit Intel/AMD server, this one is $(uname -m)."; exit 1; fi
if ! command -v apt-get >/dev/null; then echo "This script knows Ubuntu and Debian only."; exit 1; fi

# Only letters, digits and a few signs: the settings end up in the service file
for a in "$@"; do if [[ ! "$a" =~ ^[A-Za-z0-9_.-]+$ ]]; then echo "Can't use this setting: $a"; exit 1; fi; done
PORT=47620; prev=""
for a in "$@"; do if [ "$prev" = --port ]; then PORT="$a"; fi; prev="$a"; done
if [[ ! "$PORT" =~ ^[0-9]+$ ]]; then echo "The port has to be a number."; exit 1; fi

# The game is a Windows program. Wine runs it, without any window
findwine() { for w in wine64 /usr/lib/wine/wine64 wine; do if command -v "$w" >/dev/null; then command -v "$w"; return; fi; done; }
WINE=$(findwine || true)
if [ -z "$WINE" ]; then
  apt-get update
  DEBIAN_FRONTEND=noninteractive apt-get install -y --no-install-recommends wine wine64 curl ca-certificates
  WINE=$(findwine || true)
fi
if [ -z "$WINE" ]; then echo "Wine could not be installed."; exit 1; fi
if ! command -v curl >/dev/null; then apt-get update; apt-get install -y curl ca-certificates; fi

# A user of its own that can't log in and owns nothing but this folder
id moles >/dev/null 2>&1 || useradd --system --home-dir "$DIR" --shell /usr/sbin/nologin moles
mkdir -p "$DIR/data"
curl -fsSL "$URL" -o "$DIR/moles.exe.new"
chmod 644 "$DIR/moles.exe.new"
mv "$DIR/moles.exe.new" "$DIR/moles.exe"
chown moles: "$DIR/data"
RUN=/run/user/$(id -u moles)

cat > /etc/systemd/system/moles.service <<EOF
[Unit]
Description=MOLES Archipelago server
After=network-online.target
Wants=network-online.target

[Service]
User=moles
WorkingDirectory=$DIR/data
# services.exe and the four programs it starts are for devices and drivers. Nothing here needs them, and they take 45 MB
Environment=HOME=$DIR/data WINEPREFIX=$DIR/data/wine WINEDEBUG=-all "WINEDLLOVERRIDES=mscoree=;mshtml=;winemenubuilder.exe=;services.exe="
# Wine stops at the start without this folder
ExecStartPre=+/usr/bin/install -d -o moles -g moles -m700 $RUN
ExecStart=$WINE $DIR/moles.exe --server $*
Restart=always
RestartSec=5
TimeoutStopSec=10
# It must not get in the way of whatever else runs here
Nice=5
CPUQuota=100%
MemoryMax=600M
TasksMax=200
NoNewPrivileges=true
ProtectSystem=strict
ReadWritePaths=$DIR/data -$RUN
InaccessiblePaths=/root
PrivateTmp=true
PrivateDevices=true
ProtectKernelTunables=true
ProtectKernelModules=true
ProtectControlGroups=true
CapabilityBoundingSet=
RestrictAddressFamilies=AF_UNIX AF_INET AF_INET6 AF_NETLINK

[Install]
WantedBy=multi-user.target
EOF
systemctl daemon-reload
systemctl enable moles >/dev/null 2>&1
systemctl restart moles

if command -v ufw >/dev/null && ufw status | grep -q "Status: active"; then ufw allow "$PORT/udp"; fi

echo "Starting. The first time takes a minute."
LOG="$DIR/data/moles_server.log"
for _ in $(seq 90); do
  sleep 1
  if [ -n "$(find "$LOG" -newer /etc/systemd/system/moles.service 2>/dev/null)" ] && grep -q "Server is up" "$LOG"; then
    echo; cat "$LOG"; echo
    echo "It runs, and starts again by itself after a reboot. Join with this VPS's address$([ "$PORT" = 47620 ] || echo " and :$PORT")."
    echo "If nobody gets in, open UDP port $PORT in the control panel of the VPS provider."
    exit 0
  fi
done
echo "It did not come up. What it said:"; journalctl -u moles -n 30 --no-pager; exit 1
