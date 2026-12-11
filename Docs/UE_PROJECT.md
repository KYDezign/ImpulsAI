# ImpulsAI · Ведение проекта Unreal Engine

## Практика для СТРИМа

Цель — принять изменение проекта по сохранённым пакетам. Исходный каталог и снимок экрана дают контекст. В качестве подтверждения используй свежий результат проверки Asset Registry и повторной загрузки уровней. Статус running либо отсутствие файла означает незавершённую проверку.

1. Открой Content → ImpulsAI → Maps → L_Earth. До Play в Outliner должны быть Earth, Sun, EarthOverview в тематических папках. Workshop служит для проверки физических размеров.
2. Проверь наследование BP_GeoObject → BP_Earth. Папка World/Geography группирует акторы в редакторе. Наследование задаёт общий тип и поведение. Вложенность Scene Component задаёт локальное преобразование. Функциональный узел functionId определяет роль в предприятии. parentId обозначает состав экземпляров. relation указывает связь с другим объектом.
3. В редакторе используй стабильные английские имена. В интерфейсе используй русские подписи. Ключом служит ID. При совпадении названий записи сохраняются раздельно. Класс Asset передаёт геометрию с единицей м. Tank меняет форму на цилиндр и сохраняет единицу. Обратную ссылку на предка в составе отклоняй.
4. При переносе проверяй зависимости через Reference Viewer, переноси средствами Unreal, сверяй мягкие и жёсткие ссылки после сохранения. Внутренний корень ImpulsAI — /Game/ImpulsAI. Ссылки на штатные /Engine и /Script проверяй отдельно от внешних /Game. Удаление прежней копии допустимо после проверки нового пакета и резервирования.
5. Данные показателя вычисляй один раз. Его ключ, единицу, точность и значения используй и в таблице, и в экспорте. Карточку связывай с объектом по ID. Проверяй загрузку, пустые данные, ошибки и повторное открытие. Для пространственного UI нужен Widget Component в режиме World и отдельная проверка ввода. В текущей версии панели работают в Slate и встроенном браузере.
6. Выполни Scripts/check_packages.py в командлете Unreal. Прочитай Saved/Automation/editor-audit.json. Запиши статус, уровни, наследование, число пакетов и внешние проектные зависимости. Отдельно проверь игровое поведение в двух процессах. Из одного успешного запуска редактора нельзя вывести готовность AR/VR.

Контрольный пример. Виджету передали русское имя «Резервуар 1» как ключ объекта. Два экземпляра имеют одинаковое имя. Вердикт — исправить привязку на ID и проверить повторное открытие обоих паспортов. Если ресурс загружается только через redirector, исправить ссылки средствами UE, сохранить и проверить в новом процессе.

## Источники Epic

Общий подход к архитектуре и API описан в документации Epic. Один корень, функциональные узлы и правила языка — соглашения ImpulsAI. Доступные общие страницы относятся к UE 5.9; целевая установленная версия 5.8.3 требует проверки на месте.

- [Blueprint и C++](https://dev.epicgames.com/documentation/unreal-engine/coding-in-unreal-engine-blueprint-vs-cplusplus?lang=en-US)
- [Компоненты](https://dev.epicgames.com/documentation/en-us/unreal-engine/components-in-unreal-engine)
- [Outliner](https://dev.epicgames.com/documentation/unreal-engine/outliner-in-unreal-engine?lang=en-US)
- [Data Assets и наследование данных](https://dev.epicgames.com/documentation/en-us/unreal-engine/data-assets-in-unreal-engine)
- [Миграция](https://dev.epicgames.com/documentation/unreal-engine/migrating-assets-in-unreal-engine)
- [Reference Viewer](https://dev.epicgames.com/documentation/en-us/unreal-engine/reference-viewer-in-unreal-engine)
- [Перенаправления](https://dev.epicgames.com/documentation/unreal-engine/asset-redirectors-in-unreal-engine?lang=en-US)
- [UMG](https://dev.epicgames.com/documentation/unreal-engine/umg-best-practices-in-unreal-engine?lang=en-US)
- [Widget Components](https://dev.epicgames.com/documentation/unreal-engine/widget-components-in-unreal-engine?lang=en-US)
- [Data Validation 5.8](https://dev.epicgames.com/documentation/unreal-engine/API/Plugins/DataValidation?application_version=5.8)
