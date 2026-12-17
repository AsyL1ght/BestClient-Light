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
	};

	float TickMs(const CGameClient &GameClient) const;
	float Adaptation() const;
	float HookAmountMs() const;
	float SelfMaxMs() const;
	float OthersMaxMs() const;
	int LocalConn(const CGameClient &GameClient, int ClientId) const;
	bool IsHookClient(const CGameClient &GameClient, int ClientId) const;
	bool IsHookLinkedClient(const CGameClient &GameClient, int ClientId) const;
	bool IsFrozenClient(const CGameClient &GameClient, int ClientId) const;
	float ComputeTargetMs(const CGameClient &GameClient, int ClientId, int PredTick, int &StateOut) const;
	float StabilizedAmountMs(const CGameClient &GameClient, int ClientId) const;
	void SplitAmount(const CGameClient &GameClient, float AmountMs, int &Ticks, float &Intra) const;
	vec2 Interpolate(const vec2 &PrevPos, const vec2 &CurPos, float Fraction) const;
	bool IsValidPredSample(const CGameClient &GameClient, int ClientId, int Tick, float Intra, vec2 *pOutPos = nullptr) const;
	vec2 SamplePos(const CGameClient &GameClient, int ClientId, float AmountMs, bool SafeGuard) const;
	void DebugOutput(const CGameClient &GameClient, int ClientId, int State, float TargetMs, float SmoothedMs, int PredTick) const;
	static const char *StateName(int State);

	CNetObj_PlayerInput m_aInput[NUM_DUMMIES] = {};
	mutable CAtomProfile m_aProfile[NUM_DUMMIES] = {};
	bool m_HookAction = false;
	bool m_FireAction = false;
	mutable float m_aLastTargetMs[NUM_DUMMIES] = {};
	mutable int64_t m_LastDebugTime = 0;
};

#endif
