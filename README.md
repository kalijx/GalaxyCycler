# Galaxy Cycler

Uses a different galaxy texture each night on the star mesh you already have.
Status: source only, not compiled or tested in game.

## Build the DLL (free, no Visual Studio needed)
1. Create a new GitHub repository and upload everything in this folder, including `.github`.
2. Open the Actions tab, run "build" if it has not started, and wait.
3. Download the `GalaxyCycler-dll` artifact. If the build fails, copy the red error text and send it for a fix.

## Install
- `Data/SKSE/Plugins/GalaxyCycler.dll`
- `Data/textures/sky/galaxies/*.dds` (loose files, not in a BSA)

Needs SKSE64 and Address Library for SKSE Plugins.

## Textures
Use the same layout (UV) and ideally the same size and DDS format as the skyrimgalaxy.dds that looks right with your sky now.

## Testing
Look at the sky at night, then use `set gamedayspassed to X` with X one higher than `show gamedayspassed`, and wait for noon to pass.
The log is in `Documents/My Games/Skyrim Special Edition/SKSE/GalaxyCycler.log`.
