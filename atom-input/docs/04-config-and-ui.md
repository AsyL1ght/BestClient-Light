# 04. Конфигурация и интерфейс

## 1. Переменные конфигурации

Файл: `src/engine/shared/config_variables_bestclient-light.h`.
Порядок и стиль — как у Ancient/Light. Переменные добавляются **после** блока Ancient.

| Переменная C++ | Команда/конфиг | По умолчанию | Мин | Макс | Флаги | Описание |
|---|---|---|---|---|---|---|
| `BclAtomInputAmount` | `bcl_atom_input_amount` | `0` | `0` | `100` | `CLIENT \| SAVE` | Базовое смещение Atom для себя, мс (0 = выкл) |
| `BclAtomInputDummyAmount` | `bcl_atom_input_dummy_amount` | `0` | `0` | `100` | `CLIENT \| SAVE` | Базовое смещение Atom для dummy-тии, мс (0 = как `Amount`) |
| `BclAtomInputOthers` | `bcl_atom_input_others` | `0` | `0` | `1` | `CLIENT \| SAVE` | Применять Atom к другим игрокам |
| `BclAtomInputOthersAmount` | `bcl_atom_input_others_amount` | `0` | `0` | `100` | `CLIENT \| SAVE` | Смещение Atom для других, мс |
| `BclAtomInputHook` | `bcl_atom_input_hook` | `1` | `0` | `1` | `CLIENT \| SAVE` | Включить отдельный hook-профиль |
| `BclAtomInputHookAmount` | `bcl_atom_input_hook_amount` | `37` | `1` | `100` | `CLIENT \| SAVE` | Смещение Atom при хуке, мс |
| `BclAtomInputAdapt` | `bcl_atom_input_adapt` | `100` | `0` | `100` | `CLIENT \| SAVE` | Сила адаптации, % (0 = фиксированный offset) |
| `BclAtomInputTurnDamp` | `bcl_atom_input_turn_damp` | `45` | `0` | `100` | `CLIENT \| SAVE` | Гашение смещения в вертикальном TURN, % от Adaptation |
| `BclAtomInputTurnDampX` | `bcl_atom_input_turn_damp_x` | `0` | `0` | `100` | `CLIENT \| SAVE` | Гашение смещения в горизонтальном TURN, % от Adaptation (0 = горизонтальный TURN выкл) |
| `BclAtomInputFrozenDamp` | `bcl_atom_input_frozen_damp` | `50` | `0` | `100` | `CLIENT \| SAVE` | Гашение смещения в FROZEN (себе и другим), % от Adaptation |
| `BclAtomInputSmooth` | `bcl_atom_input_smooth` | `0` | `0` | `100` | `CLIENT \| SAVE` | Плавные переходы состояний (`TURN`-конверт + импульсы, плавный `RECOVER`), %; 0 = выкл |
| `BclAtomInputInterp` | `bcl_atom_input_interp` | `3` | `1` | `4` | `CLIENT \| SAVE` | Интерполяция: 1 Linear, 2 Cubic, 3 Smooth, 4 Hermite (по скоростям) |
| `BclAtomInputSafe` | `bcl_atom_input_safe` | `1` | `0` | `1` | `CLIENT \| SAVE` | Защита от вылетов и резких смен состояния |
| `BclAtomInputAccel` | `bcl_atom_input_accel` | `60` | `0` | `100` | `CLIENT \| SAVE` | Сила гашения смещения при скачке скорости, % (0 = выкл) |
| `BclAtomInputFeedback` | `bcl_atom_input_feedback` | `0` | `0` | `100` | `CLIENT \| SAVE` | Сила замкнутого контура по ошибке предсказания, % (0 = выкл) |
| `BclAtomInputPreInput` | `bcl_atom_input_preinput` | `0` | `0` | `1` | `CLIENT \| SAVE` | Применять Atom к другим только после `m_ReceivedPreInput` |
| `BclAtomInputDebug` | `bcl_atom_input_debug` | `0` | `0` | `2` | `CLIENT \| SAVE` | Debug: 0 выкл, 1 раз в секунду summary, 2 + события смены состояния |
| `BclAtomInputHud` | `bcl_atom_input_hud` | `0` | `0` | `1` | `CLIENT \| SAVE` | Компактный HUD-оверлей Atom (слева сверху) |

