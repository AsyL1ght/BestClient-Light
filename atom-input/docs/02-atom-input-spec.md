# 02. Спецификация режима Atom

## 1. Идея

**Atom** — snapshot-компонент `CAtomInput`, который, в отличие от остальных режимов,
не использует одно фиксированное смещение. Он каждый предсказанный тик вычисляет
**целевое смещение** (в миллисекундах) из набора сигналов и плавно к нему подводит
фактическое смещение. За счёт этого:

- на прямом стабильном движении смещение максимально (как у Ancient/Best);
- при развороте, резком вертикальном манёвре, заморозке и сразу после неё смещение
  автоматически снижается, чтобы не показывать «залёт» предсказания;
- при активном хуке включается отдельный hook-профиль (как у Light), но с плавным
  входом/выходом;
- для других игроков смещение настраивается отдельно и применяется безопасно
  (как `ApplyToRenderedPos` у Ancient);
- смещение никогда не выходит за валидный горизонт буфера предсказания;
- при выключенном режиме (`BC_INPUTS_OFF` или не Atom) компонент не выполняет
  никакой работы в кадре.

## 2. Термины и единицы

| Термин | Значение |
|---|---|
| `TickMs` | `1000 / GameTickSpeed()` (обычно 20 мс) |
| `BaseMs` | Базовая цель смещения для себя (`bcl_atom_input_amount`, мс) |
| `OthersBaseMs` | Базовая цель для других (`bcl_atom_input_others_amount`, мс) |
| `HookMs` | Цель hook-профиля (`bcl_atom_input_hook_amount`, мс) |
| `TargetMs` | Целевое смещение после всех множителей и ограничений |
| `SmoothedMs` | Текущее сглаженное смещение (на коннект/дамп) |
| `Adapt` | Сила адаптации `bcl_atom_input_adapt` (0..100%, по умолчанию 100) |

Все настройки смещения — в миллисекундах, как у Ancient: это не зависит от тикрейта
сервера. Перевод в тики и дробную часть выполняется через `TickMs`.

## 3. Источники сигналов

Доступны из `CGameClient`, `CCharacterCore`, `IClient`:

| Сигнал | Источник | Использование |
|---|---|---|
| Тикрейт | `GameClient.Client()->GameTickSpeed()` | Перевод мс ↔ тики |
| Скорость | `m_aClients[ClientId].m_Predicted.m_Vel` | Вертикальное доминирование, оценка запаса вылета |
| Направление ввода | `m_aInput[Conn].m_Direction` | Детект разворота |
| Флип направления | `Direction != 0 && PrevDirection != 0 && Direction != PrevDirection` | Множитель разворота |
| Доминирование по Y | `abs(Vel.y) > max(1.75, abs(Vel.x) + 0.5)` | Множитель разворота/манёвра |
| Состояние хука | `CCharacterCore::m_HookState`, `HookedPlayer()`, `m_PrevPredicted`, `m_RegularPredicted`, снимок `m_Snap` | Hook-профиль, связанные клиенты |
| Заморозка | `m_Predicted.m_FreezeEnd`, `m_RegularPredicted.m_FreezeEnd`, `m_Predicted.m_LiveFrozen` | Снижение цели в заморозке и плавный возврат после |
| Валидность буфера | `m_aPredTick[(Tick-1)%200]`, `m_aPredTick[Tick%200]` | Проверка перед выборкой |
| Доступный горизонт | `PredGameTick() + MaxOffsetTicks` | Клэмп цели |
| PreInput | `m_ReceivedPreInput` | Для других игроков (как в Cloud) |
| Локальный клиент | `IsFastInputLocalClient(ClientId)` | Разделение self/others |
| Dummy | `PredictDummy()`, `m_aLocalIds[!g_Config.m_ClDummy]` | Учёт второго ти `m_aInput[Dummy]` |

Сигналы, которых нет в API (например, точный RTT/джиттер), в v1 не используются;
под них оставлен отдельный блок `CAtomSignals` для будущего расширения.

## 4. Состояния (машина состояний)

Состояние вычисляется на каждый `PredTick` для каждого коннекта (0/1):

| Состояние | Условие входа | Цель `TargetMs` |
|---|---|---|
| `OFF` | режим не активен или `BaseMs <= 0` | 0 |
| `CRUISE` | обычное движение | `BaseMs` |
| `TURN` | флип направления на прошлом/текущем тике | `BaseMs * (1 - 0.45 * Adapt)` (при полной адаптации ×0.55) |
| `HOOK_SELF` | хук активен у локального клиента/dummy | `HookMs` |
| `HOOK_LINKED` | клиент связан хуком с локальным (для других) | `HookMs` (если включён `bcl_atom_input_hook`) иначе `OthersBaseMs` |
| `FROZEN` | `m_Predicted.m_FreezeEnd != 0` | `BaseMs * (1 - 0.50 * Adapt)` |
| `RECOVER` | `FROZEN` снят менее 2 тиков назад | Плавный возврат: EMA вверх, не более `BaseMs` |
| `CLAMPED` | доступный горизонт буфера меньше цели | `min(TargetMs, MaxAvailableMs)` |

