# 13. Atom — этап 4: профиль dummy, горизонтальный TURN, плавный hook-вход (сделано)

Дата: 2026-12-24. Ветка клиента `feature/atom-input`, коммит клиента `142d099`.

## Новые настройки

| Переменная | Скрипт | По умолч. | Диапазон | Смысл |
|---|---|---|---|---|
| `BclAtomInputDummyAmount` | `bcl_atom_input_dummy_amount` | 0 | 0..100 | Базовое смещение Atom для dummy-тии (слот 1); 0 = как у основной (`bcl_atom_input_amount`) |
| `BclAtomInputTurnDampX` | `bcl_atom_input_turn_damp_x` | 0 | 0..100 | Гашение смещения в горизонтальном `TURN`, % от Adaptation; 0 = горизонтальные развороты не переводят в `TURN` (как раньше) |

Всего переменных `BclAtomInput*` — 18. Обе входят в `ConfigStamp()`
(изменение сразу сбрасывает кэш целей).

## 1. Профиль dummy

- `CAtomInput::LocalBaseAmountMs(GameClient, ClientId)`: если
  `ClientId == GameClient.m_aLocalIds[1]` (dummy-тии) и
  `bcl_atom_input_dummy_amount > 0`, возвращает его; иначе `Amount()`.
  Используется в `ComputeTargetMs` как `RawBaseMs`; при `RawBaseMs <= 0`
  локальный таргет = 0 (`STATE_OFF`).
- `IsActive()` теперь `mode == ATOM && (Amount() > 0 || DummyAmount > 0)`.
  `SelfMaxMs()` = `max(Amount, DummyAmount, HookAmount если hook)`; тем самым
  `SelfTickOffset()` покрывает максимум всех локальных профилей.
- `CClient::Update`: условие `HasFastInput` для Atom расширено
  (`Amount > 0 || DummyAmount > 0`), иначе dummy-профиль не получал бы
  fast input при нулевом основном смещении.
- Профили `m_aProfile[0/1]` уже раздельные по Conn, поэтому состояние,
  `AccelFade`, `FeedbackFade`, `HookBlend`, EMA хранятся для dummy отдельно.
- `Others()` по-прежнему зависит от основной `Amount()` (если она 0, «другие»
  выключены).
- Остальные `Damping` (`Turn`, `Turn X`, `Frozen`) и `HookAmount` — общие для
  обоих локальных ти; dummy отличается только базовым смещением.

## 2. Горизонтальный TURN (`bcl_atom_input_turn_damp_x`)

- `HorizontalDominant = |vx| > max(1.75, |vy| + 0.5)` (по `m_Predicted.m_Vel`,
  юниты/тик). `VerticalDominant` — как раньше.
- Условие `STATE_TURN`: `RecentFlip && (VerticalDominant || (HorizontalDominant && TurnDampX > 0))`.
  При `TurnDampX = 0` поведение прежнее: горизонтальный разворот остаётся
  `CRUISE` (accel damping уже сглаживает скачок скорости).
- В `TURN`: `MoveBaseMs * (1 - (VerticalDominant ? TurnDamp : TurnDampX) * Adaptation)`.
- `StateReason(STATE_TURN)` в debug теперь `"FLIP"` (было `"FLIP_VERTICAL"`).

## 3. Плавное включение hook-профиля

- В `CAtomProfile`: `m_HookBlend` (0..1) и `m_HookBlendTick`; обновляется раз в
  тик в `UpdateHookBlend(Profile, PredTick, InHook)`:
  - вход в `STATE_HOOK_SELF`: `+0.35/тик` (≈3 тика, 60 мс при 50 Гц);
  - выход/любое другое состояние: `-0.18/тик` (≈6 тиков, 120 мс);
  - шаг ограничен `min(deltaTick, 24)`, чтобы долгий пропуск не превращал
    плавный переход в скачок;
  - первый валидный тик после сброса/реконнекта: `0.35` если хук активен,
    иначе `0` (без снэпа к 1).
- Цель в `STATE_HOOK_SELF`: `mix(MoveBaseMs, HookAmountMs(), HookBlend)`.
- В `STATE_CRUISE` при `HookBlend > 0` (и включённом hook-профиле):
  `mix(MoveBaseMs, HookAmountMs(), HookBlend)` — плавный возврат после хука
  вместо мгновенного сброса к обычному смещению.
- `FROZEN`/`RECOVER`/`TURN` не смешиваются с hook-суммой (таргет по своему
  состоянию); при выключенном `bcl_atom_input_hook` бленд не применяется.
- `DebugOutput`: в `self:` добавлено `hb=%.2f`.

## UI, поиск, переводы

- Inputs → Atom: после `Prediction offset` — слайдер `Dummy offset` (0..100
  ms, по умолчанию 0), после `Turn damping` — `Turn damping X` (0..100%, по
  умолчанию 0).
- `InputsFieldLines`: Atom = `19.0f` с hook / `18.0f` без hook.
- `settings_search_catalog.inl`: добавлены `Dummy offset`, `Turn damping X`.
- Переводы: `Dummy offset` → ru «Смещение дамми», zh «假人偏移»;
  `Turn damping X` → ru «Гашение разворота по X», zh «X 轴转向抑制».
- Пресеты `Cautious/Balanced/Aggressive` новые настройки не меняют
  (остаются на дефолтах: dummy = как main, horizontal TURN выкл).

## Сборка и состояние

- Debug и Release собраны после правок; `clang-format --dry-run --Werror`
  по `atom_input.h/.cpp` и `menus_bestclient-light.cpp` чисто;
  `git diff --check` чистый.
- Release скопирован в `D:\SteamLibrary\steamapps\common\best-client-light`
  при закрытой игре: бэкап `DDNet.exe.bak-20261224-015736`, SHA256 источника
  и цели совпали (`87397FD1...E08FB708`), длина 7 936 000; файлы переводов
  обновлены (бэкапы `*.bak-20261224-015736`).

## Что осталось

- [ ] Ручные проверки `D1–D6` из `05-testing-and-validation.md` (dummy,
  горизонтальный TURN, плавный hook, вёрстка 19/18).
- [ ] Автотест-сравнение режимов на записанной демке (метрики скачков/возвратов).
- [x] Этап 5: плавные переходы состояний (`TURN`-конверт + импульсы, плавный
  `RECOVER`) — `c4fbf20`, см. `14-atom-stage5-smooth-states.md`.
- [ ] Модульные тесты, `.clang-tidy`; регресс 9 режимов + Off.