### Замечания по значениям
- `BclAtomInputAmount = 0` — режим формально выбран, но неактивен, если и
  `BclAtomInputDummyAmount = 0`: `IsActive() == false`, смещение не применяется.
  Если `DummyAmount > 0`, режим активен и смещение применяется только к dummy-тии
  (`ClientId == m_aLocalIds[1]`), основной ти получает 0; `HasFastInput` в
  `client.cpp` учитывает оба значения.
- Профиль dummy использует то же состояние/damping, но своё базовое смещение;
  `SelfMaxMs()` = максимум из `Amount`, `DummyAmount` и (при hook) `HookAmount`.
- `OthersAmount` имеет смысл только при `BclAtomInputOthers = 1`; в коде он
  ограничивается сверху значением `BclAtomInputAmount` (нельзя дать «другим» больше,
  чем себе).
- При включении `BclAtomInputHook` с нулевым `HookAmount` (например, через конфиг)
  UI подставляет значение по умолчанию `37`, как Light подставляет `(amount + 2) / 5`.
- `Adapt = 0` превращает Atom в фиксированный offset (как Ancient с отключённой
  адаптацией): удобно для сравнения A/B.
- `TurnDamp = 45` и `FrozenDamp = 50` воспроизводят прежние жёстко заданные
  множители 0.45/0.50; при `Adapt = 0` гашение состояния отключено.
  `TurnDampX` (по умолчанию 0) — отдельное гашение для горизонтального `TURN`;
  при 0 горизонтальные развороты остаются в `CRUISE`.
- Плавность hook-профиля (`m_HookBlend`): вход `+0.35/тик` (~3 тика), выход
  `-0.18/тик` (~6 тиков); не настраивается, работает при `bcl_atom_input_hook 1`.
- `BclAtomInputSmooth` (0..100%, default 0): при >0 включается `m_TurnBlend`
  (спад `0.50 - 0.34*Smooth`/тик, импульсы от флипа `clamp(|Vel|/4,0,1)` и
  резкого ускорения `clamp((Rel-0.30)/0.50,0,1)` при повороте скорости >~75°
  или смене знака; ось по доминирующей/большей компоненте, коэффициент оси —
  `TurnDamp`/`TurnDampX`; при коэффициенте 0 импульс игнорируется) и плавный
  `RECOVER` (`RecoverBlend = clamp(1 - 0.5*(PredTick - m_FrozenUntilTick),0,1)`).
  При 0 — поведение этапа 4 без изменений.
- `Interp = 4` (Hermite) использует скорости из `m_aPredVel[]` (заполняется при
  записи `m_aPredPos[]` в предсказании, `gameclient.cpp` и `fast_practice.cpp`);
  при отсутствии валидного тика сэмпл не берётся, как и раньше.

## 2. Макет блока Inputs в меню

Файл: `src/game/client/components/bestclient-light/menus_bestclient-light.cpp`
(блок `InputsBlock`, ~строки 2061–2335).

### Кнопки режимов
Сейчас:
- ряд 1 (6 кнопок): Fast, Best, Saiko, Delta, F, Cloud;
- ряд 2 (3 кнопки): Light, Azure, Ancient.

С Atom:
- ряд 1 без изменений;
- ряд 2 (4 кнопки): Light, Azure, Ancient, Atom.

Ширина кнопки: `(ButtonsRect.w - Spacing * 3.0f) / 4.0f`, `Spacing = 2.0f`.
Углы: Light — `CORNER_L`, Azure/Ancient — `CORNER_NONE`, Atom — `CORNER_R`.

