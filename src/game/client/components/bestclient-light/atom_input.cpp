/* Copyright © 2026 BestProject Team */
#include "atom_input.h"

#include <base/dbg.h>
#include <base/io.h>
#include <base/math.h>
#include <base/str.h>
#include <base/time.h>

#include <engine/client.h>
#include <engine/console.h>
#include <engine/graphics.h>
#include <engine/shared/config.h>
#include <engine/storage.h>
#include <engine/textrender.h>

#include <game/client/components/controls.h>
#include <game/client/gameclient.h>

#include <algorithm>
#include <cmath>
#include <iterator>
#include <limits>

CAtomInput::CAtomInput()
{
	OnReset();
}

bool CAtomInput::IsActive() const
{
	return g_Config.m_BclInputs == BC_INPUTS_ATOM && (Amount() > 0.0f || g_Config.m_BclAtomInputDummyAmount > 0);
}

float CAtomInput::Amount() const
{
	return std::clamp((float)g_Config.m_BclAtomInputAmount, 0.0f, 100.0f);
}

bool CAtomInput::Others() const
{
	if(!IsActive() || g_Config.m_BclAtomInputOthers == 0 || OthersAmountMs() <= 0.0f)
		return false;
	if(g_Config.m_BclAtomInputPreInput != 0 && !GameClient()->m_ReceivedPreInput)
		return false;
	return true;
}

float CAtomInput::OthersAmountMs() const
{
	return std::min(Amount(), std::clamp((float)g_Config.m_BclAtomInputOthersAmount, 0.0f, 100.0f));
}

float CAtomInput::TickMs(const CGameClient &GameClient) const
{
	return 1000.0f / (float)std::max(1, GameClient.Client()->GameTickSpeed());
}

uint64_t CAtomInput::ConfigStamp(const CGameClient &GameClient) const
{
	uint64_t Stamp = 1469598103934665603ull;
	auto Mix = [&Stamp](uint64_t Value) {
		Stamp ^= Value;
		Stamp *= 1099511628211ull;
	};
	Mix((uint64_t)g_Config.m_BclInputs);
	Mix((uint64_t)g_Config.m_BclAtomInputAmount);
	Mix((uint64_t)g_Config.m_BclAtomInputDummyAmount);
	Mix((uint64_t)g_Config.m_BclAtomInputOthers);
	Mix((uint64_t)g_Config.m_BclAtomInputOthersAmount);
	Mix((uint64_t)g_Config.m_BclAtomInputHook);
	Mix((uint64_t)g_Config.m_BclAtomInputHookAmount);
	Mix((uint64_t)g_Config.m_BclAtomInputAdapt);
	Mix((uint64_t)g_Config.m_BclAtomInputTurnDamp);
	Mix((uint64_t)g_Config.m_BclAtomInputTurnDampX);
	Mix((uint64_t)g_Config.m_BclAtomInputFrozenDamp);
	Mix((uint64_t)g_Config.m_BclAtomInputSmooth);
	Mix((uint64_t)g_Config.m_BclAtomInputInterp);
	Mix((uint64_t)g_Config.m_BclAtomInputSafe);
	Mix((uint64_t)g_Config.m_BclAtomInputAccel);
	Mix((uint64_t)g_Config.m_BclAtomInputFeedback);
	Mix((uint64_t)g_Config.m_BclAtomInputPreInput);
	Mix((uint64_t)g_Config.m_ClDummy);
	Mix((uint64_t)g_Config.m_ClPredictDummy);
	Mix((uint64_t)GameClient.m_ReceivedPreInput);
	return Stamp;
}

bool CAtomInput::GetCachedAmount(const CGameClient &GameClient, int ClientId, int PredTick, float StepMs, uint64_t Stamp, float &AmountMs) const
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return false;
	if(m_aCachedTick[ClientId] != PredTick)
		return false;
	if(m_aCachedStamp[ClientId] != Stamp)
		return false;
	if(m_aCachedStepMs[ClientId] != StepMs)
		return false;
	AmountMs = m_aCachedAmountMs[ClientId];
	return true;
}

void CAtomInput::StoreCachedAmount(int ClientId, int PredTick, float StepMs, uint64_t Stamp, float AmountMs) const
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return;
	m_aCachedTick[ClientId] = PredTick;
	m_aCachedStepMs[ClientId] = StepMs;
	m_aCachedStamp[ClientId] = Stamp;
	m_aCachedAmountMs[ClientId] = AmountMs;
}

float CAtomInput::Adaptation() const
{
	return std::clamp(g_Config.m_BclAtomInputAdapt / 100.0f, 0.0f, 1.0f);
}

float CAtomInput::HookAmountMs() const
{
	return std::clamp((float)g_Config.m_BclAtomInputHookAmount, 1.0f, 100.0f);
}

float CAtomInput::LocalBaseAmountMs(const CGameClient &GameClient, int ClientId) const
{
	if(ClientId >= 0 && ClientId == GameClient.m_aLocalIds[1])
	{
		const float DummyMs = std::clamp((float)g_Config.m_BclAtomInputDummyAmount, 0.0f, 100.0f);
		if(DummyMs > 0.0f)
			return DummyMs;
	}
	return Amount();
}

float CAtomInput::SelfMaxMs() const
{
	float MaxMs = std::max(Amount(), std::clamp((float)g_Config.m_BclAtomInputDummyAmount, 0.0f, 100.0f));
	if(g_Config.m_BclAtomInputHook)
		MaxMs = std::max(MaxMs, HookAmountMs());
	return MaxMs;
}

float CAtomInput::OthersMaxMs() const
{
	if(!Others())
		return 0.0f;
	float MaxMs = OthersAmountMs();
	if(g_Config.m_BclAtomInputHook)
		MaxMs = std::max(MaxMs, HookAmountMs());
	return MaxMs;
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
		m_aDebugLastState[i] = -1;
		m_aDebugLastValid[i] = false;
		m_aDebugLastClamped[i] = false;
	}
	for(int i = 0; i < MAX_CLIENTS; i++)
	{
		m_aCachedAmountMs[i] = 0.0f;
		m_aCachedStepMs[i] = 0.0f;
		m_aCachedTick[i] = -1;
		m_aCachedStamp[i] = 0;
		m_aOthersSmoothedMs[i] = 0.0f;
		m_aOthersSmoothedTick[i] = -1;
		m_aOthersLastState[i] = STATE_OFF;
	}
	ResetActions();
	ResetStats();
	m_HudState = STATE_OFF;
	m_HudTargetMs = 0.0f;
	m_HudRawTargetMs = 0.0f;
	m_HudSmoothedMs = 0.0f;
	m_HudFade = 0.0f;
	m_HudAccel = 1.0f;
	m_HudFeedback = 1.0f;
	m_HudError = 0.0f;
	m_HudTick = -1;
	m_HudValid = false;
	m_HudClamped = false;
	m_HudHorizonMs = 0.0f;
}

