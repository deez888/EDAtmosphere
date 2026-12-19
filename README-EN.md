# EDAtmosphere

**[Download Preview 7 for Windows x64](https://github.com/deez888/EDAtmosphere/releases/download/preview-7/EDAtmosphere-Preview-7-Windows.zip)** · [Verify download](docs/VERIFY.md) · [In-game comparisons](README.md) · [Science](docs/SCIENCE-EN.md) · [Русский](README.md) · [Watch EDAtmosphere on YouTube](https://www.youtube.com/watch?v=OBNBOa6ZMzE)

![Valley fog from 598 metres above the surface](media/screenshots/cockpit.png)

EDAtmosphere brings layered clouds, weather fronts, dust and precipitation to existing atmospheric worlds in Elite Dangerous Odyssey. The mod builds on [Artur Bać’s edworld](https://github.com/arturbac/edworld).

Preview 7 adds separate sounds for rain, ice and wind. On foot you hear the open air. Ships, fighters and SRVs filter outside sound and add precipitation impacts. Nearby streaks and a distant veil remain visible from these viewpoints. It samples condensation at each cloud layer. Dense water clouds can briefly light up from within. [Flash](docs/preview/flash_on.png) · [Same test scene without the flash](docs/preview/flash_off.png)

## Install or update

1. Close Odyssey and extract the release ZIP. Open the folder containing `EliteDangerous64.exe`. On Steam, start with **Manage → Browse local files** and look under `Products/elite-dangerous-odyssey-64`.
2. Back up any existing `d3d11.dll` and `edworld.ini` elsewhere. If another graphics loader owns the DLL, check its chaining instructions first. Preserve a working `next` setting and use only one version of this mod.
3. Copy the new `d3d11.dll` and `edworld.ini` next to the executable. Launch Odyssey. All weather effects are enabled in the supplied INI.
4. Choose a landable atmospheric body. Look along a valley towards a low sun. The fog responds to visible terrain and may change as slopes move out of frame. Open `preview.html` in the extracted ZIP for twelve synthetic comparisons.

## Settings

| Setting | Default | Effect |
|---|---:|---|
| `valley_fog` | 1.0 | Strength from 0 to 2 |
| `valley_fog_height_m` | 120 | Maximum layer depth from 20 to 400 m |
| `weather_audio` | 0.65 | Weather sound volume. Set to 0 to mute |
| `cloud_lightning` | 1.0 | Local flashes inside dense water clouds. Set to 0 to disable flashes |
| `cloud_phase_gain` | 1.0 | Height-dependent condensation. Set to 0 for the earlier profile |
| `cloud_fronts` | 1.0 | Front contribution from 0 to 1 |
| `dust_friction_ms` | 1.2 | Assumed friction velocity in m/s, 0 to 5 |
| `water_precipitation_gain` | 1.0 | Rain and ice intensity from 0 to 1 |

Intracloud flashes, dust and water precipitation require a suitable journal Scan. Check for `clouds: journal scan` and `clouds: mixture` in `edworld.log`. Appearance also depends on local cloud cover and illumination. To remove the mod, close the game, remove the two files you installed and restore your backups.

## Contributors

[deez888](https://github.com/deez888) leads the project and supplied the gameplay captures. [Artur Bać](https://github.com/arturbac/edworld) created edworld. [OpenAI](https://openai.com/) provided AI assistance through Codex for implementation, testing and documentation.

[Support development](SUPPORT.md) · [MIT](LICENSE) · [Third-party notices](NOTICE)

Unofficial community project. Elite Dangerous and its game imagery belong to Frontier Developments.
