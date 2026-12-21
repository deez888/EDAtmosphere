# Сборка и проверка Windows x64

Нужны Git, Python 3, CMake 3.29+, Ninja, Visual Studio 2022 с компонентом C++ x64, Windows SDK с FXC x64 и LLVM clang-cl 20.1.8. `tools/build-windows.cmd` находит инструменты Visual Studio через `vswhere`. Для другой установки задайте `EDATM_VSDEVCMD` путём к `VsDevCmd.bat`. `EDATM_LLVM` указывает каталог с `clang-cl.exe`.

Из корня свежего клона запустите в PowerShell.

```powershell
.\tools\prepare-local.ps1
.\tools\build-windows.cmd
if ($LASTEXITCODE) { exit $LASTEXITCODE }
.\tools\smoke-windows.ps1
New-Item -ItemType Directory -Force build/verify | Out-Null
.\build\native\test\render_test.exe build/verify/320 --size 320 160
if ($LASTEXITCODE) { exit $LASTEXITCODE }
.\build\native\test\render_test.exe build/verify/640 --size 640 320
if ($LASTEXITCODE) { exit $LASTEXITCODE }
$zip = .\tools\package-windows.ps1
.\tools\test-installer.ps1 -Archive $zip
python tools/package_planetary.py --output-dir dist
```

`prepare-local.ps1` восстанавливает четыре зависимости из закреплённых Git bundles и проверяет SHA‑256 CPM. Генератор шрифта использует стандартную библиотеку Python и сохранённый TTF. FXC компилирует шейдеры при сборке. Для независимой установки LLVM есть `tools/bootstrap-windows.ps1 -DownloadLLVM` с проверкой SHA‑256 загрузки.

`build/native/edworld/edworld.dll` — Windows x64 DLL. В `dist` создаётся архив с версией из `VERSION`, его SHA‑256 и внутренний манифест файлов. ZIP собирается в фиксированном порядке с нормализованными датами и проверяется повторным чтением. Инструменты сборки, путь отладочной информации и данные версии могут менять байты DLL между хостами. Для сопоставимых исходных сборок фиксируйте версию SDK, компилятора, CMake и ревизию проекта.

Установщик проверяется на временном каталоге с тестовым именем EXE. Smoke и синтетические сцены можно запускать на WARP через `$env:EDATM_TEST_WARP='1'`. Для бенчмарка снимите переменную и используйте физический GPU.

```powershell
.\build\native\test\render_test.exe build/verify/320 suite --bench 1920 1080
.\build\native\test\render_test.exe build/verify/320 constants --bench 1280 720
```

`suite` пишет среднее, p50, p95 и p99 времени GPU, время отправки команд CPU и номинальный объём текстур прохода. `constants` сравнивает вычисление параметров с кэшем и без кэша. В строке `disabled` модовый проход пропущен. Игровой рендер, Present и игровая телеметрия в этой серии не участвуют.

GitHub Actions собирает Windows x64, запускает проверки на WARP и сохраняет ZIP как артефакт. Workflow не публикует релиз. Хост и состав SDK описаны в документации runner. [Windows Server 2022 runner](https://github.com/actions/runner-images/blob/main/images/windows/Windows2022-Readme.md).
