# 10. Atom — этап 1 улучшений (сделано)

Дата: 2026-12-24. Ветка клиента: `feature/atom-input`.

## Новые настройки

| Переменная | Скрипт | По умолч. | Диапазон | Смысл |
|---|---|---|---|---|
| `BclAtomInputAccel` | `bcl_atom_input_accel` | 60 | 0..100 | Сила гашения смещения при резком изменении скорости (0 = выкл) |
| `BclAtomInputPreInput` | `bcl_atom_input_preinput` | 0 | 0..1 | Применять Atom к другим только после `m_ReceivedPreInput` |
| `BclAtomInputHud` | `bcl_atom_input_hud` | 0 | 0..1 | Компактный HUD-оверлей Atom |

`bcl_atom_input_debug` остался 0..2; в UI чекбокс теперь циклически
переключает 0 → 1 → 2 (раньше из 2 мог получить 3 примитивным xor).

## 1. Гашение по ускорению (`UpdateAccelFade`)

- Раз в предсказанный тик сравнивается `m_Predicted.m_Vel` с сохранённой
  скоростью прошлого тика.
- `Relative = |ΔVel| / max(max(|Vel|, |PrevVel|), 4)`, `Impulse = clamp(Relative*0.25, 0, 0.35)`,
  `TargetFade = 1 - Strength * Impulse`, где `Strength = Accel / 100`.
- `m_AccelFade` мгновенно падает к `TargetFade` при скачке скорости и
  восстанавливается на `+0.18` за тик (≈6 тиков до 1.0).
- В `CRUISE`/`TURN` целевое смещение для себя = `Amount * m_AccelFade * stateFactor`.
  `HOOK_SELF` и `FROZEN`/`RECOVER` не затрагиваются.

## 2. Анизотропный клэмп вылета (вместо радиального)

В `SamplePos` при `SafeGuard`:
- `Delta = Anchored - RegularPos` раскладывается на компоненту вдоль `m_RegularPredicted.m_Vel`
  и перпендикулярную;
- пределы: `BaseMaxParallel = max(24, Speed*Sec*1.75 + 18)`,
  `BaseMaxPerp = max(10, Speed*Sec*0.35 + 8)`;
  на время Safety-fade они ослабляются до `Relaxed = max(96/48, Base*2 + 48/24)`
  и плавно возвращаются;
- вдоль скорости допускается ±`MaxParallel`, поперёк — `MaxPerp`;
- при `Speed <= 4` клэмп радиальный.
Направление движения при ограничении больше не искажается.

## 3. Умные «другие»

- Опция `bcl_atom_input_preinput 1`: `Others()` возвращает `false`, пока не пришёл
  preinput.
- `ComputeTargetMs` для других теперь учитывает состояния:
  - `HOOK_LINKED` → `HookAmountMs()` (если `bcl_atom_input_hook`), иначе `OthersAmountMs()`;
  - `FROZEN` → `OthersAmountMs() * (1 - 0.50 * Adaptation)`;
  - иначе `OthersAmountMs()`.
- `StabilizedAmountMs` для других применяет короткое EMA (0.50 вниз / 0.30 вверх)
  с мгновенным сбросом после паузы >25 тиков, смены `STATE_OFF` или реконнекта.
- `OthersMaxMs()` теперь `max(OthersAmountMs, HookAmountMs)` при включённом хуке,
  чтобы горизонт для других покрывал hook-профиль.

## 4. Диагностика и команды

- `CAtomInput::OnConsoleInit`:
  - `atom_status` — текущее состояние (`state`, `smoothed`, `target`, `raw`, `tick`,
    `fade`, `accel`, `clamp`, `valid`, `horizon`) и счётчики сессии;
  - `atom_reset_stats` — сброс счётчиков;
  - `atom_dump` — пишет `atom_stats.csv` в `IStorage::TYPE_SAVE` (тики/инвалидные/
    клампы/переходы, средние по состояниям, HUD-снимок).
- `CAtomInput::OnRender` (только при `bcl_atom_input_hud 1` и активном Atom):
  - панель 122×37 в левом верхнем углу (координаты 300-height интерфейса);
  - состояние, полоска `target` и `smoothed` в мс, статус `OK/INVALID/CLAMP`,
    `fade`, `accel`, `raw`;
  - при включённом debug — строка `inv %`, переходы, тик.
  - При `hud 0` оверхед нулевой; при открытой консоли/меню панель не рисуется.

## 5. UI и поиск настроек

- Блок Inputs → Atom: добавлены `Wait for preinput`, `Accel damping`, `HUD overlay`;
  высота блока увеличена до 12/13 строк (без hook / с hook).
- `settings_search_catalog.inl`: записи `Accel damping`, `Wait for preinput`,
  `HUD overlay`.

## 6. Проверка

- Debug-сборка: успешно (`build-debug\DDNet.exe`).
- Release-сборка: успешно; по пути исправлены два `str_format` без аргументов
  (в Release срабатывает `static_assert` — заменены на `str_copy`) — коммит `07f0997`.
- Release скопирован в `D:\SteamLibrary\steamapps\common\best-client-light`
  (бэкап прежнего `DDNet.exe.bak-20261224-004138`).
- `clang-format --dry-run --Werror` по `atom_input.h/.cpp` и `menus_bestclient-light.cpp` — чисто;
  `git diff --check` — чисто.

## 7. Что осталось на следующие этапы

- Замкнутый контур по ошибке предсказания (телеметрия уже есть в `stats`/`atom_dump`).
- Hermite/Catmull-Rom с `m_aPredVel`.
- Отдельные цели для `turn`/`frozen`/`hook` вместо общей `Adaptation`.
- Пресеты `Smooth/Balanced/Aggressive`, профиль dummy.
