//==================================================================================================
// Name: CAlienHudGameEffect
// Desc: Manages effects for alien hud - The effect needs to be managed in 1 global place to stop
//		   different game features fighting over setting the values
// Author: Dean Claassen
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "AlienHudGameEffect.h"
#include "ItemParams.h"

#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDAsset_CGF.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDObjectManager.h"
#include "HUD/IHUDObject.h"
#include "Effects/GameEffects/HudInterferenceGameEffect.h"

REGISTER_EFFECT_DEBUG_DATA(CAlienHudGameEffect::DebugOnInputEvent,CAlienHudGameEffect::DebugDisplay,AlienHud);
REGISTER_DATA_CALLBACKS(CAlienHudGameEffect::LoadStaticData,CAlienHudGameEffect::ReleaseStaticData,CAlienHudGameEffect::ReloadStaticData,AlienHudData);

// Soft-coding: 
IMPLEMENT_TYPE(CAlienHudGameEffect); // Provides the factory creation and access to reflection

const char* ALIENHUD_GAME_EFFECT_NAME = "AlienHud";

#define ALIENHUD_ORIGINALGLOW 1.0f
static const Vec4 vOrigHudColorMult = Vec4(1.0f,1.0f,1.0f,1.0f);

#define ALIENHUD_ENTRYVIDEO_NORMAL "/Videos/HUD_FX_AlienWeapon_Fast.usm"
#define ALIENHUD_ENTRYVIDEO_OVERCHARGE "/Videos/HUD_FX_Overcharge.usm"

//--------------------------------------------------------------------------------------------------
// Name: SAlienHudGameEffectData
// Desc: Data loaded from xml to control game effect
//--------------------------------------------------------------------------------------------------
struct SAlienHudGameEffectData
{
	struct SEnterParams
	{
		SEnterParams()
			: interference(0.0f)
			, initialAlpha(0.0f)
			, duration(0.0f)
		{
		}

		float interference;
		float initialAlpha;
		float duration;
	};

	struct SEnterCompleteParams
	{
		SEnterCompleteParams()
			: alienHudColor(1.0f,1.0f,1.0f,1.0f)
			, finalGhostedPlaneAlpha(0.0f)
			, duration(0.0f)
		{
		}

		Vec4	alienHudColor;
		float finalGhostedPlaneAlpha;
		float duration;
	};

	struct SGhostedWeaponAreaParams
	{
		SGhostedWeaponAreaParams()
			: maxNormalPosScaleRightOffset(0.0f)
			, maxNormalPosScaleUpOffset(0.0f)
			, normalUpdateInterval(0.0f)
			, minIntermittentPosScaleRightOffset(0.0f)
			, minIntermittentPosScaleUpOffset(0.0f)
			, maxIntermittentPosScaleRightOffset(0.0f)
			, maxIntermittentPosScaleUpOffset(0.0f)
			, intermittentBlendToDuration(0.0f)
			, intermittentBlendFromDuration(0.0f)
			, intermittentHoldDuration(0.0f)
			, intermittentMinUpdateInterval(0.0f)
			, intermittentMaxUpdateInterval(0.0f)
		{
		}

		float maxNormalPosScaleRightOffset;
		float maxNormalPosScaleUpOffset;
		float normalUpdateInterval;
		float minIntermittentPosScaleRightOffset;
		float minIntermittentPosScaleUpOffset;
		float maxIntermittentPosScaleRightOffset;
		float maxIntermittentPosScaleUpOffset;
		float intermittentBlendToDuration;
		float intermittentBlendFromDuration;
		float intermittentHoldDuration;
		float intermittentMinUpdateInterval;
		float intermittentMaxUpdateInterval;
	};

	struct SFlashParams
	{
		SFlashParams()
			: flashIntensity(0.0f)
			, flashHoldColor(1.0f,1.0f,1.0f,1.0f)
			, flashMinUpdateInterval(0.0f)
			, flashMaxUpdateInterval(0.0f)
			, flashHoldDuration(0.0f)
			, flashInDuration(0.0f)
			, flashOutDuration(0.0f)
		{
		}

		float flashIntensity;
		Vec4	flashHoldColor;
		float flashMinUpdateInterval;
		float flashMaxUpdateInterval;
		float flashHoldDuration;
		float flashInDuration;
		float flashOutDuration;
	};

	struct SCrosshairParams
	{
		SCrosshairParams()
			: enterDelay(0.0f)
			, enterDuration(0.0f)
			, startingScale(1.0f)
		{
		}

		float enterDelay;
		float enterDuration;
		float startingScale;
	};

	SAlienHudGameEffectData()
	{
		isInitialised = false;
	}

	SEnterParams							enterParams;
	SEnterCompleteParams			enterCompleteParams;
	SGhostedWeaponAreaParams	ghostedWeaponAreaParams;
	SFlashParams							flashParams;
	SCrosshairParams					crosshairParams;

	bool											isInitialised;
};
static SAlienHudGameEffectData s_alienHudGEData;

//--------------------------------------------------------------------------------------------------
// Name: CAlienHudGameEffect
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CAlienHudGameEffect::CAlienHudGameEffect()
: m_pGhostedPlaneBr(NULL)
, m_pGhostedPlaneTl(NULL)
, m_pAllinOne3DRoot(NULL)
, m_pCrosshairRoot(NULL)
, m_bInitializationMembersSet(false)