Правила приоритета: `OFF` > `HOOK_SELF`/`HOOK_LINKED` (если включён hook-профиль) >
`FROZEN` > `RECOVER` > `TURN` > `CRUISE`, затем общий клэмп `CLAMPED`.

Гистерезис: выход из `HOOK_SELF`/`HOOK_LINKED` — только когда хук не активен
2 предсказанных тика подряд (защита от дребезга при переключении состояния хука).
Выход из `TURN` — сразу по окончании флипа (множитель действует 1–2 тика).

## 5. Алгоритм вычисления смещения

### 5.1 Цель для локального клиента
```
BaseMs    = clamp(bcl_atom_input_amount, 0, 100)
TargetMs  = BaseMs
if HOOK_SELF:  TargetMs = clamp(bcl_atom_input_hook_amount, 1, 100)
if FROZEN:     TargetMs *= 1 - 0.50 * Adapt
if TURN:       TargetMs *= 1 - 0.45 * Adapt
if CLAMPED:    TargetMs = min(TargetMs, MaxAvailableTicks * TickMs)
```

### 5.2 Цель для других клиентов
```
if !bcl_atom_input_others: TargetMs = 0
else:
  BaseMs = clamp(bcl_atom_input_others_amount, 0, clamp(bcl_atom_input_amount, 0, 100))
  TargetMs = BaseMs
  if HOOK_LINKED && bcl_atom_input_hook: TargetMs = clamp(bcl_atom_input_hook_amount, 1, 100)
  if !m_ReceivedPreInput: TargetMs = 0
  TargetMs = min(TargetMs, MaxAvailableTicks * TickMs)
```

### 5.3 Сглаживание (EMA)
Один шаг на `PredTick` (как в Ancient):
```
if первый тик или OnReset: SmoothedMs = TargetMs; SmoothedTick = PredTick
else if SmoothedTick != PredTick || StateChanged:
    Blend = (TargetMs < SmoothedMs) ? 0.70 : 0.35
    SmoothedMs += (TargetMs - SmoothedMs) * Blend
    SmoothedTick = PredTick
SmoothedMs = clamp(SmoothedMs, 0, BaseMs)   // для hook-состояний верхняя граница = max(BaseMs, HookMs)
```
На разворот/заморозку реагируем быстрее (0.70 вниз), возвращаемся медленнее (0.35
вверх) — это сохраняет плавность картинки.

### 5.4 Разбиение на тики и дробную часть
```
TotalTicks = SmoothedMs / TickMs
WholeTicks = floor(TotalTicks)
IntraOffset = TotalTicks - WholeTicks
CombinedIntra = Intra + IntraOffset
Carry = floor(CombinedIntra)
Tick += WholeTicks + Carry
Intra = CombinedIntra - Carry
if (Intra < 0 && Tick > 0) { Tick -= 1; Intra += 1; }
```
Аналог `CAncientInput::ApplyOffset`; tick speed учитывается через `TickMs`.

### 5.5 Выборка позиции
`TryGetPredPos`:
- `Tick > 0`, `Tick <= MaxTick = PredGameTick() + ceil(MaxOffsetTicks)`;
- `m_aPredTick[(Tick-1)%200] == Tick-1` и `m_aPredTick[Tick%200] == Tick`;
- результат: `mix(m_aPredPos[(Tick-1)%200], m_aPredPos[Tick%200], Intra)`.

`SamplePos(..., SafeGuard = true)`:
- базовая точка — `mix(m_PrevPredicted.m_Pos, m_Predicted.m_Pos, PredIntraGameTick())`;
- если валидные тики для сдвинутой точки есть — берём позицию из буфера;
- при смене состояния (`FreezeEnd`, `HookState`, `HookedPlayer` у `m_Predicted` и
  `m_RegularPredicted` различаются) возвращаем `RegularPos`;
- ограничение вылета: `MaxAdvance = max(24, |vel| * SmoothedMs / 1000 * 1.75 + 18)`;
  если `|Pos - RegularPos| > MaxAdvance`, масштабируем вектор разницы.

### 5.6 Применение к другим (рендер)
Как в Ancient `ApplyToRenderedPos`:
```
if !Others() || !IsActive() || OthersTargetMs <= 0: return BasePos;
FastPos = SamplePos(GameClient, ClientId, OthersSmoothedMs, true);
return BasePos + (FastPos - RegularPos);
```
Это сохраняет работу `ClAntiPingSmooth` / improved anti-ping и не ломает базовую
позицию.

