#!/bin/bash
# PortMaster launcher for Eternal Dominion (aarch64, SDL2, controller-only).
# Diagnostic trace: every step of this script is written to ed_launch.log beside it, so a failed launch can be diagnosed.
_EDLOG="$(cd "$(dirname "${BASH_SOURCE[0]}")" 2>/dev/null && pwd)/ed_launch.log"
exec 3>>"$_EDLOG"; BASH_XTRACEFD=3; PS4='+ $(date +%T) ${BASH_SOURCE##*/}:${LINENO}: '; echo "=== launch started $(date) args=$* user=$(id -u) ===" >&3; set -x
XDG_DATA_HOME=${XDG_DATA_HOME:-$HOME/.local/share}
if [ -d "/opt/system/Tools/PortMaster/" ]; then controlfolder="/opt/system/Tools/PortMaster"
elif [ -d "/opt/tools/PortMaster/" ]; then controlfolder="/opt/tools/PortMaster"
elif [ -d "$XDG_DATA_HOME/PortMaster/" ]; then controlfolder="$XDG_DATA_HOME/PortMaster"
else controlfolder="/roms/ports/PortMaster"; fi
[ -f "$controlfolder/control.txt" ] && source "$controlfolder/control.txt"
[ -f "${controlfolder}/mod_${CFW_NAME}.txt" ] && source "${controlfolder}/mod_${CFW_NAME}.txt"
[ -n "$(type -t get_controls)" ] && get_controls

# Find the game folder: beside this script, or in PortMaster's own ports folder (e.g. /mnt/SDCARD/Data/ports, /data/ports).
SCRIPTDIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
GAMEDIR=""
for d in "$SCRIPTDIR/eternaldominion" "${directory:+/$directory/ports/eternaldominion}" "/mnt/SDCARD/Data/ports/eternaldominion" "/data/ports/eternaldominion" "/mnt/SDCARD/data/ports/eternaldominion" "/roms/ports/eternaldominion" "$XDG_DATA_HOME/ports/eternaldominion"; do
  [ -n "$d" ] && [ -f "$d/eternaldominion" ] && { GAMEDIR="$d"; break; }
done
if [ -z "$GAMEDIR" ]; then echo "Eternal Dominion: game folder not found (looked beside $SCRIPTDIR and in the ports folders)" > "$SCRIPTDIR/eternaldominion_launch_error.txt"; exit 1; fi
cd "$GAMEDIR" || exit 1
mkdir -p "$GAMEDIR/save"
exec > >(tee "$GAMEDIR/log.txt") 2>&1

echo "== Eternal Dominion launch $(date) =="
echo "cfw=${CFW_NAME:-?} controlfolder=$controlfolder arch=$(uname -m) kernel=$(uname -r)"
echo "SDL libs: $(ls /usr/lib/libSDL2* /usr/lib/aarch64-linux-gnu/libSDL2* /usr/lib64/libSDL2* 2>/dev/null | tr '\n' ' ')"
echo "glibc: $(ldd --version 2>&1 | head -1)  video=${SDL_VIDEODRIVER:-unset}  gptokeyb=${GPTOKEYB:-unset}"
export ED_HOME="$GAMEDIR"
export ED_SAVE="$GAMEDIR/save"
export LD_LIBRARY_PATH="$GAMEDIR/libs:$LD_LIBRARY_PATH"
# The game reads the pad through SDL's GameController API; PortMaster supplies the mapping for this device.
export SDL_GAMECONTROLLERCONFIG="$sdl_controllerconfig"
# Prefer the device's own SDL2 (set by PortMaster runtimes); fall back to software rendering only if asked.
[ -n "$ED_SOFTWARE" ] && SOFT="--software"

chmod +x ./eternaldominion
set +x; echo "launcher: starting game binary" >&3
$GPTOKEYB "eternaldominion" &   # provides the Select+Start (hotkey+start) emergency exit; the game itself reads the pad via SDL
./eternaldominion $SOFT
RC=$?
pm_finish 2>/dev/null
kill -9 $(pidof gptokeyb) 2>/dev/null
exit $RC
