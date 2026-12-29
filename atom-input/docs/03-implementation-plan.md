# 03. План реализации

Все пути относительно корня репозитория BestClient-Light. Номера строк — по
коммиту `70441ae9c6255744f2359c2a9d11c9f331739d30`.

## Шаг 0. Подготовка

```powershell
git clone https://github.com/BestProjectTeam/BestClient-Light.git
cd BestClient-Light
git checkout -b feature/atom-input
```

Сборка — по инструкции репозитория (CMake). Проверить, что базовый проект
собирается без изменений.

## Шаг 1. Enum и конфиг-переменные

### `src/engine/shared/config.h` (enum `BC_INPUTS_*`, ~строки 64–76)
Добавить **в конец**, не меняя существующие значения:
```cpp
	BC_INPUTS_ANCIENT,
	BC_INPUTS_ATOM,
```

### `src/engine/shared/config_variables_bestclient-light.h` (после Ancient, ~строка 121)
```cpp
MACRO_CONFIG_INT(BclAtomInputAmount, bcl_atom_input_amount, 0, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Atom input base amount in milliseconds (0 = off)")
MACRO_CONFIG_INT(BclAtomInputOthers, bcl_atom_input_others, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Apply Atom input to other tees")
MACRO_CONFIG_INT(BclAtomInputOthersAmount, bcl_atom_input_others_amount, 0, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Atom input amount for other tees in milliseconds")
MACRO_CONFIG_INT(BclAtomInputHook, bcl_atom_input_hook, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Use a separate Atom input amount for hooks")
MACRO_CONFIG_INT(BclAtomInputHookAmount, bcl_atom_input_hook_amount, 37, 1, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Atom input hook amount in milliseconds")
MACRO_CONFIG_INT(BclAtomInputAdapt, bcl_atom_input_adapt, 100, 0, 100, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Atom input adaptation strength (0-100%)")
MACRO_CONFIG_INT(BclAtomInputInterp, bcl_atom_input_interp, 3, 1, 3, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Atom input interpolation mode (1 = linear, 2 = cubic, 3 = smooth)")
MACRO_CONFIG_INT(BclAtomInputSafe, bcl_atom_input_safe, 1, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Atom input overshoot and state-change safety")
MACRO_CONFIG_INT(BclAtomInputDebug, bcl_atom_input_debug, 0, 0, 1, CFGFLAG_CLIENT | CFGFLAG_SAVE, "Show Atom input debug information")
```

## Шаг 2. Каркас компонента

### `src/game/client/components/bestclient-light/atom_input.h`
```cpp
/* Copyright © 2026 BestProject Team */
#ifndef GAME_CLIENT_COMPONENTS_BESTCLIENT_LIGHT_ATOM_INPUT_H
#define GAME_CLIENT_COMPONENTS_BESTCLIENT_LIGHT_ATOM_INPUT_H

#include <base/vmath.h>

#include <engine/client/enums.h>

#include <generated/protocol.h>

#include <game/client/component.h>

class CControls;
class CGameClient;

class CAtomInput : public CComponent
{
public:
	CAtomInput();

	int Sizeof() const override { return sizeof(*this); }
	void OnReset() override;

	bool IsActive() const;
	float Amount() const;
	bool Others() const;
	int SelfTickOffset() const;
	int OthersTickOffset() const;
	float SelfAmountMs();
	float OthersAmountMs() const;

	CNetObj_PlayerInput &Input(int Dummy);
	const CNetObj_PlayerInput &Input(int Dummy) const;
	bool CheckNewInput(const CControls &Controls);
	void ResetActions();

	void ApplyOffset(const CGameClient &GameClient, int ClientId, int &Tick, float &Intra) const;
	bool TryGetPredPos(const CGameClient &GameClient, int ClientId, int Tick, float Intra, vec2 &OutPos) const;
	vec2 FastInputPos(const CGameClient &GameClient, int ClientId);
	vec2 ApplyToRenderedPos(const CGameClient &GameClient, int ClientId, vec2 BasePos) const;

private:
	enum EState
	{
		STATE_CRUISE = 0,
		STATE_TURN,
		STATE_HOOK_SELF,
		STATE_HOOK_LINKED,
		STATE_FROZEN,
	};

	struct CAtomProfile
	{
		float m_SmoothedMs = 0.0f;
		int m_SmoothedTick = -1;
		int m_LastDirection = 0;
		int m_LastFlipTick = -1;
		int m_LastHookTick = -1;
		int m_FrozenUntilTick = -1;
		int m_State = STATE_CRUISE;
	};

	float TickMs(const CGameClient &GameClient) const;
	float Adaptation() const;
	int LocalConn(const CGameClient &GameClient, int ClientId) const;
	int OthersConn(const CGameClient &GameClient, int ClientId) const;
	bool IsHookActive(const CGameClient &GameClient, int ClientId) const;
	bool IsHookClient(const CGameClient &GameClient, int ClientId) const;
	bool IsHookLinkedClient(const CGameClient &GameClient, int ClientId) const;
	bool IsFrozenClient(const CGameClient &GameClient, int ClientId) const;
	float ComputeTargetMs(const CGameClient &GameClient, int ClientId, int PredTick, int &StateOut,
		int &FlipTickOut, int &HookTickOut, int &FrozenUntilTickOut);
	int StabilizedTicks(const CGameClient &GameClient, int ClientId, float AmountMs, float &IntraOut,
		int &FlipTickOut, int &HookTickOut, int &FrozenUntilTickOut);
	void SplitAmount(const CGameClient &GameClient, float AmountMs, int &Ticks, float &Intra) const;
	vec2 SamplePos(const CGameClient &GameClient, int ClientId, float AmountMs, bool SafeGuard) const;

	CNetObj_PlayerInput m_aInput[NUM_DUMMIES] = {};
	CAtomProfile m_aProfile[NUM_DUMMIES] = {};
	bool m_HookAction = false;
	bool m_FireAction = false;
	mutable float m_aLastTargetMs[NUM_DUMMIES] = {};
};

#endif
```

