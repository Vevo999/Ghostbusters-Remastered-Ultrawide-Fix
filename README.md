![Ghostbusters: The Video Game Remastered, Ultrawide Fix](assets/cover.jpg)

# Ghostbusters: The Video Game Remastered Ultrawide Fix

**English** | [Português](README.pt-BR.md)

A mod for the Steam version that corrects the field of view, HUD and videos on ultrawide screens (21:9 and 32:9) and unlocks the frame rate.

## ⬇️ [Download GBFix.zip](https://github.com/Vevo999/Ghostbusters-Remastered-Ultrawide-Fix/raw/main/download/GBFix.zip)

<sub>Version 1.3 · Windows · Steam version</sub>

> **Status:** version 1.3 has started in the real game on one PC at 3440x1440 (21:9), with every fix reported as active. A full playthrough, 32:9 and Linux/Steam Deck have not been tested.

## What it does

| | Original game | With the mod |
| --- | --- | --- |
| **Field of view** | Wider picture, but the camera feels close | Opens further on ultrawide, with a bar to adjust it while you play |
| **HUD** | Cropped at the top and bottom | Shown whole and spread to the sides |
| **Videos** | Small, with black borders all around | Larger, with nothing cropped |
| **Frame rate** | Up to 120 FPS, 30 in menus | No cap while playing, 60 in menus |
| **Window** | Depends on the game's options | Borderless, the size of your monitor |
| **Blur on hits and film grain** | On | Off |
| **Anisotropic filtering** | 1x | 16x |

No game file is modified: all changes are made in memory while the game runs.

## Install

1. **Close the game.**
2. **[Download the zip](https://github.com/Vevo999/Ghostbusters-Remastered-Ultrawide-Fix/raw/main/download/GBFix.zip)** and extract it.
3. In Steam, right-click the game and choose **Manage > Browse local files**.
4. Copy **`dinput8.dll`** and **`gbfix.ini`** into that folder, next to `ghost.exe`.
5. Start the game and choose **your monitor's resolution** in the options. With a different one, the picture is stretched.

**Did it work?** Open `gbfix.log`, which appears in the same folder. Every fix should say `ativado`, which is Portuguese for "enabled".

## Adjust the field of view

| Keys, while playing | What they do |
| --- | --- |
| **Ctrl** and **+** (or Page Up) | Wider view |
| **Ctrl** and **-** (or Page Down) | Narrower view |
| **Ctrl + Home** | Back to automatic |

A bar appears on the screen and your choice is saved.

## Settings (optional)

Close the game, edit `gbfix.ini` with Notepad and save.

| Setting | Default | What it does |
| --- | --- | --- |
| `UnlockFPS` | `1` | 1 = ignore the game's 30/60/120 FPS caps. 0 = keep the original behaviour. |
| `FPSLimit` | `0` | FPS limit while playing. 0 = no limit. If physics or animations look odd, use 120 (the original maximum). |
| `MenuFPS` | `60` | FPS limit in menus, pause and loading (the original is 30). |
| `VSync` | `0` | 0 = off, 1 = on, -1 = leave as is. |
| `FOVMultiplier` | `0` | Field of view. 0 = automatic (16:9 = 1.0, 21:9 = 1.25, 32:9 = 1.3). In the game: Ctrl and + or -, Ctrl+Home = automatic. |
| `FixHUD` | `2` | HUD: 0 = original (cropped), 1 = centred in 16:9, 2 = spread to the sides. |
| `HUDMaxAspect` | `2.4` | Maximum width of the HUD. 2.4 = 21:9. On 32:9 screens, use 3.6 to reach the edges. |
| `VideoMode` | `1` | Videos: 0 = original, 1 = larger, nothing cropped, 2 = fills the screen, cropping top and bottom. |
| `Borderless` | `1` | 1 = borderless window, the size of the monitor. 0 = leave as is. Use the monitor's resolution in the game menu. |
| `MotionBlur` | `0` | Screen blur on hits and impacts. 0 = off, 1 = original. |
| `FilmGrain` | `0` | Film grain. 0 = off, 1 = original. |
| `Anisotropic` | `16` | Anisotropic filtering, 1 to 16 (the original is 1). 0 = leave as is. |

## Problems?

- **The log says `Versao do ghost.exe desconhecida`:** your `ghost.exe` is a different version, so the mod changed nothing. It supports only the Steam version from November 2020.
- **No `gbfix.log`:** the files are in the wrong folder. They must be next to `ghost.exe`.
- **Physics or animations look odd:** set `FPSLimit=120`. Physics above 120 FPS have not been checked.
- **The picture is stretched:** choose your monitor's resolution in the game.
- **Black bars at the sides of videos:** expected, because nothing is cropped. `VideoMode=2` fills the screen but cuts the top and bottom.
- **Anything else:** [open an issue](https://github.com/Vevo999/Ghostbusters-Remastered-Ultrawide-Fix/issues) with `gbfix.log`, your resolution and a screenshot.

## Remove

Delete `dinput8.dll`, `gbfix.ini` and `gbfix.log`.

## Build it yourself

With MinGW-w64, inside the [`src`](src) folder:

```
x86_64-w64-mingw32-g++ -O2 -std=c++17 -static -shared -s -o dinput8.dll gbfix.cpp dinput8.def
```

## Credits

This is an unofficial fan mod, not made or endorsed by the game's owners. You need your own copy of [the game](https://store.steampowered.com/app/1449280/). Ghostbusters, its logo, characters and artwork belong to their owners. The cover uses the game's official art from Steam.
