# Сборка и проверка

Нужны Windows x64, Visual Studio 2022 Build Tools с Windows SDK, LLVM с clang-cl, CMake 3.29+, Ninja, Git и Python 3.10+. tools/build-windows.cmd ожидает стандартный путь к VsDevCmd.bat для Build Tools. При другой установке поправь переменную VS в скрипте. Если clang-cl отсутствует в PATH, задай EDATM_LLVM как каталог с clang-cl.exe.

Из корня проекта в PowerShell

    .\tools\prepare-local.ps1
    .\tools\build-windows.cmd
    python -m unittest discover -s test -p test_planetary_fronts.py -v
    python test\physics_cases.py .\build\native\test\physics_probe.exe
    .\tools\smoke-windows.ps1
    .\build\native\test\render_test.exe .\build\native\preview5 .\build\native\publish4
    .\build\native\test\render_test.exe .\build\native\preview5-large .\build\native\publish4-large --large
    .\build\native\test\render_test.exe .\build\native\bench-flash flash --bench 1280 720
    .\build\native\test\render_test.exe .\build\native\bench-fog fog --bench 1280 720
    .\build\native\test\render_test.exe .\build\native\bench-dust dust --bench 1280 720
    .\build\native\test\render_test.exe .\build\native\bench-rain rain --bench 1280 720
    python tools\package_planetary.py

Проверь коды возврата команд. Render test использует D3D11 и может требовать совместимого GPU. Без эталонных изображений он проверяет численные свойства, но не подтверждает визуальное совпадение. Готовый ZIP находится в dist.

Второй аргумент в первой команде render_test указывает каталог эталонов. Для Preview 5 каталоги publish4 и publish4-large содержали эталоны из Preview 4. В свежем клоне можно убрать второй путь и оставить --large для большого разрешения. Сравнение учитывает допуски. Каталоги вывода и эталонов должны различаться. Режимы fog, dust, rain и flash сравнивают медиану времени прохода D3D11 в четырёх сериях по 60 кадров после прогрева. Замер не включает игру.

Для обновления галереи после проверки замени одноимённые PNG в docs/preview кадрами из build/native/preview5-large. Скрипт упаковки берёт изображения из docs/preview.

Подготовка зависимостей разворачивает зафиксированные Git bundles из vendor. Рабочие файлы edplugin_common и build не входят в Git. Сборка не устанавливает мод в игру.

## Подпись будущих сборок

Для [Authenticode](https://learn.microsoft.com/en-us/windows/win32/seccrypto/signtool) нужен доверенный сертификат подписи кода с доступным закрытым ключом в CurrentUser/My и Windows SDK x64. Выберите отпечаток своего сертификата из первой команды.

    Get-ChildItem Cert:\CurrentUser\My -CodeSigningCert | Select-Object Subject, Thumbprint, NotAfter, HasPrivateKey
    python tools/package_planetary.py --sign ОТПЕЧАТОК

Упаковщик подписывает временную копию DLL с SHA-256 и запрашивает метку времени RFC 3161 у DigiCert. Отпечаток SHA-1 служит для выбора сертификата. После проверки SignTool результат записывается в `dist/signed`. При ошибке подписи или проверки команда завершается без создания нового ZIP. Без `--sign` остаётся обычная локальная сборка. Секретные ключи в Git не добавляйте.

Для нового выпуска обновите версию в упаковщике, проверьте подписанную DLL и создайте черновик с новым тегом. Загрузите ZIP и контрольную сумму, сверьте их до публикации. Для будущих релизов включена [неизменяемость](https://docs.github.com/en/code-security/concepts/supply-chain-security/immutable-releases). [Проверка Preview 4](VERIFY.md) относится только к исходным файлам этого выпуска.
