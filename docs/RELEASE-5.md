# EDPlanetary Effects · Preview 5

[Скачать для Windows x64](https://github.com/deez888/EDPlanetary-Effects/releases/download/preview-5/EDPlanetary-Effects-Preview-5-Windows.zip) · [Установка](https://github.com/deez888/EDPlanetary-Effects/blob/preview-5/docs/INSTALL-RU.md) · [Видео EDAtmosphere с 0:29](https://www.youtube.com/watch?v=OBNBOa6ZMzE&t=29s)

Внутри плотных водяных облаков теперь можно увидеть короткие вспышки. Для каждой планеты мод оценивает насыщение на высоте двух облачных слоёв. Выбор зависит от состава атмосферы и доступных данных сканирования. Вспышки можно отключить через `cloud_lightning = 0`. Разрядов до поверхности и грома в этой версии нет.

![Вспышка в синтетической сцене D3D11](https://raw.githubusercontent.com/deez888/EDPlanetary-Effects/preview-5/docs/preview/flash_on.png)

Откройте `preview.html` из распакованного архива, чтобы сравнить 11 пар тестовых кадров. Для установки закройте игру, сохраните прежние файлы и скопируйте `d3d11.dll` и `edworld.ini` рядом с `EliteDangerous64.exe`. Все эффекты включены. DLL без подписи Authenticode.

## Производительность

Верхний слой пропускает расчёт деталей в прозрачных областях. В синтетических сценах D3D11 при 1280×720 время прохода с дождём изменилось с 1,846 до 1,832–1,833 мс. В долине с туманом было 1,589–1,590 мс, стало 1,566–1,583 мс. На пике вспышки 2,074 мс против 2,067–2,076 мс при выключенных вспышках. Малые различия могут объясняться разбросом измерений. Проверены 69 сцен при 320×160 и 960×480, 65 прежних кадров в каждом разрешении уложились в допуски при прежних настройках. В самой игре FPS не измерялся.

## English

Preview 5 evaluates condensation at eight heights. Dense, moist clouds can light up briefly when a mixed-phase layer is plausible. This is a visual approximation. No ground strikes or thunder. Set `cloud_lightning = 0` to disable flashes. The linked video shows the earlier EDAtmosphere project. The ZIP includes eleven synthetic comparisons and a bilingual guide.

[Install](https://github.com/deez888/EDPlanetary-Effects/blob/preview-5/README-EN.md) · [Science](https://github.com/deez888/EDPlanetary-Effects/blob/preview-5/docs/SCIENCE-EN.md) · [Verify download](https://github.com/deez888/EDPlanetary-Effects/blob/preview-5/docs/VERIFY.md)

## SHA-256

`237e9c2d16c9fcefa59095beed64d04b57732c08834c60a3a6b5099364233d7d`
