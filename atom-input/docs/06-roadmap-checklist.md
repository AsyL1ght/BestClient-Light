# 06. Дорожная карта и чек-лист

> Актуальный журнал выполнения и следующие шаги: [08-implementation-progress.md](08-implementation-progress.md).

## Фаза 0. Подготовка (0.5–1 день)
- [x] Форкнуть/клонировать `BestProjectTeam/BestClient-Light`
- [x] Создать ветку `feature/atom-input`
- [x] Собрать базовый проект и убедиться, что игра запускается
- [x] Зафиксировать базовый коммит в описании PR

## Фаза 1. Каркас и конфиг (0.5 дня)
- [x] `BC_INPUTS_ATOM` в `src/engine/shared/config.h`
- [x] 9 переменных `BclAtomInput*` в `config_variables_bestclient-light.h`
- [x] `atom_input.h` с объявлением класса и структур `CAtomProfile`
- [x] `atom_input.cpp`: `IsActive`, `Amount`, `Others`, `TickMs`, `SelfTickOffset`,
      `OthersTickOffset`, `Input`, `OnReset`, `ResetActions`

## Фаза 2. Ядро алгоритма (2–3 дня)
- [x] `IsHookClient` / `IsHookLinkedClient` / `IsFrozenClient` (адаптация Light)
- [x] `LocalConn` (отдельный `OthersConn` не понадобился: профили только для self)
- [x] `ComputeTargetMs` со всеми состояниями и множителями
- [x] `StabilizedTicks`: EMA 0.70/0.35, сброс на первом тике, смена состояния
- [x] Клэмп по доступному горизонту (`MaxTick` / `PredGameTick` / `m_ReceivedPreInput`)
- [x] `SplitAmount`, `ApplyOffset` с переносом `Intra`
- [x] `TryGetPredPos` с проверкой `m_aPredTick`
- [x] `SamplePos` с `SafeGuard`: `RegularPos` при смене состояния, `MaxAdvance`
- [x] `FastInputPos`, `ApplyToRenderedPos`
- [x] `CheckNewInput` с `SnapTap`, sub-tick aiming, `m_HookAction/m_FireAction`
- [x] Сборка Debug проходит после интеграции (`ninja: no work to do`, `DDNet.exe` собран)

## Фаза 3. Интеграция (1–2 дня)
- [x] `m_AtomInput` в `CGameClient` + порядок в списке компонентов
- [x] `IsAtomInputMode()`
- [x] `IsSnapshotInputMode()` включает Atom
- [x] `GetInputPrediction` — ветка Atom
- [x] `SnapshotInputData` — ветка Atom
- [x] `SnapshotApplyOffset` — ветка Atom
- [x] `SnapshotTryGetPredPos` — ветка Atom
- [x] `GetFastInputPos` — ветка Atom
- [x] Рендер других: `ApplyToRenderedPos` в нужном месте цепочки приоритетов
- [x] `GetFreezePos`: `OthersPos` учитывает `m_AtomInput.Others()`
- [x] `CheckNewInput` в `CGameClient`
- [x] `GetComponentName` → `"AtomInput"`
- [x] `m_AtomInput.ResetActions()` в `CControls::OnReset()`
- [x] `client.cpp::HasFastInput` учитывает `BC_INPUTS_ATOM` (найдено при реализации)
- [ ] Проверить `fast_practice.cpp` (должен работать без изменений)

## Фаза 4. UI и локализация (1 день)
- [x] Кнопка `Atom` в ряду Light/Azure/Ancient (4 кнопки)
- [x] `InputsFieldLines` для Atom
- [x] Слайдеры/чекбоксы/кнопки интерполяции в блоке Inputs (+ Safety и Debug)
- [x] Записи в `settings_search_catalog.inl`
- [x] Строки `BcLocalize(...)` и каталог переводов
- [ ] Проверить вёрстку при разных масштабах UI (маленький/большой экран)

## Фаза 5. Тестирование (2–3 дня)
- [ ] Модульные тесты `AtomMath`
- [ ] Сценарии #1–#16 из `05-testing-and-validation.md`
- [ ] Регресс всех 9 существующих режимов + Off
- [ ] Проверка dummy, spectate, pause, practice, смены карты
- [ ] Проверка при `m_ReceivedPreInput == false`
- [ ] Debug-вывод (`bcl_atom_input_debug`), замер invalid-выборок и скачков позиции
- [ ] Сравнение с Ancient при одинаковой мс-настройке (визуально и по метрикам)
- [x] Форматирование новых файлов `.clang-format` (clang-format 20, проверка пройдена)
- [ ] `.clang-tidy` и проверка отсутствия предупреждений в новом коде

## Фаза 6. Полировка и релиз (1 день)
- [ ] Подобрать дефолты (в частности `HookAmount`, `Adapt`)
- [ ] Описать режим в README форка/PR (скриншот блока Inputs)
- [ ] Обновить эти документы по фактическим решениям
- [ ] Оформить PR в свой форк (или upstream, если команда проекта одобрит)

## Идеи на после v1
- [ ] Учёт RTT/джиттера (сигнал `m_ReceivedPreInput` + статистика сети) для
      автоматической поправки цели
- [ ] Отдельные профили для `TURN` по горизонтали/вертикали (сейчас снижение
      только при вертикальном доминировании)
- [ ] Плавное включение hook-профиля с индивидуальной скоростью EMA
- [ ] Визуализация смещения (стрелка/оверлей) при `bcl_atom_input_debug 1`
- [ ] Автотест-сравнение режимов на записанной демке (метрики скачков/возвратов)
