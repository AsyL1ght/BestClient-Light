/* Copyright © 2026 BestProject Team */
#include "atom_input.h"

#include <base/dbg.h>
#include <base/math.h>
#include <base/time.h>

#include <engine/shared/config.h>

#include <game/client/components/controls.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cmath>
#include <limits>

CAtomInput::CAtomInput()
{
	OnReset();
}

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
	return IsActive() && g_Config.m_BclAtomInputOthers != 0 && OthersAmountMs() > 0.0f;
}

float CAtomInput::SelfAmountMs() const
{
	return Amount();
}

float CAtomInput::OthersAmountMs() const
{
	return std::min(Amount(), std::clamp((float)g_Config.m_BclAtomInputOthersAmount, 0.0f, 100.0f));
}

float CAtomInput::TickMs(const CGameClient &GameClient) const
{
	return 1000.0f / (float)std::max(1, GameClient.Client()->GameTickSpeed());
}

float CAtomInput::Adaptation() const
{
	return std::clamp(g_Config.m_BclAtomInputAdapt / 100.0f, 0.0f, 1.0f);
}

float CAtomInput::HookAmountMs() const
{
	return std::clamp((float)g_Config.m_BclAtomInputHookAmount, 1.0f, 100.0f);
}

float CAtomInput::SelfMaxMs() const
{
	float MaxMs = Amount();
	if(g_Config.m_BclAtomInputHook)
		MaxMs = std::max(MaxMs, HookAmountMs());
	return MaxMs;
}

float CAtomInput::OthersMaxMs() const
{
	// Others deliberately use one fixed amount: this keeps their movement as
	// smooth as the Best/Ancient "immediate" modes and avoids hook/freeze jumps.
	return Others() ? OthersAmountMs() : 0.0f;
}

int CAtomInput::SelfTickOffset() const
{
	if(!IsActive())
		return 0;
	const float StepMs = TickMs(*GameClient());
	if(StepMs <= 0.0f)
		return 0;
	return std::max(0, (int)std::ceil(SelfMaxMs() / StepMs - 0.0001f));
}

int CAtomInput::OthersTickOffset() const
{
	if(!Others())
		return 0;
	const float StepMs = TickMs(*GameClient());
	if(StepMs <= 0.0f)
		return 0;
	return std::max(0, (int)std::ceil(OthersMaxMs() / StepMs - 0.0001f));
}

CNetObj_PlayerInput &CAtomInput::Input(int Dummy)
{
	return m_aInput[Dummy];
}

const CNetObj_PlayerInput &CAtomInput::Input(int Dummy) const
{
	return m_aInput[Dummy];
}

void CAtomInput::OnReset()
{
	for(int i = 0; i < NUM_DUMMIES; i++)
	{
		m_aProfile[i] = CAtomProfile();
		m_aLastTargetMs[i] = 0.0f;
	}
	ResetActions();
	m_LastDebugTime = 0;
}

void CAtomInput::ResetActions()
{
	m_HookAction = false;
	m_FireAction = false;
}

int CAtomInput::LocalConn(const CGameClient &GameClient, int ClientId) const
{
	if(ClientId >= 0 && ClientId == GameClient.m_aLocalIds[0])
		return 0;
	if(ClientId >= 0 && ClientId == GameClient.m_aLocalIds[1])
		return 1;
	return -1;
}

