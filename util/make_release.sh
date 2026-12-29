#!/usr/bin/env bash
# Packages the programs in build-*/ (run util/build_all.sh first) into
# releases/anetarcade_v<version>/: one installer per platform, plain archives
# for FreeBSD and macOS, and the source.  A platform without a build is skipped.
# updates/ has the same installers under the names the online updater wants:
# publish those with A-Net Hub Control, which signs them.
set -euo pipefail
cd "$(dirname "$0")/.."
VER="$(sed -n 's/.*ARCADE_VERSION "\(.*\)".*/\1/p' src/version.h)"
REL="$PWD/releases/anetarcade_v$VER"
rm -rf "$REL"
mkdir -p "$REL/updates"
WORK="$(mktemp -d)"
trap 'rm -rf "$WORK"' EXIT

stage() {      # platform, build directory, program, strip: everything but the installer, in $OUT
    OUT="$WORK/$1/ANetArcade-$VER"
    if [ ! -f "$2/$3" ]; then echo "skip $1 (no $2/$3)"; return 1; fi
    mkdir -p "$OUT/docs"
    cp "$2/$3" "$OUT/"
    if [ "$4" != - ]; then "$4" "$OUT/$3"; fi
    cp docs/*.txt "$OUT/docs/"
    cp LICENSE "$OUT/docs/LICENSE.txt"
    cp README.md FILE_ID.DIZ anetarcade.cfg.example install-xtrn.ini "$OUT/"
    printf '%s\n' "$VER" > "$OUT/release.version"
}
readme() {     # what's beside the installer in the zip
    printf 'A-Net Arcade %s\n\n%s\n\nIt asks where to install, and about InterBBS scores and shared chat.\nAn upgrade keeps your settings, players and scores.\nThen see docs/INSTALL.txt in the folder you chose.\n' "$VER" "$1"
}
linux() {
    stage "$1" "$2" anetarcade "$3" || return 0
    mkdir "$OUT/installer"
    cp installer/install-linux.sh "$OUT/installer/"
    python3 - "$1" "$VER" "$OUT/ANetARCADE-UPDATE" <<'PY'
import sys
s = open('updater/ANetARCADE-UPDATE').read()
for a, b in (('__PLATFORM__', sys.argv[1]), ('__VERSION__', sys.argv[2]), ('__PUBLIC_KEY__', open('updater/release-public.pem').read().strip())):
    s = s.replace(a, b)
open(sys.argv[3], 'w').write(s)
PY
    chmod 755 "$OUT/ANetARCADE-UPDATE" "$OUT/anetarcade" "$OUT/installer/install-linux.sh"
    if readelf -l "$OUT/anetarcade" | grep -q INTERP; then echo "$1: the program isn't static"; exit 1; fi
    local setup="$REL/updates/anetarcade-$VER-$1-setup.sh"
    cat > "$setup" <<'SH'
#!/usr/bin/env bash
set -Eeuo pipefail
TMP=$(mktemp -d "${TMPDIR:-/tmp}/anetarcade-setup.XXXXXXXX")
trap 'find "$TMP" -depth -delete' EXIT
LINE=$(awk '/^__ANETARCADE_PAYLOAD__$/ {print NR + 1; exit}' "$0")
tail -n +"$LINE" "$0" | tar -xz -C "$TMP"
bash "$TMP/installer/install-linux.sh" "$@"
exit 0
__ANETARCADE_PAYLOAD__
SH
    tar -C "$OUT" --owner=0 --group=0 -czf - . >> "$setup"
    chmod 755 "$setup"
    mkdir "$WORK/$1/zip"
    cp "$setup" "$WORK/$1/zip/INSTALL-LINUX.sh"
    readme "Extract the zip, then run:  bash INSTALL-LINUX.sh" > "$WORK/$1/zip/README.txt"
    cp FILE_ID.DIZ "$WORK/$1/zip/"
    ( cd "$WORK/$1/zip" && zip -q "$REL/ANetArcade-$VER-$1.zip" * )
    echo "packaged ANetArcade-$VER-$1.zip"
}
windows() {
    stage "$1" "$2" anetarcade.exe "$3" || return 0
    sed -i 's/\r*$/\r/' "$OUT"/docs/*.txt "$OUT/README.md" "$OUT/FILE_ID.DIZ" "$OUT/anetarcade.cfg.example"
    local flags="-O2 -DAPP_VERSION=\"$VER\"" cc=i686-w64-mingw32-gcc setup="$REL/updates/anetarcade-$VER-$1-setup.exe"
    $cc $flags "-DUPDATE_PLATFORM=\"$1\"" -o "$OUT/ANetARCADE-UPDATE.exe" updater/update-win32.c -lwinhttp -ladvapi32 -lcrypt32 -s
    python3 - "$OUT" "$WORK/$1" <<'PY'
import sys, pathlib
out, work = map(pathlib.Path, sys.argv[1:])
paths = open('installer/payload-files.txt').read().split()
have = {p.relative_to(out).as_posix() for p in out.rglob('*') if p.is_file()}
if have != set(paths): sys.exit('payload-files.txt and the release differ: %s' % sorted(have ^ set(paths)))
(work / 'payload.rc').write_text(''.join('%d RCDATA "%s"\n' % (2000 + i, (out / p).as_posix()) for i, p in enumerate(paths)))
(work / 'payload.h').write_text('static const char *paths[]={%s};\nstatic const int preserve[]={%s};\n' % (
    ','.join('"%s"' % p.replace('/', '\\\\') for p in paths), ','.join(str(int('UPDATE' in p and p.endswith('.exe'))) for p in paths)))
PY
    i686-w64-mingw32-windres "$WORK/$1/payload.rc" -O coff -o "$WORK/$1/payload.o"
    $cc $flags -I"$WORK/$1" -mwindows -o "$setup" installer/setup-windows.c "$WORK/$1/payload.o" -luser32 -lgdi32 -s
    mkdir "$WORK/$1/zip"
    cp "$setup" "$WORK/$1/zip/ANetARCADE-SETUP.exe"
    readme "Extract the zip, then run ANetARCADE-SETUP.exe." | sed 's/$/\r/' > "$WORK/$1/zip/README.txt"
    cp FILE_ID.DIZ "$WORK/$1/zip/"
    ( cd "$WORK/$1/zip" && zip -q "$REL/ANetArcade-$VER-$1.zip" * )
    echo "packaged ANetArcade-$VER-$1.zip"
}
# Built and tested by GitHub (.github/workflows/build.yml); they arrive
# stripped, and the macOS one signed.  See docs/BUILDING.md.
plain() {
    stage "$1" "$2" anetarcade - || return 0
    chmod 755 "$OUT/anetarcade"
    tar -C "$WORK/$1" -czf "$REL/ANetArcade-$VER-$1.tar.gz" "ANetArcade-$VER"
    echo "packaged ANetArcade-$VER-$1.tar.gz"
}
linux   linux-x64   build-static  strip
linux   pi-arm64    build-pi      aarch64-linux-gnu-strip
windows windows-x86 build-win32   i686-w64-mingw32-strip
windows windows-x64 build-win     x86_64-w64-mingw32-strip
plain   freebsd-x64 build-freebsd
plain   macos       build-macos

# the source: everything needed to build, nothing private
ln -s "$PWD" "$WORK/anetarcade"
( cd "$WORK" && zip -qr "$REL/ANetArcade-$VER-source.zip" anetarcade \
    -x "anetarcade/build*" "anetarcade/releases/*" "anetarcade/data/*" "anetarcade/hub/*" "anetarcade/old-src/*" "anetarcade/from-pc/*" \
       "anetarcade/ANetArcade-*.zip" "anetarcade/*.cfg" "anetarcade/*.json" "*/.git/*" "*/__pycache__/*" "anetarcade/third_party/OpenDoors/build/*" )
echo "packaged ANetArcade-$VER-source.zip"