> Важно: `m_aProfile` индексируется по **коннекту** (0/1: основной/dummy), а не по
> `ClientId`. Для других клиентов (`LocalConn == -1`) профиль не хранится —
> смещение для них детерминированно считается от текущего состояния.

## Шаг 3. Реализация `atom_input.cpp`

Ключевые методы (остальные — по аналогии с `ancient_input.cpp` и `light_input.cpp`):

### Активность и размеры
```cpp
bool CAtomInput::IsActive() const
{
	return g_Config.m_BclInputs == BC_INPUTS_ATOM && Amount() > 0.0f;
}

float CAtomInput::Amount() const
{
	return std::clamp((float)g_Config.m_BclAtomInputAmount, 0.0f, 100.0f);
}

bool CAtomInput::Others() const
{
	return IsActive() && g_Config.m_BclAtomInputOthers != 0 && g_Config.m_BclAtomInputOthersAmount > 0;
}

float CAtomInput::Adaptation() const
{
	return std::clamp(g_Config.m_BclAtomInputAdapt / 100.0f, 0.0f, 1.0f);
}

float CAtomInput::TickMs(const CGameClient &GameClient) const
{
	return 1000.0f / (float)std::max(1, GameClient.Client()->GameTickSpeed());
}

int CAtomInput::SelfTickOffset() const
{
	if(!IsActive())
		return 0;
	const float StepMs = TickMs(*GameClient());
	return std::max(0, (int)std::ceil(Amount() / StepMs - 0.0001f));
}

int CAtomInput::OthersTickOffset() const
{
	if(!Others())
		return 0;
	const float StepMs = TickMs(*GameClient());
	return std::max(0, (int)std::ceil(std::min((float)g_Config.m_BclAtomInputOthersAmount, Amount()) / StepMs - 0.0001f));
}
```

### Hook-логика
Перенести из `light_input.cpp`:
- `IsHookClient(GameClient, ClientId)` — проверка `m_HookState`/`HookedPlayer()` по
  `m_Predicted`, `m_PrevPredicted`, `m_RegularPredicted`, `m_Snap` для самого клиента
  и для входящих в него хуков;
- `IsHookLinkedClient(GameClient, ClientId)` — локальный клиент/его dummy или
  клиент, связанный с локальным хуком (в одну или другую сторону);
- `IsHookClient` для локального/dummy включается в `ComputeTargetMs` как
  `STATE_HOOK_SELF`, для связанных других — `STATE_HOOK_LINKED`.

