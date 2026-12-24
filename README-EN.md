# EDPlanetaryFX FINAL 1.4.0

[Download the EXE and ZIP](https://github.com/deez888/EDPlanetaryFX/releases/latest) · [Русский](README-RU.md)

A graphics mod for Windows x64 and Elite Dangerous: Odyssey with Direct3D 11. It adds volumetric and high clouds, weather fronts and cyclones, light scattering and haze, snow and ice particles on suitable worlds, aurorae, and atmospheric entry glow. A key feature is its science-based atmosphere and cloud model: it uses in-game `Scan` journal data (gas composition, temperature, pressure and gravity), with model parameters informed by research across 1,843 scanned planets. The project was previously known as EDAtmosphere. Additional minimum GPU requirements have yet to be established.

## Installation and controls

1. Close the game and run the release EXE. Select the directory containing EliteDangerous64.exe and choose **Install**.
2. Start Odyssey and press **F10**. Use the master switch or configure individual effects and the Low, Medium, High, Ultra and Custom presets.
3. Settings save on closing the menu or selecting **Save to INI**. New installs use Medium. Updates preserve edworld.ini.
4. Run Setup again to uninstall, keep your INI, or restore an available backup.

Standalone installs use d3d11.dll beside the game. With edloader, Setup uses the existing plugin profile. The manual ZIP includes files for both layouts. [Installation guide](docs/INSTALL-EN.md) · [Settings reference in Russian](docs/SETTINGS-RU.md)

## Troubleshooting

- **F10 does nothing.** Check the target folder and restart the game. Check for a fresh edworld.log and the menu_key value in edworld.ini. The default is 10.
- **DLL conflict.** Keep the existing loader. Setup blocks replacement of unknown DLLs. With edloader, check that only one copy of EDPlanetaryFX is registered.
- **Low FPS.** Try Low and disable individual effects. Compatibility depends on your Odyssey version and other overlays.

This is an unofficial fan project. Review the game's terms before using third-party graphics software. [Elite Dangerous EULA](https://store.steampowered.com/eula/359320_eula_0)

![In-game cloud fronts in Hyades](media/screenshots/final/hyades-cloud-fronts.jpg)

New captures:

| Cloud vortex from the cockpit | Green aurora from the cockpit |
|---|---|
| ![Planetary cloud vortex seen from the cockpit](media/screenshots/cloud-vortex-cockpit.png) | ![Green aurora over the horizon, seen from the cockpit](media/screenshots/green-aurora-cockpit.png) |

[Upstream edworld](README-edworld.md) · [MIT](LICENSE) · [Notices](NOTICE)