void CAtomInput::ResetStats() const
{
	m_LastDebugTime = 0;
	m_DebugTicks = 0;
	m_DebugInvalidSamples = 0;
	m_DebugClampTicks = 0;
	m_DebugTransitions = 0;
	m_DebugErrorSamples = 0;
	m_DebugErrorSumUnits = 0.0;
	m_DebugErrorMaxUnits = 0.0f;
	for(int i = 0; i < (int)std::size(m_DebugStateTicks); i++)
	{
		m_DebugStateTicks[i] = 0;
		m_DebugStateSumMs[i] = 0.0;
	}
	m_DebugLastOthersCount = 0;
	m_DebugLastOthersPreInput = 0;
	for(int i = 0; i < NUM_DUMMIES; i++)
	{
		m_aDebugLastState[i] = -1;
		m_aDebugLastValid[i] = false;
		m_aDebugLastClamped[i] = false;
	}
}

void CAtomInput::OnConsoleInit()
{
	Console()->Register("atom_status", "", CFGFLAG_CLIENT, [](IConsole::IResult *, void *pUserData) { static_cast<CAtomInput *>(pUserData)->ConStatus(); }, this, "Show Atom input state, target and session statistics");
	Console()->Register("atom_reset_stats", "", CFGFLAG_CLIENT, [](IConsole::IResult *, void *pUserData) { static_cast<CAtomInput *>(pUserData)->ConResetStats(); }, this, "Reset Atom input session statistics");
	Console()->Register("atom_dump", "", CFGFLAG_CLIENT, [](IConsole::IResult *, void *pUserData) { static_cast<CAtomInput *>(pUserData)->ConDump(); }, this, "Write atom_stats.csv with current Atom input session statistics");
}

void CAtomInput::ConStatus()
{
	const char *pState = StateName(m_HudState);
	dbg_msg("atom", "status: %s smoothed=%.1f target=%.1f raw=%.1f tick=%d fade=%.2f accel=%.2f fb=%.2f err=%.1f clamp=%d valid=%d horizon=%.1f",
		pState, m_HudSmoothedMs, m_HudTargetMs, m_HudRawTargetMs, m_HudTick, m_HudFade, m_HudAccel, m_HudFeedback, m_HudError,
		m_HudClamped ? 1 : 0, m_HudValid ? 1 : 0, m_HudHorizonMs);
	const float InvalidPct = m_DebugTicks > 0 ? 100.0f * (float)m_DebugInvalidSamples / (float)m_DebugTicks : 0.0f;
	const float ErrorAvg = m_DebugErrorSamples > 0 ? (float)(m_DebugErrorSumUnits / m_DebugErrorSamples) : 0.0f;
	dbg_msg("atom", "stats: ticks=%d invalid=%d (%.1f%%) transitions=%d clamped=%d errors=%d avg_err=%.1f max_err=%.1f",
		m_DebugTicks, m_DebugInvalidSamples, InvalidPct, m_DebugTransitions, m_DebugClampTicks,
		m_DebugErrorSamples, ErrorAvg, m_DebugErrorMaxUnits);
}

void CAtomInput::ConResetStats()
{
	ResetStats();
	dbg_msg("atom", "stats reset");
}

void CAtomInput::ConDump()
{
	char aPath[64];
	str_copy(aPath, "atom_stats.csv");
	IOHANDLE File = Storage()->OpenFile(aPath, IOFLAG_WRITE, IStorage::TYPE_SAVE);
	if(!File)
	{
		dbg_msg("atom", "could not open %s", aPath);
		return;
	}
	char aBuf[256];
	str_copy(aBuf, "metric,value\n");
	int Len = str_length(aBuf);
	io_write(File, aBuf, Len);
	Len = str_format(aBuf, sizeof(aBuf), "mode,%d\n", g_Config.m_BclInputs);
	io_write(File, aBuf, Len);
	Len = str_format(aBuf, sizeof(aBuf), "ticks,%d\n", m_DebugTicks);
	io_write(File, aBuf, Len);
	Len = str_format(aBuf, sizeof(aBuf), "invalid,%d\n", m_DebugInvalidSamples);
	io_write(File, aBuf, Len);
	Len = str_format(aBuf, sizeof(aBuf), "clamped,%d\n", m_DebugClampTicks);
	io_write(File, aBuf, Len);
	Len = str_format(aBuf, sizeof(aBuf), "transitions,%d\n", m_DebugTransitions);
	io_write(File, aBuf, Len);
	const float ErrorAvg = m_DebugErrorSamples > 0 ? (float)(m_DebugErrorSumUnits / m_DebugErrorSamples) : 0.0f;
	Len = str_format(aBuf, sizeof(aBuf), "error_samples,%d\nerror_avg_units,%.3f\nerror_max_units,%.3f\nfeedback_scale,%.3f\nhud_error_units,%.3f\n",
		m_DebugErrorSamples, ErrorAvg, m_DebugErrorMaxUnits, m_HudFeedback, m_HudError);
	io_write(File, aBuf, Len);
	for(int State = 0; State < (int)std::size(m_DebugStateTicks); State++)
	{
		const float Avg = m_DebugStateTicks[State] > 0 ? (float)(m_DebugStateSumMs[State] / m_DebugStateTicks[State]) : 0.0f;
		Len = str_format(aBuf, sizeof(aBuf), "state_%s_ticks,%d\n", StateName(State), m_DebugStateTicks[State]);
		io_write(File, aBuf, Len);
		Len = str_format(aBuf, sizeof(aBuf), "state_%s_avg_ms,%.3f\n", StateName(State), Avg);
		io_write(File, aBuf, Len);
	}
	Len = str_format(aBuf, sizeof(aBuf), "hud_state,%s\nhud_smoothed_ms,%.3f\nhud_target_ms,%.3f\nhud_raw_ms,%.3f\nhud_fade,%.3f\nhud_accel,%.3f\n",
		StateName(m_HudState), m_HudSmoothedMs, m_HudTargetMs, m_HudRawTargetMs, m_HudFade, m_HudAccel);
	io_write(File, aBuf, Len);
	io_close(File);
	dbg_msg("atom", "saved %s", aPath);
}

