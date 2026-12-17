# 01. Анализ существующих режимов Inputs

Все данные ниже получены из исходников BestClient-Light на коммите
`70441ae9c6255744f2359c2a9d11c9f331739d30`.

## 1. Перечень режимов

| Режим | Enum (`config.h`) | Реализация | Единицы настройки | Смещение (self) | Смещение (others) | Особенности |
|---|---|---|---|---|---|---|
| Off | `BC_INPUTS_OFF = 0` | — | — | 0 | 0 | Всё выключено, нулевая стоимость |
| Fast | `BC_INPUTS_FAST` | legacy, `inputs.cpp` | мс (`tc_fast_input_amount`, шаг 1/20 тика) | `amount / 20` тиков | столько же при `TcFastInputOthers` | Простое фиксированное смещение |
| Best | `BC_INPUTS_BEST` | legacy, `inputs.cpp` | 0.01 тика (`amount / 100`) | `offset * (1 - smoothing/200) * (1 + latency/100)` | столько же при `BclBestInputOthers` | Сглаживание уменьшает offset, latency comp увеличивает; интерполяция Linear/Cubic/Smooth (`BestInterpolate`); `ImmediateOthers()` |
| Saiko | `BC_INPUTS_SAIKO` | legacy, `controls.cpp` + `inputs.cpp` | 0.01 тика (`amount / 100`) | `amount / 100` тиков | столько же при `BclSaikoInputOthers` | Свой `CheckNewInput` в `CControls`; dummy не получает fast input (`gameclient.cpp:3314`); `ImmediateOthers()` |
| Delta | `BC_INPUTS_DELTA` | legacy, `inputs.cpp` | 0.01 тика (`amount / 100`) | `amount / 100` тиков | столько же при `BclDeltaInputOthers` | Отдельного класса нет, только общий legacy-путь; `ImmediateOthers()` |
| F | `BC_INPUTS_F` | legacy, спец-ветка в `GetFastInputPos` | 0.001 тика (`amount / 1000`, до 5 тиков) | целая часть + дробная экстраполяция | столько же при `BclFInputOthers` | Экстраполяция за пределы буфера (`SAFE_HORIZON = 2`), экспоненциальное сглаживание смещения по времени кадра |
| Cloud | `BC_INPUTS_CLOUD` | snapshot-компонент `CCloudInput` | 0.01 тика (`amount / 100`) | `ceil(amount/100)` тиков | только 1 тик и только при `m_ReceivedPreInput` | Сглаживание через `(Tick - 1) + Intra + Offset`; проверка `m_ReceivedPreInput` |
| Light | `BC_INPUTS_LIGHT` | snapshot-компонент `CLightInput` | 0.01 тика (`amount / 100`) | `ceil(amount/100)` либо hook-offset `ceil(hook_ms/20)` | как self, если `BclLightInputOthers` или клиент связан хуком | Отдельный hook-профиль (мс, по умолчанию `(amount+2)/5`), определение hook-цепочки (`IsHookClient`, `IsHookLinkedClient`), `ResetActions()` |
| Azure | `BC_INPUTS_AZURE` | snapshot-компонент `CAzureInput` | 0.01 тика (`amount / 100`) | `ceil(amount/100 + 1)` тиков | `ceil(amount/100)` тиков | `ApplySampleOffset` всегда применяет смещение для локального клиента; рендер всегда через `GetFastInputPos` |
| Ancient | `BC_INPUTS_ANCIENT` | snapshot-компонент `CAncientInput` | мс (`0..100`) | `ceil(ms / tick_ms)` | `ceil(others_ms / tick_ms)` | Учёт тикрейта; стабилизация при развороте + вертикальном доминировании (×0.55) и асимметричное EMA (0.70 вниз / 0.35 вверх); `SamplePos` с защитой от выбросов; `ApplyToRenderedPos` для других |

## 2. Формулы ключевых режимов

