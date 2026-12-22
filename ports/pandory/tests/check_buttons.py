#!/usr/bin/env python3
"""Push every cabinet button through the real game (PC test build) and check the game's state.

usage: python3 -I check_buttons.py <test build's openclaw> <run dir>
The run dir holds CLAW.REZ (a link is fine), ASSETS.ZIP, config.xml, SAVES.XML, clacon.ttf,
console02.tga and music.sf2 (tests/buttons_test.sh prepares it).
"""
import os, re, subprocess, sys

GAME, RUN = sys.argv[1], sys.argv[2]
RIGHT, LEFT, DOWN, UP = 79, 80, 81, 82
A, B, C, D, E, F, START, START2, SEL, SEL2 = 4, 5, 6, 7, 8, 9, 30, 31, 12, 38
failures = []


def press(frame, key, hold=5):
    return [(frame, key, 'd'), (frame + hold, key, 'u')]


def run(keys, frames):
    env = dict(os.environ, SDL_VIDEODRIVER='offscreen', SDL_RENDER_DRIVER='software',
               SDL_AUDIODRIVER='disk', SDL_DISKAUDIOFILE='/dev/null', OPENCLAW_TEST_WINDOW='640x480',
               OPENCLAW_TEST_FRAMES=str(frames),
               OPENCLAW_TEST_KEYS=';'.join('%d:%d:%s' % k for k in sorted(keys)))
    p = subprocess.run([os.path.abspath(GAME)], cwd=RUN, env=env, capture_output=True, text=True,
                       errors='replace', timeout=600)
    states = {}
    for line in p.stdout.splitlines():
        if not line.startswith('state: '):
            continue
        words = line[7:].split()
        s = {}
        for w in words:
            k, _, v = w.partition('=')
            s[k] = v if v else True
        states[int(s['f'])] = s
    return p.returncode, states, p.stderr


def check(ok, what):
    print(('ok    ' if ok else 'FAIL  ') + what)
    if not ok:
        failures.append(what)


def between(states, a, b):
    return [states[f] for f in range(a, b) if f in states]


def num(s, key):
    return int(s.get(key, -999999))


# A alone walks the menus into level 1
INTO = press(30, A) + press(90, A) + press(150, A)

keys = INTO + press(300, RIGHT, 40) + press(420, LEFT, 30) + press(500, A, 20) + press(580, B) + \
    press(660, C) + press(740, D) + press(800, DOWN, 40) + press(880, E) + press(900, F) + \
    press(920, 14) + press(940, 19) + press(960, 75) + \
    press(1000, START) + press(1030, DOWN) + press(1060, UP) + press(1090, START) + \
    press(1130, SEL) + press(1160, A) + press(1200, START2) + press(1230, START2) + \
    press(1260, SEL2) + press(1290, SEL2)
rc, st, err = run(keys, 1360)
check(rc == 0, 'the game ran and exited with code 0 (%d)' % rc)
check(st.get(40, {}).get('mainmenu') == 'NEW_GAME_BUTTON', 'A chooses in the main menu')
check(num(st.get(290, {}), 'x') > 0, 'A starts level 1')
check(num(st.get(350, {}), 'x') > num(st.get(299, {}), 'x'), 'Right walks right')
check(num(st.get(460, {}), 'x') < num(st.get(419, {}), 'x'), 'Left walks left')
check(any(s.get('jumping') for s in between(st, 500, 530)), 'button 1 (A) jumps')
check(any(s.get('attacking') for s in between(st, 580, 620)) and
      num(st.get(640, {}), 'bullets') == num(st.get(579, {}), 'bullets'), 'button 2 (B) attacks (no bullet used)')
