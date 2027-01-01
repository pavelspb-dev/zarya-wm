# Zarya WM

![Zarya WM v0.1](screenshotes/zarya-wm-0.1.png)

Zarya WM -- лёгкий оконный менеджер, написанный на C + XCB.

Проект учебный, на данный момент находится на ранней стадии разработки.

На данный момент поддерживает:
1) Отрисовку рамок с кнопками «развернуть/восстановить», «свернуть» и «закрыть».
2) Передвижение и ресайз окон.
3) Всплытие окна при наведении (можно отключить в def.h).
4) Изменение курсора при наведении на кнопки/края окон.
5) Частичную поддержку EWMH (см. EWMH_FEATURES в src/def.h).

## Как скомпилировать

### Требования
- Linux с X11 (Xorg или вложенный Xephyr).
- Компилятор с поддержкой C23 (рекомендуется GCC 14+).
- pkg-config.
- libxcb с заголовками.

### Установка зависимостей

```bash
# Debian/Ubuntu
sudo apt install gcc pkg-config libxcb1-dev xserver-xephyr alacritty

# Fedora
sudo dnf install gcc pkgconf-pkg-config libxcb-devel xorg-x11-server-Xephyr alacritty

# Arch Linux
sudo pacman -S gcc pkgconf libxcb xorg-server-xephyr alacritty
```

### Компиляция
```bash
chmod +x build.sh
./build.sh
```

Скрипт компилирует Zarya WM и zarya-bg с помощью GCC, результат компиляции будет в build/.

Если Вы хотите скомпиллировать только WM, используйте build-wm.sh. Для zarya-bg -- build-bg.sh.

### Запуск
Запуск в Xephyr -- примерно так:
```bash
Xephyr -br -ac -noreset -screen 1800x800 :1 &
XEPHYR_PID=$!
sleep 1.5
DISPLAY=:1 build/zaryawm &
ZARYAWM_PID=$!
sleep 0.2
DISPLAY=:1 /путь/к/бинарнику/панели &
PANEL_PID=$!
wait "$ZARYAWM_PID"
kill "$PANEL_PID"
kill "$XEPHYR_PID"
```

При запуске на основном X-сервере:
```bash
# если файла не было
echo "#!/bin/bash" > ~/.xinitrc
echo "exec /путь/к/zaryawm" >> ~/.xinitrc
chmod +x ~/.xinitrc

# если файл уже был (но никакой другой WM сейчас не запускается)
echo "exec /путь/к/zaryawm" >> ~/.xinitrc
```

## Структура проекта
```
src/
    main.c           - точка входа и цикл обработки событий
    eventctl.c/.h    - хранит функции-обработчики событий
    wm.c/.h          - инициализация, атомы, логирование
    windowctl.c/.h   - управление окнами: рамки, перетаскивание, ресайз, фокус
    ewmh.c/.h        - EWMH, ICCCM
    visual.c/.h      - визуальные ресурсы и примитивы отрисовки
    def.h            - настройки
build.sh             - сборка
run.sh               - скрипт для тестового запуска в Xephyr. Требует наличие alacritty в системе
```

## Лицензия
Проект распространяется под лицензией MIT. Подробнее в файле LICENSE.