```cpp
static CButtonContainer s_InputsLight, s_InputsAzure, s_InputsAncient, s_InputsAtom;
CUIRect ButtonsRect = Button;
const float Spacing = 2.0f;
const float InputButtonWidth = (ButtonsRect.w - Spacing * 3.0f) / 4.0f;
CUIRect LightButton, AzureButton, AncientButton, AtomButton;
ButtonsRect.VSplitLeft(InputButtonWidth, &LightButton, &ButtonsRect);
ButtonsRect.VSplitLeft(Spacing, nullptr, &ButtonsRect);
ButtonsRect.VSplitLeft(InputButtonWidth, &AzureButton, &ButtonsRect);
ButtonsRect.VSplitLeft(Spacing, nullptr, &ButtonsRect);
ButtonsRect.VSplitLeft(InputButtonWidth, &AncientButton, &ButtonsRect);
ButtonsRect.VSplitLeft(Spacing, nullptr, &ButtonsRect);
AtomButton = ButtonsRect;
AtomButton.HMargin(2.0f, &AtomButton);
if(DoButton_Menu(&s_InputsAtom, BcLocalize("Atom"), InputsMode == BC_INPUTS_ATOM, &AtomButton, BUTTONFLAG_LEFT, nullptr, IGraphics::CORNER_R))
	g_Config.m_BclInputs = BC_INPUTS_ATOM;
```

### Высота раскрытого блока
`InputsFieldLines` (в начале блока):
```cpp
else if(InputsMode == BC_INPUTS_ATOM)
	InputsFieldLines = g_Config.m_BclAtomInputHook ? 20.0f : 19.0f;
```
Строки (актуально): `Cautious / Balanced / Aggressive`, `Prediction offset`,
`Dummy offset`, `Others offset`, `Atom input others`, `Wait for preinput`,
`Hook logic` (чекбокс), при включённом хуке — слайдер `Hook amount`,
`Accel damping`, `Error feedback`, `Adaptation`, `Turn damping`,
`Turn damping X`, `Frozen damping`, `State smoothing`, `Interpolation`
(инфо/4 кнопки Linear/Cubic/Smooth/Hermite), `Safety`, `HUD overlay`, `Debug`.

### Поля режима Atom
Порядок и вид контролов:

| Строка | Контрол | Привязка | Подпись | Примечание |
|---|---|---|---|---|
| 1 | `DoSliderWithScaledValue` 0..100, шаг 1, «ms» | `m_BclAtomInputAmount` | `Prediction offset` | Как у Ancient |
| 1a | `DoSliderWithScaledValue` 0..100, шаг 1, «ms» | `m_BclAtomInputDummyAmount` | `Dummy offset` | Добавлено на этапе 4 (0 = как main) |
| 2 | `DoSliderWithScaledValue` 0..100, шаг 1, «ms» | `m_BclAtomInputOthersAmount` | `Others offset` | Как у Ancient |
| 3 | `DoButton_CheckBoxAutoVMarginAndSet` | `m_BclAtomInputOthers` | `Atom input others` | Как у Ancient |
| 4 | `DoButton_CheckBoxAutoVMarginAndSet` | `m_BclAtomInputHook` | `Hook logic` | Как у Light; при включении с 0 — выставить 37 |
| 5* | `DoSliderWithScaledValue` 1..100, шаг 1, «ms» | `m_BclAtomInputHookAmount` | `Hook amount` | Только если hook включён |
| 6 | `DoScrollbarOption` 0..100, «%» | `m_BclAtomInputAdapt` | `Adaptation` | Как `Smoothing` у Best |
| 6a | `DoScrollbarOption` 0..100, «%» | `m_BclAtomInputTurnDamp` | `Turn damping` | Добавлено на этапе 2 |
| 6aa | `DoScrollbarOption` 0..100, «%» | `m_BclAtomInputTurnDampX` | `Turn damping X` | Добавлено на этапе 4 (0 = горизонтальный TURN выкл) |
| 6b | `DoScrollbarOption` 0..100, «%» | `m_BclAtomInputFrozenDamp` | `Frozen damping` | Добавлено на этапе 2 |
| 6b2 | `DoScrollbarOption` 0..100, «%» | `m_BclAtomInputSmooth` | `State smoothing` | Добавлено на этапе 5 (0 = выкл) |
| 6c | `DoScrollbarOption` 0..100, «%» | `m_BclAtomInputFeedback` | `Error feedback` | Добавлено на этапе 3 |
| 7 | 4 кнопки Linear/Cubic/Smooth/Hermite | `m_BclAtomInputInterp` | `Interpolation` | Как у Best + Hermite |
| 8 | `DoButton_CheckBoxAutoVMarginAndSet` | `m_BclAtomInputAccel` | `Accel damping` | Слайдер 0..100 «%» |
| 9 | `DoButton_CheckBoxAutoVMarginAndSet` | `m_BclAtomInputPreInput` | `Wait for preinput` | Чекбокс |
| 10 | Чекбокс + локальный уровень | `m_BclAtomInputDebug` | `Debug` | Цикл 0→1→2→0 |
| 11 | Чекбокс | `m_BclAtomInputHud` | `HUD overlay` | Чекбокс |