check(num(st.get(700, {}), 'bullets') == num(st.get(659, {}), 'bullets') - 1, 'button 3 (C) fires the pistol')
check(st.get(760, {}).get('ammo') != st.get(739, {}).get('ammo'), 'button 4 (D) changes the ammunition')
check(any(s.get('ducking') for s in between(st, 800, 850)), 'Down ducks')
quiet = between(st, 880, 995)
check(quiet and all(not s.get(k) for s in quiet for k in ('jumping', 'attacking', 'ingamemenu')) and
      len({(s.get('x'), s.get('ammo'), s.get('bullets')) for s in quiet}) == 1,
      'buttons 5, 6 and player 2 keys do nothing')
check(st.get(1020, {}).get('ingamemenu') == 'RESUME_GAME_BUTTON', 'Start opens the menu')
check(st.get(1050, {}).get('ingamemenu') == 'END_LIFE_BUTTON', 'Down moves in the menu')
check(st.get(1080, {}).get('ingamemenu') == 'RESUME_GAME_BUTTON', 'Up moves in the menu')
check('ingamemenu' not in st.get(1110, {'ingamemenu': 1}), 'Start closes the menu')
check('ingamemenu' in st.get(1150, {}), 'Select (I) opens the menu')
check('ingamemenu' not in st.get(1180, {'ingamemenu': 1}), 'A chooses RESUME in the menu')
check('ingamemenu' in st.get(1220, {}), 'player 2 Start opens the menu')
check('ingamemenu' not in st.get(1250, {'ingamemenu': 1}), 'player 2 Start closes the menu')
check('ingamemenu' in st.get(1280, {}), 'player 2 Select (9) opens the menu')
check('ingamemenu' not in st.get(1310, {'ingamemenu': 1}), 'player 2 Select (9) closes the menu')
check('key: scancode 4' in err, 'key log written')

# Menu: END GAME -> YES goes back to the main menu, then QUIT from there
keys = INTO + press(300, START) + press(330, DOWN) + press(350, DOWN) + press(370, DOWN) + press(390, DOWN) + \
    press(420, A) + press(460, A)
rc, st, err = run(keys, 700)
check(st.get(410, {}).get('ingamemenu') == 'END_GAME_BUTTON', 'END GAME is reachable')
check('mainmenu' in st.get(690, {}), 'END GAME then A returns to the main menu')

# Quit from the main menu with arrows and A only
keys = []
for i in range(5):
    keys += press(30 + i * 20, DOWN)
keys += press(180, A) + press(240, A) + press(300, A)
rc, st, err = run(keys, 2000)
check(st.get(160, {}).get('mainmenu') == 'QUIT_BUTTON', 'QUIT is reachable in the main menu')
check(rc == 0 and max(st or [0]) < 1990, 'QUIT leaves the game with code 0 (last frame %d)' % max(st or [0]))

# Hold Start + button 4 quits from a level
rc, st, err = run(INTO + [(300, START, 'd')] + press(320, D) + [(340, START, 'u')], 900)
check(rc == 0 and max(st or [0]) < 400 and 'quit: Start + button 4' in err, 'hold Start + button 4 quits, code 0')

# No save file, and a damaged one: the game must still start and a new game must reach level 1
saves = os.path.join(RUN, 'SAVES.XML')
for what, content in (('no SAVES.XML', None), ('a damaged SAVES.XML', '<GameSaves><Lev')):
    if os.path.exists(saves):
        os.remove(saves)
    if content:
        with open(saves, 'w') as f:
            f.write(content)
    rc, st, err = run(INTO, 320)
    check(rc == 0 and num(st.get(300, {}), 'x') > 0, 'with %s the game starts and level 1 loads' % what)
    check(os.path.exists(saves) and '<LevelNumber>1<' in open(saves).read().replace(' ', ''),
          'with %s a new save file is written' % what)

# A checkpoint save goes through its own thread and must be complete when the game has quit
if os.path.exists(saves):
    os.remove(saves)
rc, st, err = run(INTO, 320)
check(rc == 0 and not os.path.exists(saves + '.tmp'), 'no half-written save file is left behind')

print('buttons_test: %s' % ('%d FAILED' % len(failures) if failures else 'all passed'))
sys.exit(1 if failures else 0)