, m_fCurEntryUpdateTime(0.0f)
, m_fCurNormalMovementUpdateTime(0.0f)
, m_fIntermittentUpdateTime(0.0f)
, m_fCurIntermittentTargetPosScaleRight(0.0f)
, m_fCurIntermittentTargetPosScaleUp(0.0f)
, m_fCurFlashUpdateTime(0.0f)
, m_fCurCrosshairUpdateTime(0.0f)
, m_outerEffectState(eAlienHudOuterEffectState_None)
, m_intermittentEffectState(eAlienHudBlendableState_None)
, m_flashEffectState(eAlienHudBlendableState_None)
, m_crosshairEffectState(eAlienHudBlendableState_None)
, m_effectType(eAlienHudEffectType_Normal)
{
}

//--------------------------------------------------------------------------------------------------
// Name: ~CAlienHudGameEffect
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CAlienHudGameEffect::~CAlienHudGameEffect()
{
	
}

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticData
// Desc: Loads static data for effect
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::LoadStaticData(IItemParamsNode* pRootNode)
{
	const IItemParamsNode* pParamNode = pRootNode->GetChild("AlienHud");
	Vec3 tempData;

	if(pParamNode)
	{
		// Enter params
		const IItemParamsNode* pSubNode = pParamNode->GetChild("Enter");
		if(pSubNode)
		{
			SAlienHudGameEffectData::SEnterParams& params = s_alienHudGEData.enterParams;
			pSubNode->GetAttribute("interference",params.interference);
			pSubNode->GetAttribute("initialAlpha",params.initialAlpha);
			pSubNode->GetAttribute("duration",params.duration);
		}

		// Enter complete params
		pSubNode = pParamNode->GetChild("EnterComplete");
		if(pSubNode)
		{
			SAlienHudGameEffectData::SEnterCompleteParams& params = s_alienHudGEData.enterCompleteParams;

			bool bResult = pSubNode->GetAttribute("alienHudColor",tempData);
			if (bResult)
			{
				params.alienHudColor.x = tempData.x;
				params.alienHudColor.y = tempData.y;
				params.alienHudColor.z = tempData.z;
			}

			pSubNode->GetAttribute("finalGhostingAlpha",params.finalGhostedPlaneAlpha);
			pSubNode->GetAttribute("duration",params.duration);
		}

		// GhostedWeaponArea params
		pSubNode = pParamNode->GetChild("GhostedWeaponArea");
		if(pSubNode)
		{
			SAlienHudGameEffectData::SGhostedWeaponAreaParams& params = s_alienHudGEData.ghostedWeaponAreaParams;
			pSubNode->GetAttribute("maxNormalPosScaleRightOffset",params.maxNormalPosScaleRightOffset);
			pSubNode->GetAttribute("maxNormalPosScaleUpOffset",params.maxNormalPosScaleUpOffset);
			pSubNode->GetAttribute("normalUpdateInterval",params.normalUpdateInterval);
			pSubNode->GetAttribute("minIntermittentPosScaleRightOffset",params.minIntermittentPosScaleRightOffset);
			pSubNode->GetAttribute("minIntermittentPosScaleUpOffset",params.minIntermittentPosScaleUpOffset);
			pSubNode->GetAttribute("maxIntermittentPosScaleRightOffset",params.maxIntermittentPosScaleRightOffset);
			pSubNode->GetAttribute("maxIntermittentPosScaleUpOffset",params.maxIntermittentPosScaleUpOffset);
			pSubNode->GetAttribute("intermittentBlendToDuration",params.intermittentBlendToDuration);
			pSubNode->GetAttribute("intermittentBlendFromDuration",params.intermittentBlendFromDuration);
			pSubNode->GetAttribute("intermittentHoldDuration",params.intermittentHoldDuration);
			pSubNode->GetAttribute("intermittentMinUpdateInterval",params.intermittentMinUpdateInterval);
			pSubNode->GetAttribute("intermittentMaxUpdateInterval",params.intermittentMaxUpdateInterval);
		}

		// Flash params
		pSubNode = pParamNode->GetChild("Flash");
		if(pSubNode)
		{
			SAlienHudGameEffectData::SFlashParams& params = s_alienHudGEData.flashParams;
			pSubNode->GetAttribute("flashIntensity",params.flashIntensity);

			bool bResult = pSubNode->GetAttribute("flashHoldColor",tempData);
			if (bResult)
			{
				params.flashHoldColor.x = tempData.x;
				params.flashHoldColor.y = tempData.y;
				params.flashHoldColor.z = tempData.z;
			}

			pSubNode->GetAttribute("flashMinUpdateInterval",params.flashMinUpdateInterval);
			pSubNode->GetAttribute("flashMaxUpdateInterval",params.flashMaxUpdateInterval);
			pSubNode->GetAttribute("flashHoldDuration",params.flashHoldDuration);
			pSubNode->GetAttribute("flashInDuration",params.flashInDuration);
			pSubNode->GetAttribute("flashOutDuration",params.flashOutDuration);
		}

		// Crosshair params
		pSubNode = pParamNode->GetChild("Crosshair");
		if(pSubNode)
		{
			SAlienHudGameEffectData::SCrosshairParams& params = s_alienHudGEData.crosshairParams;
			pSubNode->GetAttribute("enterDelay",params.enterDelay);
			pSubNode->GetAttribute("enterDuration",params.enterDuration);
			pSubNode->GetAttribute("startingScale",params.startingScale);
		}

		s_alienHudGEData.isInitialised = true;
	}
}

