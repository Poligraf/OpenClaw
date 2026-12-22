#!/bin/sh
# Every cabinet button through the real game on the PC.
# usage: sh ports/pandory/tests/buttons_test.sh <path to your CLAW.REZ> [work dir]
set -e
SRC=$(cd "$(dirname "$0")/../../.." && pwd)
REZ=$(realpath "$1")
WORK=${2:-$SRC/build/pandory-test}
g++ -std=c++11 -Wall -o /tmp/pdx_keys_test.$$ "$SRC/ports/pandory/tests/keys_test.cpp"
/tmp/pdx_keys_test.$$
rm -f /tmp/pdx_keys_test.$$
sh "$SRC/ports/pandory/build.sh" --test --out "$WORK"
RUN="$WORK/run"
mkdir -p "$RUN"
ln -sfn "$REZ" "$RUN/CLAW.REZ"
cp "$SRC/Build_Release/ASSETS.ZIP" "$SRC/Build_Release/clacon.ttf" "$SRC/Build_Release/console02.tga" \
   "$SRC/ports/pandory/config/config.xml" "$RUN/"
cp "$SRC/ports/pandory/config/SAVES.XML" "$RUN/SAVES.XML"
cp "$WORK/deps/soundfont/TimGM6mb.sf2" "$RUN/music.sf2"
python3 -I "$SRC/ports/pandory/tests/check_buttons.py" "$WORK/openclaw" "$RUN"
