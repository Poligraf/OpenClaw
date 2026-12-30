OpenClaw for Pandory DX
=======================
The open source engine for Captain Claw (1997). https://github.com/pjasicek/OpenClaw

YOU MUST ADD
  CLAW.REZ, from your own Captain Claw CD, in <card>/pandory/openclaw/

INSTALL
  Unzip onto the top of the card (pandory/ and roms_pandory/ merge with what is there).
  Start "openclaw" from the game list. The first screen takes a while to load.
  If an older OpenClaw was in that folder, libBox2D.so.2.3.2 and everything in libs/ except
  libSDL2_image-2.0.so.0 are no longer used and can be deleted.

CONTROLS
  Arrows              walk; Up/Down look and climb; Down crouches
  Button 1 (A)        jump            - in menus: choose
  Button 2 (B)        sword
  Button 3 (C)        pistol / magic / dynamite
  Button 4 (D)        change which of those button 3 uses
  Buttons 5, 6        not used
  Start or Select     open the menu; go back in a menu
  Hold Start + 4 (D)  quit at once
  QUIT in the main menu also leaves the game. One player only.

SOUND
  The volume knob sets the volume. Sound and music sliders are under OPTIONS.

FILES
  SAVES.XML     your saved games (made from SAVES.XML.default, never overwritten by an update)
  config.xml    settings (an update replaces it)
  openclaw.log  the log of the last run; make an empty file called nolog to stop it
  ASSETS/, ASSETS.ZIP  the engine's own data (the game reads the ZIP)
  libs/         SDL2_image for the Pandora Box DX 1.1, which does not have it. Every other
                box uses its own.
  music.sf2     the instruments for the music. Delete it to play without music and save
                about 12 MB of memory.

KNOWN LIMITS
  Later levels need a lot of memory. If the game drops back to the menu system during a
  level, send openclaw.log.
  Upstream has not finished level 14.

SWITCHES (edit roms_pandory/scripts/openclaw.sh)
  OPENCLAW_SCALE=integer|fit|stretch   how the 640x480 picture fills a larger screen
  OPENCLAW_FPS=60                      frames a second (0 = as fast as it can)
  noswap (an empty file here)          no swap; otherwise a 128 MB "swapfile" is made here and used while you play
  OPENCLAW_PROFILE=1                   frame timing and memory in the log

LICENCE  GPL-3.0 (LICENSE.txt); third-party licences in licenses/.
Built with Linaro GCC 6.3.1 for the device's SDL 2.0.7.