//--------------------------------------------------------------------------------------------------
// Name: ReloadStaticData
// Desc: Reloads static data
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::ReloadStaticData(IItemParamsNode* pRootNode)
{
	ReleaseStaticData();
	LoadStaticData(pRootNode);

#if DEBUG_GAME_FX_SYSTEM
	// Data has been reloaded, so re-initialse debug effect with new data
	CAlienHudGameEffect* pDebugEffect = (CAlienHudGameEffect*)GAME_FX_SYSTEM.GetDebugEffect(ALIENHUD_GAME_EFFECT_NAME);
	if(pDebugEffect && pDebugEffect->IsFlagSet(GAME_EFFECT_REGISTERED))
	{
		pDebugEffect->Initialise();
		// Re-activate effect if currently active, so it will register correctly
		if(pDebugEffect->IsFlagSet(GAME_EFFECT_ACTIVE))
		{
			pDebugEffect->SetActive(false);
			pDebugEffect->SetActive(true);
		}
	}
#endif
}

//--------------------------------------------------------------------------------------------------
// Name: ReleaseStaticData
// Desc: Releases static data
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::ReleaseStaticData()
{
	if(s_alienHudGEData.isInitialised)
	{
		s_alienHudGEData.isInitialised = false;
	}
}

//--------------------------------------------------------------------------------------------------
// Name: OnHUDStyleChanged
// Desc: Called when hud style change transition is finished
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::OnHUDStyleChanged(const EHUDStyle style)
{
	SHUDEvent postEvent(eHUDEvent_OnHUDStyleChanged);
	postEvent.AddData(SHUDEventData((int)style));
	CHUDEventDispatcher::CallEvent(postEvent);
}

//--------------------------------------------------------------------------------------------------
// Name: UpdateNormalMovement
// Desc: Updates normal ghosted movement effect
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::UpdateNormalMovement(float frameTime)
{
	float fRightOriginalOffsetX = 0.0f;
	float fLeftOriginalOffsetX = 0.0f;

	// 3 monitor center hack
	IConsole* pConsole = gEnv->pConsole;
	ICVar* r_3MonHack = pConsole->GetCVar("r_3MonHack");
	if (r_3MonHack->GetIVal() == 1)
	{
		ICVar* r_3MonHackRightCGFOffsetX = pConsole->GetCVar("r_3MonHackRightCGFOffsetX");
		fRightOriginalOffsetX += r_3MonHackRightCGFOffsetX->GetFVal();
		ICVar* r_3MonHackLeftCGFOffsetX = pConsole->GetCVar("r_3MonHackLeftCGFOffsetX");
		fLeftOriginalOffsetX += r_3MonHackLeftCGFOffsetX->GetFVal();
	}
	// 3 monitor center hack

	const SAlienHudGameEffectData::SGhostedWeaponAreaParams& ghostedWeaponAreaParams = s_alienHudGEData.ghostedWeaponAreaParams;
	const float fNormalMovementUpdatedTime = m_fCurNormalMovementUpdateTime + frameTime;
	if (fNormalMovementUpdatedTime < ghostedWeaponAreaParams.normalUpdateInterval)
	{
		m_fCurNormalMovementUpdateTime = fNormalMovementUpdatedTime;
	}
	else
	{
		const float fBottomRightRandomMovementPosScaleRight = LERP(fRightOriginalOffsetX, ghostedWeaponAreaParams.maxNormalPosScaleRightOffset + fRightOriginalOffsetX, cry_frand());
		const float fTopLeftRandomMovementPosScaleRight = -1.0f * fBottomRightRandomMovementPosScaleRight;
		const float fTopLeftRandomMovementPosScaleUp = LERP(0.0f, ghostedWeaponAreaParams.maxNormalPosScaleUpOffset, cry_frand());
		const float fBottomRightRandomMovementPosScaleUp = -1.0f * fTopLeftRandomMovementPosScaleUp;

		// Only update normal movement if intermiittent movement isn't happening for bottom right plane
		if (m_intermittentEffectState == eAlienHudBlendableState_None && m_pGhostedPlaneBr)
		{
			m_pGhostedPlaneBr->SetPosScaleRightOffset(fBottomRightRandomMovementPosScaleRight);
			m_pGhostedPlaneBr->SetPosScaleUpOffset(fBottomRightRandomMovementPosScaleUp);
		}
		if(m_pGhostedPlaneTl)
		{
			m_pGhostedPlaneTl->SetPosScaleRightOffset(fTopLeftRandomMovementPosScaleRight);
			m_pGhostedPlaneTl->SetPosScaleUpOffset(fTopLeftRandomMovementPosScaleUp);
		}
		m_fCurNormalMovementUpdateTime = 0.0f;
	}
}