Дополнительно можно добавить чекбокс `Safety` (`m_BclAtomInputSafe`) и
`Debug` (`m_BclAtomInputDebug`) — по одной строке, увеличив `InputsFieldLines`.

## 3. Каталог поиска настроек

Файл: `src/game/client/components/bestclient-light/settings_search_catalog.inl`
(секция `Inputs`, ~строки 104–116). Добавить по одной записи на каждую настройку:

```cpp
	{"Atom", SETTINGS_NAV_LEAF_BC_TOOLS, "Inputs", &g_Config.m_BclInputs, &g_Config.m_BclInputs},
	{"Prediction offset", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputAmount, &g_Config.m_BclInputs},
	{"Dummy offset", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputDummyAmount, &g_Config.m_BclInputs},
	{"Others offset", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputOthersAmount, &g_Config.m_BclInputs},
	{"Atom input others", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputOthers, &g_Config.m_BclInputs},
	{"Hook logic", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputHook, &g_Config.m_BclInputs},
	{"Hook amount", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputHookAmount, &g_Config.m_BclInputs},
	{"Adaptation", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputAdapt, &g_Config.m_BclInputs},
	{"Interpolation", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputInterp, &g_Config.m_BclInputs},
	{"Safety", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputSafe, &g_Config.m_BclInputs},
	{"Frozen damping", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputFrozenDamp, &g_Config.m_BclInputs},
	{"State smoothing", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputSmooth, &g_Config.m_BclInputs},
```

> Ранее чекбокс и слайдеры Light/Atom имели одинаковую подпись `Hook amount`;
> исправлено в `e3282d8`: чекбокс — `Hook logic` (переводы ru/zh и поиск),
> слайдер — `Hook amount`. Одинаковые слайдеры `Hook amount` остаются в
> каталоге у разных режимов — это нормально.

## 4. Локализация

- Все новые видимые строки — через `BcLocalize(...)`, как в соседнем коде.
- Ключи для перевода (если каталог переводится): `Atom`, `Atom input others`,
  `Atom input hook`, `Hook amount`, `Adaptation`, `Interpolation`, `Safety`,
  `Dummy offset`, `Turn damping X`, `Error feedback`, `Turn damping`,
  `Frozen damping`, `State smoothing`, `Wait for preinput`, `Accel damping`, `HUD overlay`,
  `Cautious`, `Balanced`, `Aggressive`.
- Описания конфиг-переменных остаются на английском.

## 5. Пресеты и сохранение

- Все переменные с `CFGFLAG_SAVE` автоматически попадают в `settings_bestclient-light.cfg`
  (или аналог) и участвуют в существующих механизмах пресетов конфигурации
  (`config_presets.cpp`) без дополнительного кода.
- Проверить, что сброс настроек («Reset to defaults») возвращает значения из таблицы
  выше, а не оставляет старые.