bool CAtomInput::IsHookClient(const CGameClient &GameClient, int ClientId) const
{
	if(!IsActive() || ClientId < 0 || ClientId >= MAX_CLIENTS || !GameClient.m_Snap.m_aCharacters[ClientId].m_Active)
		return false;

	const auto HasCoreHook = [](const CCharacterCore &Core) {
		return Core.m_HookState != HOOK_IDLE && Core.m_HookState != HOOK_RETRACTED;
	};
	const auto HasSnapHook = [](const CNetObj_Character &Char) {
		return Char.m_HookState != HOOK_IDLE && Char.m_HookState != HOOK_RETRACTED;
	};

	if(HasCoreHook(GameClient.m_aClients[ClientId].m_Predicted) ||
		HasCoreHook(GameClient.m_aClients[ClientId].m_PrevPredicted) ||
		HasSnapHook(GameClient.m_Snap.m_aCharacters[ClientId].m_Cur) ||
		HasSnapHook(GameClient.m_Snap.m_aCharacters[ClientId].m_Prev) ||
		GameClient.m_aClients[ClientId].m_Predicted.HookedPlayer() >= 0 ||
		GameClient.m_aClients[ClientId].m_PrevPredicted.HookedPlayer() >= 0 ||
		GameClient.m_Snap.m_aCharacters[ClientId].m_Cur.m_HookedPlayer >= 0 ||
		GameClient.m_Snap.m_aCharacters[ClientId].m_Prev.m_HookedPlayer >= 0)
		return true;

	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		if(i == ClientId || !GameClient.m_Snap.m_aCharacters[i].m_Active)
			continue;
		if(GameClient.m_aClients[i].m_Predicted.HookedPlayer() == ClientId ||
			GameClient.m_aClients[i].m_PrevPredicted.HookedPlayer() == ClientId ||
			GameClient.m_Snap.m_aCharacters[i].m_Cur.m_HookedPlayer == ClientId ||
			GameClient.m_Snap.m_aCharacters[i].m_Prev.m_HookedPlayer == ClientId)
			return true;
	}
	return false;
}

bool CAtomInput::IsHookLinkedClient(const CGameClient &GameClient, int ClientId) const
{
	if(!IsActive() || ClientId < 0 || ClientId >= MAX_CLIENTS || !GameClient.m_Snap.m_aCharacters[ClientId].m_Active)
		return false;
	if(GameClient.IsFastInputLocalClient(ClientId))
		return true;

	const auto HooksPlayer = [&](int From, int To) {
		if(From < 0 || From >= MAX_CLIENTS || To < 0 || To >= MAX_CLIENTS || !GameClient.m_Snap.m_aCharacters[From].m_Active)
			return false;
		return GameClient.m_aClients[From].m_Predicted.HookedPlayer() == To ||
		       GameClient.m_aClients[From].m_PrevPredicted.HookedPlayer() == To ||
		       GameClient.m_Snap.m_aCharacters[From].m_Cur.m_HookedPlayer == To ||
		       GameClient.m_Snap.m_aCharacters[From].m_Prev.m_HookedPlayer == To;
	};

	const int aLocalIds[] = {GameClient.m_Snap.m_LocalClientId, GameClient.PredictDummy() ? GameClient.m_aLocalIds[!g_Config.m_ClDummy] : -1};
	for(const int LocalId : aLocalIds)
	{
		if(LocalId >= 0 && LocalId < MAX_CLIENTS && GameClient.m_Snap.m_aCharacters[LocalId].m_Active &&
			(HooksPlayer(LocalId, ClientId) || HooksPlayer(ClientId, LocalId)))
			return true;
	}
	return false;
}

bool CAtomInput::IsFrozenClient(const CGameClient &GameClient, int ClientId) const
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return false;
	const auto &Client = GameClient.m_aClients[ClientId];
	return Client.m_Predicted.m_FreezeEnd != 0 ||
	       Client.m_RegularPredicted.m_FreezeEnd != 0 ||
	       Client.m_Predicted.m_LiveFrozen ||
	       Client.m_RegularPredicted.m_LiveFrozen;
}