void CAtomInput::OnRender()
{
	if(!g_Config.m_BclAtomInputHud || !IsActive())
		return;
	if(Client()->State() != IClient::STATE_ONLINE && Client()->State() != IClient::STATE_DEMOPLAYBACK)
		return;
	if(m_HudTick <= 0 || (GameClient()->m_Menus.IsActive() && !g_Config.m_BclAtomInputDebug))
		return;
	if(GameClient()->m_GameConsole.IsActive())
		return;

	const float Width = 300.0f * Graphics()->ScreenAspect();
	const float Height = 300.0f;
	Graphics()->MapScreenToSize(Width, Height);

	const float X = 8.0f;
	const float Y = 8.0f;
	const float W = 122.0f;
	const float H = 37.0f;
	Graphics()->DrawRect(X, Y, W, H, ColorRGBA(0.0f, 0.0f, 0.0f, 0.55f), IGraphics::CORNER_ALL, 4.0f);

	char aBuf[128];
	str_format(aBuf, sizeof(aBuf), "ATOM  %s", StateName(m_HudState));
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 0.95f);
	TextRender()->Text(X + 5.0f, Y + 2.0f, 5.0f, aBuf, -1.0f);

	const float MaxMs = std::max(1.0f, SelfMaxMs());
	const float BarX = X + 5.0f;
	const float BarW = W - 10.0f;
	const float TargetFrac = std::clamp(m_HudTargetMs / MaxMs, 0.0f, 1.0f);
	const float SmoothFrac = std::clamp(m_HudSmoothedMs / MaxMs, 0.0f, 1.0f);
	Graphics()->DrawRect(BarX, Y + 10.0f, BarW, 2.2f, ColorRGBA(1.0f, 1.0f, 1.0f, 0.16f), IGraphics::CORNER_NONE, 0.0f);
	Graphics()->DrawRect(BarX, Y + 10.0f, BarW * TargetFrac, 2.2f, ColorRGBA(0.45f, 0.70f, 1.0f, 0.55f), IGraphics::CORNER_NONE, 0.0f);
	Graphics()->DrawRect(BarX, Y + 10.0f, BarW * SmoothFrac, 2.2f, ColorRGBA(0.35f, 1.0f, 0.55f, 0.95f), IGraphics::CORNER_NONE, 0.0f);

	str_format(aBuf, sizeof(aBuf), "%.1f / %.1f ms  %s", m_HudSmoothedMs, m_HudTargetMs,
		m_HudClamped ? "CLAMP" : (m_HudValid ? "OK" : "INVALID"));
	TextRender()->TextColor(0.78f, 0.86f, 1.0f, 0.95f);
	TextRender()->Text(X + 5.0f, Y + 15.0f, 4.2f, aBuf, -1.0f);

	if(g_Config.m_BclAtomInputFeedback)
		str_format(aBuf, sizeof(aBuf), "fade %.2f  accel %.2f  fb %.2f  err %.1f", m_HudFade, m_HudAccel, m_HudFeedback, m_HudError);
	else
		str_format(aBuf, sizeof(aBuf), "fade %.2f  accel %.2f  raw %.1f", m_HudFade, m_HudAccel, m_HudRawTargetMs);
	TextRender()->TextColor(0.65f, 0.75f, 0.85f, 0.9f);
	TextRender()->Text(X + 5.0f, Y + 22.0f, 4.0f, aBuf, -1.0f);

	if(g_Config.m_BclAtomInputDebug)
	{
		const float InvalidPct = m_DebugTicks > 0 ? 100.0f * (float)m_DebugInvalidSamples / (float)m_DebugTicks : 0.0f;
		str_format(aBuf, sizeof(aBuf), "inv %.1f%%  tr %d  tick %d", InvalidPct, m_DebugTransitions, m_HudTick);
		TextRender()->TextColor(0.60f, 0.70f, 0.80f, 0.85f);
		TextRender()->Text(X + 5.0f, Y + 29.0f, 3.6f, aBuf, -1.0f);
	}
	TextRender()->TextColor(1.0f, 1.0f, 1.0f, 1.0f);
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
	const float TurnDamp = std::clamp(g_Config.m_BclAtomInputTurnDamp / 100.0f, 0.0f, 1.0f);
	const float TurnDampX = std::clamp(g_Config.m_BclAtomInputTurnDampX / 100.0f, 0.0f, 1.0f);
	const float FrozenDamp = std::clamp(g_Config.m_BclAtomInputFrozenDamp / 100.0f, 0.0f, 1.0f);
	const float Smooth = std::clamp(g_Config.m_BclAtomInputSmooth / 100.0f, 0.0f, 1.0f);
	const bool SmoothStates = Smooth > 0.0f;
	bool VerticalDominant = false;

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
			if(Frozen)
			{
				Profile.m_FrozenUntilTick = PredTick;
				Profile.m_WasFrozen = true;
			}

			Profile.m_LastTick = PredTick;
		}

		UpdateAccelFade(GameClient, ClientId, PredTick);
		UpdateFeedbackFade(Profile, PredTick);

		const bool RecentFlip = Profile.m_LastFlipTick >= 0 && (PredTick - Profile.m_LastFlipTick) <= 1;
		const vec2 Vel = GameClient.m_aClients[ClientId].m_Predicted.m_Vel;
		VerticalDominant = absolute(Vel.y) > std::max(1.75f, absolute(Vel.x) + 0.5f);
		const bool HorizontalDominant = absolute(Vel.x) > std::max(1.75f, absolute(Vel.y) + 0.5f);
		const bool Recover = !Frozen && Profile.m_WasFrozen && Profile.m_FrozenUntilTick >= 0 &&
				     (PredTick - Profile.m_FrozenUntilTick) <= 2;
		const bool InHookState = HookEnabled && Profile.m_HookLatched;
		if(SmoothStates)
		{
			const bool AllowTurnImpulse = !InHookState && !Frozen && !Recover;
			UpdateTurnBlend(GameClient, ClientId, PredTick, Smooth, TurnDamp, TurnDampX, VerticalDominant, HorizontalDominant, AllowTurnImpulse);
		}

		if(InHookState)
			StateOut = STATE_HOOK_SELF;
		else if(Frozen)
			StateOut = STATE_FROZEN;
		else if(Recover)
			StateOut = STATE_RECOVER;
		else if(SmoothStates)
		{
			const float TurnCoef = Profile.m_TurnAxis == 1 ? TurnDamp : TurnDampX;
			StateOut = Profile.m_TurnBlend > 0.02f && TurnCoef > 0.0f ? STATE_TURN : STATE_CRUISE;
		}
		else if(RecentFlip && (VerticalDominant || (HorizontalDominant && TurnDampX > 0.0f)))
			StateOut = STATE_TURN;
		else
			StateOut = STATE_CRUISE;
		UpdateHookBlend(Profile, PredTick, StateOut == STATE_HOOK_SELF);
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
		const float RawBaseMs = LocalBaseAmountMs(GameClient, ClientId);
		if(RawBaseMs <= 0.0f)
		{
			StateOut = STATE_OFF;
			return 0.0f;
		}
		const float AccelFade = Conn >= 0 ? std::clamp(m_aProfile[Conn].m_AccelFade, 0.0f, 1.0f) : 1.0f;
		const float FeedbackFade = Conn >= 0 ? std::clamp(m_aProfile[Conn].m_FeedbackFade, 0.35f, 1.0f) : 1.0f;
		const float MoveBaseMs = RawBaseMs * AccelFade * FeedbackFade;
		const float HookBlend = HookEnabled && Conn >= 0 ? std::clamp(m_aProfile[Conn].m_HookBlend, 0.0f, 1.0f) : 0.0f;

		switch(StateOut)
		{
		case STATE_HOOK_SELF:
			return mix(MoveBaseMs, HookAmountMs(), HookBlend);
		case STATE_FROZEN:
			return RawBaseMs * (1.0f - FrozenDamp * Adaptation());
		case STATE_TURN:
			if(SmoothStates && Conn >= 0)
			{
				const CAtomProfile &Profile = m_aProfile[Conn];
				const float TurnCoef = Profile.m_TurnAxis == 1 ? TurnDamp : TurnDampX;
				const float TurnBlend = std::clamp(Profile.m_TurnBlend, 0.0f, 1.0f);
				return MoveBaseMs * (1.0f - TurnCoef * Adaptation() * TurnBlend);
			}
			return MoveBaseMs * (1.0f - (VerticalDominant ? TurnDamp : TurnDampX) * Adaptation());
		case STATE_RECOVER:
			if(SmoothStates)
			{
				// Ease the target back up from the frozen level instead of
				// jumping straight to the full base on the first tick.
				const float RecoverBlend = std::clamp(1.0f - 0.5f * (float)(PredTick - m_aProfile[Conn].m_FrozenUntilTick), 0.0f, 1.0f);
				return RawBaseMs * (1.0f - FrozenDamp * Adaptation() * RecoverBlend);
			}
			return RawBaseMs;
		case STATE_CRUISE:
		default:
			// Keep easing back from the hook amount for a few ticks after the
			// hook state ends instead of snapping straight to the cruise target.
			if(HookBlend > 0.0f)
				return mix(MoveBaseMs, HookAmountMs(), HookBlend);
			return MoveBaseMs;
		}
	}

	if(!Others())
	{
		StateOut = STATE_OFF;
		return 0.0f;
	}

	const float OthersBaseMs = OthersAmountMs();
	switch(StateOut)
	{
	case STATE_HOOK_LINKED:
		return HookEnabled ? HookAmountMs() : OthersBaseMs;
	case STATE_FROZEN:
		return OthersBaseMs * (1.0f - FrozenDamp * Adaptation());
	case STATE_CRUISE:
	default:
		return OthersBaseMs;
	}
}

