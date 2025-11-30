#ifndef _NANO_GLASS_GAME_EFFECT_
#define _NANO_GLASS_GAME_EFFECT_

#pragma once

// Includes
#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"
#include "Effects/Tools/LerpParam.h"

// Forward declares
struct SNanoGlassPostEffectParams;
struct SNanoGlassAnimParams;
struct SNanoGlassFilterParams;

// Consts
const uint NANO_GLASS_VAR_MOVEMENT_COUNT = 2;

//==================================================================================================
// Name: ENanoGlassStateFlags
// Desc: Nano Glass state flags
// Author: James Chilvers
//==================================================================================================
enum ENanoGlassStateFlags
{
	ARMOUR_MODE_ACTIVE				= (1<<0),
	ARMOUR_MODE_INTRO					=	(1<<1),
	ARMOUR_MODE_OUTRO					= (1<<2),
	MENU_ACTIVE								= (1<<3),
	MENU_INTRO								= (1<<4),
	MENU_OUTRO								= (1<<5),
	ALIEN_ARMOUR_TYPE					= (1<<6),
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SNanoGlassAnimParams
// Desc: Animation data for nano glass
//--------------------------------------------------------------------------------------------------
struct SNanoGlassAnimParams
{
	SNanoGlassAnimParams()
	{
		animPos = 0.0f;
		animSpeed = 0.0f;
		vignettAnimSpeed = 0.0f;
		animSaturation = 0.0f;
	}

	float	animPos;
	float animSpeed;
	float vignettAnimSpeed;
	float animSaturation;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SNanoGlassFilterParams
// Desc: Animation data for nano glass
//--------------------------------------------------------------------------------------------------
struct SNanoGlassFilterParams
{
	SNanoGlassFilterParams()
	{
		scale = 1.0f;
		fadeInSpeed = 1.0f;
		fadeOutSpeed = 1.0f;
	}

	float	scale;
	float fadeInSpeed;
	float fadeOutSpeed;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SNanoGlassPostEffectParams
// Desc: Nano Glass post effect params
//--------------------------------------------------------------------------------------------------
struct SNanoGlassPostEffectParams
{
	SNanoGlassPostEffectParams()
	{
		filter = Vec4(0.0f,0.0f,0.0f,0.0f);
		vignette = Vec4(0.0f,0.0f,0.0f,0.0f);
		for(uint i=0; i<NANO_GLASS_VAR_MOVEMENT_COUNT; i++)
		{
			movement[i] = Vec4(0.0f,0.0f,0.0f,0.0f);
		}
		armourTypeTransitionSpeed = 0.0f;
	}

	Vec4										movement[NANO_GLASS_VAR_MOVEMENT_COUNT];
	Vec4										filter;
	Vec4										vignette;

	SNanoGlassAnimParams		introAnim;
	SNanoGlassAnimParams		outroAnim;

	SNanoGlassFilterParams	brightness;
	SNanoGlassFilterParams	alpha;

	float										armourTypeTransitionSpeed;
};//------------------------------------------------------------------------------------------------

//==================================================================================================
// Name: CNanoGlassGameEffect
// Desc: Nano Glass visual effects
// Author: James Chilvers
//==================================================================================================
class CNanoGlassGameEffect : public CGameEffect
{
public:
	CNanoGlassGameEffect();
	~CNanoGlassGameEffect();

	virtual void	Release();
	virtual void	Update(float frameTime);

	void  Reset();
	void  SetArmourMode(bool bSetActive,bool transition = true);
	void	ApplyDamageToArmourMode();
	void  SetMenu(bool bSetActive,bool transition = true);
	void  UpdateMPNanoSuitMaterials(IEntity* pEntity, int teamIndex, bool isFriendlyToLocalClient);
	void	ReApplyEffectFromCurrentState();
	ILINE void	SetAlphaOverride(float alphaOverride)
	{
		m_alphaOverride = alphaOverride;
	}

	ILINE uint8  GetCurrentState() const
	{
		return m_currentState;
	}
	void SetAlienArmourType(bool bAlienArmourType,bool bDoTransition = true);
	ILINE bool IsAlienArmourType() const
	{
		return IS_FLAG_SET(m_currentState,ALIEN_ARMOUR_TYPE);
	}

	virtual const char* GetName() const { return "Nano Glass"; }

#if DEBUG_GAME_FX_SYSTEM
	static void  DebugOnInputEvent(int keyId);
	static void	 DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep);
#endif

	static void LoadStaticData(IItemParamsNode* pRootNode);
	static void ReloadStaticData(IItemParamsNode* pRootNode);
	static void ReleaseStaticData();

private:

	static void LoadStaticPostEffectParams(SNanoGlassPostEffectParams* pParams,const IItemParamsNode* pRootNode);
	static void LoadStaticAnimationParams(SNanoGlassAnimParams* pParams,const IItemParamsNode* pParamsNode);
	static void LoadStaticMPNanoSuitMaterials(const IItemParamsNode* pMPNanoSuitMaterialNode);
	static void LoadStaticFilterParams(SNanoGlassFilterParams* pFilterParams,const IItemParamsNode* pParamsNode);
	static void LoadStaticHitColors(const IItemParamsNode* pHitNode);

	void SetPostEffectParams(SNanoGlassPostEffectParams* pParams1,SNanoGlassPostEffectParams* pParams2=NULL,float lerpValue=0.0f);
	void UpdatePostEffectAnimation(float frameTime);
	void SetHitColors();
	void ReApplyArmourMode();

	void SetMeshVisible(bool bVisible);

	// Animation
  void UpdateArmourModeIntroAnim(float frameTime);
	void UpdateArmourModeOutroAnim(float frameTime);
	void UpdateMenuIntroAnim(float frameTime);
	void UpdateMenuOutroAnim(float frameTime);

	void UpdateFilterValues(float frameTime);

	void UpdateHitColorStrength(float frameTime);
	void UpdateAlienArmourTransition(float frameTime);
	void LerpAlienArmourParams();

	void UpdateHitColourIndex();

#if DEBUG_GAME_FX_SYSTEM
	void DrawEffectDebugDisplay();
#endif

	SNanoGlassPostEffectParams m_armourMode;

	CLerpParam m_brightness;
	CLerpParam m_alpha;

	float		m_menuIntroPos;
	float		m_menuOutroPos;
	float		m_armourModeIntroPos;
	float		m_armourModeOutroPos;
	
	float		m_hitColorStrength;
	float		m_hitColorDuration;

	float		m_alphaOverride;

	float		m_alienArmourTypeLerp;

	int			m_hitColourIndex;
	uint8		m_currentState;
};//------------------------------------------------------------------------------------------------

#endif // _NANO_GLASS_GAME_EFFECT_