//--------------------------------------------------------------------------------------------------
// Name: UpdateIntermittentMovement
// Desc: Updates large intermittent movement effect
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::UpdateIntermittentMovement(float frameTime)
{
	const SAlienHudGameEffectData::SGhostedWeaponAreaParams& ghostedWeaponAreaParams = s_alienHudGEData.ghostedWeaponAreaParams;
	const float fIntermittentUpdateTime = m_fIntermittentUpdateTime - frameTime;

	float fRightOriginalOffsetX = 0.0f;

	// 3 monitor center hack
	IConsole* pConsole = gEnv->pConsole;
	ICVar* r_3MonHack = pConsole->GetCVar("r_3MonHack");
	if (r_3MonHack->GetIVal() == 1)
	{
		ICVar* r_3MonHackRightCGFOffsetX = pConsole->GetCVar("r_3MonHackRightCGFOffsetX");
		fRightOriginalOffsetX += r_3MonHackRightCGFOffsetX->GetFVal();
	}
	// 3 monitor center hack

	switch (m_intermittentEffectState)
	{
	case eAlienHudBlendableState_None:
		{
			if (fIntermittentUpdateTime > 0.0f)
			{
				m_fIntermittentUpdateTime = fIntermittentUpdateTime;
			}
			else
			{
				// Set up blending to
				m_intermittentEffectState = eAlienHudBlendableState_BlendingTo;
				m_fIntermittentUpdateTime = ghostedWeaponAreaParams.intermittentBlendToDuration;

				// Calculate target pos
				const float fRightPosInitialVal = ghostedWeaponAreaParams.minIntermittentPosScaleRightOffset + fRightOriginalOffsetX;
				const float fRightPosFinalVal = ghostedWeaponAreaParams.maxIntermittentPosScaleRightOffset + fRightOriginalOffsetX;

				m_fCurIntermittentTargetPosScaleRight = LERP(fRightPosInitialVal, fRightPosFinalVal, cry_frand());
				m_fCurIntermittentTargetPosScaleUp = LERP(ghostedWeaponAreaParams.minIntermittentPosScaleUpOffset, ghostedWeaponAreaParams.maxIntermittentPosScaleUpOffset, cry_frand());
			}
		}
		break;
	case eAlienHudBlendableState_BlendingTo:
		{
			if(m_pGhostedPlaneBr)
			{
				// Set blended to target pos
				const float fBlendDuration = ghostedWeaponAreaParams.intermittentBlendToDuration;
				float fTimeFactor = 1.0f;
				if (fBlendDuration > 0.0f) // Prevent divide by 0
				{
					fTimeFactor -= CLAMP((fIntermittentUpdateTime / fBlendDuration), 0.0f, 1.0f);
				}
				float fBlendedPos = LERP(fRightOriginalOffsetX, m_fCurIntermittentTargetPosScaleRight, fTimeFactor);
				m_pGhostedPlaneBr->SetPosScaleRightOffset(fBlendedPos);
				fBlendedPos = LERP(0.0f, m_fCurIntermittentTargetPosScaleUp, fTimeFactor);
				m_pGhostedPlaneBr->SetPosScaleUpOffset(fBlendedPos);		
			}

			if (fIntermittentUpdateTime > 0.0f)
			{
				m_fIntermittentUpdateTime = fIntermittentUpdateTime;
			}
			else
			{
				// Set up holding
				m_intermittentEffectState = eAlienHudBlendableState_Hold;
				m_fIntermittentUpdateTime = ghostedWeaponAreaParams.intermittentHoldDuration;
			}
		}
		break;
	case eAlienHudBlendableState_Hold:
		{
			if (fIntermittentUpdateTime > 0.0f)
			{
				m_fIntermittentUpdateTime = fIntermittentUpdateTime;
			}
			else
			{
				// Set up blendingfrom
				m_intermittentEffectState = eAlienHudBlendableState_BlendingFrom;
				m_fIntermittentUpdateTime = ghostedWeaponAreaParams.intermittentBlendFromDuration;
			}

		}
		break;
	case eAlienHudBlendableState_BlendingFrom:
		{
			if(m_pGhostedPlaneBr)
			{
				// Set blended to target pos
				const float fBlendDuration = ghostedWeaponAreaParams.intermittentBlendFromDuration;
				float fTimeFactor = 1.0f;
				if (fBlendDuration > 0.0f) // Prevent divide by 0
				{
					fTimeFactor -= CLAMP((fIntermittentUpdateTime / fBlendDuration), 0.0f, 1.0f);
				}
				float fBlendedPos = LERP(m_fCurIntermittentTargetPosScaleRight, fRightOriginalOffsetX, fTimeFactor);
				m_pGhostedPlaneBr->SetPosScaleRightOffset(fBlendedPos);
				fBlendedPos = LERP(m_fCurIntermittentTargetPosScaleUp, 0.0f, fTimeFactor);
				m_pGhostedPlaneBr->SetPosScaleUpOffset(fBlendedPos);		
			}

			if (fIntermittentUpdateTime > 0.0f)
			{
				m_fIntermittentUpdateTime = fIntermittentUpdateTime;
			}
			else
			{
				// Back to start
				m_intermittentEffectState = eAlienHudBlendableState_None;
				m_fIntermittentUpdateTime = LERP(ghostedWeaponAreaParams.intermittentMinUpdateInterval, ghostedWeaponAreaParams.intermittentMaxUpdateInterval, cry_frand());
			}
		}
		break;
	}
}

