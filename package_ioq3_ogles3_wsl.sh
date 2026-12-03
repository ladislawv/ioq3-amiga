#!/bin/bash
# Packs the ogles3.library build (build_ioq3_ogles3_wsl.sh) for users:
# build_ogles3/Quake3-GLES3-<version>.lha, holding the drawer Quake3-GLES3/:
#   quake3-gl2, Quake3-GLES3 (a start script), baseq3/*.dll
#   Quake III Arena, Quake III Arena.info  (the launcher and its icon,
#                                          code/amiga-gl2/make_icon.py)
#   libs/ogles3.library, libs/v3dglslc3    (ogles3: library and compiler)
#   shaders/*.v3dp, *.v3ds                 (the renderer's programs, compiled)
#   ReadMe-GLES3.txt, COPYING.txt, licences/
# In Linux or WSL, after the build:
#
#   OGLES3_RELEASE=/path/to/ogles3 SHADERS=/path/to/shaders bash package_ioq3_ogles3_wsl.sh VERSION [dist]
#
# VERSION: the build number in the archive's name (296 was the last
# ogles2.library package, release/Quake3-GLES2-296.lha).
# dist: also copies the package into release/ (with SHA256SUMS), the copy
# kept in the repository for those who clone it. Only when a build is
# released, not for every test build: each copy is another 7 MB in the
# history.
# OGLES3_RELEASE: an unpacked ogles3 user archive (ogles3-<version>.lha from
# github.com/ladislawv/ogles3/releases: Libs/ogles3.library, Libs/v3dglslc3,
# LICENSE, licences/).
# OGLES3_LIB: a different ogles3.library to ship (default: the release's).
# SHADERS: the renderer's compiled programs and shader records (.v3dp,
# .v3ds) for 640x480 and 1920x1080, as ogles3 writes them into OGLES3Cache:
# (in its subdrawers) when the game first runs in a screen mode; they are
# copied flat into shaders/, where ogles3 looks first (PROGDIR:shaders/).
# The renderer has 213 programs with the default settings.
# OUTDIR: the build's output, as given to build_ioq3_ogles3_wsl.sh (default
# build_ogles3/ here; a path without spaces, which the build needs).
# LHA: the lha program (default ~/tools/bin/lha, else lha).
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
VERSION=${1:?give the build number, e.g. 297}
DIST=${2:-}
REL=${OGLES3_RELEASE:?set OGLES3_RELEASE to an unpacked ogles3 user archive}
SH=${SHADERS:?set SHADERS to the drawer of compiled shaders}
LIB=${OGLES3_LIB:-$REL/Libs/ogles3.library}
LHA=${LHA:-$HOME/tools/bin/lha}
[ -x "$LHA" ] || LHA=lha
OUT=${OUTDIR:-$HERE/build_ogles3}
P=$OUT/pkg/Quake3-GLES3
[ -f "$OUT/quake3-gl2" ] || { echo "build first (build_ioq3_ogles3_wsl.sh)"; exit 1; }
[ -f "$LIB" ] && [ -f "$REL/Libs/v3dglslc3" ] && [ -f "$REL/LICENSE" ] || { echo "$REL is not an unpacked ogles3 user archive"; exit 1; }
[ -n "$(find "$SH" -name '*.v3dp' | head -1)" ] || { echo "no .v3dp files in $SH"; exit 1; }

rm -rf "$OUT/pkg"
mkdir -p "$P/baseq3" "$P/libs" "$P/shaders" "$P/licences/ogles3"
cp "$OUT/quake3-gl2" "$P/"
cp "$OUT"/cgame68k.dll "$OUT"/qagame68k.dll "$OUT"/ui68k.dll "$P/baseq3/"
cp "$LIB" "$P/libs/ogles3.library"
cp "$REL/Libs/v3dglslc3" "$P/libs/"
find "$SH" \( -name '*.v3dp' -o -name '*.v3ds' \) -exec cp {} "$P/shaders/" \;
# Texts with Amiga line ends.
sed 's/\r$//' "$HERE/code/amiga-gl2/ReadMe-GLES3.txt" > "$P/ReadMe-GLES3.txt"
sed 's/\r$//' "$HERE/code/amiga-gl2/Quake3-GLES3" > "$P/Quake3-GLES3"
sed 's/\r$//' "$HERE/code/amiga-gl2/Quake III Arena" > "$P/Quake III Arena"
cp "$HERE/code/amiga-gl2/Quake III Arena.info" "$P/"
sed 's/\r$//' "$HERE/COPYING.txt" > "$P/COPYING.txt"
cp "$REL/LICENSE" "$P/licences/ogles3/LICENSE"
cp -r "$REL/licences/." "$P/licences/ogles3/"

(cd "$OUT/pkg" && rm -f "../Quake3-GLES3-$VERSION.lha" && $LHA -ao5q "../Quake3-GLES3-$VERSION.lha" Quake3-GLES3)
ls -l "$OUT/Quake3-GLES3-$VERSION.lha"
(cd "$OUT" && sha256sum "Quake3-GLES3-$VERSION.lha")
echo "$(ls "$P/shaders" | wc -l) files in shaders/"
if [ "$DIST" = dist ]; then
    mkdir -p "$HERE/release"
    rm -f "$HERE"/release/Quake3-GLES2-*.lha "$HERE"/release/Quake3-GLES3-*.lha
    cp "$OUT/Quake3-GLES3-$VERSION.lha" "$HERE/release/"
    (cd "$HERE/release" && sha256sum Quake3-GLES3-*.lha > SHA256SUMS)
    echo "copied to $HERE/release"
fi
