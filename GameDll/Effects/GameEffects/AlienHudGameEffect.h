#ifndef _ALIENHUD_GAME_EFFECT_
#define _ALIENHUD_GAME_EFFECT_

#pragma once

// Includes
#include "GameEffect.h"
#include "Effects/GameEffectsSystem.h"

#include "HUD/HUDTypes.h"

// Forward declarations
class CHUDAsset_CgfFlash;
struct IFlashVariableObject;

//==================================================================================================
// Name: CAlienHudGameEffect
// Desc: Manages effects for alien hud - The effect needs to be managed in 1 global place to stop
//		   different game features fighting over setting the values
// Author: Dean Claassen
//==================================================================================================
class CAlienHudGameEffect : public CGameEffect
{
	DECLARE_TYPE(CAlienHudGameEffect, CGameEffect); // Exposes this type for SoftCoding

public:
	enum EAlienHudEffectType
	{
		eAlienHudEffectType_Normal = 0,
		eAlienHudEffectType_Normal_NoVideo,
		eAlienHudEffectType_Overcharge,
	};

	typedef std::vector<CHUDAsset_CgfFlash*> THUDPlaneAssets;

	CAlienHudGameEffect();
	~CAlienHudGameEffect();

	virtual void	Initialise(const SGameEffectParams* gameEffectParams = NULL);
	virtual void	Release();
	virtual void	SetActive(bool isActive);

	virtual void	Update(float frameTime);

	virtual const char* GetName() const;

#if DEBUG_GAME_FX_SYSTEM
	static void  DebugOnInputEvent(int keyId);
	static void	 DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep);
#endif

	static void LoadStaticData(IItemParamsNode* pRootNode);
	static void ReloadStaticData(IItemParamsNode* pRootNode);
	static void ReleaseStaticData();

	void EnableEnterMovie(const bool bEnable);

	void OnLoadHud2DItems();
	void OnLoadHud3DItems();
	void OnDemandUnloadHud2D();
	void OnDemandUnloadHud3D();

	void SetEffectType(const EAlienHudEffectType effectType) { m_effectType = effectType; } // Must be called before activation

private:
	enum EAlienHudOuterEffectState
	{
		eAlienHudOuterEffectState_None = 0,
		eAlienHudOuterEffectState_Entry,
		eAlienHudOuterEffectState_EntryComplete,
		eAlienHudOuterEffectState_Main,
	};

	enum EAlienHudBlendableState
	{
		eAlienHudBlendableState_None = 0,
		eAlienHudBlendableState_BlendingTo,
		eAlienHudBlendableState_Hold,
		eAlienHudBlendableState_BlendingFrom,
	};

	void OnHUDStyleChanged(const EHUDStyle style);
	void UpdateNormalMovement(float frameTime);
	void UpdateIntermittentMovement(float frameTime);
	void UpdateFlash(float frameTime);
	void UpdateCrosshair(float frameTime);
	void SetCrosshairScale(float fScale);
	void SetLeftPlanesPosScaleRightOffset(float fOffset);
	void SetRightPlanesPosScaleRightOffset(float fOffset);

	// Params set from initialization
	THUDPlaneAssets SOFT(m_leftHudPlanes);
	THUDPlaneAssets SOFT(m_rightHudPlanes);
	CHUDAsset_CgfFlash* SOFT(m_pGhostedPlaneBr);
	CHUDAsset_CgfFlash* SOFT(m_pGhostedPlaneTl);
	IFlashVariableObject* SOFT(m_pAllinOne3DRoot);
	IFlashVariableObject* SOFT(m_pCrosshairRoot);
	bool SOFT(m_bInitializationMembersSet);

	// Effect params
	float m_fCurEntryUpdateTime;
	float m_fCurNormalMovementUpdateTime;
	float m_fIntermittentUpdateTime;
	float m_fCurIntermittentTargetPosScaleRight;
	float m_fCurIntermittentTargetPosScaleUp;
	float m_fCurFlashUpdateTime;
	float m_fCurCrosshairUpdateTime;
	EAlienHudOuterEffectState m_outerEffectState;
	EAlienHudBlendableState m_intermittentEffectState;
	EAlienHudBlendableState m_flashEffectState;
	EAlienHudBlendableState m_crosshairEffectState;
	EAlienHudEffectType			m_effectType;
};

//==================================================================================================
// Name: SAlienHudGameEffectParams
// Desc: Alien Hud game effect parameters
// Author: Dean Claassen
//==================================================================================================
struct SAlienHudGameEffectParams : public SGameEffectParams
{
	SAlienHudGameEffectParams()
	: m_pGhostedPlaneBr(NULL)
	, m_pGhostedPlaneTl(NULL)
	{
	}

	CHUDAsset_CgfFlash* m_pGhostedPlaneBr;
	CHUDAsset_CgfFlash* m_pGhostedPlaneTl;
	CAlienHudGameEffect::THUDPlaneAssets m_leftHudPlanes;
	CAlienHudGameEffect::THUDPlaneAssets m_rightHudPlanes;
};

#endif // _ALIENHUD_GAME_EFFECT_
