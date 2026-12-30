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
# Swap, in case a late level does not fit in memory: a 128 MB file on the card, on only while the game runs.
# Made once and kept (the first start takes longer). An empty file named "noswap" here turns it off.
SWAP="${GAME_DIR}/swapfile"
SWAP_ON=""
swap_off() {
    [ -n "$SWAP_ON" ] && swapoff "$SWAP" >> "$LOG" 2>&1
    SWAP_ON=""
}
if [ ! -e noswap ]; then
    if [ "$(wc -c 2>/dev/null < "$SWAP")" != 134217728 ]; then
        rm -f "$SWAP"
        FREE_KB=$(df -k . 2>/dev/null | awk 'END { print $(NF-2) }')
        if [ "${FREE_KB:-0}" -gt 200000 ] 2>/dev/null; then
            echo "swap: making a 128 MB file (once)" >> "$LOG"
            dd if=/dev/zero of="$SWAP" bs=1048576 count=128 >/dev/null 2>&1 || rm -f "$SWAP"
            sync
        else
            echo "swap: not enough room on the card (${FREE_KB:-?} KB free)" >> "$LOG"
        fi
    fi
    if [ -f "$SWAP" ]; then
        if grep -q 'openclaw/swapfile' /proc/swaps 2>/dev/null; then
            SWAP_ON=1  # left on by a run that was cut short
        elif swapon "$SWAP" >/dev/null 2>&1; then
            SWAP_ON=1  # already set up: nothing is written
        elif mkswap "$SWAP" >/dev/null 2>> "$LOG" && swapon "$SWAP" >> "$LOG" 2>&1; then
            SWAP_ON=1
        fi
    fi
    echo "swap: ${SWAP_ON:+on, }$(grep -E '^SwapTotal' /proc/meminfo 2>/dev/null)" >> "$LOG"
fi
trap 'swap_off; exit 143' HUP INT TERM
# OPENCLAW_SCALE=integer|fit|stretch : how the 640x480 picture fills a larger screen.
# OPENCLAW_FPS=0 turns the 60 fps pacing off (the game then runs as fast as it can).
# OPENCLAW_PROFILE=1 logs frame timing every 120 frames.
# libs/ holds SDL2_image for the Pandora Box DX 1.1 (board K6216), which does not have it. The box's own libraries come first, so every other box uses its own.
HOME="$GAME_DIR" \
LD_LIBRARY_PATH="${LD_LIBRARY_PATH:+$LD_LIBRARY_PATH:}/lib:/usr/lib:$GAME_DIR/libs" \
OPENCLAW_PROFILE=1 \
    ./"$BIN_NAME" >> "$LOG" 2>&1
EXIT_CODE=$?
echo "${BIN_NAME} exit code: $EXIT_CODE (128 + n: killed by signal n)" >> "$LOG"
swap_off
exit "$EXIT_CODE"
