#!/bin/bash
# Builds Quake III Arena for AmigaOS 3 (68k) with ioquake3's renderergl2 on
# ogles3.library (OpenGL ES 3.1 for the PiStorm, github.com/ladislawv/ogles3):
# build_ogles3/quake3-gl2 and the game modules. This is the build the package
# is made from (package_ioq3_ogles3_wsl.sh). It runs build_ioq3_ogles2_wsl.sh
# (the same sources) against ogles3's SDK. In Linux or WSL:
#
#   OGLES3_SDK=/path/to/SDK bash build_ioq3_ogles3_wsl.sh
#
# OGLES3_SDK: the SDK/ drawer of ogles3-<version>-sdk.lha or .zip (include/
# with libraries/ogles3.h and ogles2_dispatch.h, lib/libogles3.a), or an
# ogles3 build tree's release/ogles3/SDK. The renderer's glue and glimp use
# ogles2's names; ogles3's SDK keeps ogles2's dispatch table layout and,
# in libraries/ogles3.h, the OGLES2_ tag names, so a small shim SDK in
# build_ogles3/sdk-shim maps the rest: <libraries/ogles2.h> includes
# <libraries/ogles3.h>, libogles2.a is libogles3.a, and OGLES2Open,
# OGLES2Close, OGLES2Dispatch and OGLES2CurrentContext are defined to
# ogles3's. AMIGA_OGLES3 makes the glimp's messages name ogles3.library.
# The renderer asks for no version and gets an OpenGL ES 3.1 context, in
# which its GLSL ES 1.00 programs run.
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
SDK3=${OGLES3_SDK:?set OGLES3_SDK to the ogles3 SDK drawer (include/, lib/libogles3.a)}
[ -f "$SDK3/lib/libogles3.a" ] && [ -f "$SDK3/include/libraries/ogles3.h" ] &&
    [ -f "$SDK3/include/libraries/ogles2_dispatch.h" ] ||
    { echo "$SDK3 is not the ogles3 SDK (lib/libogles3.a, include/libraries/ogles3.h, ogles2_dispatch.h)"; exit 1; }
OUT=${OUTDIR:-$HERE/build_ogles3}
SHIM=$OUT/sdk-shim
rm -rf "$SHIM"
mkdir -p "$SHIM/include" "$SHIM/lib"
cp -r "$SDK3/include/." "$SHIM/include/"
echo '#include <libraries/ogles3.h>' > "$SHIM/include/libraries/ogles2.h"
cp "$SDK3/lib/libogles3.a" "$SHIM/lib/libogles2.a"
OGLES2_SDK=$SHIM OUTDIR=$OUT \
EXTRA_CFLAGS="-DAMIGA_OGLES3 -DOGLES2Open=OGLES3Open -DOGLES2Close=OGLES3Close -DOGLES2Dispatch=OGLES3Dispatch \
-DOGLES2CurrentContext=OGLES3CurrentContext" \
    bash "$HERE/build_ioq3_ogles2_wsl.sh"
