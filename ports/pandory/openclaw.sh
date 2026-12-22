#!/bin/sh
# OpenClaw (Captain Claw) launcher for Pandory DX. Lives in <card>/roms_pandory/scripts/;
# the game is in <card>/pandory/openclaw/. You add CLAW.REZ there.
BIN_NAME="openclaw"
GAME_DIR=""
for DIR in \
    "/media/usb0/pandory/openclaw" \
    "/media/sdcard/pandory/openclaw" \
    "/mnt/sdcard/pandory/openclaw" \
    "/media/mmcblk1p1/pandory/openclaw"
do
    if [ -x "${DIR}/${BIN_NAME}" ]; then GAME_DIR="$DIR"; break; fi
done
if [ -z "$GAME_DIR" ]; then echo "ERROR: Could not find ${BIN_NAME}" >&2; exit 1; fi
cd "$GAME_DIR" || exit 1
LOG="${GAME_DIR}/openclaw.log"
[ -e "${GAME_DIR}/nolog" ] && LOG=/dev/null
for GOV in /sys/devices/system/cpu/cpu*/cpufreq/scaling_governor; do
    echo performance > "$GOV" 2>/dev/null
done
echo "governor: $(cat /sys/devices/system/cpu/cpu0/cpufreq/scaling_governor 2>/dev/null)" > "$LOG"
echo "stack limit: $(ulimit -s), $(grep -E 'MemFree' /proc/meminfo 2>/dev/null | head -1)" >> "$LOG"
if [ ! -f CLAW.REZ ]; then
    echo "ERROR: put CLAW.REZ (from your Captain Claw CD) in ${GAME_DIR}" >> "$LOG"
    exit 1
fi
# Your saved games are never overwritten by an update.
[ -f SAVES.XML ] || cp SAVES.XML.default SAVES.XML >> "$LOG" 2>&1
# Sound: the stock sound setup, then the stock card ("default" can be busy).
[ -x /usr/bin/av_config_hp.sh ] && /usr/bin/av_config_hp.sh --set-playback internal >/dev/null 2>&1
amixer cset name='Playback Path' 'HP' >/dev/null 2>&1
AUDIODEV=internal; export AUDIODEV
HOLD=""
for P in $(fuser /dev/snd/pcmC*p 2>/dev/null); do
    case "$P" in *[!0-9]*) continue ;; esac
    HOLD="$HOLD $P($(cat /proc/$P/comm 2>/dev/null))"
done
echo "audio: /tmp/alsa_device.cfg = $(cat /tmp/alsa_device.cfg 2>/dev/null), AUDIODEV=$AUDIODEV, card held by:${HOLD:- nobody}" >> "$LOG"
echo "volume: mixer at $(amixer cget name='Master Playback Volume' 2>/dev/null | sed -n 's/.*: values=//p')" >> "$LOG"
# OPENCLAW_SCALE=integer|fit|stretch : how the 640x480 picture fills a larger screen.
# OPENCLAW_FPS=0 turns the 60 fps pacing off (the game then runs as fast as it can).
# OPENCLAW_PROFILE=1 logs frame timing every 120 frames.
HOME="$GAME_DIR" \
OPENCLAW_PROFILE=1 \
    ./"$BIN_NAME" >> "$LOG" 2>&1
EXIT_CODE=$?
echo "${BIN_NAME} exit code: $EXIT_CODE (128 + n: killed by signal n)" >> "$LOG"
exit "$EXIT_CODE"
