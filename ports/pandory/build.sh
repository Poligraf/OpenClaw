#!/bin/sh
# Cross-build OpenClaw for the Pandory DX. Usage: sh ports/pandory/build.sh [--sdk DIR] [--out DIR] [--test]
# --test builds the PC test program instead (tests/buttons_test.sh uses it).
# --pgo train|use: the two stages of pgo.sh (train = instrumented ARM build with scripted keys).
set -e
SDK=/opt/pandorydx; OUT=; TEST=; PGO=
SRC=$(cd "$(dirname "$0")/../.." && pwd)
while [ $# -gt 0 ]; do
	case $1 in
		--sdk) SDK=$2; shift 2 ;;
		--out) OUT=$2; shift 2 ;;
		--test) TEST=1; shift ;;
		--pgo) PGO=$2; shift 2 ;;
		*) echo "usage: $0 [--sdk DIR] [--out DIR] [--test] [--pgo train|use]" >&2; exit 2 ;;
	esac
done
VERSION=$(git -C "$SRC" describe --always --dirty 2>/dev/null || echo release)
LAUNCHER=
# always passed: CMake keeps the last value in the build folder
LAUNCHER="-DCMAKE_C_COMPILER_LAUNCHER= -DCMAKE_CXX_COMPILER_LAUNCHER="
[ -z "$PGO" ] && command -v ccache >/dev/null 2>&1 && LAUNCHER="-DCMAKE_C_COMPILER_LAUNCHER=ccache -DCMAKE_CXX_COMPILER_LAUNCHER=ccache"
OPT="-O3 -DNDEBUG"; TESTHOOKS=OFF
case $PGO in
	train) OPT="$OPT -fprofile-generate"; TESTHOOKS=ON ;;
	# the few functions with test hooks differ from the training build: they get no profile, not an error
	use) OPT="$OPT -fprofile-use -fprofile-correction -Wno-coverage-mismatch" ;;
esac
if [ -n "$TEST" ]; then
	OUT=${OUT:-$SRC/build/pandory-test}
	sh "$SRC/ports/pandory/deps.sh" "$OUT/deps" --sdk "$SDK" --host
	TESTHOOKS=ON
	CONF=
else
	OUT=${OUT:-$SRC/build/pandory}
	sh "$SRC/ports/pandory/deps.sh" "$OUT/deps" --sdk "$SDK"
	CONF="-DCMAKE_TOOLCHAIN_FILE=$SRC/ports/pandory/linaro_armhf.cmake"
fi
cmake -S "$SRC" -B "$OUT" -G Ninja $LAUNCHER $CONF -DCMAKE_BUILD_TYPE=Release -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
	-DOPENCLAW_TEST=$TESTHOOKS -DCMAKE_C_FLAGS_RELEASE="$OPT" -DCMAKE_CXX_FLAGS_RELEASE="$OPT" \
	-DPANDORY=ON -DPANDORY_SDK="$SDK" -DPANDORY_DEPS="$OUT/deps" -DPANDORY_VERSION="$VERSION"
cmake --build "$OUT" --target openclaw
echo "built: $OUT/openclaw"