### Целевое смещение
```cpp
float CAtomInput::ComputeTargetMs(const CGameClient &GameClient, int ClientId, int PredTick, int &StateOut,
	int &FlipTickOut, int &HookTickOut, int &FrozenUntilTickOut)
{
	const float StepMs = TickMs(GameClient);
	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	const int Conn = Local ? LocalConn(GameClient, ClientId) : -1;
	const bool Frozen = IsFrozenClient(GameClient, ClientId);
	const bool HookSelf = Local && IsHookClient(GameClient, ClientId);
	const bool HookLinked = !Local && IsHookLinkedClient(GameClient, ClientId);

	if(Frozen)
		StateOut = STATE_FROZEN;
	else if(HookSelf && g_Config.m_BclAtomInputHook)
		StateOut = STATE_HOOK_SELF;
	else if(HookLinked && g_Config.m_BclAtomInputHook)
		StateOut = STATE_HOOK_LINKED;

	if(Conn >= 0)
	{
		const int Direction = std::clamp(m_aInput[Conn].m_Direction, -1, 1);
		const int PrevDirection = std::clamp(m_aProfile[Conn].m_LastDirection, -1, 1);
		const vec2 Vel = GameClient.m_aClients[ClientId].m_Predicted.m_Vel;
		const bool VerticalDominant = absolute(Vel.y) > std::max(1.75f, absolute(Vel.x) + 0.5f);
		const bool Flip = Direction != 0 && PrevDirection != 0 && Direction != PrevDirection;
		if(Flip)
		{
			m_aProfile[Conn].m_LastFlipTick = PredTick;
			FlipTickOut = PredTick;
			HookTickOut = PredTick;
		}
		m_aProfile[Conn].m_LastDirection = Direction;

		if(StateOut == STATE_CRUISE && Flip && VerticalDominant)
			StateOut = STATE_TURN;
	}

	const float BaseMs = Local ? Amount() : std::min((float)g_Config.m_BclAtomInputOthersAmount, Amount());
	const float MaxMs = BaseMs + (g_Config.m_BclAtomInputHook ? std::max(0.0f, (float)g_Config.m_BclAtomInputHookAmount - BaseMs) : 0.0f);
	float TargetMs = BaseMs;

	switch(StateOut)
	{
	case STATE_HOOK_SELF:
	case STATE_HOOK_LINKED:
		TargetMs = std::clamp((float)g_Config.m_BclAtomInputHookAmount, 1.0f, 100.0f);
		break;
	case STATE_FROZEN:
		TargetMs = BaseMs * (1.0f - 0.50f * Adaptation());
		break;
	case STATE_TURN:
		TargetMs = BaseMs * (1.0f - 0.45f * Adaptation());
		break;
	default:
		break;
	}

	// Клэмп по доступному горизонту буфера.
	const int PredNow = GameClient.Client()->PredGameTick(g_Config.m_ClDummy);
	const int MaxTicks = std::max(0, (int)std::ceil(MaxMs / StepMs) + 1);
	(void)PredNow;
	(void)MaxTicks;
	(void)HookTickOut;
	(void)FrozenUntilTickOut;
	return std::clamp(TargetMs, 0.0f, MaxMs);
}
```

> Примечание: в реальной реализации клэмп по горизонту делать в `StabilizedTicks`
> (там известен `MaxTick` для конкретного клиента и `m_ReceivedPreInput`), а не в
> `ComputeTargetMs`. Поля `FlipTickOut/HookTickOut/FrozenUntilTickOut` нужны для
> обновления профиля в одном месте.

### Сглаживание и получение смещения
`StabilizedTicks(...)` для локальных клиентов:
```cpp
int CAtomInput::StabilizedTicks(const CGameClient &GameClient, int ClientId, float AmountMs, float &IntraOut,
	int &FlipTickOut, int &HookTickOut, int &FrozenUntilTickOut)
{
	const float StepMs = TickMs(GameClient);
	if(StepMs <= 0.0f || AmountMs <= 0.0f)
	{
		IntraOut = 0.0f;
		return 0;
	}

	const int PredTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy);
	const int Conn = LocalConn(GameClient, ClientId);
	float TargetMs = AmountMs;

	if(Conn >= 0)
	{
		CAtomProfile &Profile = m_aProfile[Conn];
		int State = STATE_CRUISE;
		// ComputeTargetMs также обновляет LastDirection/LastFlipTick.
		TargetMs = ComputeTargetMs(GameClient, ClientId, PredTick, State, FlipTickOut, HookTickOut, FrozenUntilTickOut);

		if(Profile.m_SmoothedTick < 0)
		{
			Profile.m_SmoothedMs = TargetMs;
			Profile.m_SmoothedTick = PredTick;
		}
		else if(Profile.m_SmoothedTick != PredTick || State != Profile.m_State)
		{
			const float Blend = TargetMs < Profile.m_SmoothedMs ? 0.70f : 0.35f;
			Profile.m_SmoothedMs += (TargetMs - Profile.m_SmoothedMs) * Blend;
			Profile.m_SmoothedTick = PredTick;
		}
		Profile.m_State = State;
		TargetMs = std::clamp(Profile.m_SmoothedMs, 0.0f, std::max(AmountMs, TargetMs));
		m_aLastTargetMs[Conn] = TargetMs;
	}
	else
	{
		// Для других клиентов сглаживание не храним: цельное смещение от текущего состояния.
		FlipTickOut = PredTick;
		HookTickOut = PredTick;
		FrozenUntilTickOut = PredTick;
	}

	const float TotalTicks = std::max(0.0f, TargetMs) / StepMs;
	float Whole = 0.0f;
	IntraOut = std::modf(TotalTicks, &Whole);
	return std::max(0, (int)Whole);
}
```

