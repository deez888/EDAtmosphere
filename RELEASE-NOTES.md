# EDPlanetaryFX FINAL 1.4.0

Графический мод для Elite Dangerous: Odyssey на Windows x64. В FINAL объединены физически мотивированное рассеяние, два слоя облаков, более плавный горизонт и настройки прямо в игре.

- Планетарная привязка облаков сохраняет их рисунок при снижении. Дальние перистые облака постепенно теряют контраст у горизонта.
- Цвет и глубина атмосферы учитывают доступные данные о составе, давлении, температуре и свете звезды. Реализованы фронты, циклоны, снег, ледяные частицы, аэрозоли, сияния и свечение входа.
- **F10** открывает пресеты и переключатели эффектов. Конфигурация сохраняется в INI.
- Windows x64 EXE поддерживает standalone и edloader. При первой установке выбран Medium. При обновлении настройки сохраняются. ZIP предназначен для ручной установки.

**Установка.** Закройте Odyssey, запустите EXE и выберите каталог EliteDangerous64.exe. При конфликте сохраните имеющуюся DLL. Для ручной установки следуйте INSTALL-RU.md или INSTALL-EN.md в ZIP. Файлы SHA‑256 приложены для проверки обеих загрузок.

**Ограничения.** EXE без подписи Authenticode. Совместимость с другими оверлеями и цепочками загрузчиков зависит от установки. В сборке отсутствуют отдельный дождь, звук погоды, молнии и пылевые бури. Это фан-проект, условия Frontier продолжают действовать.

## Кадры из игры / In-game captures

**Облачные фронты / Cloud fronts**

![Cloud fronts over Hyades](media/screenshots/final/hyades-cloud-fronts.jpg)

**Атмосферный горизонт с орбиты / Atmospheric limb**

![Atmospheric limb of Nandhis B 1](media/screenshots/final/nandhis-atmospheric-limb.jpg)

**Горизонт у поверхности / Surface horizon**

![Surface horizon over Nandhis B 1](media/screenshots/final/nandhis-surface-horizon.jpg)

**Настройки в кабине / In-game settings**

![Settings with Medium selected](media/screenshots/final/in-game-settings.jpg)

## English

FINAL brings together planet-anchored volumetric and high clouds, a softer horizon, composition-aware scattering, weather and **F10** settings. Close Odyssey and run the Windows x64 EXE for guided setup, or follow the guide in the manual ZIP. Fresh installs use Medium. Updates retain your INI. The EXE is unsigned. Mod and overlay compatibility varies, and Frontier's terms apply.

---

# EDPlanetaryFX 1.4.0-rc.3 · Windows x64

F10 открывает меню EDPlanetaryFX. В меню доступны главный выключатель, переключатели эффектов, пресеты и ручное качество. Настройки сохраняются при закрытии окна или по кнопке Save to INI.

Press F10 to open EDPlanetaryFX settings. The overlay offers a master switch, effect toggles, presets and manual quality. Closing the menu or selecting Save to INI stores the settings.

---

# EDPlanetaryFX 1.4.0-rc.2 · Windows x64

Исправлен горизонт облаков над низким рельефом. Дальние перистые облака плавно теряют контраст. Реальная глубина кабины и рельефа сохраняет приоритет. Обновление не требует изменений в `edworld.ini`.

The cloud horizon now follows open sky above low terrain. Distant cirrus fades into the atmosphere, with terrain and cockpit depth still taking priority. Existing `edworld.ini` files remain compatible.

---

# EDPlanetaryFX 1.4.0-rc.1 · Windows x64

Кандидат в релиз для Elite Dangerous: Odyssey. Версия сохраняет индивидуальные цвета атмосфер и планетарную привязку облаков при подлёте. В текущем обновлении уменьшена стоимость выборок шума, пропускаются вычисления в пустых и затенённых участках. CPU повторно использует рассчитанные параметры одной планеты.

Для установки доступны ручное копирование двух файлов и `Install-EDPlanetaryFX.ps1` с проверкой архива и откатом. Установщик сохраняет существующий `edworld.ini`. Настройки Low, Medium, High и Ultra описаны в `SETTINGS-RU.md`. Откройте `README-RU.md` для команд установки. Перед извлечением можно сверить ZIP с приложенным файлом SHA‑256.

На RTX 5070 медиана синтетического прохода D3D11 при 1920×1080 снизилась с 17,43 до 10,15 мс на дневной орбите и с 7,85 до 4,95 мс на снижении. Прошли проверки двух разрешений, включая 240 кадров спуска и временной джиттер. Это время прохода мода, а не измеренный FPS в игре. Совместимость с конкретной версией Odyssey, цепочками загрузчиков и разными GPU требует отдельной проверки.

