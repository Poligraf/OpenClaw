#!/bin/sh
# Profile-guided build: an instrumented ARM build plays the levels under qemu-arm-static, then the game is rebuilt
# with what it recorded. Usage: sh ports/pandory/pgo.sh --rez /path/to/CLAW.REZ [--sdk DIR] [--out DIR] [--jobs N]
# CLAW.REZ is read in place (through a link in a temporary folder).
set -e
SDK=/opt/pandorydx; OUT=; REZ=; JOBS=6
SRC=$(cd "$(dirname "$0")/../.." && pwd)
while [ $# -gt 0 ]; do
	case $1 in
		--sdk) SDK=$2; shift 2 ;;
		--out) OUT=$2; shift 2 ;;
		--rez) REZ=$2; shift 2 ;;
		--jobs) JOBS=$2; shift 2 ;;
		*) echo "usage: $0 --rez CLAW.REZ [--sdk DIR] [--out DIR] [--jobs N]" >&2; exit 2 ;;
	esac
done
[ -f "$REZ" ] || { echo "no CLAW.REZ: $REZ" >&2; exit 2; }
command -v qemu-arm-static >/dev/null || { echo "qemu-arm-static is needed" >&2; exit 1; }
REZ=$(cd "$(dirname "$REZ")" && pwd)/$(basename "$REZ")
OUT=${OUT:-$SRC/build/pandory}

sh "$SRC/ports/pandory/build.sh" --sdk "$SDK" --out "$OUT" --pgo train
OUT=$(cd "$OUT" && pwd)
find "$OUT" -name '*.gcda' -delete

W=$(mktemp -d)
mkdir -p "$W/sysroot"
ln -s "$SDK/libraries_from_pandoradx" "$W/sysroot/lib"
echo "pgo: playing the levels (several minutes); logs in $OUT/pgo-logs"
rm -rf "$OUT/pgo-logs"; mkdir -p "$OUT/pgo-logs"
SRC="$SRC" SDK="$SDK" OUT="$OUT" REZ="$REZ" W="$W" JOBS="$JOBS" python3 -I - <<'PY'
import os, subprocess, sys
from concurrent.futures import ThreadPoolExecutor
env = os.environ
SRC, SDK, OUT, W = env['SRC'], env['SDK'], env['OUT'], env['W']

saves = '<GameSaves>' + ''.join(
    '<Level><LevelNumber>%d</LevelNumber><LevelName>L%d</LevelName><Checkpoint><CheckpointNumber>0</CheckpointNumber>'
    '<Score>0</Score><Health>100</Health><Lives>9</Lives><BulletCount>99</BulletCount><MagicCount>99</MagicCount>'
    '<DynamiteCount>99</DynamiteCount></Checkpoint></Level>' % (n, n) for n in range(1, 15)) + '</GameSaves>'

def keys(start, end):
    """Run both ways, jump, sword, fire, change ammo, duck: cabinet scancodes."""
    k, f, n = [], start, 0
    def press(at, code, hold=5):
        k.append('%d:%d:d' % (at, code)); k.append('%d:%d:u' % (at + hold, code))
    while f < end:
        side = 80 if n % 5 == 4 else 79
        press(f, side, 70); press(f + 15, 4, 18); press(f + 45, 5); press(f + 58, 5)
        press(f + 75, 6); press(f + 85, 7); press(f + 92, 81, 12); press(f + 95, 6)
        f += 112; n += 1
    return k

def play(job):
    name, level, frames, script = job
    d = os.path.join(W, name); os.mkdir(d)
    for f in ('ASSETS.ZIP', 'clacon.ttf', 'console02.tga'):
        os.symlink(os.path.join(SRC, 'Build_Release', f), os.path.join(d, f))
    os.symlink(env['REZ'], os.path.join(d, 'CLAW.REZ'))
    os.symlink(os.path.join(OUT, 'deps', 'soundfont', 'TimGM6mb.sf2'), os.path.join(d, 'music.sf2'))
    config = open(os.path.join(SRC, 'ports', 'pandory', 'config', 'config.xml')).read()
    if level:
        assert 'DebugOptions' not in config
        end = config.rindex('</')
        config = config[:end] + ('<DebugOptions><SkipMenu>true</SkipMenu><SkipBossFightIntro>true</SkipBossFightIntro>'
                                 '<SkipMenuToLevel>%d</SkipMenuToLevel></DebugOptions>\n' % level) + config[end:]
    open(os.path.join(d, 'config.xml'), 'w').write(config)
    open(os.path.join(d, 'SAVES.XML'), 'w').write(saves)
    run = dict(os.environ, SDL_VIDEODRIVER='dummy', SDL_AUDIODRIVER='disk', SDL_DISKAUDIOFILE='/dev/null',
               OPENCLAW_TEST_FRAMES=str(frames), OPENCLAW_TEST_KEYS=';'.join(script))
    with open(os.path.join(OUT, 'pgo-logs', name + '.log'), 'w') as log:
        try:
            rc = subprocess.call(['qemu-arm-static', '-L', os.path.join(W, 'sysroot'), '-E',
                                  'LD_LIBRARY_PATH=' + os.path.join(SDK, 'libraries_from_pandoradx'),
                                  os.path.join(OUT, 'openclaw')], cwd=d, env=run, stdout=log, stderr=log, timeout=3600)
        except subprocess.TimeoutExpired:
            rc = 'timeout'
    print('pgo: %-8s exit %s' % (name, rc), flush=True)
    return rc == 0

def press(at, code):
    return ['%d:%d:d' % (at, code), '%d:%d:u' % (at + 5, code)]

# the menus into a new game, then pause and quit paths; after that one run a level
menu = press(30, 4) + press(90, 4) + press(150, 4) + keys(300, 1500) + press(1500, 30) + press(1530, 81) + \
    press(1560, 82) + press(1590, 30)
jobs = [('menu', 0, 1800, menu)] + [('level%d' % n, n, 1800 if n == 1 else 900, keys(120, 1800 if n == 1 else 900))
                                    for n in range(1, 14)]
with ThreadPoolExecutor(int(env['JOBS'])) as pool:
    good = sum(pool.map(play, jobs))
print('pgo: %d of %d runs finished' % (good, len(jobs)))
sys.exit(0 if good >= len(jobs) - 2 else 1)
PY
rm -rf "$W"
echo "pgo: $(find "$OUT" -name '*.gcda' | wc -l) profile files"

sh "$SRC/ports/pandory/build.sh" --sdk "$SDK" --out "$OUT" --pgo use