float CAtomInput::StabilizedAmountMs(const CGameClient &GameClient, int ClientId) const
{
	if(!IsActive() || ClientId < 0 || ClientId >= MAX_CLIENTS)
		return 0.0f;

	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	if(!Local && !Others())
		return 0.0f;

	const int PredTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy);
	const float StepMs = TickMs(GameClient);
	if(StepMs <= 0.0f)
		return 0.0f;

	const uint64_t Stamp = ConfigStamp(GameClient);
	float CachedMs = 0.0f;
	if(GetCachedAmount(GameClient, ClientId, PredTick, StepMs, Stamp, CachedMs))
		return CachedMs;

	int State = STATE_OFF;
	const float RawTargetMs = ComputeTargetMs(GameClient, ClientId, PredTick, State);

	const int HorizonTicks = Local ? SelfTickOffset() : OthersTickOffset();
	const int MaxTick = PredTick + HorizonTicks;
	const float MaxAvailableMs = std::max(0, MaxTick - PredTick) * StepMs;
	const float TargetMs = std::clamp(RawTargetMs, 0.0f, MaxAvailableMs);
	const bool Clamped = RawTargetMs > MaxAvailableMs + 0.001f;

	if(Local)
		UpdateSafetyFade(GameClient, ClientId, PredTick);

	float ResultMs = TargetMs;
	if(Local)
	{
		const int Conn = LocalConn(GameClient, ClientId);
		if(Conn < 0)
			return 0.0f;

		CAtomProfile &Profile = m_aProfile[Conn];
		if(Profile.m_SmoothedTick < 0)
		{
			Profile.m_SmoothedMs = TargetMs;
			Profile.m_SmoothedTick = PredTick;
		}
		else if(Profile.m_SmoothedTick != PredTick)
		{
			const float Blend = TargetMs < Profile.m_SmoothedMs ? 0.70f : 0.35f;
			Profile.m_SmoothedMs += (TargetMs - Profile.m_SmoothedMs) * Blend;
			Profile.m_SmoothedTick = PredTick;
		}
		const float UpperMs = std::min(SelfMaxMs(), MaxAvailableMs);
		ResultMs = std::clamp(Profile.m_SmoothedMs, 0.0f, UpperMs);
		Profile.m_SmoothedMs = ResultMs;

		// bestclient-light: keep the status snapshot current even when the HUD
		// overlay and debug output are disabled, so atom_status is meaningful.
		int HudTicks = 0;
		float HudIntra = 0.0f;
		SplitAmount(GameClient, ResultMs, HudTicks, HudIntra);
		m_HudState = State;
		m_HudTargetMs = TargetMs;
		m_HudRawTargetMs = RawTargetMs;
		m_HudSmoothedMs = ResultMs;
		m_HudFade = std::clamp(Profile.m_SafeFade, 0.0f, 1.0f);
		m_HudAccel = std::clamp(Profile.m_AccelFade, 0.0f, 1.0f);
		m_HudFeedback = std::clamp(Profile.m_FeedbackFade, 0.35f, 1.0f);
		m_HudError = Profile.m_LastErrorUnits;
		m_HudTick = PredTick;
		m_HudValid = IsValidPredSample(GameClient, ClientId, PredTick + HudTicks, HudIntra);
		m_HudClamped = Clamped;
		m_HudHorizonMs = MaxAvailableMs;
		// bestclient-light

		DebugOutput(GameClient, ClientId, State, RawTargetMs, TargetMs, ResultMs, PredTick, Clamped, MaxAvailableMs);
	}
	else
	{
		// Smooth the hook/freeze transitions for other players with a short
		// EMA and snap only after a gap (spectating, reconnect, long stall).
		float &SmoothedMs = m_aOthersSmoothedMs[ClientId];
		const int LastTick = m_aOthersSmoothedTick[ClientId];
		const bool Snap = LastTick < 0 || LastTick > PredTick || PredTick - LastTick > 25 ||
				  m_aOthersLastState[ClientId] == STATE_OFF;
		if(Snap)
			SmoothedMs = TargetMs;
		else if(LastTick != PredTick)
		{
			const float Blend = TargetMs < SmoothedMs ? 0.50f : 0.30f;
			SmoothedMs += (TargetMs - SmoothedMs) * Blend;
		}
		m_aOthersSmoothedTick[ClientId] = PredTick;
		m_aOthersLastState[ClientId] = State;
		const float UpperMs = std::min(OthersMaxMs(), MaxAvailableMs);
		ResultMs = std::clamp(SmoothedMs, 0.0f, UpperMs);
		SmoothedMs = ResultMs;
	}

	StoreCachedAmount(ClientId, PredTick, StepMs, Stamp, ResultMs);
	return ResultMs;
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