EDPlanetaryFX — неофициальная графическая модификация на основе edworld (MIT). Убедитесь, что ваша установка соответствует условиям игры. [Elite Dangerous EULA](https://store.steampowered.com/eula/359320_eula_0).

## English

Windows x64 release candidate for Elite Dangerous: Odyssey. It preserves composition-based skies and planet-anchored cloud shapes while sharing noise calculations, skipping empty or unlit work, and caching stable planetary inputs. The package includes a SHA-256 manifest and a rollback-capable PowerShell installer. Existing `edworld.ini` files are preserved. See `README-EN.md` for install and rollback instructions.

On an RTX 5070, the synthetic D3D11 pass at 1920×1080 dropped from 17.43 to 10.15 ms in the daylight orbit scene and from 7.85 to 4.95 ms during descent. These are isolated pass measurements. In-game FPS and loader compatibility remain hardware- and setup-dependent.

---

# EDPlanetaryFX FINAL — Windows x64

Историческая сборка EDPlanetaryFX-FINAL-Windows.zip · [Инструкция](README-RU.md) · [English](README-EN.md) · [Иллюстрированное руководство](START.html)

Неофициальная графическая модификация для Elite Dangerous: Odyssey на базе edworld (MIT). Добавляет объёмные облака, атмосферную дымку и свечение входа в атмосферу на планетах с поддерживаемой тонкой атмосферой. Финальная сборка для Windows x64.

## Возможности

- Объёмные нижние облака с выраженными участками и просветами; верхний слой тоньше и рассчитывается с числом шагов по длине луча.
- Учёт глубины сцены: рельеф и элементы кабины ограничивают луч; без данных глубины используется средний радиус планеты, чтобы скрыть облака на обратной стороне.
- Отдельные профили плотности газа и аэрозолей. Дымка учитывает тень планеты и расстояние до рельефа.
- Свечение при снижении в режиме планирования рассчитывается по свежим данным Status.json; скорость оценивается по изменению высоты и углу траектории.
- Параметры планеты берутся из Status.json и последних записей Scan в журнале игры; при отсутствии подходящих данных используются оценки по типу газа.
- Надпись в углу экрана (`build_info = 3`) — `EDPlanetaryFX FINAL`.
- Настройки в `edworld.ini`: `atmosphere_scatter`, `upper_clouds`, `haze_strength`, `entry_glow`.

## Установка и обновление

1. Полностью закрой Elite Dangerous. Сохрани текущие `d3d11.dll` и `edworld.ini` в отдельную папку вне игры.
2. Распакуй архив в отдельную папку. Скопируй только `d3d11.dll` и `edworld.ini` рядом с `EliteDangerous64.exe`. В Steam это обычно `steamapps\common\Elite Dangerous\Products\elite-dangerous-odyssey-64`.
3. Если используешь цепочку графических модов, перенеси свою строку `next` из предыдущего INI. Не подключай другие версии EDPlanetaryFX через `next`.
4. Запусти Odyssey и выбери планету с тонкой атмосферой, например HIP 35985 6 b. Посмотри облака над кабиной, дальний рельеф и дымку у поверхности; свечение у края зависит от свежих данных планирования.

**Откат:** закрой игру и верни сохранённые файлы. Для проверки без мода временно убери оба файла EDPlanetaryFX из каталога игры и восстанови исходную конфигурацию других загрузчиков, если они использовались.

**Настройка и устранение неполадок:** иллюстрированная инструкция, параметры и поддержка — в `START.html`. Краткое описание — в `README-RU.md` / `README-EN.md`. Лог работы — `edworld.log` и `edworld.draw.log` рядом с DLL. Запросы к EDSM в поставляемой конфигурации отключены; Status.json и Scan читаются локально.

## Важно

- Проверено в тестовом приложении и рендерере D3D11 (47 синтетических кадров, smoke-тест). В игре возможны отличия, зернистость, снижение FPS и несовместимость с обновлениями игры или другими модами.
- Неофициальный проект, не связанный с Frontier Developments и не одобренный ею. Elite Dangerous — торговая марка Frontier Developments plc.
- Условия использования игры: https://store.steampowered.com/eula/359320_eula_0
- Авторство и лицензии: `LICENSE`, `NOTICE`, `licenses/`.

## Контрибьюторы

- **Artur Bać** — автор [edworld](https://github.com/arturbac/edworld), основы проекта.
- **OpenAI** — помощь в разработке и подготовке релиза.
- **Claude (Anthropic)** — помощь в разработке и подготовке релиза.

## SHA-256

```text
de6785a4365808c7cb453d49278c49b154807bff39cc682e3e6169ca94dd992e  EDPlanetaryFX-FINAL-Windows.zip
621c20afeccc4a03fd9c530dd100738c317427ad8b6591cce98eda71e64cb56d  d3d11.dll
6afd9925b2d6a68ecdb0afe22f5a458552bc552e15238a41df5812fe63db29d0  edworld.ini
```
