#!/bin/sh
# usage: sh ports/pandory/tests/save_test.sh <test build folder>   (build.sh --test first, e.g. through buttons_test.sh)
SRC=$(cd "$(dirname "$0")/../../.." && pwd)
B=$(cd "$1" && pwd) || exit 1
OUT=$(mktemp -d) || exit 1
MIX=$(find "$B" -name 'libSDL2_mixer*.a' | head -1)
INC=$B/deps/include/SDL2
mkdir "$OUT/SDL2" && cp "$INC/SDL_mixer.h" "$OUT/SDL2/"
g++ -std=c++11 -UNDEBUG -DPANDORY_VERSION='"test"' -I"$SRC/ports/pandory" -I"$OUT" -I"$B/deps/include" $(sdl2-config --cflags) \
    "$SRC/ports/pandory/tests/save_test.cpp" "$SRC/ports/pandory/pandory.cpp" "$MIX" $(sdl2-config --libs) -o "$OUT/save_test" || exit 1
(cd "$OUT" && ./save_test); RC=$?
rm -rf "$OUT"
exit $RC
