#!/bin/sh
# Fetch the pinned dependency sources and lay them out. Usage: sh deps.sh <dir> [--sdk DIR]
set -e
D=$1; shift; SDK=/opt/pandorydx; HOSTSDL=
while [ $# -gt 0 ]; do
    case $1 in
        --sdk) SDK=$2; shift 2 ;;
        --host) HOSTSDL=1; shift ;;  # PC test build: the PC's SDL2 headers
        *) echo "usage: $0 <dir> [--sdk DIR] [--host]" >&2; exit 2 ;;
    esac
done
mkdir -p "$D/dl"
get() { # file sha256 url
    [ -f "$D/dl/$1" ] || curl -fsSL -o "$D/dl/$1" "$3"
    echo "$2  $D/dl/$1" | sha256sum -c --quiet
}
TSF=a3621a19c6504885cd9583e6e26c35bc954fc8ec
get SDL_mixer-2.0.4.tar.gz 5605b6f230717acf6d09549671f7fe03f006700c61a61b86042888f81792e2b3 https://github.com/libsdl-org/SDL_mixer/archive/refs/tags/release-2.0.4.tar.gz
get SDL_ttf-2.0.15.tar.gz 02e887b560faf398cbd60f56ce0a1cbaf96012dd4ddaa455f8307cb4911c86cc https://github.com/libsdl-org/SDL_ttf/archive/refs/tags/release-2.0.15.tar.gz
get SDL2_gfx-1.0.4.tar.gz 63e0e01addedc9df2f85b93a248f06e8a04affa014a835c2ea34bfe34e576262 http://www.ferzkopp.net/Software/SDL2_gfx/SDL2_gfx-1.0.4.tar.gz
get freetype-2.8.1.tar.gz 876711d064a6a1bd74beb18dd37f219af26100f72daaebd2d86cb493d7cd7ec6 https://download.savannah.gnu.org/releases/freetype/freetype-2.8.1.tar.gz
get timgm6mb.tar.gz af8f3a00e416dfb262bcaa904a1c84df04a51b72bbc1313aed012bc754bdf99b http://deb.debian.org/debian/pool/main/t/timgm6mb-soundfont/timgm6mb-soundfont_1.3.orig.tar.gz
get tsf.h 70d55963c98f60ebb81518eaa1f25d46888d5180eb5f5289fd6b74ffc177d197 https://raw.githubusercontent.com/schellingb/TinySoundFont/$TSF/tsf.h
get tml.h 93257db259e0efb2ea2037d7157841bec8cb4a2d7986286e43c8090705326546 https://raw.githubusercontent.com/schellingb/TinySoundFont/$TSF/tml.h
unpack() { rm -rf "$D/$1"; mkdir -p "$D/$1"; tar -xzf "$D/dl/$2" -C "$D/$1" --strip-components=1; }
unpack SDL_mixer SDL_mixer-2.0.4.tar.gz
unpack SDL_ttf SDL_ttf-2.0.15.tar.gz
unpack SDL2_gfx SDL2_gfx-1.0.4.tar.gz
unpack freetype freetype-2.8.1.tar.gz
unpack soundfont timgm6mb.tar.gz
# SDL 2.0.7 headers (the upstream release), SDL_image 2.0.1 header (the device's version)
get SDL2-2.0.7.tar.gz ee35c74c4313e2eda104b14b1b86f7db84a04eeab9430d56e001cea268bf4d5e https://www.libsdl.org/release/SDL2-2.0.7.tar.gz
get SDL_image.h 196f19cc2069bcbb4f94c213781ec5311769bf092c19855dfbe0883e4ed2dbc5 https://raw.githubusercontent.com/libsdl-org/SDL_image/release-2.0.1/SDL_image.h
unpack sdl2 SDL2-2.0.7.tar.gz
rm -rf "$D/include"; mkdir -p "$D/include/SDL2"
if [ -n "$HOSTSDL" ]; then
    cp /usr/include/SDL2/*.h "$D/include/SDL2/"
elif [ -f "$SDK/ports/.cache/inc207/SDL2/SDL_config.h" ]; then
    cp "$SDK"/ports/.cache/inc207/SDL2/*.h "$D/include/SDL2/"
else
    cp "$D"/sdl2/include/*.h "$D/include/SDL2/"
fi
cp "$D/SDL_mixer/SDL_mixer.h" "$D/SDL_ttf/SDL_ttf.h" "$D"/SDL2_gfx/SDL2_*.h "$D/include/SDL2/"
[ -n "$HOSTSDL" ] || cp "$D/dl/SDL_image.h" "$D/include/SDL2/SDL_image.h"
cp "$D/dl/tsf.h" "$D/dl/tml.h" "$D/include/"