vec2 CAtomInput::InterpolateHermite(const vec2 &PrevPos, const vec2 &CurPos, const vec2 &PrevVel, const vec2 &CurVel, float Fraction) const
{
	// Velocities are stored in position units per tick, so they can be used
	// directly as Hermite tangents without rescaling by the tick rate.
	const float T = std::clamp(Fraction, 0.0f, 1.0f);
	const float T2 = T * T;
	const float T3 = T2 * T;
	const float H00 = 2.0f * T3 - 3.0f * T2 + 1.0f;
	const float H10 = T3 - 2.0f * T2 + T;
	const float H01 = -2.0f * T3 + 3.0f * T2;
	const float H11 = T3 - T2;
	return PrevPos * H00 + PrevVel * H10 + CurPos * H01 + CurVel * H11;
}

vec2 CAtomInput::InterpolateWithVel(const vec2 &PrevPos, const vec2 &CurPos, const vec2 &PrevVel, const vec2 &CurVel, float Fraction) const
{
	if(std::clamp(g_Config.m_BclAtomInputInterp, 1, 4) == 4)
		return InterpolateHermite(PrevPos, CurPos, PrevVel, CurVel, Fraction);
	return Interpolate(PrevPos, CurPos, Fraction);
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
	if(Client.m_aPredTick[BclPrediction::Slot((Tick - 1))] != Tick - 1 || Client.m_aPredTick[BclPrediction::Slot(Tick)] != Tick)
		return false;

	if(pOutPos)
	{
		const vec2 &PrevPos = Client.m_aPredPos[BclPrediction::Slot((Tick - 1))];
		const vec2 &CurPos = Client.m_aPredPos[BclPrediction::Slot(Tick)];
		*pOutPos = InterpolateWithVel(PrevPos, CurPos, Client.m_aPredVel[BclPrediction::Slot((Tick - 1))], Client.m_aPredVel[BclPrediction::Slot(Tick)], Intra);
	}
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

bool CAtomInput::StateChanged(const CGameClient &GameClient, int ClientId) const
{
	if(ClientId < 0 || ClientId >= MAX_CLIENTS)
		return false;
	const auto &Client = GameClient.m_aClients[ClientId];
	return Client.m_Predicted.m_FreezeEnd != Client.m_RegularPredicted.m_FreezeEnd ||
	       Client.m_Predicted.m_HookState != Client.m_RegularPredicted.m_HookState ||
	       Client.m_Predicted.HookedPlayer() != Client.m_RegularPredicted.HookedPlayer();
}

void CAtomInput::UpdateSafetyFade(const CGameClient &GameClient, int ClientId, int PredTick) const
{
	const int Conn = LocalConn(GameClient, ClientId);
	if(Conn < 0)
		return;
	CAtomProfile &Profile = m_aProfile[Conn];
	if(Profile.m_SafeFadeTick == PredTick)
		return;

	const bool Changed = StateChanged(GameClient, ClientId);
	if(Profile.m_SafeFadeTick < 0 || Profile.m_SafeFadeTick > PredTick)
		Profile.m_SafeFade = Changed ? 1.0f : 0.0f;
	else if(Changed)
		Profile.m_SafeFade = std::min(1.0f, Profile.m_SafeFade + 0.5f);
	else
		Profile.m_SafeFade = std::max(0.0f, Profile.m_SafeFade - 0.25f);
	Profile.m_SafeFadeTick = PredTick;
}

void CAtomInput::UpdateAccelFade(const CGameClient &GameClient, int ClientId, int PredTick) const
{
	const int Conn = LocalConn(GameClient, ClientId);
	if(Conn < 0)
		return;
	CAtomProfile &Profile = m_aProfile[Conn];
	if(Profile.m_AccelVelTick == PredTick)
		return;

	const vec2 Vel = GameClient.m_aClients[ClientId].m_Predicted.m_Vel;
	if(Profile.m_AccelVelTick < 0 || Profile.m_AccelVelTick > PredTick)
	{
		Profile.m_AccelVel = Vel;
		Profile.m_AccelFade = 1.0f;
		Profile.m_AccelVelTick = PredTick;
		return;
	}

	const float Strength = std::clamp(g_Config.m_BclAtomInputAccel / 100.0f, 0.0f, 1.0f);
	const float DV = length(Vel - Profile.m_AccelVel);
	const float Speed = std::max(length(Vel), length(Profile.m_AccelVel));
	const float Relative = DV / std::max(Speed, 4.0f);
	const float Impulse = std::clamp(Relative * 0.25f, 0.0f, 0.35f);
	const float TargetFade = 1.0f - Strength * Impulse;
	// Velocity changes are transient: drop the target quickly, then let the
	// offset ramp back to full within a few predicted ticks.
	Profile.m_AccelFade = TargetFade < Profile.m_AccelFade ? TargetFade : std::min(TargetFade, Profile.m_AccelFade + 0.18f);
	Profile.m_AccelVel = Vel;
	Profile.m_AccelVelTick = PredTick;
}

void CAtomInput::UpdateFeedbackFade(CAtomProfile &Profile, int PredTick) const
{
	if(Profile.m_FeedbackDecayTick < 0 || PredTick <= Profile.m_FeedbackDecayTick)
		return;
	// Error feedback decays toward a full offset over time. A rate of 0.07
	// per tick recovers the worst case (0.35) in about nine ticks; a shorter
	// gap only partly restores it so repeated errors keep the offset reduced.
	const int Ticks = std::min(PredTick - Profile.m_FeedbackDecayTick, 24);
	Profile.m_FeedbackFade = std::min(1.0f, Profile.m_FeedbackFade + 0.07f * (float)Ticks);
	Profile.m_FeedbackDecayTick = PredTick;
}

void CAtomInput::UpdateHookBlend(CAtomProfile &Profile, int PredTick, bool InHook) const
{
	if(Profile.m_HookBlendTick == PredTick)
		return;
	if(Profile.m_HookBlendTick < 0 || Profile.m_HookBlendTick > PredTick)
	{
		Profile.m_HookBlend = InHook ? 0.35f : 0.0f;
		Profile.m_HookBlendTick = PredTick;
		return;
	}
	// Ramp into the hook profile over ~3 predicted ticks and release it over
	// ~5-6 when the hook state ends. Missed ticks are capped so a long stall
	// does not turn the ramp into an instant snap.
	const int Delta = std::min(PredTick - Profile.m_HookBlendTick, 24);
	if(InHook)
		Profile.m_HookBlend = std::min(1.0f, Profile.m_HookBlend + 0.35f * (float)Delta);
	else
		Profile.m_HookBlend = std::max(0.0f, Profile.m_HookBlend - 0.18f * (float)Delta);
	Profile.m_HookBlendTick = PredTick;
}

void CAtomInput::UpdateTurnBlend(const CGameClient &GameClient, int ClientId, int PredTick, float Smooth, float TurnDamp, float TurnDampX, bool VerticalDominant, bool HorizontalDominant, bool AllowImpulse) const
{
	const int Conn = LocalConn(GameClient, ClientId);
	if(Conn < 0)
		return;
	CAtomProfile &Profile = m_aProfile[Conn];
	if(Profile.m_TurnBlendTick == PredTick)
		return;

	const vec2 Vel = GameClient.m_aClients[ClientId].m_Predicted.m_Vel;
	const bool Stale = Profile.m_TurnBlendTick < 0 || Profile.m_TurnBlendTick > PredTick;
	if(Stale)
	{
		Profile.m_TurnBlend = 0.0f;
		Profile.m_TurnAxis = 0;
	}
	else
	{
		// Release slowly (about seven ticks at 100%) or over two ticks at 1%.
		const float DecayPerTick = 0.50f + (0.16f - 0.50f) * Smooth;
		const int Ticks = std::clamp(PredTick - Profile.m_TurnBlendTick, 1, 24);
		Profile.m_TurnBlend = std::max(0.0f, Profile.m_TurnBlend - DecayPerTick * (float)Ticks);
	}

	float Impulse = 0.0f;
	int Axis = -1;
	if(AllowImpulse && Profile.m_LastFlipTick == PredTick)
	{
		// Direction flip: only counts with some speed, and the side with the
		// larger velocity component decides which damping coefficient applies.
		const float Speed = length(Vel);
		const float FlipImpulse = std::clamp(Speed / 4.0f, 0.0f, 1.0f);
		if(FlipImpulse > 0.0f)
		{
			const int FlipAxis = VerticalDominant ? 1 : (HorizontalDominant ? 0 : (absolute(Vel.y) > absolute(Vel.x) ? 1 : 0));
			const float Coef = FlipAxis == 1 ? TurnDamp : TurnDampX;
			if(Coef > 0.0f)
			{
				Axis = FlipAxis;
				Impulse = FlipImpulse;
			}
		}
	}
	if(AllowImpulse)
	{
		const bool HavePrev = Profile.m_TurnVelTick >= 0 && Profile.m_TurnVelTick < PredTick && (PredTick - Profile.m_TurnVelTick) <= 2;
		if(HavePrev)
		{
			const vec2 PrevVel = Profile.m_TurnPrevVel;
			const vec2 DV = Vel - PrevVel;
			const float PrevSpeed = length(PrevVel);
			const float Speed = length(Vel);
			const float MinSpeed = std::min(PrevSpeed, Speed);
			const float MaxSpeed = std::max(PrevSpeed, Speed);
			const float Relative = length(DV) / std::max(MaxSpeed, 4.0f);
			const float Dot = dot(Vel, PrevVel);
			// A turn sharper than ~75 degrees between two predicted ticks, or
			// an outright velocity reversal, with a nontrivial speed change.
			const bool Sharp = MinSpeed > 2.0f ? Dot < 0.25f * PrevSpeed * Speed : Dot < 0.0f;
			if(Sharp && Relative > 0.30f && MaxSpeed > 2.0f)
			{
				const int AccelAxis = absolute(DV.y) >= absolute(DV.x) ? 1 : 0;
				const float TurnCoef = AccelAxis == 1 ? TurnDamp : TurnDampX;
				if(TurnCoef > 0.0f)
				{
					const float AccelImpulse = std::clamp((Relative - 0.30f) / 0.50f, 0.0f, 1.0f);
					if(AccelImpulse > Impulse)
					{
						Impulse = AccelImpulse;
						Axis = AccelAxis;
					}
				}
			}
		}
		Profile.m_TurnPrevVel = Vel;
		Profile.m_TurnVelTick = PredTick;
	}

	const float CurrentCoef = Profile.m_TurnAxis == 1 ? TurnDamp : TurnDampX;
	if(Impulse > 0.0f && Axis >= 0 && (Impulse > Profile.m_TurnBlend || CurrentCoef <= 0.0f))
	{
		Profile.m_TurnBlend = std::min(1.0f, Impulse);
		Profile.m_TurnAxis = Axis;
	}
	Profile.m_TurnBlendTick = PredTick;
}

void CAtomInput::RecordPredictionError(const CGameClient &GameClient, int ClientId, vec2 PredictedPos, vec2 ActualPos, int Tick) const
{
	if(!IsActive())
		return;
	const int Conn = LocalConn(GameClient, ClientId);
	if(Conn < 0 || ClientId < 0 || ClientId >= MAX_CLIENTS || Tick <= 0)
		return;
	// Only compare positions that actually belong to the confirmed tick;
	// otherwise stale buffer slots from before a teleport or reconnect could
	// look like prediction errors.
	if(GameClient.m_aClients[ClientId].m_aPredTick[BclPrediction::Slot(Tick)] != Tick)
		return;

	const float Error = distance(PredictedPos, ActualPos);
	// Telemetry is independent of the feedback strength / debug toggle.
	if(Error > 0.0f)
	{
		m_DebugErrorSamples++;
		m_DebugErrorSumUnits += (double)Error;
		m_DebugErrorMaxUnits = std::max(m_DebugErrorMaxUnits, Error);
	}
	const vec2 Vel = GameClient.m_aClients[ClientId].m_Predicted.m_Vel;
	const float Trusted = std::max(6.0f, length(Vel) * 2.5f);
	const float Threshold = std::max(4.0f, 0.40f * Trusted);
	CAtomProfile &Profile = m_aProfile[Conn];
	if(Error > Threshold)
		Profile.m_LastErrorUnits = Error;
	if(g_Config.m_BclAtomInputFeedback <= 0 || Error <= Threshold)
		return;

	if(Profile.m_FeedbackErrorTick == Tick)
		return;
	Profile.m_FeedbackErrorTick = Tick;

	const float Strength = std::clamp(g_Config.m_BclAtomInputFeedback / 100.0f, 0.0f, 1.0f);
	const float Excess = (Error - Threshold) / Trusted;
	const float Impulse = std::clamp(Excess * 0.6f, 0.05f, 1.0f);
	const float TargetFade = std::clamp(1.0f - Strength * 0.65f * Impulse, 0.35f, 1.0f);
	if(TargetFade < Profile.m_FeedbackFade)
		Profile.m_FeedbackFade = TargetFade;
	// Decay is measured in predicted ticks (the same clock UpdateFeedbackFade
	// and ComputeTargetMs use), not in confirmed snapshot ticks.
	Profile.m_FeedbackDecayTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy);
}

