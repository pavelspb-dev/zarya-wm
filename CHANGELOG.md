# Changelog

Все значимые изменения Zarya WM документируются в этом файле.
Формат основан на [Keep a Changelog](https://keepachangelog.com/ru/1.1.0/),
проект следует [семантическому версионированию](https://semver.org/lang/ru/).

## [Unreleased]

### Добавлено
- Частичная поддержка _MOTIF_WM_HINTS

### Исправлено
- https://github.com/pavelspb-dev/zarya-wm/issues/4 Проблема с отрисовкой фона рабочего стола

## [0.2] — 2027-01-02

### Добавлено
- run.sh для тестового запуска в Xephyr
- Отрисовка фона(.jpg) с помощью zarya-bg
- Переключение раскладок клавиатуры с помощью Alt+Shift и/или Super+Space(настраивается в def.h)

### Исправлено
- https://github.com/pavelspb-dev/zarya-wm/issues/1 Некорректное закрытие окон, поддерживающих WM_DELETE_WINDOW
- https://github.com/pavelspb-dev/zarya-wm/issues/2 _NET_ACTIVE_WINDOW и _NET_CLIENT_LIST не обновляются без WM_DELETE_WINDOW
- https://github.com/pavelspb-dev/zarya-wm/issues/3 UAF

## [0.1] — 2027-01-01

### Добавлено
- Отрисовка рамок с кнопками «развернуть/восстановить», «свернуть» и «закрыть»
- Перемещение и ресайз окон
- Изменение курсора при наведении на кнопки или края фрейма
- Частичная поддержка EWMH/ICCCM

[Unreleased]: https://github.com/pavelspb-dev/zarya-wm/compare/v0.2...HEAD
[0.2]: https://github.com/pavelspb-dev/zarya-wm/releases/tag/v0.2
[0.1]: https://github.com/pavelspb-dev/zarya-wm/releases/tag/v0.1
