# EDAtmosphere FINAL · Windows x64

Open START.html and choose English for an illustrated guide, tuning and optional support. EDAtmosphere is an unofficial Direct3D 11 graphics mod for Elite Dangerous Odyssey, built on Artur Bać’s edworld. Only supported atmospheric worlds can show the effects.

## Install or update

1. Close the game. Extract EDAtmosphere-FINAL-Windows.zip into a separate folder.
2. In Steam, right-click Elite Dangerous → Manage → Browse local files. Open `Products/elite-dangerous-odyssey-64`. Other launchers may use different directories. Find the folder containing `EliteDangerous64.exe`.
3. Back up existing `d3d11.dll` and `edworld.ini` outside the game. If a third-party loader uses that name, check its instructions before replacing anything. Preserve a known working `next` setting. Never chain two EDAtmosphere versions.
4. Copy only `d3d11.dll` and `edworld.ini` from the ZIP into the EXE folder. No compiler is needed.
5. Launch Odyssey. Choose a landable planet with a thin atmosphere, for example HIP 35985 6 b. Watch the cloud layers from orbit and the haze near the surface. The edge glow depends on fresh glide telemetry.

## Tune or troubleshoot

Edit the INI while the game is closed. Decimal points matter. Defaults are atmosphere_scatter = 0.45, upper_clouds = 1.0, haze_strength = 1.0 and entry_glow = 1.0. Haze accepts 0–2, the others 0–1. To reduce load, try upper_clouds = 0. To troubleshoot, check edworld.log and edworld.draw.log beside the DLL. The supplied configuration disables EDSM. Status.json and recent Scan entries are read locally. When no matching scan exists, the renderer uses estimates.

Mauve Adder indicates a matchmaking problem. Compare with the same flight without the mod. [Frontier support](https://customersupport.frontier.co.uk/hc/en-us/articles/25580424171676-Launch-crashing-or-performance-issues-with-Elite-Dangerous-on-PC). Keep raw network logs private.

To remove, exit the game, remove only the two installed files and restore the originals. Game updates, graphics loaders and VR may affect compatibility. This unofficial project is not endorsed by Frontier. Review the [EULA](https://store.steampowered.com/eula/359320_eula_0). The game, imagery and trademarks belong to their respective owners. See LICENSE, NOTICE and licenses for credits.

## Contributors

- **[Artur Bać](https://github.com/arturbac)** — author of [edworld](https://github.com/arturbac/edworld), the project's foundation.
- **OpenAI** — development and release assistance.
- **Claude (Anthropic)** — development and release assistance.
