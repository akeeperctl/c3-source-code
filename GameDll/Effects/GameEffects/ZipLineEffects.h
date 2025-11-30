/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2001-2012.
-------------------------------------------------------------------------
$Id$
$DateTime$
Description: Water related effects

-------------------------------------------------------------------------
History:
- 16:11:2012   Created by Benito Gangoso Rodriguez

*************************************************************************/
#pragma once

#ifndef _ZIPLINE_GAME_EFFECTS_
#define _ZIPLINE_GAME_EFFECTS_

#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"

class CZipLineEffects : public CGameEffect
{
	typedef CGameEffect BaseEffectClass;

public:
	CZipLineEffects( );
	virtual ~CZipLineEffects( );

	virtual void SetActive(bool isActive);
	virtual void	Update(float frameTime);
	virtual const char* GetName() const;
	virtual void GetMemoryUsage( ICrySizer *pSizer ) const;

	void	SetFocusDistance( const float initialFocusDistance, const float currentFocusDistance )
	{
		m_initialFocusDistance = max(initialFocusDistance, 5.0f);
		m_currentFocusDistance = max(currentFocusDistance, 5.0f);
	}

	static void LoadStaticData(IItemParamsNode* pRootNode);
	static void ReloadStaticData(IItemParamsNode* pRootNode);
	static void ReleaseStaticData();

private:

	float m_initialFocusDistance;
	float m_currentFocusDistance;
	
};

#endif // _WATER_GAME_EFFECTS_