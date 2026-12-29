# 14. Atom — этап 5: плавные переходы состояний и TURN по ускорению (сделано)

Дата: 2026-12-24. Ветка клиента `feature/atom-input`, коммит клиента `c4fbf20`.

## Новая настройка

| Переменная | Скрипт | По умолч. | Диапазон | Смысл |
|---|---|---|---|---|
| `BclAtomInputSmooth` | `bcl_atom_input_smooth` | 0 | 0..100 | Сглаживание переходов состояний, %: 0 = выключено (поведение этапа 4 без изменений), 100 = максимальная плавность |

Всего переменных `BclAtomInput*` — 19. `BclAtomInputSmooth` входит в
`ConfigStamp()`.

## Как работает (`Smooth > 0`)

### 1. Конверт `TURN` (`m_TurnBlend`, 0..1)

В `ComputeTargetMs` перед выбором состояния вызывается
`UpdateTurnBlend(GameClient, ClientId, PredTick, Smooth, TurnDamp, TurnDampX,
VerticalDominant, HorizontalDominant, AllowTurnImpulse)`, где
`AllowTurnImpulse = !InHookState && !Frozen && !Recover`.

- Спад: `DecayPerTick = 0.50 - 0.34 * Smooth` (0.50 при 1%, 0.16 при 100%),
  за `clamp(PredTick - m_TurnBlendTick, 1, 24)` тиков; при первом/устаревшем
  тике (`m_TurnBlendTick < 0` или в будущем) blend сбрасывается в 0, ось = 0.
- Импульс разворота (`m_LastFlipTick == PredTick`): `Impulse =
  clamp(|Vel| / 4, 0, 1)`; ось — `1` (вертикальная, `Turn damping`) при
  `VerticalDominant`, иначе `0` (горизонтальная, `Turn damping X`) при
  `HorizontalDominant`, иначе по `|vy| > |vx|`. Если коэффициент оси = 0,
  импульс игнорируется (как и раньше для `turn_damp_x = 0`).
- Импульс ускорения (без флипа, в т.ч. удар/стена/резкая смена скорости):
  предыдущая скорость хранится в `m_TurnPrevVel`/`m_TurnVelTick`, если
  разница ≤2 тиков. `DV = Vel - PrevVel`, `Rel = |DV| / max(MaxSpeed, 4)`,
  `Sharp = MinSpeed > 2 ? dot(Vel, PrevVel) < 0.25 * PrevSpeed * Speed :
  dot < 0` (поворот круче ~75° за тик или полная смена знака на малой
  скорости). Условие: `Sharp && Rel > 0.30 && MaxSpeed > 2`;
  `AccelImpulse = clamp((Rel - 0.30) / 0.50, 0, 1)`; ось — по большей
  компоненте `|DV|`; при коэффициенте оси 0 импульс игнорируется.
- Берётся максимум импульсов; если `Impulse > m_TurnBlend` или коэффициент
  текущей оси = 0, blend := `min(1, Impulse)`, ось := ось импульса.
  Иначе blend продолжает спадать.

### 2. Состояние и цель

- `STATE_TURN`: при `Smooth > 0` — `m_TurnBlend > 0.02` и коэффициент оси > 0.
  Цель: `MoveBaseMs * (1 - CoefAxis * Adaptation * m_TurnBlend)`.
  Таким образом `TURN` включается и гаснет плавно (на 100% — до ~7 тиков
  после сильного разворота, слабые импульсы короче), а диагональные/резкие
  изменения скорости, не попавшие в доминирующую ось, тоже дают вклад.
- `STATE_RECOVER`: при `Smooth > 0` `RecoverBlend =
  clamp(1 - 0.5 * (PredTick - m_FrozenUntilTick), 0, 1)`, цель
  `RawBaseMs * (1 - FrozenDamp * Adaptation * RecoverBlend)` — первый тик
  после заморозки получает половину frozen damping, второй — полное
  смещение (раньше сразу `RawBaseMs`).
- `STATE_HOOK_SELF`, `STATE_FROZEN`, `STATE_CRUISE` не меняются: вход/выход
  хука по-прежнему через `m_HookBlend`; в `CRUISE` при спаде `TURN` blend
  просто уменьшает гашение до нуля в формуле `TURN` или выходит в `CRUISE`
  при `≤ 0.02`.
- При `Smooth == 0` вся старая логика (бинарный `TURN` только по флипу +
  `VerticalDominant`/`TurnDampX`, `RECOVER` = `RawBaseMs`) выполняется без
  изменений; `UpdateTurnBlend` не вызывается.

## Диагностика

- `DebugOutput` (`self:`): добавлено `tb=%.2f` (текущий `m_TurnBlend`).
- Остальные поля (`state`, `target`, `hb`, `fade`, `accel`, `fb`, `err`) без
  изменений.

## UI, поиск, переводы

- Inputs → Atom: после `Frozen damping` — слайдер `State smoothing`
  (0..100%, по умолчанию 0).
- `InputsFieldLines`: Atom = `20.0f` с hook / `19.0f` без hook.
- `settings_search_catalog.inl`: запись `State smoothing`.
- Переводы: ru «Сглаживание состояний», zh «状态平滑».
- Пресеты `Cautious / Balanced / Aggressive` новую настройку не меняют
  (остаётся 0 = прежнее поведение).

## Сборка и состояние

- Debug и Release собраны после `c4fbf20`; `clang-format --dry-run --Werror`
  по `atom_input.h/.cpp` и `menus_bestclient-light.cpp` чисто;
  `git diff --check` чистый.
- Release скопирован в `D:\SteamLibrary\steamapps\common\best-client-light`
  при закрытой игре: бэкап `DDNet.exe.bak-20261224-021156`, SHA256 источника
  и цели совпали (`2D3D5BE2...073400F6`), длина 7 939 584; переводы в D:
  обновлены (бэкапы `*.bak-20261224-021156`).

## Что осталось

- [ ] Ручные проверки `E1–E6` из `05-testing-and-validation.md`.
- [ ] Автотест-сравнение режимов на записанной демке (метрики скачков/возвратов).
- [ ] Модульные тесты, `.clang-tidy`; регресс 9 режимов + Off.
