#!/bin/sh
# Build and package. Usage: sh ports/pandory/package.sh [--sdk DIR] [--out DIR] [--pgo CLAW.REZ]
# --pgo builds with a profile recorded from your own game data (pgo.sh; about half an hour).
set -e
SDK=/opt/pandorydx; OUT=; REZ=
SRC=$(cd "$(dirname "$0")/../.." && pwd)
while [ $# -gt 0 ]; do
	case $1 in
		--sdk) SDK=$2; shift 2 ;;
		--out) OUT=$2; shift 2 ;;
		--pgo) REZ=$2; shift 2 ;;
		*) echo "usage: $0 [--sdk DIR] [--out DIR] [--pgo CLAW.REZ]" >&2; exit 2 ;;
	esac
done
OUT=${OUT:-$SRC/build/dist}
B=$SRC/build/pandory
if [ -n "$REZ" ]; then
	sh "$SRC/ports/pandory/pgo.sh" --sdk "$SDK" --out "$B" --rez "$REZ"
else
	sh "$SRC/ports/pandory/build.sh" --sdk "$SDK" --out "$B"
fi
S=$(mktemp -d)
G=$S/openclaw/pandory/openclaw
mkdir -p "$G/licenses" "$G/libs" "$S/openclaw/roms_pandory/scripts" "$OUT"
OUT=$(cd "$OUT" && pwd)
cp "$B/openclaw" "$G/openclaw"
"$SDK/existing_toolchain_gcc_6.3.1_linaro/bin/arm-linux-gnueabihf-strip" "$G/openclaw"
cp "$SRC/Build_Release/ASSETS.ZIP" "$SRC/Build_Release/clacon.ttf" "$SRC/Build_Release/console02.tga" "$G/"
cp -r "$SRC/Build_Release/ASSETS" "$G/ASSETS"
cp "$SRC/ports/pandory/config/config.xml" "$G/config.xml"
cp "$SRC/ports/pandory/config/SAVES.XML" "$G/SAVES.XML.default"
cp "$B/deps/soundfont/TimGM6mb.sf2" "$G/music.sf2"
cp "$SRC/ports/pandory/README.txt" "$G/"
cp "$SRC/LICENSE.txt" "$G/"
cp "$B/deps/SDL_mixer/COPYING.txt" "$G/licenses/SDL_mixer.txt"
cp "$B/deps/SDL_ttf/COPYING.txt" "$G/licenses/SDL_ttf.txt"
sed -n '1,30p' "$B/deps/SDL2_gfx/SDL2_gfxPrimitives.h" > "$G/licenses/SDL2_gfx.txt"
cp "$SRC/ports/pandory/licenses/"*.txt "$G/licenses/"
# the Pandora Box DX 1.1 (board K6216) has no SDL2_image
cp "$SDK/libraries_from_pandoradx/libSDL2_image-2.0.so.0.0.1" "$G/libs/libSDL2_image-2.0.so.0"
sed -n '20,45p' "$B/deps/include/tsf.h" > "$G/licenses/TinySoundFont.txt"
cp "$SRC/ports/pandory/openclaw.sh" "$S/openclaw/roms_pandory/scripts/"
chmod 755 "$G/openclaw" "$S/openclaw/roms_pandory/scripts/openclaw.sh"
rm -f "$OUT/openclaw.zip"
(cd "$S" && zip -r -X -q "$OUT/openclaw.zip" openclaw)
rm -r "$S"
cp "$B/openclaw" "$OUT/openclaw.unstripped"
echo "package: $OUT/openclaw.zip"
