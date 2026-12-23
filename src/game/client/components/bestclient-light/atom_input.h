/* Copyright © 2026 BestProject Team */
#ifndef GAME_CLIENT_COMPONENTS_BESTCLIENT_LIGHT_ATOM_INPUT_H
#define GAME_CLIENT_COMPONENTS_BESTCLIENT_LIGHT_ATOM_INPUT_H

#include <base/vmath.h>

#include <engine/client/enums.h>
#include <engine/shared/protocol.h>

#include <generated/protocol.h>

#include <game/client/component.h>

#include <cstdint>

class CControls;
class CGameClient;

class CAtomInput : public CComponent
{
public:
	CAtomInput();

	int Sizeof() const override { return sizeof(*this); }
	void OnReset() override;
	void OnConsoleInit() override;
	void OnRender() override;

	bool IsActive() const;
	float Amount() const;
	bool Others() const;
	int SelfTickOffset() const;
	int OthersTickOffset() const;
	float SelfAmountMs() const;
	float OthersAmountMs() const;

	CNetObj_PlayerInput &Input(int Dummy);
	const CNetObj_PlayerInput &Input(int Dummy) const;
	bool CheckNewInput(const CControls &Controls);
	void ResetActions();

	void ApplyOffset(const CGameClient &GameClient, int ClientId, int &Tick, float &Intra) const;
	bool TryGetPredPos(const CGameClient &GameClient, int ClientId, int Tick, float Intra, vec2 &OutPos) const;
	vec2 FastInputPos(const CGameClient &GameClient, int ClientId) const;
	vec2 ApplyToRenderedPos(const CGameClient &GameClient, int ClientId, vec2 BasePos) const;
	void RecordPredictionError(const CGameClient &GameClient, int ClientId, vec2 PredictedPos, vec2 ActualPos, int Tick) const;

private:
	enum EState
	{
		STATE_OFF = 0,
		STATE_CRUISE,
		STATE_TURN,
		STATE_HOOK_SELF,
		STATE_HOOK_LINKED,
		STATE_FROZEN,
		STATE_RECOVER,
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
		int m_LastTick = -1;
		int m_HookInactiveTicks = 0;
		bool m_HookLatched = false;
		bool m_WasFrozen = false;
		// Safety fade: 1 = full guard, 0 = plain RegularPos. Falls fast on a
		// predicted/regular state mismatch and recovers slowly afterwards.
		float m_SafeFade = 1.0f;
		int m_SafeFadeTick = -1;
		// Acceleration damping: 1 = no damping, lower = quicker velocity
		// changes shrink the target offset.
		float m_AccelFade = 1.0f;
		vec2 m_AccelVel = vec2(0.0f, 0.0f);
		int m_AccelVelTick = -1;
		// Closed-loop error feedback: snapshot-confirmed position mismatches
		// pull the target offset down to m_FeedbackFade (1 = full, floor
		// clamped by FeedbackStrength()), then it recovers slowly.
		float m_FeedbackFade = 1.0f;
		int m_FeedbackDecayTick = -1;
		int m_FeedbackErrorTick = -1;
		float m_LastErrorUnits = 0.0f;
		// Hook profile engagement: 0 = cruise target, 1 = full hook amount.
		// Ramps in quickly and releases slower, independent of the general EMA.
		float m_HookBlend = 0.0f;
		int m_HookBlendTick = -1;
		// State smoothing (bcl_atom_input_smooth > 0): decaying TURN envelope
		// with a per-axis coefficient, triggered by direction flips and sharp
		// velocity changes.
		float m_TurnBlend = 0.0f;
		int m_TurnBlendTick = -1;
		int m_TurnAxis = 0; // 0 = horizontal (TurnDampX), 1 = vertical (TurnDamp)
		vec2 m_TurnPrevVel = vec2(0.0f, 0.0f);
		int m_TurnVelTick = -1;
	};

