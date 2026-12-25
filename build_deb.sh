#!/usr/bin/env bash
set -euo pipefail

PKG="genius-ssd-lab"
VER="2.0.0"
ARCH="amd64"
ROOT="build_pkg/${PKG}_${VER}_${ARCH}"

rm -rf build_pkg
mkdir -p "$ROOT/DEBIAN"
mkdir -p "$ROOT/usr/bin"
mkdir -p "$ROOT/usr/share/${PKG}/scripts/matrix"
mkdir -p "$ROOT/usr/share/${PKG}/tools"
mkdir -p "$ROOT/usr/share/applications"
mkdir -p "$ROOT/usr/share/icons/hicolor/scalable/apps"
mkdir -p "$ROOT/usr/share/polkit-1/actions"

echo "[1/3] Compiling C core + GTK3 GUI (universal baseline x86-64 for older CPUs like AMD A4)..."
gcc -O2 -Wall -march=x86-64 -mtune=generic -mno-avx -mno-avx2 -mno-fma -mno-bmi -mno-bmi2 \
  -Wa,-mx86-used-note=no \
  core/genius_core.c gui/linux_gtk.c \
  $(pkg-config --cflags --libs gtk+-3.0) -lpthread \
  -o "$ROOT/usr/bin/${PKG}"
if command -v readelf >/dev/null 2>&1; then
  readelf -n "$ROOT/usr/bin/${PKG}" || true
fi

echo "[2/3] Copying 1,134 scripts, battery tools, logo & polkit..."
cp scripts/*.sh "$ROOT/usr/share/${PKG}/scripts/"
cp -r scripts/matrix/* "$ROOT/usr/share/${PKG}/scripts/matrix/" 2>/dev/null || true
find "$ROOT/usr/share/${PKG}/scripts" -name "*.sh" -exec chmod +x {} +
cp tools/* "$ROOT/usr/share/${PKG}/tools/" 2>/dev/null || true
cp assets/genius.svg "$ROOT/usr/share/icons/hicolor/scalable/apps/${PKG}.svg"
cp packaging/linux/genius-ssd-lab.desktop "$ROOT/usr/share/applications/"
cp packaging/linux/com.genius.ssdlab.policy "$ROOT/usr/share/polkit-1/actions/"
cp packaging/linux/DEBIAN/control "$ROOT/DEBIAN/control"
cp packaging/linux/DEBIAN/postinst "$ROOT/DEBIAN/postinst"
chmod 755 "$ROOT/DEBIAN/postinst"

echo "[3/3] Building .deb package..."
dpkg-deb --build "$ROOT" "${PKG}_${VER}_${ARCH}.deb"
echo "DONE: ${PKG}_${VER}_${ARCH}.deb"
