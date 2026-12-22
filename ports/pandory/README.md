# OpenClaw on the Pandory DX

## Build
    sh ports/pandory/build.sh [--sdk /opt/pandorydx]      # -> build/pandory/openclaw
    sh ports/pandory/package.sh [--out DIR]               # -> DIR/openclaw.zip (builds first)
    sh ports/pandory/package.sh --out DIR --pgo /path/to/CLAW.REZ   # profile-guided (pgo.sh), about half an hour

`build.sh` fetches pinned sources (SDL_mixer 2.0.4, SDL_ttf 2.0.15, SDL2_gfx 1.0.4, FreeType 2.8.1
headers, SDL 2.0.7 and SDL_image 2.0.1 headers, TinySoundFont, TimGM6mb) and checks their SHA-256.
mixer, ttf and gfx are linked into the game; SDL2, SDL2_image, FreeType and libstdc++ are the
device's own.

## Test
    sh ports/pandory/tests/buttons_test.sh /path/to/CLAW.REZ

Needs a PC with SDL2, SDL2_image and FreeType. It runs the key map unit test, then pushes every
cabinet button through the real game and checks what the game did.

## What the port changes
| | |
|---|---|
| Buttons | cabinet keys are mapped to the game's own keys in `pandory_keys.h` |
| Picture | 640x480, placed on larger screens by the GPU (integer, fit or stretch) |
| Music | the game's MIDI through TinySoundFont; SDL_mixer would need instrument patches the device does not have |
| Fixes | textures are freed before the renderer, and empty textures are not passed to SDL (`sdl207_compat.h`): the device's SDL 2.0.7 asserted on both, stopping the game on level load and on quit |

No frame skip: the game moves by elapsed time, so a slow frame does not slow it down.

## Profile-guided build

`pgo.sh` builds an instrumented ARM program with scripted keys (`OPENCLAW_TEST`), plays the menus and levels 1-13
with it under `qemu-arm-static`, then rebuilds without the hooks using the recorded counts. It needs your own
`CLAW.REZ`, read in place. The counts (`*.gcda`) stay in the build folder. The speed gain is not measured on the
device: compare the `profile:` lines.