vec2 CAtomInput::SamplePos(const CGameClient &GameClient, int ClientId, float AmountMs, bool SafeGuard) const
{
	const float PredIntraTick = GameClient.Client()->PredIntraGameTick(g_Config.m_ClDummy);
	const int PredTick = GameClient.Client()->PredGameTick(g_Config.m_ClDummy);
	const auto &Client = GameClient.m_aClients[ClientId];

	vec2 Pos = InterpolateWithVel(Client.m_PrevPredicted.m_Pos, Client.m_Predicted.m_Pos, Client.m_PrevPredicted.m_Vel, Client.m_Predicted.m_Vel, PredIntraTick);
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

	const int Conn = LocalConn(GameClient, ClientId);
	const float Fade = Conn >= 0 ? std::clamp(m_aProfile[Conn].m_SafeFade, 0.0f, 1.0f) : 0.0f;
	if(Fade <= 0.001f)
		return Pos;

	// Anchor the speculative offset smoothly to the regular predicted position
	// on a hook/freeze state mismatch instead of snapping to it. The overshoot
	// clamp is anisotropic: along the regular velocity the normal margin is
	// allowed, sideways excursions (which the prediction rarely justifies)
	// are kept much tighter and scaled independently from forward motion.
	// Both the anchor weight and the relaxed clamp limits ease in with Fade,
	// so Fade = 0 is the plain full speculative sample and Fade = 1 is anchored.
	const vec2 Anchored = mix(Pos, RegularPos, Fade);
	const vec2 Delta = Anchored - RegularPos;
	const vec2 Vel = Client.m_RegularPredicted.m_Vel;
	const float Speed = length(Vel);
	const float Sec = AmountMs / 1000.0f;
	const float BaseMaxParallel = std::max(24.0f, Speed * Sec * 1.75f + 18.0f);
	const float BaseMaxPerp = std::max(10.0f, Speed * Sec * 0.35f + 8.0f);
	const float RelaxedMaxParallel = std::max(96.0f, BaseMaxParallel * 2.0f + 48.0f);
	const float RelaxedMaxPerp = std::max(48.0f, BaseMaxPerp * 2.0f + 24.0f);
	const float MaxParallel = BaseMaxParallel + (RelaxedMaxParallel - BaseMaxParallel) * Fade;
	const float MaxPerp = BaseMaxPerp + (RelaxedMaxPerp - BaseMaxPerp) * Fade;

	vec2 Clamped = Delta;
	if(Speed > 4.0f)
	{
		const vec2 Axis = Vel / Speed;
		const float Along = dot(Delta, Axis);
		const vec2 PerpVec = Delta - Axis * Along;
		const float Perp = length(PerpVec);
		const float ClampedAlong = std::clamp(Along, -MaxParallel, MaxParallel);
		const vec2 ClampedPerp = Perp > MaxPerp && Perp > 0.0f ? PerpVec * (MaxPerp / Perp) : PerpVec;
		Clamped = Axis * ClampedAlong + ClampedPerp;
	}
	else
	{
		const float DeltaLength = length(Delta);
		if(DeltaLength > MaxParallel && DeltaLength > 0.0f)
			Clamped = Delta * (MaxParallel / DeltaLength);
	}
	Pos = RegularPos + Clamped;

	return Pos;
}

