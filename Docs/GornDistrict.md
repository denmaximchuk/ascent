# Горн — первый район v0.03

Открыть ascent.uproject и нажать Play с Default Player Start. Подойти к борту, отпустить WASD, нажать E, затем I. После запуска W даёт газ, S тормозит и включает задний ход, A/D поворачивают, пробел включает ручник. C меняет обзор, мышь поворачивает голову, R возвращает взгляд. Выход по E после остановки.

## Маршруты

Размер внутри ограждения около 498 × 498 м. Восток соответствует +X, юг +Y. Старт во дворе на северо-западе. SUV смотрит вдоль улицы к заводу. На первом большом перекрёстке прямо — завод, направо — центральная улица к гаражам и АЗС. Внешнее кольцо проходит по осям ±190 м, ширина двухполосной дороги 7 м. Внешние продолжения улиц закрыты. Выделенный гараж № 17 находится в первом ряду со стороны центральной улицы.

[Двор](Gorn/01_Court.png) · [Салон](Gorn/02_Driver.png) · [Завод](Gorn/03_Works.png) · [Гаражи](Gorn/04_Garages.png) · [Заправка](Gorn/05_Fuel.png) · [Район](Gorn/06_District.png)

## Устройство и происхождение

[Карта](../Content/Gorn/Maps/L_Gorn_District01.umap) содержит PlayerStart, источники света и звука, текстовые вывески и группы [AGornBatch](../Source/ascent/GornBatch.h). У каждого экземпляра группы один InstancedStaticMeshComponent. Геометрия сохранена в уровне. Для старта не нужны Python и повторная генерация. AAscentWalkGameMode создаёт машину после появления игрока. Резервный уровень VehicleBasic сохранён.

Шаблон содержал сегмент трассы, конус, туннель и материалы полигона. Для района использованы стандартные формы Engine/BasicShapes в рамках лицензии Unreal Engine. Планировка, модули, оформление, текстуры и шум ветра с промышленным гулом созданы для ASCENT. Сторонних скачанных материалов и записей нет. Автомобиль сохраняет [авторство и лицензию CC BY 4.0](../SourceAssets/Vehicles/LuxurySUV/CREDITS.md). Символика ARDEN и цифры на АЗС декоративные.

- [GornSurfaces.py](../Tools/Unreal/GornSurfaces.py) создаёт процедурные PNG и WAV стандартным Python. [GornMaterials.py](../Tools/Unreal/GornMaterials.py) импортирует их и создаёт материалы через Unreal Python.
- [District.py](../Tools/Unreal/District.py) задаёт координаты в метрах. [Gorn.py](../Tools/Unreal/Gorn.py) заменяет объекты с тегом District01 и сохраняет карту. Ручные изменения этих объектов будут потеряны. Из корня проекта после сборки редактора команду ниже можно применить для пересборки карты. Для первого импорта поверхностей заменить Gorn.py на GornMaterials.py и -NullRHI на -AllowCommandletRendering -RenderOffscreen.

```powershell
& 'C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/ascent.uproject" '-EnablePlugins=PythonScriptPlugin,EditorScriptingUtilities' -run=pythonscript "-script=$PWD/Tools/Unreal/Gorn.py" -NullRHI -unattended -nop4 -NoLiveCoding
```

## Проверки и ограничения

[Ascent.TestGorn](../Source/ascent/Tests/GornTest.cpp) проверяет опору дороги, свободный коридор шириной 2,5 м, повороты кольца, подъезды, коллизии четырёх зданий и разгон до третьей передачи. Автомобиль физически проезжает прямую из двора через центральную улицу. Остальные маршруты проверены геометрически. Первые два снимка сняты глазами игрока, остальные — тестовой камерой в запущенной игре.

```powershell
& 'C:/Program Files/Epic Games/UE_5.9/Engine/Binaries/Win64/UnrealEditor-Cmd.exe' "$PWD/ascent.uproject" -game -RenderOffscreen -ResX=1600 -ResY=900 -Windowed -NoSound -unattended -nop4 '-ExecCmds=Ascent.TestGorn' -NoLiveCoding -benchmark -seconds=45
```

Кадры пишутся в Saved/Gorn. Сценарий Ascent.TestCameras из [дорожной карты](Roadmap.md) запускается на Горне без аргумента VehicleBasic. В ходе проверки редактор сообщал о переполнении очереди виртуальных теней VSM. Нужна проверка нагрузки на длинной поездке. Растительность и дальние здания упрощены, рельеф почти плоский. Дым не добавлен. У гаражей, завода и АЗС пока нет интерактивных функций. Ручная приёмка и оценка звука на слух ожидаются.
