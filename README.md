# EDPlanetary Effects

**[Скачать Preview 4 для Windows x64](https://github.com/deez888/EDPlanetary-Effects/releases/download/preview-4/EDPlanetary-Effects-Preview-4-Windows.zip)** · [Установка](docs/INSTALL-RU.md) · [Проверить файлы](docs/VERIFY.md) · [English](README-EN.md) · [Научная модель](docs/SCIENCE-RU.md)

![Туман между горными грядами с высоты 598 м в Elite Dangerous Odyssey](media/screenshots/cockpit.png)

На высоте 598 м хорошо видно, как светлая дымка заполняет низины, а вершины выступают над ней. **EDPlanetary Effects** продолжает EDAtmosphere и добавляет погоду на существующих планетах Elite Dangerous Odyssey.

## С поверхности

| Оригинальная игра | С модом |
| :---: | :---: |
| [![Вид на долину без мода](media/screenshots/valley-stock.png)](media/screenshots/valley-stock.png) | [![Долина с облаками и дымкой](media/screenshots/valley-mod.png)](media/screenshots/valley-mod.png) |
| [![ТРП на фоне звёздного неба](media/screenshots/srv-stock.png)](media/screenshots/srv-stock.png) | [![ТРП под светлым облачным небом](media/screenshots/srv-mod.png)](media/screenshots/srv-mod.png) |

Игровые снимки с близких ракурсов. Нажмите на кадр, чтобы открыть оригинал.

## От орбиты до посадки

С орбиты видны два слоя облаков и протяжённые фронты. При снижении появляется свечение по краям кабины. У поверхности ветер переносит пыль и туман, а под облаками при подходящем составе и температуре возможны дождь и ледяные кристаллы. На ночной стороне ищите полярные сияния.

Параметры атмосферы мод берёт из игрового журнала. По ним он оценивает плотность газа и условия конденсации. Видимые склоны определяют, где собирается туман. [Формулы, исследования и ограничения](docs/SCIENCE-RU.md)

## Установка

1. Закройте игру и распакуйте [архив релиза](https://github.com/deez888/EDPlanetary-Effects/releases/tag/preview-4).
2. Найдите папку Odyssey с `EliteDangerous64.exe`. Сохраните копии прежних `d3d11.dll` и `edworld.ini`.
3. Скопируйте эти два файла из архива рядом с EXE и запустите игру. Если у вас уже есть другой графический загрузчик, сначала проверьте [совместимость и порядок обновления](docs/INSTALL-RU.md).

В комплекте все погодные эффекты включены. В распакованном архиве откройте `preview.html`, чтобы сравнить девять тестовых сцен с помощью ползунка.

[Сборка и тесты](docs/BUILD-RU.md) · [История версий](CHANGELOG.md) · [Планы](docs/ROADMAP-RU.md)

## Участники · Contributors

- [deez888](https://github.com/deez888) — автор проекта, художественное направление, игровые испытания и скриншоты.
- [Artur Bać](https://github.com/arturbac) — автор [edworld](https://github.com/arturbac/edworld), графической основы проекта.
- [OpenAI](https://openai.com/) — помощь в разработке через Codex, включая шейдеры, численные проверки и документацию.

[![Поддержать проект](media/support/button.svg)](SUPPORT.md)

Неофициальный проект сообщества. Elite Dangerous и изображённые игровые материалы принадлежат Frontier Developments. [MIT](LICENSE) · [Авторы и лицензии компонентов](NOTICE)
