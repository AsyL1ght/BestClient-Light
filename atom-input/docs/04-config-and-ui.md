# 04. Конфигурация и интерфейс

## 1. Переменные конфигурации

Файл: `src/engine/shared/config_variables_bestclient-light.h`.
Порядок и стиль — как у Ancient/Light. Переменные добавляются **после** блока Ancient.

| Переменная C++ | Команда/конфиг | По умолчанию | Мин | Макс | Флаги | Описание |
|---|---|---|---|---|---|---|
| `BclAtomInputAmount` | `bcl_atom_input_amount` | `0` | `0` | `100` | `CLIENT \| SAVE` | Базовое смещение Atom для себя, мс (0 = выкл) |
| `BclAtomInputOthers` | `bcl_atom_input_others` | `0` | `0` | `1` | `CLIENT \| SAVE` | Применять Atom к другим игрокам |
| `BclAtomInputOthersAmount` | `bcl_atom_input_others_amount` | `0` | `0` | `100` | `CLIENT \| SAVE` | Смещение Atom для других, мс |
| `BclAtomInputHook` | `bcl_atom_input_hook` | `1` | `0` | `1` | `CLIENT \| SAVE` | Включить отдельный hook-профиль |
| `BclAtomInputHookAmount` | `bcl_atom_input_hook_amount` | `37` | `1` | `100` | `CLIENT \| SAVE` | Смещение Atom при хуке, мс |
| `BclAtomInputAdapt` | `bcl_atom_input_adapt` | `100` | `0` | `100` | `CLIENT \| SAVE` | Сила адаптации, % (0 = фиксированный offset) |
| `BclAtomInputInterp` | `bcl_atom_input_interp` | `3` | `1` | `3` | `CLIENT \| SAVE` | Интерполяция: 1 Linear, 2 Cubic, 3 Smooth |
| `BclAtomInputSafe` | `bcl_atom_input_safe` | `1` | `0` | `1` | `CLIENT \| SAVE` | Защита от вылетов и резких смен состояния |
| `BclAtomInputAccel` | `bcl_atom_input_accel` | `60` | `0` | `100` | `CLIENT \| SAVE` | Сила гашения смещения при скачке скорости, % (0 = выкл) |
| `BclAtomInputPreInput` | `bcl_atom_input_preinput` | `0` | `0` | `1` | `CLIENT \| SAVE` | Применять Atom к другим только после `m_ReceivedPreInput` |
| `BclAtomInputDebug` | `bcl_atom_input_debug` | `0` | `0` | `2` | `CLIENT \| SAVE` | Debug: 0 выкл, 1 раз в секунду summary, 2 + события смены состояния |
| `BclAtomInputHud` | `bcl_atom_input_hud` | `0` | `0` | `1` | `CLIENT \| SAVE` | Компактный HUD-оверлей Atom (слева сверху) |

### Замечания по значениям
- `BclAtomInputAmount = 0` — режим формально выбран, но неактивен: `IsActive() == false`,
  смещение не применяется.
- `OthersAmount` имеет смысл только при `BclAtomInputOthers = 1`; в коде он
  ограничивается сверху значением `BclAtomInputAmount` (нельзя дать «другим» больше,
  чем себе).
- При включении `BclAtomInputHook` с нулевым `HookAmount` (например, через конфиг)
  UI подставляет значение по умолчанию `37`, как Light подставляет `(amount + 2) / 5`.
- `Adapt = 0` превращает Atom в фиксированный offset (как Ancient с отключённой
  адаптацией): удобно для сравнения A/B.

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
	InputsFieldLines = g_Config.m_BclAtomInputHook ? 7.0f : 6.0f;
