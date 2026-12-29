# 12. Atom — этап 3: замкнутый контур по ошибке предсказания (сделано)

Дата: 2026-12-24. Ветка клиента `feature/atom-input`, коммит клиента `4cff41b`.
Исправления источника ошибки/шкалы и Safety-fade — см. `a8401db`, `08`, `09`.

## Новая настройка

| Переменная | Скрипт | По умолч. | Диапазон | Смысл |
|---|---|---|---|---|
| `BclAtomInputFeedback` | `bcl_atom_input_feedback` | 0 | 0..100 | Сила обратной связи по ошибке предсказания: 0 = выкл (поведение не меняется), 100 = максимальное гашение |

Всего переменных `BclAtomInput*` — 16. `BclAtomInputFeedback` входит в
`ConfigStamp()`, поэтому изменение настройки сразу сбрасывает кэш целей.

## Как измеряется ошибка

В `CGameClient::OnPredict` (перед перезапуском предсказания от снимка, после
проверки паузы) вызывается
`m_AtomInput.RecordPredictionError(*this, LocalId, PredictedPos, ActualPos, Tick)`:

- `Tick = Client()->GameTick(g_Config.m_ClDummy)` — тик только что полученного
  серверного снимка;
- `ActualPos` — подтверждённая позиция локального персонажа из снимка;
- `PredictedPos` — `m_aClients[LocalId].m_aPredPos[Tick % 200]`, т.е. позиция,
  которую предыдущий цикл `OnPredict` записал для этого тика (тот же буфер
  `m_aPredPos`, что используется Hermite; раньше по ошибке передавался
  `m_Cur` снимка дважды, и `Error` всегда был 0 — исправлено 2026-12-24);
- сравнение идёт только если `m_aPredTick[Tick % 200] == Tick` (защита от
  устаревших слотов после реконнекта/телепорта);
- `Error = distance(PredictedPos, ActualPos)` в юнитах карты;
- `Trusted = max(6, |m_Predicted.m_Vel| * 2.5)`;
  `Threshold = max(4, 0.40 * Trusted)` — шум до порога игнорируется;
- `Excess = (Error - Threshold) / Trusted`;
  `Impulse = clamp(Excess * 0.6, 0.05, 1.0)`;
  `TargetFade = clamp(1 - Strength * 0.65 * Impulse, 0.35, 1.0)`;
- `m_FeedbackFade` мгновенно снижается до `TargetFade`, если он ниже;
  повторная ошибка на том же тике игнорируется (`m_FeedbackErrorTick`);
- восстановление: `UpdateFeedbackFade` при каждом пересчёте цели добавляет
  `+0.07` за тик (не больше 24 тиков за раз); из минимума 0.35 до 1.0 — около
  9–10 тиков (~180–200 мс при 50 Гц); шкала `m_FeedbackDecayTick` —
  `PredGameTick(g_Config.m_ClDummy)` (исправлено 2026-12-24: раньше хранился
  тик снимка, и при латентности восстановление ускорялось на её величину);
- ошибка ниже порога не трогает `m_FeedbackFade`, но при включённом debug
  всё равно попадает в статистику (`m_DebugErrorSamples/Sum/Max`).

## Как влияет на смещение

В `ComputeTargetMs` для локального персонажа:

```cpp
const float FeedbackFade = clamp(Profile.m_FeedbackFade, 0.35f, 1.0f);
const float MoveBaseMs = RawBaseMs * AccelFade * FeedbackFade;
```

- множитель входит в `MoveBaseMs` → действует в `CRUISE` и `TURN` (в `TURN`
  поверх `TurnDamp`);
- `HOOK_SELF`, `FROZEN`, `RECOVER` не затрагиваются;
- при `Feedback = 0` `RecordPredictionError` выходит сразу, `m_FeedbackFade`
  остаётся 1.0 — поведение и производительность не меняются;
- на других игроков контур не распространяется (только локальный Conn).

## Диагностика

- HUD (`CAtomInput::OnRender`): при `Feedback > 0` нижняя строка показывает
  `fade ..  accel ..  fb ..  err ..` вместо `raw`; `fb` — текущий
  `m_FeedbackFade`, `err` — последняя измеренная ошибка в юнитах.
- `DebugOutput` (debug 1/2): в `self:` добавлены `accel`, `fb`, `err`;
  в `stats:` — `error_samples`, `avg_error`, `max_error`.
- `atom_status` — те же поля в статусе и статистике.
- `atom_dump` → `atom_stats.csv`: `error_samples`, `error_avg_units`,
  `error_max_units`, `feedback_scale`, `hud_error_units`.
- `atom_reset_stats` сбрасывает и статистику ошибок.

## UI, поиск, переводы

- Inputs → Atom: после `Accel damping` добавлен слайдер `Error feedback`
  (0..100%, «%», по умолчанию 0).
- `InputsFieldLines`: Atom = `17.0f` с hook / `16.0f` без hook.
- `settings_search_catalog.inl`: добавлена запись `Error feedback`.
- Переводы: `Error feedback` → ru «Обратная связь по ошибке»,
  zh «误差反馈» (в `russian.txt`/`simplified_chinese.txt`).
- Пресеты `Cautious/Balanced/Aggressive` `Error feedback` не меняют — его
  пользователь настраивает отдельно.

## Сборка и состояние

- Debug-сборка и Release-сборка (`4cff41b`) — успешно.
- `clang-format --dry-run --Werror` по `atom_input.h/.cpp` и
  `menus_bestclient-light.cpp` — чисто; `git diff --check` чистый.
- Перед этапом 3, когда игра была закрыта, Release предыдущего этапа
  (Hermite + damping + пресеты) скопирован в
  `D:\SteamLibrary\steamapps\common\best-client-light\DDNet.exe`
  (бэкап `DDNet.exe.bak-20261224-013104`, SHA256 совпали) — это
  `f3aec50`/`9ef1d85`. Файлы переводов там уже обновлены.
- Release с `4cff41b` скопирован в D: после закрытия игры: бэкап
  `DDNet.exe.bak-20261224-014204`, SHA256 источника и цели совпали
  (`EB1F1000...CBF61FE`), длина 7 934 976. Файлы переводов в D: обновлены
  (с бэкапами `*.bak-20261224-014204`, SHA256 совпали).

## Что осталось (этапы 2–3)

- [ ] Автотест-сравнение режимов на записанной демке (метрики скачков/возвратов).
- [x] Профиль dummy (`142d099`), TURN по осям (`142d099`), плавный hook-вход
  (`142d099`) — см. `13-atom-stage4-dummy-turnx-hook.md`.
- [ ] Ручные проверки `D1–D6` из `05-testing-and-validation.md`.
- [x] Плавные переходы состояний — этап 5, `c4fbf20`, см.
  `14-atom-stage5-smooth-states.md`; ручные проверки `E1–E6`.
- [ ] Модульные тесты, `.clang-tidy`.