### Best (`inputs.cpp`)
```
OffsetTicks = (BclBestInputAmount / 100)
            * (1 - BclBestInputSmoothing / 200)
            * (1 + BclBestInputLatencyComp / 100)
```
Интерполяция `BestInterpolationAmount`:
- `1` — линейная `T`;
- `2` — кубическая `3T² - 2T³`;
- `3` — смесь линейной и кубической по `clamp(DeltaLength / 1000, 0, 1)`.

### F (`gameclient.cpp`, ветка `BC_INPUTS_F` в `GetFastInputPos`)
```
f = BclFInputAmount / 1000
SafeTick = PredTick + min(int(f), 2)
ExtraTime = f - min(int(f), 2)
Pos = mix(Pos[SafeTick-1], Pos[SafeTick], PredIntra) + SmoothedOffset
SmoothedOffset = EMA(ExtrapVel * ExtraTime)   // тау от 1/(1+ExtraTime*0.5)
```
Экстраполяция уходит за пределы реально предсказанных тиков и зависит от частоты кадров.

### Cloud (`cloud_input.cpp`)
```
TotalSmoothTick = (Tick - 1) + Intra + Offset
Tick = int(TotalSmoothTick) + 1
Intra = TotalSmoothTick - int(TotalSmoothTick)
```
Для других (`!IsFastInputLocalClient`) отключается без `m_ReceivedPreInput`, а
`OthersTickOffset()` жёстко равен 1 тику, независимо от `Amount()`.

### Light (`light_input.cpp`)
```
Amount = BclLightInputAmount / 100
HookAmountMs = BclLightInputHook ? BclLightInputHookAmount : (BclLightInputAmount + 2) / 5
HookTickOffset = (HookAmountMs + 19) / 20
```
`UseHookLogic()` включается, если локальный клиент (или dummy) сам зацеплен/тянет
хук. Дополнительно `IsHookLinkedClient()` расширяет список «своих» на клиентов,
связанных с локальным хуком, и сохраняет для них позиции в буфере предсказания
(`StoreLightHookPositions`).

### Ancient (`ancient_input.cpp`)
```
Target = AmountMs
if (RecentFlip && VerticalDominant) Target *= 0.55
Smoothed = Current + (Target - Current) * (Target < Current ? 0.70 : 0.35)   // раз в PredTick
```
`SamplePos`:
- при смене состояния (`FreezeEnd`, `HookState`, `HookedPlayer` относительно
  `RegularPredicted`) возвращает `RegularPos`;
- ограничивает вылет `|Pos - RegularPos|` величиной
  `max(24, |vel| * AmountMs / 1000 * 1.75 + 18)`.

`ApplyToRenderedPos` для других: `BasePos + (FastPos - RegularPos)` — сохраняет
базовое сглаживание anti-ping.

## 3. Общая архитектура интеграции

### Хранилище предсказания
- `m_aClients[i].m_aPredPos[Tick % 200]`, `m_aPredTick[Tick % 200]` — кольцевой
  буфер на 200 тиков (`gameclient.cpp:3382-3400`).
- Позиции других клиентов пишутся только пока `Tick <= FinalTickOthers`, кроме
  Light hook-linked клиентов.
- Снимок текущего ввода хранится в `m_aInput[NUM_DUMMIES]` у snapshot-компонента
  либо в `m_Controls.m_aFastInput` у legacy-режимов.

### Диспетчеры в `CGameClient`
| Функция | Назначение |
|---|---|
| `IsCloudInputMode()` … `IsAncientInputMode()` | Активен ли конкретный snapshot-режим |
| `IsSnapshotInputMode()` | Любой из Cloud/Light/Azure/Ancient |
| `GetInputPrediction(OffsetTicks, SelfTicks, AffectsOthers, OthersTicks)` | Сколько тиков вперёд предсказывать и кому |
| `SnapshotInputData(Dummy)` | Какой снимок ввода использовать для дополнительных тиков |
| `SnapshotApplyOffset(ClientId, Tick, Intra)` | Сдвинуть точку выборки в буфере |
| `SnapshotTryGetPredPos(ClientId, Tick, Intra, OutPos)` | Достать позицию с проверкой валидности тиков |
| `CheckNewInput()` | Выбор `CheckNewInput` активного режима |
| `GetFastInputPos(ClientId)` | Позиция для рендера/сглаживания |
| `GetSmoothPos(ClientId)`, `GetFreezePos(ClientId)` | Позиции для anti-ping сглаживания и заморозки |

