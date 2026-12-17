# 08. Ход реализации Atom (рабочий журнал)

Обновлено: 2026-12-15.

## Итог

Реализация Atom в форке `C:\Users\AsyL1ght\Documents\BestClient-Light` завершена
(ветка `feature/atom-input`, базовый HEAD `8553aac`). Debug-сборка проходит:
`build-debug\DDNet.exe` собран, `ninja: no work to do` при повторной сборке.
Новые файлы отформатированы `clang-format` 20.1.8 (проверка `--dry-run --Werror`
по `atom_input.h/.cpp` проходит); `git diff --check` чистый.

## Что реализовано

### Новые файлы

- `src/game/client/components/bestclient-light/atom_input.h` — `CAtomInput`,
  `CAtomProfile`, состояния `OFF/CRUISE/TURN/HOOK_SELF/HOOK_LINKED/FROZEN/RECOVER`.
- `src/game/client/components/bestclient-light/atom_input.cpp` — полная реализация:
  - `IsActive/Amount/Others/SelfAmountMs/OthersAmountMs`;
  - `IsHookClient`/`IsHookLinkedClient` (адаптация Light), `IsFrozenClient`
    (`m_Predicted`/`m_RegularPredicted`: `m_FreezeEnd`, `m_LiveFrozen`);
  - `ComputeTargetMs`: приоритет `HOOK > FROZEN > RECOVER > TURN > CRUISE`;
    `TURN` при вертикальном доминировании и развороте за 1–2 предсказанных тика;
    `RECOVER` — 2 тика после заморозки; hook-гистерезис 2 тика обновляется
    один раз на `PredTick`;
  - `StabilizedAmountMs`: EMA 0.70 вниз / 0.35 вверх, мгновенный первый тик,
    доп. шаг EMA при смене состояния, клэмп по доступному горизонту
    `PredGameTick + HorizonTicks`, для others — без EMA и только при
    `Others() && m_ReceivedPreInput`;
  - `SelfTickOffset/OthersTickOffset` учитывают `max(Amount, HookAmount)`
    при включённом hook-профиле;
  - `SplitAmount`, `ApplyOffset` (перенос `Intra`), `Interpolate`
    (Linear/Cubic/Smooth), `TryGetPredPos`/`IsValidPredSample`
    (строгая проверка `m_aPredTick` и `MaxTick`);
  - `SamplePos`: при `SafeGuard` — `RegularPos` при смене freeze/hook-состояния,
    ограничение `MaxAdvance`; `FastInputPos`, `ApplyToRenderedPos`;
  - `CheckNewInput`: копирование логики Light + SnapTap + sub-tick aiming;
    `m_HookAction/m_FireAction` удерживают цель один тик и сбрасываются,
    чтобы цель мыши не залипала (сознательное отличие от Light);
  - `OnReset`/`ResetActions`, debug-вывод `dbg_msg("atom", ...)` не чаще 1 раза
    в секунду: состояние, цель, сглаженное смещение, валидность выборки,
    строка про others (`enabled/preinput/count`).

### Конфиг и enum

- `BC_INPUTS_ATOM` добавлен в конец `src/engine/shared/config.h`.
- `bcl_inputs` расширен до `0..10`, описание дополнено `10 = atom`.
- Добавлены 9 переменных `BclAtomInput*` (значения по `docs/04`):
  Amount=0, Others=0, OthersAmount=0, Hook=1, HookAmount=37, Adapt=100,
  Interp=3, Safe=1, Debug=0.

### Интеграция

- `CMakeLists.txt`: `atom_input.cpp/.h`.
- `gameclient.h/.cpp`: include, `m_AtomInput`, `IsAtomInputMode()`;
  ветки в `GetInputPrediction`, `SnapshotInputData`, `SnapshotApplyOffset`,
  `SnapshotTryGetPredPos`, `GetFastInputPos`, `CheckNewInput`, `GetComponentName`;
  `IsSnapshotInputMode()`; рендер других через `ApplyToRenderedPos`;
  `GetFreezePos` учитывает `m_AtomInput.Others()`.
- `controls.cpp`: `m_AtomInput.ResetActions()` в `OnReset()`.
- `client.cpp::HasFastInput`: условие `BC_INPUTS_ATOM && BclAtomInputAmount > 0`
  (в исходном плане отсутствовало, без него не вызывался бы `CheckNewInput`).

### UI и локализация

- `menus_bestclient-light.cpp`: 4-я кнопка `Atom` в ряду Light/Azure/Ancient;
  `InputsFieldLines` для Atom; слайдеры Amount/OthersAmount/HookAmount,
  чекбоксы Others/Hook/Safety/Debug, `Adaptation`, кнопки интерполяции;
  при включении Hook с нулевым значением выставляется 37.
- `settings_search_catalog.inl`: записи Atom (offset, others, hook, adapt,
  interp, safety, debug).
- `russian.txt` и `simplified_chinese.txt`: добавлены `Atom`,
  `Atom input others`, `Adaptation`, `Safety`, `Debug` (остальные ключи уже были).

## Правка после теста «others дёргаются»

Исправлено поведение Atom для других игроков:

- убран `SafeGuard` для others — он реагировал на jitter снапшотов и вызывал
  откаты/телепорты;
- others больше не зависят от `m_ReceivedPreInput` (как immediate-режимы
  Best/Saiko/Delta), поэтому смещение применяется стабильно;
- others используют фиксированное `bcl_atom_input_others_amount`, без
  hook/freeze-состояний и без EMA — это устраняет скачки при смене хука;
- в рендере других Atom теперь идёт через `GetFastInputPos(i)`, как Best,
  а не через `ApplyToRenderedPos`.

Release-сборка после правки пересобрана успешно.

## Что осталось

1. In-game сценарии #1–#16 из `docs/05-testing-and-validation.md`.
2. Регресс остальных 9 режимов + Off, dummy/spectate/pause/practice/смена карты.
3. Проверка `m_ReceivedPreInput == false` и debug-вывода в реальной игре.
4. Проверить вёрстку UI при разных масштабах; проверить `fast_practice.cpp`.
5. `.clang-tidy` / предупреждения MSVC (сборка Debug прошла без новых ошибок,
   но отдельный прогон tidy не делался).
6. Модульные тесты `AtomMath` (если команда проекта одобрит; пока не добавлены).

## Git

Изменены: `CMakeLists.txt`, `config.h`, `config_variables_bestclient-light.h`,
`client.cpp`, `gameclient.h/.cpp`, `controls.cpp`, `menus_bestclient-light.cpp`,
`settings_search_catalog.inl`, оба файла локализации.
Добавлены (untracked): `atom_input.h`, `atom_input.cpp`. Коммит не создавался.
Примечание: `git` предупреждает о переводе LF→CRLF в файлах локализации —
это ожидаемое поведение настроек autocrlf, содержимое корректно.