float CAtomInput::ComputeTargetMs(const CGameClient &GameClient, int ClientId, int PredTick, int &StateOut) const
{
	StateOut = STATE_CRUISE;
	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	const int Conn = Local ? LocalConn(GameClient, ClientId) : -1;
	const bool HookEnabled = g_Config.m_BclAtomInputHook != 0;
	const bool Frozen = IsFrozenClient(GameClient, ClientId);

	if(Local && Conn >= 0)
	{
		CAtomProfile &Profile = m_aProfile[Conn];
		if(Profile.m_LastTick != PredTick)
		{
			const int Direction = std::clamp(m_aInput[Conn].m_Direction, -1, 1);
			const int PrevDirection = std::clamp(Profile.m_LastDirection, -1, 1);
			if(Direction != 0 && PrevDirection != 0 && Direction != PrevDirection)
				Profile.m_LastFlipTick = PredTick;
			Profile.m_LastDirection = Direction;

			const bool HookNow = IsHookClient(GameClient, ClientId);
			if(HookNow)
			{
				Profile.m_HookLatched = true;
				Profile.m_HookInactiveTicks = 0;
			}
			else if(Profile.m_HookLatched)
			{
				Profile.m_HookInactiveTicks++;
				if(Profile.m_HookInactiveTicks >= 2)
					Profile.m_HookLatched = false;
			}
			if(Profile.m_HookLatched)
				Profile.m_LastHookTick = PredTick;

			if(Frozen)
			{
				Profile.m_FrozenUntilTick = PredTick;
				Profile.m_WasFrozen = true;
			}

			Profile.m_LastTick = PredTick;
		}

		const bool RecentFlip = Profile.m_LastFlipTick >= 0 && (PredTick - Profile.m_LastFlipTick) <= 1;
		const vec2 Vel = GameClient.m_aClients[ClientId].m_Predicted.m_Vel;
		const bool VerticalDominant = absolute(Vel.y) > std::max(1.75f, absolute(Vel.x) + 0.5f);
		const bool Recover = !Frozen && Profile.m_WasFrozen && Profile.m_FrozenUntilTick >= 0 &&
				     (PredTick - Profile.m_FrozenUntilTick) <= 2;

		if(HookEnabled && Profile.m_HookLatched)
			StateOut = STATE_HOOK_SELF;
		else if(Frozen)
			StateOut = STATE_FROZEN;
		else if(Recover)
			StateOut = STATE_RECOVER;
		else if(RecentFlip && VerticalDominant)
			StateOut = STATE_TURN;
		else
			StateOut = STATE_CRUISE;
	}
	else
	{
		if(HookEnabled && IsHookLinkedClient(GameClient, ClientId))
			StateOut = STATE_HOOK_LINKED;
		else if(Frozen)
			StateOut = STATE_FROZEN;
		else
			StateOut = STATE_CRUISE;
	}

	if(Local)
	{
		const float BaseMs = Amount();
		if(BaseMs <= 0.0f)
		{
			StateOut = STATE_OFF;
			return 0.0f;
		}

		switch(StateOut)
		{
		case STATE_HOOK_SELF:
			return HookAmountMs();
		case STATE_FROZEN:
			return BaseMs * (1.0f - 0.50f * Adaptation());
		case STATE_TURN:
			return BaseMs * (1.0f - 0.45f * Adaptation());
		case STATE_RECOVER:
		case STATE_CRUISE:
		default:
			return BaseMs;
		}
	}

	if(!Others())
	{
		StateOut = STATE_OFF;
		return 0.0f;
	}

	// For other players a constant offset is much smoother than following
	// their hook/freeze state: those signals can flicker between snapshots,
	// which looks like teleporting and adds visible delay.
	return OthersAmountMs();
}

float CAtomInput::StabilizedAmountMs(const CGameClient &GameClient, int ClientId) const
{
	if(!IsActive())
		return 0.0f;

	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	const int PredTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy);
	const float StepMs = TickMs(GameClient);
	if(StepMs <= 0.0f)
		return 0.0f;
	if(!Local && !Others())
		return 0.0f;

	int State = STATE_OFF;
	float TargetMs = ComputeTargetMs(GameClient, ClientId, PredTick, State);

	const int HorizonTicks = Local ? SelfTickOffset() : OthersTickOffset();
	const int MaxTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy) + HorizonTicks;
	const float MaxAvailableMs = std::max(0, MaxTick - PredTick) * StepMs;
	TargetMs = std::clamp(TargetMs, 0.0f, MaxAvailableMs);

	if(!Local)
		return TargetMs;

	const int Conn = LocalConn(GameClient, ClientId);
	if(Conn < 0)
		return 0.0f;

	CAtomProfile &Profile = m_aProfile[Conn];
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

	const float UpperMs = std::min(SelfMaxMs(), MaxAvailableMs);
	const float SmoothedMs = std::clamp(Profile.m_SmoothedMs, 0.0f, UpperMs);
	Profile.m_SmoothedMs = SmoothedMs;
	m_aLastTargetMs[Conn] = TargetMs;

	DebugOutput(GameClient, ClientId, State, TargetMs, SmoothedMs, PredTick);
	return SmoothedMs;
}