	float TickMs(const CGameClient &GameClient) const;
	float Adaptation() const;
	float HookAmountMs() const;
	float LocalBaseAmountMs(const CGameClient &GameClient, int ClientId) const;
	float SelfMaxMs() const;
	float OthersMaxMs() const;
	uint64_t ConfigStamp() const;
	int LocalConn(const CGameClient &GameClient, int ClientId) const;
	bool IsHookClient(const CGameClient &GameClient, int ClientId) const;
	bool IsHookLinkedClient(const CGameClient &GameClient, int ClientId) const;
	bool IsFrozenClient(const CGameClient &GameClient, int ClientId) const;
	float ComputeTargetMs(const CGameClient &GameClient, int ClientId, int PredTick, int &StateOut) const;
	float StabilizedAmountMs(const CGameClient &GameClient, int ClientId) const;
	bool GetCachedAmount(const CGameClient &GameClient, int ClientId, int PredTick, float StepMs, uint64_t Stamp, float &AmountMs) const;
	void StoreCachedAmount(int ClientId, int PredTick, float StepMs, uint64_t Stamp, float AmountMs) const;
	void SplitAmount(const CGameClient &GameClient, float AmountMs, int &Ticks, float &Intra) const;
	vec2 Interpolate(const vec2 &PrevPos, const vec2 &CurPos, float Fraction) const;
	vec2 InterpolateHermite(const vec2 &PrevPos, const vec2 &CurPos, const vec2 &PrevVel, const vec2 &CurVel, float Fraction) const;
	vec2 InterpolateWithVel(const vec2 &PrevPos, const vec2 &CurPos, const vec2 &PrevVel, const vec2 &CurVel, float Fraction) const;
	bool IsValidPredSample(const CGameClient &GameClient, int ClientId, int Tick, float Intra, vec2 *pOutPos = nullptr) const;
	vec2 SamplePos(const CGameClient &GameClient, int ClientId, float AmountMs, bool SafeGuard) const;
	void UpdateSafetyFade(const CGameClient &GameClient, int ClientId, int PredTick) const;
	bool StateChanged(const CGameClient &GameClient, int ClientId) const;
	void UpdateAccelFade(const CGameClient &GameClient, int ClientId, int PredTick) const;
	void UpdateFeedbackFade(CAtomProfile &Profile, int PredTick) const;
	void UpdateHookBlend(CAtomProfile &Profile, int PredTick, bool InHook) const;
	void UpdateTurnBlend(const CGameClient &GameClient, int ClientId, int PredTick, float Smooth, float TurnDamp, float TurnDampX, bool VerticalDominant, bool HorizontalDominant, bool AllowImpulse) const;
	void DebugOutput(const CGameClient &GameClient, int ClientId, int State, float RawTargetMs, float TargetMs, float SmoothedMs, int PredTick, bool Clamped, float MaxAvailableMs) const;
	void ResetStats() const;
	void ConStatus();
	void ConResetStats();
	void ConDump();
	static const char *StateName(int State);
	static const char *StateReason(int State);

	CNetObj_PlayerInput m_aInput[NUM_DUMMIES] = {};
	mutable CAtomProfile m_aProfile[NUM_DUMMIES] = {};
	bool m_HookAction = false;
	bool m_FireAction = false;
	mutable float m_aLastTargetMs[NUM_DUMMIES] = {};

	// Per-client per-tick cache so the (potentially expensive) hook scan and
	// EMA update run once per predicted tick instead of once per call site.
	mutable float m_aCachedAmountMs[MAX_CLIENTS] = {};
	mutable float m_aCachedStepMs[MAX_CLIENTS] = {};
	mutable int m_aCachedTick[MAX_CLIENTS] = {};
	mutable uint64_t m_aCachedStamp[MAX_CLIENTS] = {};

	// Debug stats (updated only while bcl_atom_input_debug != 0).
	mutable int m_DebugTicks = 0;
	mutable int m_DebugInvalidSamples = 0;
	mutable int m_DebugClampTicks = 0;
	mutable int m_DebugTransitions = 0;
	mutable int m_DebugErrorSamples = 0;
	mutable double m_DebugErrorSumUnits = 0.0;
	mutable float m_DebugErrorMaxUnits = 0.0f;
	mutable int m_DebugStateTicks[8] = {};
	mutable double m_DebugStateSumMs[8] = {};
	mutable int m_aDebugLastState[NUM_DUMMIES] = {-1, -1};
	mutable bool m_aDebugLastValid[NUM_DUMMIES] = {false, false};
	mutable bool m_aDebugLastClamped[NUM_DUMMIES] = {false, false};
	mutable int64_t m_LastDebugTime = 0;
	mutable int m_DebugLastOthersCount = 0;
	mutable int m_DebugLastOthersPreInput = 0;

	// Adaptive smoothing for other players (per client): hook/freeze state
	// changes are followed through an EMA instead of a constant offset.
	mutable float m_aOthersSmoothedMs[MAX_CLIENTS] = {};
	mutable int m_aOthersSmoothedTick[MAX_CLIENTS] = {};
	mutable int m_aOthersLastState[MAX_CLIENTS] = {};

	// Compact HUD snapshot (updated once per local predicted tick when the
	// HUD or debug output is enabled).
	mutable int m_HudState = STATE_OFF;
	mutable float m_HudTargetMs = 0.0f;
	mutable float m_HudRawTargetMs = 0.0f;
	mutable float m_HudSmoothedMs = 0.0f;
	mutable float m_HudFade = 1.0f;
	mutable float m_HudAccel = 1.0f;
	mutable float m_HudFeedback = 1.0f;
	mutable float m_HudError = 0.0f;
	mutable int m_HudTick = -1;
	mutable bool m_HudValid = false;
	mutable bool m_HudClamped = false;
	mutable float m_HudHorizonMs = 0.0f;
};

#endif