### 5.7 Ввод (снимок)
`CheckNewInput(const CControls &Controls)` — как у Light/Ancient:
- копируем `Controls.m_aInputData[Dummy]` для обоих dummy;
- для активного dummy применяем `m_SnapTap.ResolveMovementDirection(...)`;
- отслеживаем действие hook/fire (`m_HookAction`, `m_FireAction`) для фиксации цели
  мыши на первом тике хука/выстрела (защита от mispredicted hook, как в Light);
- обновляем `m_aInput[Dummy]`, возвращаем `true` при изменении любого поля ввода.

`ResetActions()` вызывается из `CControls::OnReset()` (рядом с `m_LightInput.ResetActions()`).

## 6. Настройки (сводно)

Подробная таблица и UI — в `04-config-and-ui.md`. Кратко:

> Исходная таблица v1. К 2026-12-24 добавлены `BclAtomInputDummyAmount`,
> `BclAtomInputTurnDamp`, `BclAtomInputTurnDampX`, `BclAtomInputFrozenDamp`,
> `BclAtomInputSmooth`, `BclAtomInputAccel`, `BclAtomInputFeedback`,
> `BclAtomInputPreInput`, `BclAtomInputHud` (всего 19 переменных);
> `BclAtomInputDebug` расширен до 0..2, `BclAtomInputInterp` — до 4 (Hermite по
> `m_aPredVel`) — см. `04`, `10`–`14`.

| Переменная | Скрипт | По умолчанию | Диапазон | Смысл |
|---|---|---|---|---|
| `BclAtomInputAmount` | `bcl_atom_input_amount` | 0 | 0..100 | Базовое смещение для себя, мс (0 = выкл) |
| `BclAtomInputOthers` | `bcl_atom_input_others` | 0 | 0..1 | Применять к другим игрокам |
| `BclAtomInputOthersAmount` | `bcl_atom_input_others_amount` | 0 | 0..100 | Смещение для других, мс |
| `BclAtomInputHook` | `bcl_atom_input_hook` | 1 | 0..1 | Отдельный hook-профиль |
| `BclAtomInputHookAmount` | `bcl_atom_input_hook_amount` | 37 | 1..100 | Смещение при хуке, мс |
| `BclAtomInputAdapt` | `bcl_atom_input_adapt` | 100 | 0..100 | Сила адаптации (0 = фиксированный offset) |
| `BclAtomInputInterp` | `bcl_atom_input_interp` | 3 | 1..4 | Интерполяция: 1 Linear, 2 Cubic, 3 Smooth, 4 Hermite |
| `BclAtomInputSafe` | `bcl_atom_input_safe` | 1 | 0..1 | Защита от вылетов и смена состояния → плавный Safety-fade/RegularPos |
| `BclAtomInputDebug` | `bcl_atom_input_debug` | 0 | 0..2 | Отладочный вывод: 1 периодический, 2 + события |

## 7. Нефункциональные требования

- **Производительность:** при неактивном режиме — ни одной лишней операции в кадре;
  при активном — O(1) на клиента, без аллокаций в горячем пути.
- **Детерминизм:** результат зависит только от состояния игры и настроек, не от
  частоты кадров (в отличие от F).
- **Безопасность:** нулевой `Tick <= 0` и невалидные тики никогда не читаются;
  запись в буфер других клиентов не расширяется (в отличие от Light hook-linked —
  в v1 не требуется).
- **Обратная совместимость:** значения enum существующих режимов не меняются,
  Atom добавляется в конец (`BC_INPUTS_ATOM`). Все существующие режимы работают
  как раньше.
- **Стиль кода:** табы, Allman, префикс `CAtomInput`, комментарии `// bestclient-light`
  в местах интеграции, как в проекте.

## 8. Критерии приёмки

1. При `BC_INPUTS_ATOM` и `bcl_atom_input_amount = 0` поведение идентично выключенным
   inputs (0 смещения, 0 изменений позиции).
2. На прямом движении смещение выходит на `BaseMs` и совпадает по поведению с
   Ancient при той же мс-настройке (в пределах 1–2 кадров EMA).
3. При развороте на вертикальном участке смещение плавно снижается до ~55% и
   возвращается вверх без скачка позиции (визуально без «телепорта»).
4. В состоянии хука смещение равно `HookMs` (если hook-профиль включён), выход из
   хука возвращает `BaseMs` не мгновенно, а по EMA.
5. При заморозке и сразу после неё нет вылета за `RegularPredicted`-позицию.
6. Смена тикрейта сервера (50 ↔ 25/100 Гц, если применимо) не меняет физический
   смысл настройки в мс.
7. `bcl_atom_input_others = 1` не ломает anti-ping сглаживание других и не двигает
   других при `m_ReceivedPreInput == false`.
8. Все остальные режимы Inputs и `BC_INPUTS_OFF` проходят регресс-тесты.
9. Включённый `bcl_atom_input_debug` показывает состояние, цель, сглаженное
   смещение и валидность выборки не реже раза в секунду.
