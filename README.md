# Barn Finds in Autoshow

An offline FH2 Mod Platform mod for Azimuth. It makes the ten mainland Barn Finds and the Storm Island MG Metro 6R4 available at their existing credit prices. The MG still follows the game's Storm Island content availability rules. Barn rumours, discovery, restoration, and collection continue through the existing game logic.

## Install

Requires FH2 Mod Platform 2.8.0 or later and the supported FH2 executable. Copy `BarnFindAutoshow.dll` into `fh2-mods` next to `azimuth.exe` and restart the game. The mod uses the platform's update checker for published releases of this repository.

## Build

Run the following from the repository with 64-bit llvm-mingw and the FH2 Mod Platform headers.

```powershell
.\build.ps1 -ToolchainBin C:\llvm-mingw\bin -PlatformInclude C:\FH2-Mod-Platform\platform\include
```