//--------------------------------------------------------------------------------------------------
// Name: UpdateFlash
// Desc: Updates intermittent flash
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::UpdateFlash(float frameTime)
{
	const SAlienHudGameEffectData::SFlashParams& params = s_alienHudGEData.flashParams;
	const float fUpdateTime = m_fCurFlashUpdateTime - frameTime;
	I3DEngine* pEngine = gEnv->p3DEngine;

	switch (m_flashEffectState)
	{
	case eAlienHudBlendableState_None:
		{
			if (fUpdateTime > 0.0f)
			{
				m_fCurFlashUpdateTime = fUpdateTime;
			}
			else
			{
				// Set up blending to
				m_flashEffectState = eAlienHudBlendableState_BlendingTo;
				m_fCurFlashUpdateTime = params.flashInDuration;
			}
		}
		break;
	case eAlienHudBlendableState_BlendingTo:
		{
			const float fBlendDuration = params.flashInDuration;
			float fTimeFactor = 1.0f;
			if (fBlendDuration > 0.0f) // Prevent divide by 0
			{
				fTimeFactor -= CLAMP((fUpdateTime / fBlendDuration), 0.0f, 1.0f);
			}
			const float fFlashIntensity = LERP(ALIENHUD_ORIGINALGLOW, params.flashIntensity, fTimeFactor);
			pEngine->SetPostEffectParam("HUD3D_GlowMultiplier", fFlashIntensity);
		
			if (fUpdateTime > 0.0f)
			{
				m_fCurFlashUpdateTime = fUpdateTime;
			}
			else
			{
				// Set up holding
				m_flashEffectState = eAlienHudBlendableState_Hold;
				m_fCurFlashUpdateTime = params.flashHoldDuration;
				pEngine->SetPostEffectParamVec4("HUD3D_GlowColorMultiplier", params.flashHoldColor);
			}
		}
		break;
	case eAlienHudBlendableState_Hold:
		{
			if (fUpdateTime > 0.0f)
			{
				m_fCurFlashUpdateTime = fUpdateTime;
			}
			else
			{
				// Set up blendingfrom
				m_flashEffectState = eAlienHudBlendableState_BlendingFrom;
				m_fCurFlashUpdateTime = params.flashOutDuration;
				pEngine->SetPostEffectParamVec4("HUD3D_GlowColorMultiplier", s_alienHudGEData.enterCompleteParams.alienHudColor);
			}

		}
		break;
	case eAlienHudBlendableState_BlendingFrom:
		{
			const float fBlendDuration = params.flashOutDuration;
			float fTimeFactor = 1.0f;
			if (fBlendDuration > 0.0f) // Prevent divide by 0
			{
				fTimeFactor -= CLAMP((fUpdateTime / fBlendDuration), 0.0f, 1.0f);
			}

			const float fFlashIntensity = LERP(params.flashIntensity, ALIENHUD_ORIGINALGLOW, fTimeFactor);
			pEngine->SetPostEffectParam("HUD3D_GlowMultiplier", fFlashIntensity);

			if (fUpdateTime > 0.0f)
			{
				m_fCurFlashUpdateTime = fUpdateTime;
			}
			else
			{
				// Back to start
				m_flashEffectState = eAlienHudBlendableState_None;
				m_fCurFlashUpdateTime = LERP(params.flashMinUpdateInterval, params.flashMaxUpdateInterval, cry_frand());
			}
		}
		break;
	}
}

//--------------------------------------------------------------------------------------------------
// Name: UpdateCrosshair
// Desc: Updates entry effects on crosshair
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::UpdateCrosshair(float frameTime)
{
	const SAlienHudGameEffectData::SCrosshairParams& params = s_alienHudGEData.crosshairParams;
	const float fUpdateTime = m_fCurCrosshairUpdateTime - frameTime;

	switch (m_crosshairEffectState)
	{
	case eAlienHudBlendableState_None:
		{
			if (fUpdateTime > 0.0f)
			{
				m_fCurCrosshairUpdateTime = fUpdateTime;
			}
			else
			{
				m_crosshairEffectState = eAlienHudBlendableState_BlendingTo;
				m_fCurCrosshairUpdateTime = params.enterDuration;
			}
		}
		break;
	case eAlienHudBlendableState_BlendingTo:
		{
			const float fBlendDuration = params.enterDuration;
			float fTimeFactor = 1.0f;
			if (fBlendDuration > 0.0f) // Prevent divide by 0
			{
				fTimeFactor -= CLAMP((fUpdateTime / fBlendDuration), 0.0f, 1.0f);
			}

			const float fInterpolatedScale = LERP(params.startingScale, 100.0f, fTimeFactor);
			SetCrosshairScale(fInterpolatedScale);

			if (fUpdateTime > 0.0f)
			{
				m_fCurCrosshairUpdateTime = fUpdateTime;
			}
			else
			{
				m_crosshairEffectState = eAlienHudBlendableState_Hold; // End state
			}
		}
		break;
	}
}

//--------------------------------------------------------------------------------------------------
// Name: SetCrosshairScale
// Desc: Sets crosshair scale
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::SetCrosshairScale(float fScale)
{
	SFlashDisplayInfo displayInfo;
	displayInfo.SetXScale(fScale);
	displayInfo.SetYScale(fScale);
	displayInfo.SetZScale(fScale);
	m_pCrosshairRoot->SetDisplayInfo(displayInfo);
}

//--------------------------------------------------------------------------------------------------
// Name: SetLeftPlanesPosScaleRightOffset
// Desc: Sets offset on left hud planes
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::SetLeftPlanesPosScaleRightOffset(float fOffset)
{
	THUDPlaneAssets::iterator planeIter = m_leftHudPlanes.begin();
	const THUDPlaneAssets::const_iterator planeIterEnd = m_leftHudPlanes.end();
	for (; planeIter != planeIterEnd; ++planeIter)
	{
		CHUDAsset_CgfFlash* pPlane = *planeIter;
		CRY_ASSERT(pPlane != NULL);
		pPlane->SetPosScaleRightOffset(fOffset);
	}
}

//--------------------------------------------------------------------------------------------------
// Name: SetRightPlanesPosScaleRightOffset
// Desc: Sets offset on right hud planes
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::SetRightPlanesPosScaleRightOffset(float fOffset)
{
	THUDPlaneAssets::iterator planeIter = m_rightHudPlanes.begin();
	const THUDPlaneAssets::const_iterator planeIterEnd = m_rightHudPlanes.end();
	for (; planeIter != planeIterEnd; ++planeIter)
	{
		CHUDAsset_CgfFlash* pPlane = *planeIter;
		CRY_ASSERT(pPlane != NULL);
		pPlane->SetPosScaleRightOffset(fOffset);
	}
}

