# EDPlanetary Effects · Разработка

[Актуальная сборка и тесты](docs/BUILD-RU.md) · [Научная документация](docs/SCIENCE-RU.md) · [Science notes](docs/SCIENCE-EN.md)

Ниже приведена история предыдущего проекта EDAtmosphere. Для текущей версии используйте команды из инструкции выше.

## От первого прототипа до Preview 3

1. **Основа.** Для действующих планет Odyssey выбрана графическая интеграция через Direct3D 11. Проект продолжает [edworld](https://github.com/arturbac/edworld/tree/65341b83d468217686fd2ecb5f72da894e240fff) Артура Баця. Исходная реализация уже включала распознавание атмосферы, объёмный проход, погодные эффекты и инфраструктуру тестирования. Godot для работы мода не требуется.
2. **Preview 1.** Добавлены нативная сборка под Windows с clang-cl, CMake, Ninja и FXC из Windows SDK, рассеяние света вдоль луча и подсветка края облака в направлении звезды. После первого запуска тест с синтетическими данными перенесён в отдельный каталог, чтобы он не записывал данные в игровой Status.json.
3. **Preview 2.** По снимкам из кабины разделили высотный и нижний слои. Добавили тени, насыщенность дымки и анимированное свечение при планировании. Появились настройки upper_clouds, haze_strength и entry_glow. Отдельно проверили освещение ночной стороны и полярное сияние.
4. **Preview 3.** После второго полёта разбили широкие полосы на объёмные ячейки. Длину марша ограничили глубиной сцены. Если глубина отсутствует, обратную сторону планеты закрывает сфера среднего радиуса. Рассеяние молекулами и аэрозолями рассчитывается отдельно. Эффект входа учитывает угол снижения, изменение высоты и плотность. При смене режима полёта старый замер сбрасывается.
5. **Наблюдения.** На HIP 35985 6 b журнал показал CO₂, 181,73 K, 1,247 м/с² и 3026,6 Па. Расчёт H = RT/(Mg) дал около 27,5 км. Используется [изотермическая модель NASA](https://www.grc.nasa.gov/WWW/k-12/Numbers/Math/Mathematical_Thinking/ideal_gases_under_constant.htm). Для чистого CO₂ в диапазоне 154,26–195,89 K используется [таблица NIST](https://webbook.nist.gov/cgi/cbook.cgi?ID=C124389&Type=ANTOINE). Покрытие облаками, параметры аэрозолей и яркость свечения остаются художественными приближениями. Мод не рассчитывает повреждение корабля или реальную температуру корпуса.
6. **Стабильность.** Устранили несовпадение размеров константного буфера и массива в тестовом рендерере. Для Preview 3 прошли 12 повторных прогонов по 47 изображений и проверка загрузки DLL с искусственным журналом. В тесте на RTX 5070 при 3840×2160 время графического прохода изменилось примерно с 17,35 до 13,56 мс. Это сравнение шейдеров на одной синтетической сцене. Оно не предсказывает FPS в игре. В журнале эпизода Mauve Adder отмечен разрыв соединения с сервером. Причина разрыва остаётся неизвестной.
7. **Выпуск.** Подготовлены архив для игроков, документация RU/EN, локальные зависимости, галерея, кнопка поддержки и двухминутный фильм. Пять присланных снимков проекта дополнены восемью кадрами из записи. В media/validation находятся тестовые рендеры без игрового окружения.

## Engineering summary

The fork adds a native Windows build, separate high and low cloud layers, depth-aware scattering, approximate glide heating and local scan data. The final pass uses two vertical density profiles and rejects stale or discontinuous telemetry. Read [NASA on scattering](https://psg.gsfc.nasa.gov/helpatm.php) and [entry heating](https://ntrs.nasa.gov/api/citations/20160012771/downloads/20160012771.pdf#page=14). The shader is a visual approximation. The smoke test uses synthetic Status.json and Scan fixtures in an isolated folder. The 47 reference outputs in media/validation are synthetic scenes. The gameplay stills in media/screenshots include earlier versions.

| Files | Role |
|---|---|
| shaders/clouds3d.hlsl, shaders/clouds_up.hlsl | Lighting, ray marching, depth, compositing and upscale |
| src/planet_scan.h, src/game_state.cc | Recent Scan lookup, body and radius checks, flight data |
| src/atmosphere_scattering.h, src/entry_effect.h | Pressure, temperature, scale height and filtered glide signal |
| src/clouds_values.h, src/hooks.cc | GPU constants and game integration |
| src/runtime.h, src/settings_log.cc, packaging/edworld.ini | Settings and player defaults |
| test/render_test.cc, test/test_app.cc | D3D11 scenes, status checks and integration tests |
| vendor, tools, cmake | Pinned dependency bundles, Windows build and release packaging |

## Сборка Windows x64 / Windows x64 build

Для игры достаточно архива из releases. Сборка нужна для изменения кода. Установите Git, Python 3, CMake 3.29+, Ninja, Visual Studio 2022 Build Tools с C++ x64 и Windows SDK с FXC, LLVM clang-cl 20. Скрипт ожидает Build Tools в стандартной папке. Для другого пути отредактируйте VS в tools/build-windows.cmd. При необходимости задайте EDATM_LLVM как каталог, содержащий clang-cl.exe.

Use the Windows prerequisites above. Run these commands in PowerShell from the repository root. The first command restores pinned Git bundles and CPM locally. No network download is needed for project dependencies. Developers without LLVM can run tools/bootstrap-windows.ps1 -DownloadLLVM after prepare-local.ps1, with 7-Zip installed. This optional step needs Internet access.

```powershell
.\tools\prepare-local.ps1
.\tools\build-windows.cmd
.\build\native\test\render_test.exe .\build\native\check
.\tools\smoke-windows.ps1
.\tools\package-windows.ps1
```

Результат сборки находится в build/native/edworld/edworld.dll, архив в dist. Поставляемая DLL взята из проверенной Preview 3. Повторная сборка содержит собственные время и номер коммита, поэтому её хеш может отличаться. После изменения версии обновите описание и файлы выпуска.

Build output is build/native/edworld/edworld.dll. The packaging script writes a ZIP under dist. Rebuilds can differ in commit and timestamp. Run the smoke wrapper in a disposable directory as provided. Never run the test executable inside a game or player data directory.

The original upstream changelog and README are retained as CHANGELOG.md and README-edworld.md. Code licensing is documented in LICENSE and NOTICE. Font and dependency notices are in media/licenses. The footage is separate from the software license.