### Точки в `gameclient.cpp`
- Конструктор (список компонентов): ~строки 150–161.
- `IsXInputMode`, `IsSnapshotInputMode`, `GetInputPrediction`, `SnapshotInputData`,
  `SnapshotApplyOffset`, `SnapshotTryGetPredPos`: ~строки 2980–3090.
- Цикл предсказания (`FetchStats`/`OnUpdate`): `GetInputPrediction` ~3240,
  подмена входа на fast-input тиках ~3310–3317, условие записи позиций в буфер
  ~3382–3400, `SnapshotApplyOffset` при сохранении других ~3649–3650.
- Рендер позиций: ~4813–4990 (выбор позиции для локального и других,
  `ApplyToRenderedPos` ~4982, `GetFastInputPos` ~4946/4975/4984/4986).
- `GetSmoothPos`: ~5136–5180.
- `GetFastInputPos`: ~5186–5250+ (ветки Light, Azure, Ancient, Cloud, F, legacy).
- `GetFreezePos`: ~5317–5420.
- `CheckNewInput`: ~6069–6082.
- `GetComponentName`: ~6153–6160.
- `IsFastInputLocalClient`: ~3090.

### Прочие места, зависящие от `m_BclInputs`
- `players.cpp:1272` и `minimap.cpp:864` — флаг заморозки берётся из
  `m_RegularPredicted` при любом включённом режиме (`!= BC_INPUTS_OFF`).
- `controls.cpp:540-...` — особая ветка `CheckNewInput` для Saiko;
  `controls.cpp:283-286` — сброс `m_FastInputHookAction/FireAction` и
  `m_LightInput.ResetActions()`.
- `fast_practice.cpp:1564-1679` — практика использует `IsSnapshotInputMode()`,
  `GetInputPrediction()` и `SnapshotInputData()`.
- `menus_bestclient-light.cpp:2061-2335` — блок Inputs в настройках.
- `settings_search_catalog.inl:104-116` — поиск по настройкам.

## 4. Слабые места существующих режимов

| Проблема | Где проявляется | Что нужно Atom |
|---|---|---|
| Фиксированный offset не учитывает состояние | Fast, Best, Saiko, Delta, Cloud, Azure, Light (вне хука) | Адаптивная цель смещения по сигналам состояния |
| Единицы в тиках ломаются при смене тикрейта | все, кроме Fast/Ancient | Базовая единица — миллисекунды, перевод в тики через `GameTickSpeed()` |
| Резкие развороты и вертикальные выбросы | Fast, Delta, F, Azure | Снижение цели при развороте + вертикальном доминировании, как в Ancient |
| Экстраполяция за буфер даёт артефакты | F | Не выходить за пределы валидных тиков, только жёстко ограниченная защита |
| Скачки смещения при переключении состояния | Light (хук), Cloud | Плавный переход состояний через EMA и гистерезис |
| «Другие» либо отключены, либо получают 1 тик, либо полный offset | Cloud, Light, Azure | Отдельный профиль для других + безопасный `ApplyToRenderedPos` |
| Нет проверки доступного горизонта буфера | legacy-режимы | Клэмп по `MaxTick` и валидности `m_aPredTick` |
| Нет диагностики | все | Опциональный debug-вывод текущего состояния/смещения |
| Hook-профиль только у Light | Light | Переиспользовать hook-логику Light + учитывать заморозку/освобождение |
