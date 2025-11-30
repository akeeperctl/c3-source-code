#ifndef _MAXIMUM_SUIT_GAME_EFFECT_
#define _MAXIMUM_SUIT_GAME_EFFECT_

#pragma once

// Includes
#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"

//==================================================================================================
// Name: CMaximumSuitGameEffect
// Desc: Maximum suit game effect
//			 - Gets the nano suit to glow
// Author: James Chilvers
//==================================================================================================
class CMaximumSuitGameEffect : public CGameEffect
{
public:
	CMaximumSuitGameEffect();
	~CMaximumSuitGameEffect();

	virtual void	Initialise(const SGameEffectParams* gameEffectParams = NULL);

	virtual void	SetActive(bool isActive);
	virtual void  Update(float frameTime);

	virtual const char* GetName() const { return "Maximum Suit"; }

#if DEBUG_GAME_FX_SYSTEM
	static void  DebugOnInputEvent(int keyId);
	static void	 DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep);
#endif

	static void LoadStaticData(IItemParamsNode* pRootNode);
	static void ReloadStaticData(IItemParamsNode* pRootNode);
	static void ReleaseStaticData();

private:

	EntityId	m_entityId;
	float     m_updateTime;

};//------------------------------------------------------------------------------------------------

//==================================================================================================
// Name: SMaximumSuitGameEffectParams
// Desc: Maximum suit game effect parameters
// Author: James Chilvers
//==================================================================================================
struct SMaximumSuitGameEffectParams : public SGameEffectParams
{
	SMaximumSuitGameEffectParams()
	{
		autoUpdatesWhenActive = false;
		entityId = 0;
	}

	EntityId	entityId;
};//------------------------------------------------------------------------------------------------

#endif // _MAXIMUM_SUIT_GAME_EFFECT_
