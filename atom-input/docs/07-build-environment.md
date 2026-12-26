# 07. Окружение сборки (установлено на этой машине)

Дата настройки: 2026-12-15.

## Что установлено / найдено

| Компонент | Версия | Расположение / примечание |
|---|---|---|
| Visual Studio 2022 Community | MSVC 14.44 | `C:\Program Files\Microsoft Visual Studio\2022\Community` |
| Visual Studio 18 Community | MSVC 14.50 (используется сборкой) | `C:\Program Files\Microsoft Visual Studio\18\Community` |
| Windows SDK | 10.0.26100.0 | `C:\Program Files (x86)\Windows Kits\10` |
| CMake | 4.4.4 | `C:\Program Files\CMake\bin\cmake.exe` |
| Ninja | установлен через winget | `%LOCALAPPDATA%\Microsoft\WinGet\Links\ninja.exe` |
| Git / Git LFS | 2.56.1 / 3.8.1 | `C:\Program Files\Git\cmd\git.exe` |
| Python | 3.15 (`py`), 3.14 (`python` msys64) | `py -3.15` используется для pip-инструментов |
| Rust / Cargo | 1.100.0, target `x86_64-pc-windows-msvc` | `%USERPROFILE%\.cargo\bin` |
| Vulkan SDK | 1.4.363.0 | `C:\VulkanSDK\1.4.363.0` (установлен через `winget install KhronosGroup.VulkanSDK`) |
| clang-format | 20.1.8 | `%APPDATA%\Python\Python315\Scripts\clang-format.exe` (pip, версия совпадает с CI) |
| ruff | 0.16.10 | `%APPDATA%\Python\Python315\Scripts\ruff.exe` (pip, версия из CI) |

## Исходники клиента

- Клон BestClient-Light: `C:\Users\AsyL1ght\Documents\BestClient-Light`
  - ветка: `feature/atom-input` (создана от `main`, коммит `70441ae`)
  - клон неглубокий (`--depth 1`), сабмодуль `ddnet-libs` инициализирован
    (`c0e6703`), общий размер ~510 МБ
- Локальный коммит в ветке `feature/atom-input`:
  - `build: link synchronization.lib for newer Rust std with MSVC` —
    добавление `synchronization.lib` в `PLATFORM_LIBS` для MSVC (`CMakeLists.txt`,
    блок `TARGET_OS STREQUAL "windows"`). Без этого линковка `DDNet.exe` падает с
    `LNK2019: __imp_WaitOnAddress / __imp_WakeByAddressSingle / __imp_WakeByAddressAll`
    на Rust 1.100 + MSVC.

## Сборка

Скрипт-обёртка: `atom-input/scripts/build-client.ps1`. `scripts/build_client_debug.bat`
в репозитории также исправлен (`0d9e139`): путь к Visual Studio теперь ищется через
`vswhere.exe` (с запасными путями Common), захардкоженный `E:\visual-studio`
убран.

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File "C:\Users\AsyL1ght\Documents\atom-input\scripts\build-client.ps1" `
  -Root "C:\Users\AsyL1ght\Documents\BestClient-Light" -Config Debug -Target everything -Reconfigure
```

Что делает скрипт:
- находит Visual Studio через `vswhere` и вызывает `vcvars64.bat`;
- находит Vulkan SDK в `C:\VulkanSDK` / `C:\Program Files\Khronos\VulkanSDK`;
- конфигурирует `build-debug` (или `build-release`) с
  `-G Ninja -DDEV=ON -DPREFER_BUNDLED_LIBS=ON -DDOWNLOAD_GTEST=ON -DCLIENT=ON -DSERVER=OFF -DTOOLS=OFF -DVULKAN=ON`;
- собирает `everything`.

Результат первой успешной сборки:
- `C:\Users\AsyL1ght\Documents\BestClient-Light\build-debug\DDNet.exe` (~29 МБ, Debug)
- `C:\Users\AsyL1ght\Documents\BestClient-Light\build-debug\bestclient-light-updater.exe`
- `VULKAN:BOOL=ON`, компилятор MSVC 14.50, `PREFER_BUNDLED_LIBS:BOOL=ON`

## Запуск

Клиент портативный, установщик не требуется:
```powershell
Start-Process "C:\Users\AsyL1ght\Documents\BestClient-Light\build-debug\DDNet.exe" -WorkingDirectory "C:\Users\AsyL1ght\Documents\BestClient-Light"
```
Рабочая директория важна: клиент ищет `data/` и конфиги относительно неё.

## Проверка стиля

```powershell
cd C:\Users\AsyL1ght\Documents\BestClient-Light
& "$env:APPDATA\Python\Python315\Scripts\clang-format.exe" -i src/game/client/components/bestclient-light/atom_input.h src/game/client/components/bestclient-light/atom_input.cpp
py scripts/fix_style.py --dry-run
```

## Быстрая пересборка после правок

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File "C:\Users\AsyL1ght\Documents\atom-input\scripts\build-client.ps1" -Target everything
```
(без `-Reconfigure` — конфигурация уже готова, пересобираются только изменённые файлы)

Для проверки FPS используйте Release-сборку:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File "C:\Users\AsyL1ght\Documents\atom-input\scripts\build-client.ps1" -Config Release -Target everything
```

В текущей конфигурации `build-debug`/`build-release` `SERVER=OFF`, поэтому
`testrunner` (GTest) не собирается, хотя `DOWNLOAD_GTEST=ON` в кэше. Для
модульных тестов нужна отдельная конфигурация с `-DSERVER=ON` (и GTest),
существующие 205 целей клиента при этом не должны ломаться. Пользовательские
ручные проверки — в `05-testing-and-validation.md` (A/B/C/D/E).