void CAtomInput::SplitAmount(const CGameClient &GameClient, float AmountMs, int &Ticks, float &Intra) const
{
	const float StepMs = TickMs(GameClient);
	if(StepMs <= 0.0f)
	{
		Ticks = 0;
		Intra = 0.0f;
		return;
	}

	const float TotalTicks = std::max(0.0f, AmountMs) / StepMs;
	float WholeTicks = 0.0f;
	Intra = std::modf(TotalTicks, &WholeTicks);
	Ticks = std::max(0, (int)WholeTicks);
}

vec2 CAtomInput::Interpolate(const vec2 &PrevPos, const vec2 &CurPos, float Fraction) const
{
	const float T = std::clamp(Fraction, 0.0f, 1.0f);
	const float T2 = T * T;
	const float CubicT = 3.0f * T2 - 2.0f * T2 * T;
	float Blend = T;
	switch(std::clamp(g_Config.m_BclAtomInputInterp, 1, 3))
	{
	case 2:
		Blend = CubicT;
		break;
	case 3:
		Blend = mix(T, CubicT, std::clamp(length(CurPos - PrevPos) / 1000.0f, 0.0f, 1.0f));
		break;
	default:
		break;
	}
	return mix(PrevPos, CurPos, Blend);
}

bool CAtomInput::IsValidPredSample(const CGameClient &GameClient, int ClientId, int Tick, float Intra, vec2 *pOutPos) const
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS || Tick <= 0)
		return false;

	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	const int HorizonTicks = Local ? SelfTickOffset() : OthersTickOffset();
	const int MaxTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy) + HorizonTicks;
	if(Tick > MaxTick)
		return false;

	const auto &Client = GameClient.m_aClients[ClientId];
	if(Client.m_aPredTick[(Tick - 1) % 200] != Tick - 1 || Client.m_aPredTick[Tick % 200] != Tick)
		return false;

	if(pOutPos)
		*pOutPos = Interpolate(Client.m_aPredPos[(Tick - 1) % 200], Client.m_aPredPos[Tick % 200], Intra);
	return true;
}

bool CAtomInput::TryGetPredPos(const CGameClient &GameClient, int ClientId, int Tick, float Intra, vec2 &OutPos) const
{
	if(!IsActive())
		return false;
	return IsValidPredSample(GameClient, ClientId, Tick, Intra, &OutPos);
}

void CAtomInput::ApplyOffset(const CGameClient &GameClient, int ClientId, int &Tick, float &Intra) const
{
	if(!IsActive())
		return;

	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	if(!Local && !Others())
		return;

	const float AmountMs = StabilizedAmountMs(GameClient, ClientId);
	if(AmountMs <= 0.0f)
		return;

	int FastInputTicks = 0;
	float FastInputIntra = 0.0f;
	SplitAmount(GameClient, AmountMs, FastInputTicks, FastInputIntra);

	const float CombinedIntra = Intra + FastInputIntra;
	float WholeIntra = 0.0f;
	const float FinalIntra = std::modf(CombinedIntra, &WholeIntra);
	const int CarryOverTicks = (int)WholeIntra;

	Tick += FastInputTicks + CarryOverTicks;
	Intra = FinalIntra;

	if(Intra < 0.0f && Tick > 0)
	{
		Tick -= 1;
		Intra += 1.0f;
	}
}

