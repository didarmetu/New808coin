#!/usr/bin/env bash

set -euo pipefail

echo "New808coin v5.2.6.11-GA"
echo "Ubuntu 26.04 x86_64 runtime dependency installer"

if [ ! -r /etc/os-release ]; then
    echo "ERROR: Cannot identify operating system."
    exit 1
fi

. /etc/os-release

if [ "${ID:-}" != "ubuntu" ] || \
   [ "${VERSION_ID:-}" != "26.04" ]; then
    echo "ERROR: This installer requires Ubuntu 26.04."
    exit 1
fi

if [ "$(dpkg --print-architecture)" != "amd64" ]; then
    echo "ERROR: This package requires x86_64."
    exit 1
fi

if [ "$(id -u)" -eq 0 ]; then
    SUDO=()
else
    SUDO=(sudo)
fi

PACKAGES=(
    libboost-filesystem1.90.0
    libboost-program-options1.90.0
    libboost-thread1.90.0
    libboost-chrono1.90.0
    libqt5network5t64
    libqt5widgets5t64
    libqt5gui5t64
    libqt5dbus5t64
    libqt5core5t64
    libqrencode4
    libminiupnpc21
    libevent-pthreads-2.1-7t64
    libevent-2.1-7t64
    libzmq5
    ca-certificates
)

"${SUDO[@]}" apt-get update

"${SUDO[@]}" apt-get install -y "${PACKAGES[@]}"

echo
echo "Runtime dependencies installed."
echo "Launch the wallet with ./new808coin-qt"
echo "Bundled OpenSSL 4.1.1 remains unchanged."
