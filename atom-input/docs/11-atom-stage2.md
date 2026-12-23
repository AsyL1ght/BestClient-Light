# 11. Atom — этап 2, часть 1: Hermite-интерполяция и отдельные damping состояний (сделано)

Дата: 2026-12-24. Ветка клиента `feature/atom-input`, коммит клиента `b226733`.

## Новые/изменённые настройки

| Переменная | Скрипт | По умолч. | Диапазон | Смысл |
|---|---|---|---|---|
| `BclAtomInputTurnDamp` | `bcl_atom_input_turn_damp` | 45 | 0..100 | Гашение смещения в состоянии TURN, % от Adaptation |
| `BclAtomInputFrozenDamp` | `bcl_atom_input_frozen_damp` | 50 | 0..100 | Гашение смещения в FROZEN (для себя и для других), % от Adaptation |
| `BclAtomInputInterp` | `bcl_atom_input_interp` | 3 | 1..4 | 1 Linear, 2 Cubic, 3 Smooth, 4 Hermite |

Итого переменных `BclAtomInput*` — 15 (13 прежних + 2 новых).

## 1. Буфер скоростей предсказания `m_aPredVel[200]`

- В `CClientData` (`src/game/client/gameclient.h`) рядом с `m_aPredPos[200]`
  добавлен `vec2 m_aPredVel[200]` (в единицах позиции за тик — `m_Vel` ядра).
- Заполняется во всех 5 точках записи `m_aPredPos`:
  - `gameclient.cpp`: предсказанный тик (`Tick == PredGameTick`), тик снимка
    (`m_aPredTick[...] = Tick` около строки 3413) и два места в обработке
    замороженных/текущих персонажей (~4623, ~4663);
  - `fast_practice.cpp`: обе точки записи при `fast_practice` (~1370, ~1451).
- Сброс не требуется: выборка идёт только после проверки `m_aPredTick`.

## 2. Hermite-интерполяция

- `CAtomInput::InterpolateHermite(PrevPos, CurPos, PrevVel, CurVel, Fraction)`:
  классический кубический Hermite `H00`, `H10`, `H01`, `H11`; скорости
  используются напрямую (позиция/тик), без пересчёта на тикрейт.
- `InterpolateWithVel(...)`: при `bcl_atom_input_interp == 4` вызывает Hermite,
  иначе прежний `Interpolate` (Linear/Cubic/Smooth). Режимы 1–3 не изменились.
- Применяется во всех местах выборки Atom:
  - `IsValidPredSample` (целевой предсказанный тик из `m_aPredPos`/`m_aPredVel`);
  - `SamplePos` (интервал `m_PrevPredicted` → `m_Predicted`);
  - `FastInputPos` при `AmountMs <= 0`;
  - соответственно, и `ApplyToRenderedPos`/`GetFastInputPos` получают Hermite.
- По умолчанию остаётся `3` (Smooth), т.е. поведение существующих настроек
  пользователя не меняется.

## 3. Отдельные damping-множители TURN и FROZEN

- Прежние жёсткие `0.45` (TURN) и `0.50` (FROZEN) заменены на
  `TurnDamp/100` и `FrozenDamp/100` (значения по умолчанию дают прежнюю
  картину). Оба умножаются на `Adaptation()`, как и раньше.
- Локальный `TURN`: `MoveBaseMs * (1 - TurnDamp * Adaptation)` (после accel damping).
- Локальный `FROZEN`: `RawBaseMs * (1 - FrozenDamp * Adaptation)` (accel не применяется).
- Другие игроки в `FROZEN`: `OthersBaseMs * (1 - FrozenDamp * Adaptation)`
  (далее смазывается EMA для других).
- `HOOK_SELF` по-прежнему равен `HookAmountMs()` и damping не использует.
- `bcl_atom_input_adapt 0` отключает оба гашения (становится фиксированный offset).
- `ConfigStamp()` теперь включает `TurnDamp`, `FrozenDamp`, `Interp` — кэш
  пересчитывается при изменении этих настроек.

## 4. UI, поиск и переводы

- В блоке Inputs → Atom после `Adaptation` добавлены два слайдера:
  `Turn damping` и `Frozen damping` (0..100%, по умолчанию 45/50).
- Ряд `Interpolation` расширен до 4 кнопок: `Linear`, `Cubic`, `Smooth`, `Hermite`
  (ширина кнопок пересчитана на 4 равные части).
- `InputsFieldLines`: Atom = `15.0f` с hook / `14.0f` без hook.
- `settings_search_catalog.inl`: добавлены записи `Turn damping`,
  `Frozen damping`; `Interpolation` уже был.
- Переводы `data/bestclient-light/languages/russian.txt` и
  `simplified_chinese.txt`: добавлены секции `[BestClient Light]` для
  `Prediction offset`, `Others offset`, `Hook amount`, `Wait for preinput`,
  `Accel damping`, `Turn damping`, `Frozen damping`, `Interpolation`,
  `Linear`, `Cubic`, `Smooth`, `Hermite`, `HUD overlay`.

## 5. Сборка и состояние

- Debug-сборка (`build-debug\DDNet.exe`) — успешно.
- Release-сборка (`build-release\DDNet.exe`) — успешно.
- `clang-format --dry-run --Werror` по `atom_input.h/.cpp` и
  `menus_bestclient-light.cpp` — чисто; `git diff --check` чистый.
- **Release НЕ скопирован в `D:\SteamLibrary\steamapps\common\best-client-light`:**
  на момент сборки у пользователя запущена игра (PID 24104, путь
  `D:\SteamLibrary\steamapps\common\best-client-light\DDNet.exe`). Игру не трогать.
  После её закрытия скопировать `build-release\DDNet.exe` с бэкапом
  `DDNet.exe.bak-<timestamp>` и проверить SHA256. Также обновить в D: файлы
  `data\bestclient-light\languages\russian.txt` и `simplified_chinese.txt`
  (для русских/китайских подписей новых настроек).

## 6. Что осталось (этап 2/3)

- [ ] Пресеты `Smooth / Balanced / Aggressive`, профиль dummy.
- [ ] Замкнутый контур по ошибке предсказания (телеметрия: debug stats, HUD, `atom_dump`).
- [ ] Отдельные профили TURN по горизонтали/вертикали.
- [ ] Плавное включение hook-профиля с индивидуальной EMA.
- [ ] Ручные тесты Hermite и Turn/Frozen damping в игре (B1–B5 в `05-testing-and-validation.md`).
- [ ] Модульные тесты, `.clang-tidy`, автотест на записанной демке.