vec2 CAtomInput::SamplePos(const CGameClient &GameClient, int ClientId, float AmountMs, bool SafeGuard) const
{
	const float PredIntraTick = GameClient.Client()->PredIntraGameTick(g_Config.m_ClDummy);
	const int PredTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy);
	const auto &Client = GameClient.m_aClients[ClientId];

	vec2 Pos = Interpolate(Client.m_PrevPredicted.m_Pos, Client.m_Predicted.m_Pos, PredIntraTick);
	const vec2 RegularPos = Client.m_RegularPredicted.m_Pos;

	int FastInputTicks = 0;
	float FastInputIntra = 0.0f;
	SplitAmount(GameClient, AmountMs, FastInputTicks, FastInputIntra);

	const float CombinedIntra = PredIntraTick + FastInputIntra;
	float WholeIntra = 0.0f;
	const float FinalIntra = std::modf(CombinedIntra, &WholeIntra);
	FastInputTicks += (int)WholeIntra;

	const int FinalTick = PredTick + FastInputTicks;
	vec2 PredPos;
	if(IsValidPredSample(GameClient, ClientId, FinalTick, FinalIntra, &PredPos))
		Pos = PredPos;

	if(!SafeGuard)
		return Pos;

	const bool StateChanged =
		Client.m_Predicted.m_FreezeEnd != Client.m_RegularPredicted.m_FreezeEnd ||
		Client.m_Predicted.m_HookState != Client.m_RegularPredicted.m_HookState ||
		Client.m_Predicted.HookedPlayer() != Client.m_RegularPredicted.HookedPlayer();
	if(StateChanged)
		return RegularPos;

	const float MaxAdvance = std::max(24.0f, length(Client.m_RegularPredicted.m_Vel) * (AmountMs / 1000.0f) * 1.75f + 18.0f);
	const vec2 Delta = Pos - RegularPos;
	const float DeltaLength = length(Delta);
	if(DeltaLength > MaxAdvance && DeltaLength > 0.0f)
		Pos = RegularPos + Delta * (MaxAdvance / DeltaLength);

	return Pos;
}

vec2 CAtomInput::FastInputPos(const CGameClient &GameClient, int ClientId) const
{
	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	const float AmountMs = Local ? StabilizedAmountMs(GameClient, ClientId) : (Others() ? StabilizedAmountMs(GameClient, ClientId) : 0.0f);
	const float PredIntraTick = GameClient.Client()->PredIntraGameTick(g_Config.m_ClDummy);

	if(AmountMs <= 0.0f)
		return Interpolate(GameClient.m_aClients[ClientId].m_PrevPredicted.m_Pos, GameClient.m_aClients[ClientId].m_Predicted.m_Pos, PredIntraTick);

	// Safety is intended for the local prediction. For other players the
	// state-change/overshoot clamp reacts to snapshot jitter and makes them
	// visibly snap back, so use the plain Best-like sample there.
	const bool SafeGuard = Local && g_Config.m_BclAtomInputSafe != 0;
	return SamplePos(GameClient, ClientId, AmountMs, SafeGuard);
}

vec2 CAtomInput::ApplyToRenderedPos(const CGameClient &GameClient, int ClientId, vec2 BasePos) const
{
	if(!Others() || !IsActive())
		return BasePos;

	const float OthersMs = StabilizedAmountMs(GameClient, ClientId);
	if(OthersMs <= 0.0f)
		return BasePos;

	const vec2 RegularPos = GameClient.m_aClients[ClientId].m_RegularPredicted.m_Pos;
	const vec2 FastPos = SamplePos(GameClient, ClientId, OthersMs, false);
	return BasePos + (FastPos - RegularPos);
}

