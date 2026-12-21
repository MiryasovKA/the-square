# The Square

Семестровый проект (РТУ МИРЭА). Головоломка с перемещением клеток: игрок сдвигает строки (клавиши 1–6) и столбцы (клавиши A–F), Shift — обратный сдвиг. Игровая логика вынесена в скрипт `game.lua` и исполняется встроенным интерпретатором Lua 5.5.

## Технологии

- **C99** — основной код игры
- **SDL3** (3.4.22) — графика и ввод
- **Lua 5.5.1** (встроенный) — игровая логика в `game.lua`
- **Emscripten** — сборка в WebAssembly для запуска в браузере
- **Docker / Ubuntu 24.04** — Linux-сборка и тесты

## Платформы

| Платформа | Цель сборки | Артефакт |
|-----------|-------------|----------|
| Windows (MinGW) | `make program` | `program.exe` |
| Linux (Docker) | `make program` | `program` |
| Web (Emscripten) | `make web` | `game.html`, `game.js`, `game.wasm` |

## Требования

### Windows
- MinGW-w64 (`gcc.exe`) — в проекте: `E:\rkps\mingw64\bin`
- SDL 3.4.22 (prebuilt MinGW): `E:\rkps\SDL3-3.4.22\x86_64-w64-mingw32`
- Исходники Lua 5.5.1: `E:\rkps\lua-5.5.1\src`
- emsdk: `D:\emsdk`

### Linux / Docker
- Docker Desktop (WSL2-бэкенд)

## Сборка

### Windows

```bat
make program
```

### Тесты логики

```bat
make test
```

Ожидаемый вывод: `PASS: 0 failure(s)`. Тесты прогнаны на Windows и Linux.

### Web (Emscripten)

```bat
make web
make webrun
```

`make web` собирает `game.html` + `game.js` + `game.wasm` (файл `game.lua` упаковывается внутрь через `--preload-file`). `make webrun` запускает локальный сервер через `emrun` — открывается `http://localhost:8000/game.html`.

### Linux через Docker

Образ собирается из `Dockerfile` (Ubuntu 24.04 + Lua 5.5.1 + SDL 3.4.22 из исходников):

```bat
docker build -t the-square .
```

Сборка и тесты в контейнере:

```bat
docker run --rm -v "$(pwd)":/src -w /src the-square make program
docker run --rm -v %cd%:/src -w /src the-square make test
```

Headless-запуск (без окна, с фиктивным видеодрайвером):

```bat
docker run --rm -v %cd%:/src -w /src -e SDL_VIDEODRIVER=dummy the-square ./program
```

### Окно игры из контейнера (WSLg)

Из терминала Ubuntu (WSL), при включённой WSL-интеграции Docker Desktop:

```bash
cd /mnt/d/proekt
docker run --rm -it -e DISPLAY=$DISPLAY -v /tmp/.X11-unix:/tmp/.X11-unix \
  -v "$(pwd)":/src -w /src the-square ./program
```

## Управление

- `1`–`6` — сдвиг строки
- `A`–`F` — сдвиг столбца
- `Shift` — обратный сдвиг

## Структура проекта

```
proekt/
├── game.c        — основной код игры (SDL3 + встроенный Lua)
├── game.lua      — игровая логика на Lua
├── test_logic.c  — модульные тесты логики
├── Makefile      — единый Makefile для Windows и Linux (автоопределение ОС)
├── Dockerfile    — среда Linux-сборки (Ubuntu 24.04, Lua, SDL3)
└── README.md
```

## Примечания

- Makefile определяет ОС по переменной `OS` (make в Windows всегда задаёт `OS=Windows_NT`).
- В новых выпусках emsdk обёртки emcc/emrun — исполняемые файлы `.exe` (не `.bat`).
- Порт SDL3 для Emscripten включается флагом `-sUSE_SDL=3`; заголовки SDL в web-сборку не включаются отдельно.