vec2 CAtomInput::FastInputPos(const CGameClient &GameClient, int ClientId) const
{
	const bool Local = GameClient.IsFastInputLocalClient(ClientId);
	const float AmountMs = Local ? StabilizedAmountMs(GameClient, ClientId) : (Others() ? StabilizedAmountMs(GameClient, ClientId) : 0.0f);
	const float PredIntraTick = GameClient.Client()->PredIntraGameTick(g_Config.m_ClDummy);

	if(AmountMs <= 0.0f)
	{
		const auto &Client = GameClient.m_aClients[ClientId];
		return InterpolateWithVel(Client.m_PrevPredicted.m_Pos, Client.m_Predicted.m_Pos, Client.m_PrevPredicted.m_Vel, Client.m_Predicted.m_Vel, PredIntraTick);
	}

	// Safety is intended for the local prediction. For other players the
	// state-change/overshoot clamp reacts to snapshot jitter and makes them
	// visibly snap back, so use the plain Best-like sample there.
	const bool SafeGuard = Local && g_Config.m_BclAtomInputSafe != 0;
	return SamplePos(GameClient, ClientId, AmountMs, SafeGuard);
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

const char *CAtomInput::StateReason(int State)
{
	switch(State)
	{
	case STATE_OFF: return "OFF";
	case STATE_CRUISE: return "CRUISE";
	case STATE_TURN: return "FLIP";
	case STATE_HOOK_SELF: return "HOOK_SELF";
	case STATE_HOOK_LINKED: return "HOOK_LINKED";
	case STATE_FROZEN: return "FROZEN";
	case STATE_RECOVER: return "RECOVER";
	default: return "UNKNOWN";
	}
}

void CAtomInput::DebugOutput(const CGameClient &GameClient, int ClientId, int State, float RawTargetMs, float TargetMs, float SmoothedMs, int PredTick, bool Clamped, float MaxAvailableMs) const
{
	const int Level = std::clamp(g_Config.m_BclAtomInputDebug, 0, 2);
	if(!GameClient.IsFastInputLocalClient(ClientId))
		return;

	const int Conn = LocalConn(GameClient, ClientId);
	if(Conn < 0)
		return;

	int Ticks = 0;
	float Intra = 0.0f;
	SplitAmount(GameClient, SmoothedMs, Ticks, Intra);
	const bool Valid = IsValidPredSample(GameClient, ClientId, PredTick + Ticks, Intra);

	// Stats are updated once per local predicted tick (the caller is cached
	// per tick), even while console output itself is throttled below.
	const int StateIdx = (State >= 0 && State < (int)std::size(m_DebugStateTicks)) ? State : 0;
	m_DebugTicks++;
	m_DebugStateTicks[StateIdx]++;
	m_DebugStateSumMs[StateIdx] += SmoothedMs;
	if(!Valid)
		m_DebugInvalidSamples++;
	if(Clamped)
		m_DebugClampTicks++;
	if(m_aDebugLastState[Conn] >= 0 && m_aDebugLastState[Conn] != State)
		m_DebugTransitions++;

	const int PrevState = m_aDebugLastState[Conn];
	const bool PrevValid = m_aDebugLastValid[Conn];
	const bool PrevClamped = m_aDebugLastClamped[Conn];
	m_aDebugLastState[Conn] = State;
	m_aDebugLastValid[Conn] = Valid;
	m_aDebugLastClamped[Conn] = Clamped;

	if(Level == 0)
		return;

	if(Level >= 2 && PrevState >= 0 && (PrevState != State || PrevValid != Valid || PrevClamped != Clamped))
	{
		dbg_msg("atom", "event: %s(%s) -> %s(%s) target=%.1f raw=%.1f smoothed=%.1f clamp=%d valid=%d tick=%d",
			StateName(PrevState), StateReason(PrevState), StateName(State), StateReason(State),
			TargetMs, RawTargetMs, SmoothedMs, Clamped ? 1 : 0, Valid ? 1 : 0, PredTick);
	}

	const int64_t Now = time_get();
	if(m_LastDebugTime != 0 && Now - m_LastDebugTime < time_freq())
		return;
	m_LastDebugTime = Now;

	int OthersCount = 0;
	if(Others() && GameClient.m_ReceivedPreInput)
	{
		for(int i = 0; i < MAX_CLIENTS; i++)
		{
			if(!GameClient.IsFastInputLocalClient(i) && GameClient.m_aClients[i].m_Active)
				OthersCount++;
		}
	}
	m_DebugLastOthersCount = OthersCount;
	m_DebugLastOthersPreInput = GameClient.m_ReceivedPreInput ? 1 : 0;

	const float AvgMs = m_DebugTicks > 0 ? (float)(m_DebugStateSumMs[STATE_CRUISE] + m_DebugStateSumMs[STATE_TURN] +
						       m_DebugStateSumMs[STATE_HOOK_SELF] + m_DebugStateSumMs[STATE_HOOK_LINKED] +
						       m_DebugStateSumMs[STATE_FROZEN] + m_DebugStateSumMs[STATE_RECOVER]) /
						       (float)std::max(1, m_DebugTicks) :
					       0.0f;
	const float InvalidPct = m_DebugTicks > 0 ? 100.0f * (float)m_DebugInvalidSamples / (float)m_DebugTicks : 0.0f;

	dbg_msg("atom", "self: state=%s reason=%s target=%.1f raw=%.1f smoothed=%.1f clamp=%d horizon=%.1f fade=%.2f accel=%.2f fb=%.2f err=%.1f tick=%d dir=%d flip=%d hook=%d hb=%.2f tb=%.2f valid=%d",
		StateName(State), StateReason(State), TargetMs, RawTargetMs, SmoothedMs, Clamped ? 1 : 0, MaxAvailableMs,
		std::clamp(m_aProfile[Conn].m_SafeFade, 0.0f, 1.0f), std::clamp(m_aProfile[Conn].m_AccelFade, 0.0f, 1.0f),
		std::clamp(m_aProfile[Conn].m_FeedbackFade, 0.35f, 1.0f), m_aProfile[Conn].m_LastErrorUnits,
		PredTick, m_aProfile[Conn].m_LastDirection, m_aProfile[Conn].m_LastFlipTick, m_aProfile[Conn].m_HookLatched ? 1 : 0,
		std::clamp(m_aProfile[Conn].m_HookBlend, 0.0f, 1.0f), std::clamp(m_aProfile[Conn].m_TurnBlend, 0.0f, 1.0f), Valid ? 1 : 0);
	dbg_msg("atom", "stats: ticks=%d invalid=%d invalid_pct=%.1f transitions=%d clamped=%d avg_smoothed=%.1f frozen_ticks=%d turn_ticks=%d hook_ticks=%d error_samples=%d avg_error=%.1f max_error=%.1f",
		m_DebugTicks, m_DebugInvalidSamples, InvalidPct, m_DebugTransitions, m_DebugClampTicks, AvgMs,
		m_DebugStateTicks[STATE_FROZEN], m_DebugStateTicks[STATE_TURN],
		m_DebugStateTicks[STATE_HOOK_SELF] + m_DebugStateTicks[STATE_HOOK_LINKED],
		m_DebugErrorSamples, m_DebugErrorSamples > 0 ? (float)(m_DebugErrorSumUnits / m_DebugErrorSamples) : 0.0f,
		m_DebugErrorMaxUnits);
	dbg_msg("atom", "others: enabled=%d preinput=%d count=%d amount=%.1f", Others() ? 1 : 0,
		m_DebugLastOthersPreInput, m_DebugLastOthersCount, Others() ? OthersAmountMs() : 0.0f);
}