bool CAtomInput::CheckNewInput(const CControls &Controls)
{
	bool NewInput[2] = {};
	for(int Dummy = 0; Dummy < NUM_DUMMIES; Dummy++)
	{
		CNetObj_PlayerInput NextInput = Controls.m_aInputData[Dummy];
		if(Dummy == g_Config.m_ClDummy)
		{
			const bool LeftPressed = Controls.m_aInputDirectionLeft[Dummy] != 0;
			const bool RightPressed = Controls.m_aInputDirectionRight[Dummy] != 0;
			NextInput.m_Direction = GameClient()->m_SnapTap.ResolveMovementDirection(Dummy, LeftPressed, RightPressed, false);
		}

		if(m_aInput[Dummy].m_Direction != NextInput.m_Direction)
			NewInput[Dummy] = true;
		if(m_aInput[Dummy].m_Hook != NextInput.m_Hook)
			NewInput[Dummy] = true;
		if(m_aInput[Dummy].m_Fire != NextInput.m_Fire)
			NewInput[Dummy] = true;
		if(m_aInput[Dummy].m_Jump != NextInput.m_Jump)
			NewInput[Dummy] = true;
		if(m_aInput[Dummy].m_NextWeapon != NextInput.m_NextWeapon)
			NewInput[Dummy] = true;
		if(m_aInput[Dummy].m_PrevWeapon != NextInput.m_PrevWeapon)
			NewInput[Dummy] = true;
		if(m_aInput[Dummy].m_WantedWeapon != NextInput.m_WantedWeapon)
			NewInput[Dummy] = true;

		bool SetMousePos = false;
		bool HoldTarget = false;
		if(Dummy == g_Config.m_ClDummy)
		{
			if(m_HookAction || m_FireAction)
			{
				HoldTarget = true;
				m_HookAction = false;
				m_FireAction = false;
			}
			if(g_Config.m_ClSubTickAiming)
				SetMousePos = true;
			if(m_aInput[Dummy].m_Hook == 0 && NextInput.m_Hook == 1)
			{
				m_HookAction = true;
				SetMousePos = true;
			}
			if(m_aInput[Dummy].m_Fire != NextInput.m_Fire && NextInput.m_Fire % 2 == 1)
			{
				m_FireAction = true;
				SetMousePos = true;
			}
			if(!m_HookAction && !m_FireAction && !HoldTarget)
				SetMousePos = true;
		}

		if(SetMousePos)
		{
			NextInput.m_TargetX = (int)Controls.m_aMousePos[Dummy].x;
			NextInput.m_TargetY = (int)Controls.m_aMousePos[Dummy].y;
		}
		else
		{
			NextInput.m_TargetX = m_aInput[Dummy].m_TargetX;
			NextInput.m_TargetY = m_aInput[Dummy].m_TargetY;
		}

		m_aInput[Dummy] = NextInput;
	}

	return NewInput[0] || NewInput[1];
}

const char *CAtomInput::StateName(int State)
{
	switch(State)
	{
	case STATE_OFF: return "OFF";
	case STATE_CRUISE: return "CRUISE";
	case STATE_TURN: return "TURN";
	case STATE_HOOK_SELF: return "HOOK_SELF";
	case STATE_HOOK_LINKED: return "HOOK_LINKED";
	case STATE_FROZEN: return "FROZEN";
	case STATE_RECOVER: return "RECOVER";
	default: return "UNKNOWN";
	}
}

void CAtomInput::DebugOutput(const CGameClient &GameClient, int ClientId, int State, float TargetMs, float SmoothedMs, int PredTick) const
{
	if(!g_Config.m_BclAtomInputDebug)
		return;

	const int64_t Now = time_get();
	if(m_LastDebugTime != 0 && Now - m_LastDebugTime < time_freq())
		return;
	m_LastDebugTime = Now;

	if(!GameClient.IsFastInputLocalClient(ClientId))
		return;

	const int Conn = LocalConn(GameClient, ClientId);
	if(Conn < 0)
		return;

	int Ticks = 0;
	float Intra = 0.0f;
	SplitAmount(GameClient, SmoothedMs, Ticks, Intra);
	const bool Valid = IsValidPredSample(GameClient, ClientId, PredTick + Ticks, Intra);

	int OthersCount = 0;
	if(Others() && GameClient.m_ReceivedPreInput)
	{
		for(int i = 0; i < MAX_CLIENTS; i++)
		{
			if(!GameClient.IsFastInputLocalClient(i) && GameClient.m_aClients[i].m_Active)
				OthersCount++;
		}
	}

	dbg_msg("atom", "self: state=%s target=%.1f smoothed=%.1f tick=%d dir=%d flip=%d hook=%d valid=%d",
		StateName(State), TargetMs, SmoothedMs, PredTick, m_aProfile[Conn].m_LastDirection,
		m_aProfile[Conn].m_LastFlipTick, m_aProfile[Conn].m_HookLatched ? 1 : 0, Valid ? 1 : 0);
	dbg_msg("atom", "others: enabled=%d preinput=%d count=%d", Others() ? 1 : 0, GameClient.m_ReceivedPreInput ? 1 : 0, OthersCount);
}
