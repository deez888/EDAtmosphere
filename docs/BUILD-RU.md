# Сборка и проверка

Нужны Windows x64, Visual Studio 2022 Build Tools с Windows SDK, LLVM с clang-cl, CMake 3.29+, Ninja, Git и Python 3.10+. tools/build-windows.cmd ожидает стандартный путь к VsDevCmd.bat для Build Tools. При другой установке поправь переменную VS в скрипте. Если clang-cl отсутствует в PATH, задай EDATM_LLVM как каталог с clang-cl.exe.

Из корня проекта в PowerShell

    .\tools\prepare-local.ps1
    .\tools\build-windows.cmd
    python -m unittest discover -s test -p test_planetary_fronts.py -v
    python test\physics_cases.py .\build\native\test\physics_probe.exe
    .\tools\smoke-windows.ps1
    .\build\native\test\render_test.exe .\build\native\preview4 .\build\native\preview3
    .\build\native\test\render_test.exe .\build\native\preview4-large --large
    .\build\native\test\render_test.exe .\build\native\bench-fog fog --bench 1280 720
    .\build\native\test\render_test.exe .\build\native\bench-dust dust --bench 1280 720
    .\build\native\test\render_test.exe .\build\native\bench-rain rain --bench 1280 720
    python tools\package_planetary.py

Проверь коды возврата команд. Render test использует D3D11 и может требовать совместимого GPU. Без эталонных изображений он проверяет численные свойства, но не подтверждает визуальное совпадение. Готовый ZIP находится в dist.

Второй аргумент в первой команде render_test указывает каталог эталонов. Для проверки Preview 4 использовались кадры Preview 3. Сравнение учитывает допуски. Каталоги вывода и эталонов должны различаться. Режимы fog, dust и rain сравнивают медиану времени прохода D3D11 в четырёх сериях по 60 кадров после прогрева. Замер не включает игру.

Для обновления галереи после проверки замени одноимённые PNG в docs/preview кадрами из build/native/preview4-large. Скрипт упаковки берёт изображения из docs/preview.

Подготовка зависимостей разворачивает зафиксированные Git bundles из vendor. Рабочие файлы edplugin_common и build не входят в Git. Сборка не устанавливает мод в игру.
