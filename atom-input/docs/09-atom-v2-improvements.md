# 09. Atom v2 — первый этап улучшений (сделано)

Дата: 2026-12-21. Инверсия Safety-fade, описанная в разделе 2, исправлена
2026-12-24 в `a8401db` (см. сноску в разделе 2 и `08`).

Реализовано в ветке `feature/atom-input` клиента `BestClient-Light`.

## 1. Кэш расчёта смещения на тик (/клиент)

Раньше `StabilizedAmountMs()` (поиск хука по всем клиентам, `IsValidPredSample`,
EMA) вызывался из нескольких мест за кадр для одного и того же тика:
`ApplyOffset`, `FastInputPos`, `ApplyToRenderedPos`, debug.

Теперь в `CAtomInput` есть кэш:
- `m_aCachedAmountMs[MAX_CLIENTS]`
- `m_aCachedTick[MAX_CLIENTS]`
- `m_aCachedStepMs[MAX_CLIENTS]`
- `m_aCachedStamp[MAX_CLIENTS]`

Ключ кэша: `ClientId`, `PredTick`, `TickMs(GameClient)` и `ConfigStamp(GameClient)`
(FNV-1a по `m_BclInputs`, всем `m_BclAtomInput*`, `m_ClDummy`, `m_ClPredictDummy`
и `m_ReceivedPreInput`; последние два добавлены в `e3282d8`). При несовпадении
любого поля значение пересчитывается. Кэш сбрасывается в `OnReset()`.

## 2. Плавный Safety-возврат (fade) вместо жёсткого снэпа

Было: при изменении состояния (`FreezeEnd`, `HookState`, `HookedPlayer` у
`m_Predicted`/`m_RegularPredicted`) `SamplePos` мгновенно возвращал `RegularPos` —
визуальный скачок на величину смещения (до нескольких пикселей).

Стало:
- в `CAtomProfile` добавлены `m_SafeFade` (0..1, вес якоря на `RegularPos`) и
  `m_SafeFadeTick`;
- `UpdateSafetyFade()` вызывается один раз на предсказанный тик:
  - при смене состояния `m_SafeFade += 0.5` (не выше 1);
  - иначе `m_SafeFade -= 0.25` (не ниже 0).
  Первый тик после загрузки/реконнекта — `m_SafeFade = 1`, если уже смена,
  иначе 0.
- `SamplePos` при `SafeGuard`:
  - `Fade = m_SafeFade`, `Anchored = mix(Pos, RegularPos, Fade)`: в покое
    `Fade = 0` → полный спекулятивный сдвиг `Pos`, на смене состояния сдвиг
    плавно притягивается к обычной позиции, а после снятия смены возвращается
    за ~2 тика (`0.5 → 0.25 → 0`);
  - предел вылета расширяется на время якорения:
    `BaseMaxParallel = max(24, |vel| * AmountMs/1000 * 1.75 + 18)`,
    `BaseMaxPerp = max(10, |vel| * AmountMs/1000 * 0.35 + 8)`,
    `RelaxedMaxParallel = max(96, BaseMaxParallel * 2 + 48)`,
    `RelaxedMaxPerp = max(48, BaseMaxPerp * 2 + 24)`,
    `MaxParallel = BaseMaxParallel + (RelaxedMaxParallel - BaseMaxParallel) * Fade`,
    `MaxPerp = BaseMaxPerp + (RelaxedMaxPerp - BaseMaxPerp) * Fade`.
- `Safety = off` или не локальный клиент — без изменений (для других fade = 0).

> Исправлено 2026-12-24: раньше `mix(Pos, RegularPos, Fade)` и пределы были с
> `Fade`, начинавшимся с 1 и убывавшим на смене — из-за этого при включённом
> `Safety` сдвиг был притянут к `RegularPos` постоянно, а на смене состояния
> отпускался. Теперь `Fade` — вес якоря (0 в покое, растёт на смене).

## 3. Debug v2

Переменная `bcl_atom_input_debug`, диапазон **0..2**:

| Значение | Поведение |
|---|---|
| `0` | Ничего не делает, оверхед нулевой |
| `1` | Раз в секунду: `self`, `stats`, `others` |
| `2` | То же + событийные строки `event:` при смене состояния/валидности/клампа |

Новые поля строки `self`:
- `reason` — причина: `CRUISE`, `FLIP_VERTICAL`, `HOOK_SELF`, `HOOK_LINKED`,
  `FROZEN`, `RECOVER`, `OFF`
- `raw` — цель до клэмпа по горизонту
- `clamp` — был ли применён клэмп
- `horizon` — доступный горизонт в мс
- `fade` — текущий Safety fade (вес якоря 0..1: 0 = полный сдвиг, 1 = у `RegularPos`)

Счётчики сеанса (сбрасываются в `OnReset`), строка `stats`:
- `ticks` — число предсказанных тиков локального клиента;
- `invalid` / `invalid_pct` — доля невалидных выборок из буфера;
- `transitions` — смены состояния;
- `clamped` — тики с клэмпом по горизонту;
- `avg_smoothed` — среднее сглаженное смещение, мс;
- `frozen_ticks`, `turn_ticks`, `hook_ticks` — тики по состояниям.

Строка `others`: `enabled`, `preinput`, `count`, `amount` (мс, 0 если выкл).

Ограничения: вывод по-прежнему в консоль/лог (`dbg_msg("atom", ...)`), а не в
HUD-оверлей; счётчики обновляются только при включённом debug.

## 4. Проверка

- Сборка Debug: `build-debug\DDNet.exe` — успешно.
- `clang-format --dry-run --Werror` по `atom_input.h/.cpp` — чисто.
- `git diff --check` — чисто.
- Сборка Release и копирование в `D:\SteamLibrary\steamapps\common\best-client-light`
  (см. `07-build-environment.md`).

## 5. Что осталось из идей (не сделано)

- `others`: отдельный hook-профиль с гистерезисом/EMA (сейчас для других —
  фиксированный `OthersAmountMs()`, состояния только в debug).
- Гейт `m_ReceivedPreInput` для других (как в Cloud) или отдельная опция.
- Доп. сигналы разворота: несовпадение ввода и скорости, горизонтальный разворот,
  покой.
- Закрытый контур по ошибке предсказания (авто-подстройка в пределах `[0, base]`).
- Клэмп вылета по осям / фактическому перемещению за тик вместо радиального.
- Hermite/Catmull-Rom интерполяция с учётом скорости из буфера.
- HUD-оверлей для debug (полоска `target → smoothed`).
