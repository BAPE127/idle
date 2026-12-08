# Installing on the TrimUI Smart Pro S (PortMaster)
1. Install PortMaster for your firmware (see PortMaster's own instructions).
2. Build or obtain `dist/eternaldominion.zip` (`make arm64 && tools/package.sh`).
3. Unzip into the ports folder on the SD card (e.g. `/mnt/SDCARD/Roms/PORTS` or your CFW's equivalent) so you have
   `EternalDominion.sh` and the `eternaldominion/` folder side by side.
4. Refresh the game list and launch *Eternal Dominion* from Ports.

Saves: `eternaldominion/save/` (main save + rotating backups; corrupt saves fall back to a backup). Log: `eternaldominion/log.txt`.
Quit: START -> Quit to Desktop (saves first); emergency exit is PortMaster's Select+Start hotkey (gptokeyb).
The launcher sets `SDL_GAMECONTROLLERCONFIG` from PortMaster's control.txt. Set `ED_SOFTWARE=1` in the environment to force SDL's software renderer.
The binary is stdc++/libgcc-static and needs glibc <= 2.31 plus the firmware's SDL2 (>= 2.0.14; geometry acceleration is used only if SDL >= 2.0.18).