## 6. Актуальное состояние UI (реализовано к 2026-12-24)

- Блок Inputs → Atom содержит строки:
  `Cautious / Balanced / Aggressive` (пресеты),
  `Prediction offset`, `Dummy offset`, `Others offset`, `Atom input others`,
  `Wait for preinput`, `Hook amount` (чекбокс) + `Hook amount` (слайдер при hook),
  `Accel damping`, `Error feedback`, `Adaptation`, `Turn damping`,
  `Turn damping X`, `Frozen damping`, `State smoothing`, `Interpolation` (лейбл + ряд из 4 кнопок
  Linear / Cubic / Smooth / Hermite), `Safety`, `HUD overlay`, `Debug`.
- `InputsFieldLines` для Atom = `20.0f` с hook / `19.0f` без hook.
- Пресеты (`BestClientLightApplyAtomPreset`, таблица `s_aAtomPresets`) меняют
  только 9 настроек профиля; активный пресет подсвечивается, если все 9
  совпадают (`BestClientLightMatchingAtomPreset`). Значения:

| Пресет | Amount | Others | Hook | HookAmount | Accel | Adapt | TurnDamp | FrozenDamp | Interp |
|---|---|---|---|---|---|---|---|---|---|
| `Cautious` | 28 | 28 | 0 | 30 | 75 | 100 | 50 | 55 | 3 (Smooth) |
| `Balanced` | 35 | 35 | 0 | 29 | 60 | 100 | 45 | 50 | 3 (Smooth) |
| `Aggressive` | 47 | 47 | 1 | 37 | 45 | 100 | 35 | 40 | 3 (Smooth) |

  Тумблеры `Atom input others`, `Wait for preinput`, `Safety`, `HUD overlay`,
  `Debug` и `Error feedback` пресеты не меняют. Текущие настройки пользователя (35/35, hook off,
  accel 60, turn 45, frozen 50) совпадают с `Balanced`.
- `Error feedback` (0..100%, по умолчанию 0) — слайдер сразу после
  `Accel damping`; включает замкнутый контур по ошибке предсказания
  (подробно — `12-atom-stage3-error-feedback.md`). При 0 поведение и HUD
  полностью прежние.
- `Debug` — циклический чекбокс 0 → 1 → 2 → 0 (через локальный уровень и
  `% 3`, а не xor, чтобы 2 не превращалось в 3).
- В `settings_search_catalog.inl` записи Atom: `Prediction offset`, `Others offset`,
  `Atom input others`, `Hook logic` (чекбокс), `Hook amount` (слайдер), `Adaptation`, `Turn damping`,
  `Frozen damping`, `State smoothing`, `Interpolation`, `Safety`, `Accel damping`, `Error feedback`,
  `Wait for preinput`, `HUD overlay`, `Debug`.
- HUD-оверлей рисуется в `CAtomInput::OnRender` в координатах 300-height
  (122×37 слева сверху): состояние, полоски target/smoothed, `OK/INVALID/CLAMP`,
  `fade`, `accel`, `raw`; при debug > 0 — `inv %`, переходы, тик.
- Консольные команды (`CAtomInput::OnConsoleInit`): `atom_status`,
  `atom_reset_stats`, `atom_dump` (CSV в `IStorage::TYPE_SAVE`).
- Локализация: `data/bestclient-light/languages/russian.txt` и
  `simplified_chinese.txt` дополнены секциями `[BestClient Light]` для
  `Prediction offset`, `Others offset`, `Hook logic`, `Hook amount`, `Wait for preinput`,
  `Accel damping`, `Turn damping`, `Turn damping X`, `Frozen damping`, `State smoothing`,
  `Error feedback`,
  `Interpolation`, `Linear`, `Cubic`, `Smooth`, `Hermite`, `HUD overlay`,
  `Cautious`, `Balanced`, `Aggressive`. При копировании Release в D: обновить
  и эти файлы данных (не только exe).