```
Строки: `Prediction offset`, `Others offset`, `Atom input others`, `Hook amount`
(чекбокс), при включённом хуке — слайдер `Hook amount`, `Adaptation`, `Interpolation`.

### Поля режима Atom
Порядок и вид контролов:

| Строка | Контрол | Привязка | Подпись | Примечание |
|---|---|---|---|---|
| 1 | `DoSliderWithScaledValue` 0..100, шаг 1, «ms» | `m_BclAtomInputAmount` | `Prediction offset` | Как у Ancient |
| 2 | `DoSliderWithScaledValue` 0..100, шаг 1, «ms» | `m_BclAtomInputOthersAmount` | `Others offset` | Как у Ancient |
| 3 | `DoButton_CheckBoxAutoVMarginAndSet` | `m_BclAtomInputOthers` | `Atom input others` | Как у Ancient |
| 4 | `DoButton_CheckBoxAutoVMarginAndSet` | `m_BclAtomInputHook` | `Hook amount` | Как у Light; при включении с 0 — выставить 37 |
| 5* | `DoSliderWithScaledValue` 1..100, шаг 1, «ms» | `m_BclAtomInputHookAmount` | `Hook amount` | Только если hook включён |
| 6 | `DoScrollbarOption` 0..100, «%» | `m_BclAtomInputAdapt` | `Adaptation` | Как `Smoothing` у Best |
| 7 | 3 кнопки Linear/Cubic/Smooth | `m_BclAtomInputInterp` | `Interpolation` | Как у Best |

Дополнительно можно добавить чекбокс `Safety` (`m_BclAtomInputSafe`) и
`Debug` (`m_BclAtomInputDebug`) — по одной строке, увеличив `InputsFieldLines`.

## 3. Каталог поиска настроек

Файл: `src/game/client/components/bestclient-light/settings_search_catalog.inl`
(секция `Inputs`, ~строки 104–116). Добавить по одной записи на каждую настройку:

```cpp
	{"Atom", SETTINGS_NAV_LEAF_BC_TOOLS, "Inputs", &g_Config.m_BclInputs, &g_Config.m_BclInputs},
	{"Prediction offset", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputAmount, &g_Config.m_BclInputs},
	{"Others offset", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputOthersAmount, &g_Config.m_BclInputs},
	{"Atom input others", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputOthers, &g_Config.m_BclInputs},
	{"Hook amount", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputHook, &g_Config.m_BclInputs},
	{"Hook amount", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputHookAmount, &g_Config.m_BclInputs},
	{"Adaptation", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputAdapt, &g_Config.m_BclInputs},
	{"Interpolation", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputInterp, &g_Config.m_BclInputs},
	{"Safety", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputSafe, &g_Config.m_BclInputs},
```

> Дублирующиеся подписи (`Prediction offset`, `Hook amount`) уже встречаются в
> каталоге для Light/Best/Ancient — это нормально, поиск показывает все совпадения
> с привязкой к разделу `Atom`.

## 4. Локализация

- Все новые видимые строки — через `BcLocalize(...)`, как в соседнем коде.
- Ключи для перевода (если каталог переводится): `Atom`, `Atom input others`,
  `Atom input hook`, `Hook amount`, `Adaptation`, `Interpolation`, `Safety`.
- Описания конфиг-переменных остаются на английском.

## 5. Пресеты и сохранение

- Все переменные с `CFGFLAG_SAVE` автоматически попадают в `settings_bestclient-light.cfg`
  (или аналог) и участвуют в существующих механизмах пресетов конфигурации
  (`config_presets.cpp`) без дополнительного кода.
- Проверить, что сброс настроек («Reset to defaults») возвращает значения из таблицы
  выше, а не оставляет старые.

## 6. Актуальное состояние UI (реализовано к 2026-12-24)

- Блок Inputs → Atom содержит строки:
  `Prediction offset`, `Others offset`, `Atom input others`,
  `Wait for preinput`, `Hook amount` (чекбокс) + `Hook amount` (слайдер при hook),
  `Accel damping`, `Adaptation`, `Interpolation` (лейбл + ряд кнопок),
  `Safety`, `HUD overlay`, `Debug`.
- `InputsFieldLines` для Atom = `13.0f` с hook / `12.0f` без hook.
- `Debug` — циклический чекбокс 0 → 1 → 2 → 0 (через локальный уровень и
  `% 3`, а не xor, чтобы 2 не превращалось в 3).
- В `settings_search_catalog.inl` добавлены записи: `Accel damping`,
  `Wait for preinput`, `HUD overlay` (плюс прежние записи Atom).
- HUD-оверлей рисуется в `CAtomInput::OnRender` в координатах 300-height
  (122×37 слева сверху): состояние, полоски target/smoothed, `OK/INVALID/CLAMP`,
  `fade`, `accel`, `raw`; при debug > 0 — `inv %`, переходы, тик.
- Консольные команды (`CAtomInput::OnConsoleInit`): `atom_status`,
  `atom_reset_stats`, `atom_dump` (CSV в `IStorage::TYPE_SAVE`).
- Локализация: новые ключи `Wait for preinput`, `Accel damping`, `HUD overlay`
  идут через `BcLocalize(...)`; при необходимости добавить их в каталоги переводов.