`ApplyOffset` — как `CAncientInput::ApplyOffset`: для локальных берём
`StabilizedTicks(SelfAmountMs())`, для других — только если `Others()` и
`GameClient.m_ReceivedPreInput`, затем складываем `Intra` с переносом.

`FastInputPos` — как `CAncientInput::FastInputPos` + при необходимости
интерполяция:
- если режим не активен или клиент не локальный и `!Others()` — вернуть обычный `mix`;
- иначе `SamplePos(GameClient, ClientId, AmountMs, g_Config.m_BclAtomInputSafe != 0)`.

Интерполяция в `TryGetPredPos`/`SamplePos`: линейная по умолчанию; для режима
`m_BclAtomInputInterp` можно применять ту же функцию, что и `BestInterpolationAmount`
(вынести общий helper или продублировать 3 формулы, чтобы не тянуть legacy-заголовок).

`OnReset()` — обнулить `m_aProfile`, `m_aLastTargetMs`, `m_HookAction/FireAction`.

## Шаг 4. Интеграция в `CGameClient`

### `src/game/client/gameclient.h`
1. Рядом с `m_AncientInput` (~строка 249):
```cpp
	CAtomInput m_AtomInput; // bestclient-light
```
2. Рядом с `IsAncientInputMode` (~строка 846):
```cpp
	bool IsAtomInputMode() const; // bestclient-light
```

### `src/game/client/gameclient.cpp`
1. Список компонентов в конструкторе (~строка 160): после `&m_AncientInput` добавить
   `&m_AtomInput, // bestclient-light`.
2. `IsAtomInputMode()` (~после строки 3000):
```cpp
bool CGameClient::IsAtomInputMode() const
{
	return m_AtomInput.IsActive();
}
```
3. `IsSnapshotInputMode()` (~строка 3005): добавить `|| IsAtomInputMode()`.
4. `GetInputPrediction(...)` (~после ветки Ancient):
```cpp
	if(IsAtomInputMode())
	{
		OffsetTicks = 0.0f;
		SelfTicks = m_AtomInput.SelfTickOffset();
		OthersTicks = m_AtomInput.OthersTickOffset();
		AffectsOthers = OthersTicks > 0;
		return;
	}
```
5. `SnapshotInputData(Dummy)`:
```cpp
	if(IsAtomInputMode())
		return &m_AtomInput.Input(Dummy);
```
6. `SnapshotApplyOffset(ClientId, Tick, Intra)`:
```cpp
	else if(IsAtomInputMode())
		m_AtomInput.ApplyOffset(*this, ClientId, Tick, Intra);
```
7. `SnapshotTryGetPredPos(...)`:
```cpp
	if(IsAtomInputMode())
		return m_AtomInput.TryGetPredPos(*this, ClientId, Tick, Intra, OutPos);
```
8. `CheckNewInput()` (~строка 6069):
```cpp
	if(IsAtomInputMode())
		return m_AtomInput.CheckNewInput(m_Controls);
```
9. `GetComponentName` (~строка 6160):
```cpp
	if(pComp == &m_AtomInput)
		return "AtomInput";
```
10. `GetFastInputPos(ClientId)` (~строка 5186, в начале):
```cpp
	if(IsAtomInputMode())
		return m_AtomInput.FastInputPos(*this, ClientId);
```
11. Цикл рендера других (~строки 4978–4986): после ветки Ancient добавить
```cpp
	else if(IsAtomInputMode() && FastInputOthers)
		Pos = m_AtomInput.ApplyToRenderedPos(*this, i, Pos);
```
Порядок важен: ветка `IsAncientInputMode()` уже стоит после `TcRemoveAnti`; Atom
должен идти по тому же принципу (после обработки anti-ping сглаживания и до
`TcShowOthersGhosts`).
12. `GetFreezePos` (~строки 5321–5328): в блоке `SnapshotInputMode` заменить условие
`OthersPos` так, чтобы для Atom оно вычислялось как `m_AtomInput.Others()`:
```cpp
			const bool OthersPos = IsAncientInputMode() ? m_AncientInput.Others() :
				(IsAtomInputMode() ? m_AtomInput.Others() :
					(IsAzureInputMode() ? m_AzureInput.Others() : (m_LightInput.Others() || LightHookLinked)));
```
13. `GetSmoothPos` (~строка 5136): работает через `SnapshotInputMode` /
`SnapshotApplyOffset` / `SnapshotTryGetPredPos` автоматически. Проверить, что
`FastInputTicksClient` для других при `AffectsOthers=false` равен 0 — это уже так.
14. `CGameClient::IsFastInputLocalClient` — без изменений.

