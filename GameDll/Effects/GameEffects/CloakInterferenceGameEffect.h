#ifndef _CLOAK_INTERFERENCE_GAME_EFFECT_
#define _CLOAK_INTERFERENCE_GAME_EFFECT_

#pragma once

// Includes
#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"
#include "NanoSuitDefs.h"

//==================================================================================================
// Name: CCloakInterferenceGameEffect
// Desc: Visual effect for when cloak is force deactivated eg when you are shot whilst cloaked
// Author: James Chilvers
//==================================================================================================
class CCloakInterferenceGameEffect : public CGameEffect
{
	DECLARE_TYPE(CCloakInterferenceGameEffect, CGameEffect); // Exposes this type for SoftCoding
public:
	enum ECloakInterferenceMode
	{
		eCIM_FlickerThenDeactivate,
		eCIM_Flicker,
	};

	CCloakInterferenceGameEffect();
	~CCloakInterferenceGameEffect();

	virtual void	Initialise(const SGameEffectParams* gameEffectParams = NULL);

	virtual void	SetActive(bool isActive);
	virtual void	Update(float frameTime);

	virtual const char* GetName() const;

	void SetRestoreStealth( bool restoreStealth ) { m_restoreSteath = restoreStealth; }
	void SetOverrideElectricalTimer( float overrideElectricalTimer ) { m_overrideElectricalTimer = overrideElectricalTimer; }

	void SetMode(ECloakInterferenceMode mode) { m_mode = mode; }
	ECloakInterferenceMode GetMode() const { return m_mode; }

#if DEBUG_GAME_FX_SYSTEM
	static void  DebugOnInputEvent(int keyId);
	static void	 DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep);
#endif

	static void LoadStaticData(IItemParamsNode* pRootNode);
	static void ReloadStaticData(IItemParamsNode* pRootNode);
	static void ReleaseStaticData();

private:

	void SetNanoSuitMode(ENanoSuitMode nanoSuitMode);
	void UpdateFlashing();
	void UpdateElectricity();
	void UpdateNanoSuitFlag(bool isActive);
	void	SetCloak(bool enableCloak,bool applyFade);

	EntityId								SOFT(m_entityId);
	float										SOFT(m_life);
	float										SOFT(m_timer);
	float										SOFT(m_overrideElectricalTimer);
	ECloakInterferenceMode	SOFT(m_mode);
	uint8										SOFT(m_currentState);
	bool										SOFT(m_cloakEnabled);
	bool										SOFT(m_restoreSteath);

};//------------------------------------------------------------------------------------------------

//==================================================================================================
// Name: SCloakInterferenceGameEffectParams
// Desc: Force Cloak Deactivation game effect parameters
// Author: James Chilvers
//==================================================================================================
struct SCloakInterferenceGameEffectParams : public SGameEffectParams
{
	SCloakInterferenceGameEffectParams()
	{
		entityId = 0;
	}

	EntityId	entityId;
};//------------------------------------------------------------------------------------------------

#endif // _CLOAK_INTERFERENCE_GAME_EFFECT_
