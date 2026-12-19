# EDAtmosphere

**[Скачать Preview 7 для Windows x64](https://github.com/deez888/EDAtmosphere/releases/download/preview-7/EDAtmosphere-Preview-7-Windows.zip)** · [Установка](docs/INSTALL-RU.md) · [Проверить файлы](docs/VERIFY.md) · [English](README-EN.md) · [Научная модель](docs/SCIENCE-RU.md) · [Смотреть EDAtmosphere на YouTube](https://www.youtube.com/watch?v=OBNBOa6ZMzE)

![Туман между горными грядами с высоты 598 м в Elite Dangerous Odyssey](media/screenshots/cockpit.png)

На высоте 598 м хорошо видно, как светлая дымка заполняет низины, а вершины выступают над ней. **EDAtmosphere** добавляет погоду на существующих планетах Elite Dangerous Odyssey.

**В Preview 7** дождь и ледяные частицы видны у поверхности пешком, из корабля, истребителя и ТРП. Ветер, дождь и лёд звучат по-разному. В кабинах наружный шум приглушён и слышны отдельные удары по обшивке. Облачность зависит от условий на высоте каждого слоя. В плотных водяных облаках при подходящей температуре возможны короткие вспышки. Отключить их можно в edworld.ini через `cloud_lightning = 0`.

[Сравнение в тестовой сцене](docs/preview/flash_on.png) · [Тот же кадр без вспышки](docs/preview/flash_off.png)

[Ливень в тестовой сцене](docs/preview/walk_rain.png) · [Тот же кадр без дождя](docs/preview/walk_dry.png) · [Ледяные частицы пешком](docs/preview/walk_ice.png)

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

1. Закройте игру и распакуйте [архив релиза](https://github.com/deez888/EDAtmosphere/releases/tag/preview-7).
2. Найдите папку Odyssey с `EliteDangerous64.exe`. Сохраните копии прежних `d3d11.dll` и `edworld.ini`.
3. Скопируйте эти два файла из архива рядом с EXE и запустите игру. Если у вас уже есть другой графический загрузчик, сначала проверьте [совместимость и порядок обновления](docs/INSTALL-RU.md).

В комплекте все погодные эффекты включены. В распакованном архиве откройте `preview.html`, чтобы сравнить двенадцать тестовых сцен с помощью ползунка.

[Сборка и тесты](docs/BUILD-RU.md) · [История версий](CHANGELOG.md) · [Планы](docs/ROADMAP-RU.md)

## Участники · Contributors

- [deez888](https://github.com/deez888) — автор проекта, художественное направление, игровые испытания и скриншоты.
- [Artur Bać](https://github.com/arturbac) — автор [edworld](https://github.com/arturbac/edworld), графической основы проекта.
- [OpenAI](https://openai.com/) — помощь в разработке через Codex, включая шейдеры, численные проверки и документацию.

[![Поддержать проект](media/support/button.svg)](SUPPORT.md)

Неофициальный проект сообщества. Elite Dangerous и изображённые игровые материалы принадлежат Frontier Developments. [MIT](LICENSE) · [Авторы и лицензии компонентов](NOTICE)
