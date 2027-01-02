# Zarya WM

![Zarya WM v0.2](screenshotes/zarya-wm-0.2.png)

Zarya WM -- лёгкий оконный менеджер, написанный на C + XCB.

Проект учебный, на данный момент находится на ранней стадии разработки.

На данный момент поддерживает:
1) Отрисовку рамок с кнопками «развернуть/восстановить», «свернуть» и «закрыть».
2) Передвижение и ресайз окон.
3) Всплытие окна при наведении (можно отключить в def.h).
4) Изменение курсора при наведении на кнопки/края окон.
5) Частичную поддержку EWMH (см. EWMH_FEATURES в src/def.h).
6) Отрисовка фона(zarya-bg, только .jpg)
7) Переключение раскладок клавиатуры с помощью Alt+Shift и/или Super+Space(настраивается в def.h)
8) Частичная поддержка _MOTIF_WM_HINTS

## Как скомпилировать

### Требования
- Linux с X11 (Xorg или вложенный Xephyr)
- Компилятор с поддержкой C23 (рекомендуется GCC 14+)
- pkg-config
- libxcb с заголовками
- xkb

Опционально:
- libjpeg-turbo для zarya-bg

### Установка зависимостей

```bash
# Debian/Ubuntu
sudo apt install gcc pkg-config libxcb1-dev xserver-xephyr alacritty libjpeg-turbo8-dev libxcb-xkb-dev

# Fedora
sudo dnf install gcc pkgconf-pkg-config libxcb-devel xorg-x11-server-Xephyr alacritty libjpeg-turbo-devel libxcb-xkb-devel

# Arch Linux
sudo pacman -S gcc pkgconf libxcb xorg-server-xephyr alacritty libjpeg-turbo libxcb-xkb
```

### Компиляция
```bash
chmod +x build.sh
./build.sh
```

Скрипт компилирует Zarya WM и zarya-bg с помощью GCC, результат компиляции будет в build/.

Если Вы хотите скомпилировать только WM, используйте build-wm.sh. Для zarya-bg -- build-bg.sh.

### Запуск
Запуск в Xephyr -- с помощью run.sh.

При запуске на основном X-сервере:
```bash
# если файла не было
echo "#!/bin/bash" > ~/.xinitrc
echo "exec /путь/к/zaryawm" >> ~/.xinitrc
chmod +x ~/.xinitrc

# если файл уже был (но никакой другой WM сейчас не запускается)
echo "exec /путь/к/zaryawm" >> ~/.xinitrc
```

Рекомендуется выполнить `setxkbmap us,ru`, чтобы переключение между раскладками работало.


## Структура проекта
```
src/
    main.c           - точка входа и цикл обработки событий
    eventctl.c/.h    - хранит функции-обработчики событий
    wm.c/.h          - инициализация, атомы, логирование
    windowctl.c/.h   - управление окнами: рамки, перетаскивание, ресайз, фокус
    ewmh.c/.h        - EWMH, ICCCM
    visual.c/.h      - визуальные ресурсы и примитивы отрисовки
    keyboard.c/.h    - клавиатура(переключение раскладок)
    def.h            - настройки
zarya-bg/
    main.c           - zarya-bg
build.sh             - сборка
build-bg.sh          - сборка zarya-bg
build-wm.sh          - сборка WM
run.sh               - скрипт для тестового запуска в Xephyr. Требует наличие alacritty в системе
```

## Лицензия
Проект распространяется под лицензией MIT. Подробнее в файле LICENSE.