### `src/game/client/components/controls.cpp`
- В `CControls::OnReset()` (~строка 286) добавить `GameClient()->m_AtomInput.ResetActions();`
  рядом с `m_LightInput.ResetActions()`.
- Ветка Saiko в `CheckNewInput` не затрагивается.

### `fast_practice.cpp`
- Ничего менять не нужно: используется `IsSnapshotInputMode()`, `GetInputPrediction()`
  и `SnapshotInputData()`, которые подхватят Atom автоматически. Проверить в тестах
  практику с включённым Atom.

## Шаг 5. Меню и поиск настроек

### `menus_bestclient-light.cpp` (~2061–2335)
1. `InputsFieldLines` для Atom: `6.0f` (amount, others amount, hook toggle + hook
   amount, adapt, interpolation) или `7.0f` при включённом hook.
2. Ряд кнопок: сейчас 3 кнопки в ряду (Light, Azure, Ancient). Сделать 4
   (Light, Azure, Ancient, Atom) с `Spacing` и шириной `(w - Spacing * 3) / 4`,
   `AtomButton` — `CORNER_R`.
3. Блок параметров `else if(InputsMode == BC_INPUTS_ATOM)` — по образцу Ancient/Light:
   слайдеры `DoSliderWithScaledValue(..., "ms")`, чекбоксы `DoButton_CheckBoxAutoVMarginAndSet`,
   кнопки интерполяции — как в Best.
4. Подсказка/описание для каждой опции (по стилю блока).

### `settings_search_catalog.inl` (~104–116)
```cpp
	{"Atom", SETTINGS_NAV_LEAF_BC_TOOLS, "Inputs", &g_Config.m_BclInputs, &g_Config.m_BclInputs},
	{"Prediction offset", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputAmount, &g_Config.m_BclInputs},
	{"Others offset", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputOthersAmount, &g_Config.m_BclInputs},
	{"Atom input others", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputOthers, &g_Config.m_BclInputs},
	{"Hook amount", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputHook, &g_Config.m_BclInputs},
	{"Adaptation", SETTINGS_NAV_LEAF_BC_TOOLS, "Atom", &g_Config.m_BclAtomInputAdapt, &g_Config.m_BclInputs},
```
Точный формат строк сверить с соседними записями файла.

## Шаг 6. Локализация

- Новые подписи оборачивать в `BcLocalize("...")`, как соседние режимы.
- Если в проекте есть каталог переводов, добавить ключи: `"Atom"`,
  `"Atom input others"`, `"Atom input hook"`, `"Adaptation"` и т.д. (по образцу
  `"Ancient input others"`, `"Light input hook"`).
- Строки `MACRO_CONFIG_*` описаний конфигов — на английском, как в остальных BCL
  переменных.

## Шаг 7. Проверка сборки и статического анализа

- Собрать проект в конфигурации, которой пользуется команда (см. CI/README).
- Запустить `.clang-format` / `.clang-tidy` (в репозитории есть конфиги) на новых файлах.
- Проверить, что нет предупреждений `-Wshadow`, `-Wconversion` в новом коде.