//--------------------------------------------------------------------------------------------------
// Name: EnableEnterMovie
// Desc: Enables / disables enter movie
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::EnableEnterMovie(const bool bEnable)
{
	CHUDObjectManager* pObjectManager = g_pGame->GetHUD()->GetObjectManager();
	CRY_ASSERT(pObjectManager != NULL);
	IHUDObject* p2DAllInOneHUDObject = pObjectManager->FindObjectByName("UnifiedAsset2D");
	CRY_ASSERT(p2DAllInOneHUDObject != NULL);
	if (p2DAllInOneHUDObject)
	{
		IHUDAsset* p2DAllInOneAsset = p2DAllInOneHUDObject->GetAsset("unified2d");
		CRY_ASSERT(p2DAllInOneAsset != NULL);
		if (p2DAllInOneAsset)
		{
			IFlashPlayer* pFlashPlayer = p2DAllInOneAsset->GetFlashPlayer();
			CRY_ASSERT(pFlashPlayer != NULL);
			if (pFlashPlayer)
			{
				if (bEnable)
				{
					if (m_effectType == eAlienHudEffectType_Overcharge)
					{
						pFlashPlayer->Invoke1("startAlienHUDVideo", SFlashVarValue(ALIENHUD_ENTRYVIDEO_OVERCHARGE));
					}
					else if (m_effectType == eAlienHudEffectType_Normal)
					{
						pFlashPlayer->Invoke1("startAlienHUDVideo", SFlashVarValue(ALIENHUD_ENTRYVIDEO_NORMAL));
					}
				}
				else
				{
					pFlashPlayer->Invoke0("stopAlienHUDVideo");
				}
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::OnLoadHud2DItems()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pCrosshairRoot);

	// Get crosshair root
	CHUDObjectManager* pObjectManager = g_pGame->GetHUD()->GetObjectManager();
	CRY_ASSERT(pObjectManager != NULL);
	IHUDObject* pCrosshairHUDObject = pObjectManager->FindObjectByName("Crosshair");
	CRY_ASSERT(pCrosshairHUDObject != NULL);
	if (!pCrosshairHUDObject)
		return;

	IHUDAsset* pCrosshairAsset = pCrosshairHUDObject->GetAsset("crosshair");	
	HUD_FLASHVAROBJ_REG(pCrosshairAsset, "Crosshair_Root", m_pCrosshairRoot);
}

//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::OnLoadHud3DItems()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pAllinOne3DRoot);
	HUD_FLASHVAROBJ_REG(m_pGhostedPlaneBr, "_root", m_pAllinOne3DRoot);
}

//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::OnDemandUnloadHud2D()
{
	EnableEnterMovie(false);

	HUD_FLASHOBJ_SAFERELEASE(m_pCrosshairRoot);
	m_pCrosshairRoot = FlashUtils::GetNullFlashVariableObject();
	
}

//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::OnDemandUnloadHud3D()
{
	HUD_FLASHOBJ_SAFERELEASE(m_pAllinOne3DRoot);
	m_pAllinOne3DRoot = FlashUtils::GetNullFlashVariableObject();
}

//--------------------------------------------------------------------------------------------------
// Name: Initialise
// Desc: Initializes game effect
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::Initialise(const SGameEffectParams* pGameEffectParams)
{
	CGameEffect::Initialise(pGameEffectParams);

	if (pGameEffectParams)
	{
		SAlienHudGameEffectParams* pAlienHudGameEffectParams = (SAlienHudGameEffectParams*)pGameEffectParams;
		CRY_ASSERT(pAlienHudGameEffectParams != NULL);
		CHUDAsset_CgfFlash* pGhostedPlaneBr = pAlienHudGameEffectParams->m_pGhostedPlaneBr;
		m_pGhostedPlaneBr = pGhostedPlaneBr;
		CHUDAsset_CgfFlash* pGhostedPlaneTl = pAlienHudGameEffectParams->m_pGhostedPlaneTl;
		m_pGhostedPlaneTl = pGhostedPlaneTl;

		if(pGhostedPlaneBr)
		{
			// Set bottom right ghosted plane alpha
			IEntity* pGhostedPlaneEntityBr = gEnv->pEntitySystem->GetEntity(pGhostedPlaneBr->GetEntityId());
			CRY_ASSERT(pGhostedPlaneEntityBr != NULL);
			if (pGhostedPlaneEntityBr != NULL)
			{
				IEntityRenderProxy *pRenderProxy = (IEntityRenderProxy *)pGhostedPlaneEntityBr->GetProxy(ENTITY_PROXY_RENDER);
				if (pRenderProxy)
				{
					pRenderProxy->SetOpacity(s_alienHudGEData.enterCompleteParams.finalGhostedPlaneAlpha); // Set alpha only for this plane
					pRenderProxy->SetHUDDisableBloom(true); // Required to avoid overglow and cutoff with ghosted planes
				}
			}

			OnLoadHud3DItems();
		}

		if(pGhostedPlaneTl)
		{
			// Set top left ghosted plane alpha
			IEntity* pGhostedPlaneEntityTl = gEnv->pEntitySystem->GetEntity(pGhostedPlaneTl->GetEntityId());
			CRY_ASSERT(pGhostedPlaneEntityTl != NULL);
			if (pGhostedPlaneEntityTl != NULL)
			{
				IEntityRenderProxy *pRenderProxy = (IEntityRenderProxy *)pGhostedPlaneEntityTl->GetProxy(ENTITY_PROXY_RENDER);
				if (pRenderProxy)
				{
					pRenderProxy->SetOpacity(s_alienHudGEData.enterCompleteParams.finalGhostedPlaneAlpha); // Set alpha only for this plane
					pRenderProxy->SetHUDDisableBloom(true); // Required to avoid overglow and cutoff with ghosted planes
				}
			}
		}

		m_leftHudPlanes = pAlienHudGameEffectParams->m_leftHudPlanes;
		m_rightHudPlanes = pAlienHudGameEffectParams->m_rightHudPlanes;

		CRY_ASSERT(m_leftHudPlanes.size() > 0);
		if (m_leftHudPlanes.size() == 0)
			return;

		CRY_ASSERT(m_rightHudPlanes.size() > 0);
		if (m_rightHudPlanes.size() == 0)
			return;

		if(pGhostedPlaneBr)
		{
			pGhostedPlaneBr->SetVisible(false);
		}
		if(pGhostedPlaneTl)
		{
			pGhostedPlaneTl->SetVisible(false);
		}

		OnLoadHud2DItems();

		m_bInitializationMembersSet = true;
	}
}

//--------------------------------------------------------------------------------------------------
// Name: Release
// Desc: Releases game effect
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::Release()
{
	SetActive(false);

	// Clear initialized data
	HUD_FLASHOBJ_SAFERELEASE(m_pCrosshairRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_pAllinOne3DRoot);
	stl::free_container(m_leftHudPlanes);
	stl::free_container(m_rightHudPlanes);
	m_pGhostedPlaneBr = NULL;
	m_pGhostedPlaneTl = NULL;

	m_bInitializationMembersSet = false;

	CGameEffect::Release();
}

//--------------------------------------------------------------------------------------------------
// Name: SetActive
// Desc: Sets active status of effect
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::SetActive(bool isActive)
{
	if(m_bInitializationMembersSet && s_alienHudGEData.isInitialised)
	{
		CGameEffect::SetActive(isActive);
		
		if (isActive)
		{
			m_outerEffectState = eAlienHudOuterEffectState_Entry;

			// Play center video
			if(!gEnv->bMultiplayer)
			{
				EnableEnterMovie(true);
			}

			m_fCurCrosshairUpdateTime = s_alienHudGEData.crosshairParams.enterDelay;
			m_crosshairEffectState = eAlienHudBlendableState_None;
			SetCrosshairScale(s_alienHudGEData.crosshairParams.startingScale);
		}
		else // Reset effect params
		{
			float fRightOriginalOffsetX = 0.0f;
			float fLeftOriginalOffsetX = 0.0f;

			// 3 monitor center hack
			IConsole* pConsole = gEnv->pConsole;
			ICVar* r_3MonHack = pConsole->GetCVar("r_3MonHack");
			if (r_3MonHack->GetIVal() != 0)
			{
				ICVar* r_3MonHackRightCGFOffsetX = pConsole->GetCVar("r_3MonHackRightCGFOffsetX");
				fRightOriginalOffsetX += r_3MonHackRightCGFOffsetX->GetFVal();
				ICVar* r_3MonHackLeftCGFOffsetX = pConsole->GetCVar("r_3MonHackLeftCGFOffsetX");
				fLeftOriginalOffsetX += r_3MonHackLeftCGFOffsetX->GetFVal();
			}
			// 3 monitor center hack

			if(m_pGhostedPlaneBr)
			{
				m_pGhostedPlaneBr->SetPosScaleRightOffset(fRightOriginalOffsetX);
				m_pGhostedPlaneBr->SetPosScaleUpOffset(0.0f);
				m_pGhostedPlaneBr->SetVisible(false);
			}
			if(m_pGhostedPlaneTl)
			{
				m_pGhostedPlaneTl->SetPosScaleRightOffset(fLeftOriginalOffsetX);
				m_pGhostedPlaneTl->SetPosScaleUpOffset(0.0f);
				m_pGhostedPlaneTl->SetVisible(false);
			}

			SetLeftPlanesPosScaleRightOffset(fLeftOriginalOffsetX);
			SetRightPlanesPosScaleRightOffset(fRightOriginalOffsetX);

			// Reset postfx
			I3DEngine* pEngine = gEnv->p3DEngine;
			pEngine->SetPostEffectParam("HUD3D_GlowMultiplier", ALIENHUD_ORIGINALGLOW);
			pEngine->SetPostEffectParamVec4("HUD3D_GlowColorMultiplier", vOrigHudColorMult);

			m_fCurEntryUpdateTime = 0.0f;
			m_fCurNormalMovementUpdateTime = 0.0f;
			m_fIntermittentUpdateTime = 0.0f;
			m_fCurFlashUpdateTime = 0.0f;
			m_outerEffectState = eAlienHudOuterEffectState_None;
			m_intermittentEffectState = eAlienHudBlendableState_None;
			m_flashEffectState = eAlienHudBlendableState_None;

			SetCrosshairScale(100.0f);

			// No exit effects yet, immediate transition back to normal hud
			OnHUDStyleChanged(eHUDStyle_Normal);
		}
	}
}

//--------------------------------------------------------------------------------------------------
// Name: GetName
// Desc: Gets effect's name
//--------------------------------------------------------------------------------------------------
const char* CAlienHudGameEffect::GetName() const
{
	return ALIENHUD_GAME_EFFECT_NAME;
}

//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates effect
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::Update(float frameTime)
{
	// Will never get to update, since setactive will never succeed if initialization pointers are not setup correct, safe to avoid pointer checks

	CGameEffect::Update(frameTime);

	I3DEngine* pEngine = gEnv->p3DEngine;

	// Move planes in
	if (m_outerEffectState == eAlienHudOuterEffectState_Entry)
	{
		const SAlienHudGameEffectData::SEnterParams& enterParams = s_alienHudGEData.enterParams;
		const float fUpdatedTime = m_fCurEntryUpdateTime + frameTime;
		m_fCurEntryUpdateTime = fUpdatedTime;

		if(m_pAllinOne3DRoot)
		{
			// Fade in hud objects
			const float fBlendDuration = enterParams.duration;
			float fTimeFactor = 1.0f;
			if (fBlendDuration > 0.0f) // Prevent divide by 0
			{
				fTimeFactor = CLAMP((fUpdatedTime / fBlendDuration), 0.0f, 1.0f);
			}

			const float fCurAlpha = LERP(enterParams.initialAlpha, 100.0f, fTimeFactor);
			SFlashDisplayInfo displayInfo;
			displayInfo.SetAlpha(fCurAlpha); // Alpha is btw 0 and 100
			m_pAllinOne3DRoot->SetDisplayInfo(displayInfo);
		}

		// Start interference effect
		CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect();
		if(pHudInterferenceGameEffect)
		{
			pHudInterferenceGameEffect->SetInterference(s_alienHudGEData.enterParams.interference, false);
		}

		if (fUpdatedTime >= enterParams.duration)
		{
			m_outerEffectState = eAlienHudOuterEffectState_EntryComplete; // Enter effects finished
			m_fCurEntryUpdateTime = 0.0f;

			// Now notify everything hud is formally in alien hud state
			OnHUDStyleChanged(eHUDStyle_Alien);

			if(m_pGhostedPlaneBr)
			{
				m_pGhostedPlaneBr->SetVisible(true);
			}
			if(m_pGhostedPlaneTl)
			{
				m_pGhostedPlaneTl->SetVisible(true);
			}
		}
	}
	else if (m_outerEffectState == eAlienHudOuterEffectState_EntryComplete)
	{
		const SAlienHudGameEffectData::SEnterParams& enterParams = s_alienHudGEData.enterParams;
		const SAlienHudGameEffectData::SEnterCompleteParams& enterCompleteParams = s_alienHudGEData.enterCompleteParams;
		const float fUpdatedTime = m_fCurEntryUpdateTime + frameTime;
		m_fCurEntryUpdateTime = fUpdatedTime;

		const float fDuration = enterCompleteParams.duration;
		float fTimeFactor = 1.0f;
		if (fDuration > 0.0f) // Prevent divide by 0
		{
			fTimeFactor = CLAMP((fUpdatedTime / fDuration), 0.0f, 1.0f);
		}

		// Interpolate out interference
		CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect();
		if(pHudInterferenceGameEffect)
		{
			const float fCurInterference = LERP(enterParams.interference, 0.0f, fTimeFactor);
			pHudInterferenceGameEffect->SetInterference(fCurInterference, false);
		}

		// Interpolate to alien hud color
		Vec4 curAlienHudColor(1.0f,1.0f,1.0f,1.0f);
		curAlienHudColor.x = LERP(vOrigHudColorMult.x, enterCompleteParams.alienHudColor.x, fTimeFactor);
		curAlienHudColor.y = LERP(vOrigHudColorMult.y, enterCompleteParams.alienHudColor.y, fTimeFactor);
		curAlienHudColor.z = LERP(vOrigHudColorMult.z, enterCompleteParams.alienHudColor.z, fTimeFactor);
		pEngine->SetPostEffectParamVec4("HUD3D_GlowColorMultiplier", curAlienHudColor);

		UpdateNormalMovement(frameTime);

		if (fUpdatedTime >= enterParams.duration)
		{
			m_outerEffectState = eAlienHudOuterEffectState_Main; // Enter effects finished

			// Set up initial intermittent update time
			const SAlienHudGameEffectData::SGhostedWeaponAreaParams& ghostedWeaponAreaParams = s_alienHudGEData.ghostedWeaponAreaParams;
			m_fIntermittentUpdateTime = LERP(ghostedWeaponAreaParams.intermittentMinUpdateInterval, ghostedWeaponAreaParams.intermittentMaxUpdateInterval, cry_frand());
		}
	}
	else if (m_outerEffectState == eAlienHudOuterEffectState_Main)
	{
		UpdateNormalMovement(frameTime);
		UpdateIntermittentMovement(frameTime);
		UpdateFlash(frameTime);
	}

	UpdateCrosshair(frameTime);
}

#if DEBUG_GAME_FX_SYSTEM
//--------------------------------------------------------------------------------------------------
// Name: DebugOnInputEvent
// Desc: Called when input events happen in debug builds
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::DebugOnInputEvent(int keyId)
{
	if(s_alienHudGEData.isInitialised)
	{
		CAlienHudGameEffect* pEffect = (CAlienHudGameEffect*)GAME_FX_SYSTEM.GetDebugEffect(ALIENHUD_GAME_EFFECT_NAME);

		// Read input
		switch(keyId)
		{
		case eKI_NP_1:
			{
				// Create debug effect for development
				if(pEffect == NULL)
				{
					pEffect = CREATE_GAME_FX_SOFT_CODE_INSTANCE(CAlienHudGameEffect);
					if(pEffect)
					{
						pEffect->Initialise();
						pEffect->SetFlag(GAME_EFFECT_DEBUG_EFFECT,true);
					}
				}
				break;
			}
		case eKI_NP_2:
			{
				SAFE_DELETE_GAME_EFFECT(pEffect);
				break;
			}
		case eKI_NP_4:
			{
				if(pEffect)
					pEffect->SetActive(true);
				break;
			}
		case eKI_NP_5:
			{
				if(pEffect)
					pEffect->SetActive(false);
				break;
			}
		}
	}
}

//--------------------------------------------------------------------------------------------------
// Name: DebugDisplay
// Desc: Display when this effect is selected to debug through the game effects system
//--------------------------------------------------------------------------------------------------
void CAlienHudGameEffect::DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep)
{
	ColorF textCol(1.0f,1.0f,0.0f,1.0f);
	Vec2 currentTextPos = textStartPos;

	if(s_alienHudGEData.isInitialised)
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Create: NumPad 1");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Destroy: NumPad 2");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Turn on: NumPad 4");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Turn off: NumPad 5");
		currentTextPos.y += textYStep;
	}
	else
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Effect failed to load data");
	}
}

#endif