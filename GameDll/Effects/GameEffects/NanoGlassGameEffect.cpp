//==================================================================================================
// Name: CNanoGlassGameEffect
// Desc: Nano Glass visual effects
// Author: James Chilvers
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "NanoGlassGameEffect.h"
#include "ItemParams.h"
#include "Player.h"
#include "GameRules.h"
#include "CryFixedArray.h"
#include "HUD/HUDEventDispatcher.h"
#include "IOverloadSceneManager.h"
#include "RecordingSystem.h"

REGISTER_EFFECT_DEBUG_DATA(CNanoGlassGameEffect::DebugOnInputEvent,CNanoGlassGameEffect::DebugDisplay,NanoGlass);
REGISTER_DATA_CALLBACKS(CNanoGlassGameEffect::LoadStaticData,CNanoGlassGameEffect::ReleaseStaticData,CNanoGlassGameEffect::ReloadStaticData,NanoGlassData);

// Consts
const uint MAX_HITCOLOUR_COUNT = 2;

//--------------------------------------------------------------------------------------------------
// Name: SMPNanoSuitMaterials
// Desc: MP nano suit materials
//--------------------------------------------------------------------------------------------------
struct SMPNanoSuitMaterials
{
	SMPNanoSuitMaterials()
	{
		pFriendMtl = NULL;
		pEnemyMtl = NULL;
	}

	IMaterial*	pFriendMtl;
	IMaterial*	pEnemyMtl;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SNanoGlassHitColorParams
// Desc: Nano glass hit color params
//--------------------------------------------------------------------------------------------------
struct SNanoGlassHitColorParams
{
	SNanoGlassHitColorParams()
	{
		color = ZERO;
		defaultStrength = 0.0f;
		hitStrength = 0.0f;
	}

	Vec3 color;
	float defaultStrength;
	float hitStrength;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: EArmourModeType
// Desc: Armour mode type
//--------------------------------------------------------------------------------------------------
enum EArmourModeType
{
	ARMOUR_MODE_TYPE_DEFAULT = 0,
	ARMOUR_MODE_TYPE_ALIEN,
	MAX_ARMOUR_MODE_TYPE
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SNanoGlassGameEffectData
// Desc: Data loaded from xml to control nano glass game effect
//--------------------------------------------------------------------------------------------------
struct SNanoGlassGameEffectData
{
	SNanoGlassGameEffectData()
	{
		hitColorFadeOutSpeed = 0.5f;
		hitColorMenuFadeOutSpeed = 2.0f;
		hitColorDuration = 1.0f;
		useTeamColors = false;
		isInitialised = false;

		while(armourMode.size() < armourMode.max_size())
		{
			armourMode.push_back();
		}
	}

	SNanoGlassPostEffectParams	menu;
	CryFixedArray<SNanoGlassPostEffectParams,MAX_ARMOUR_MODE_TYPE> armourMode;
	CryFixedArray<SMPNanoSuitMaterials,MAX_HITCOLOUR_COUNT>	mpNanoSuitMaterial;

	SNanoGlassHitColorParams hitColor[MAX_HITCOLOUR_COUNT];
	float hitColorDuration;
	float hitColorFadeOutSpeed;
	float hitColorMenuFadeOutSpeed;
	
	bool useTeamColors;
	bool isInitialised;
};
static SNanoGlassGameEffectData s_nanoGlassGEData;
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CNanoGlassGameEffect
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CNanoGlassGameEffect::CNanoGlassGameEffect()
{
	Reset();
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CNanoGlassGameEffect
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CNanoGlassGameEffect::~CNanoGlassGameEffect()
{
	
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticData
// Desc: Loads static data for effect
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::LoadStaticData(IItemParamsNode* pRootNode)
{
	// Reset post effect params
	CNanoGlassGameEffect* pNanoGlassGameEffect = NULL;
	if(g_pGame)
	{
		pNanoGlassGameEffect = g_pGame->GetNanoGlassGameEffect();
		if(pNanoGlassGameEffect)
		{	
			pNanoGlassGameEffect->Reset();
		}
	}

	const IItemParamsNode* pParamNode = pRootNode->GetChild("NanoGlass");

	if(pParamNode)
	{
		LoadStaticPostEffectParams(&s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_DEFAULT],pParamNode->GetChild("ArmourMode"));
		LoadStaticPostEffectParams(&s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_ALIEN],pParamNode->GetChild("AlienArmourMode"));
		LoadStaticPostEffectParams(&s_nanoGlassGEData.menu,pParamNode->GetChild("Menu"));
		LoadStaticMPNanoSuitMaterials(pParamNode->GetChild("MPMaterials"));
		LoadStaticHitColors(pParamNode->GetChild("hitColors"));

		s_nanoGlassGEData.isInitialised = true;
	}

	if(pNanoGlassGameEffect)
	{
		// Set default params for armour mode
		pNanoGlassGameEffect->m_armourMode = s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_DEFAULT];
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticHitColors
// Desc: Loads static hit colors
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::LoadStaticHitColors(const IItemParamsNode* pHitNode)
{
	if(pHitNode)
	{
		pHitNode->GetAttribute("fadeOutSpeed",s_nanoGlassGEData.hitColorFadeOutSpeed);
		pHitNode->GetAttribute("menuFadeOutSpeed",s_nanoGlassGEData.hitColorMenuFadeOutSpeed);
		pHitNode->GetAttribute("duration",s_nanoGlassGEData.hitColorDuration);

		for(int i=0; i<MAX_HITCOLOUR_COUNT; i++)
		{
			const IItemParamsNode* pHitColorNode = pHitNode->GetChild(i);
			if(pHitColorNode)
			{
				SNanoGlassHitColorParams* pHitColor = &s_nanoGlassGEData.hitColor[i];
				pHitColorNode->GetAttribute("color",pHitColor->color);
				pHitColorNode->GetAttribute("defaultStrength",pHitColor->defaultStrength);
				pHitColorNode->GetAttribute("hitStrength",pHitColor->hitStrength);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticMPNanoSuitMaterials
// Desc: Loads static nano suit materials
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::LoadStaticMPNanoSuitMaterials(const IItemParamsNode* pMPNanoSuitMaterialNode)
{
	if(pMPNanoSuitMaterialNode)
	{	
		int useTeamColor;
		pMPNanoSuitMaterialNode->GetAttribute("useTeamColors",useTeamColor);
		s_nanoGlassGEData.useTeamColors = (useTeamColor!=0) ? true : false;

		if(s_nanoGlassGEData.useTeamColors)
		{
			uint maxTeamCount = s_nanoGlassGEData.mpNanoSuitMaterial.max_size();
			while(s_nanoGlassGEData.mpNanoSuitMaterial.size() < maxTeamCount)
			{
				s_nanoGlassGEData.mpNanoSuitMaterial.push_back();
			}

			int teamCount = min(pMPNanoSuitMaterialNode->GetChildCount(),(int)maxTeamCount);
			for(int i=0; i<teamCount; i++)
			{
				const IItemParamsNode* pMPTeamMaterialNode = pMPNanoSuitMaterialNode->GetChild(i);
				if(pMPTeamMaterialNode)
				{
					const char* pFriendMaterialName = pMPTeamMaterialNode->GetAttribute("friend");
					const char* pEnemyMaterialName = pMPTeamMaterialNode->GetAttribute("enemy");

					IMaterial* pFriendMaterial = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial(pFriendMaterialName);
					IMaterial* pEnemyMaterial = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial(pEnemyMaterialName);

					if(pFriendMaterial)
					{
						pFriendMaterial->AddRef();
						s_nanoGlassGEData.mpNanoSuitMaterial[i].pFriendMtl = pFriendMaterial;
					}

					if(pEnemyMaterial)
					{
						pEnemyMaterial->AddRef();
						s_nanoGlassGEData.mpNanoSuitMaterial[i].pEnemyMtl = pEnemyMaterial;
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticPostEffectParams
// Desc: Loads static post effect params
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::LoadStaticPostEffectParams(SNanoGlassPostEffectParams* pParams,const IItemParamsNode* pRootNode)
{
	if(pRootNode && pParams)
	{
		LoadStaticAnimationParams(&pParams->introAnim,pRootNode->GetChild("intro"));
		LoadStaticAnimationParams(&pParams->outroAnim,pRootNode->GetChild("outro"));

		const IItemParamsNode* pMovementNode = pRootNode->GetChild("movement");
		if(pMovementNode)
		{
			pMovementNode->GetAttribute("timeSpeed",pParams->movement[0].x);
			pMovementNode->GetAttribute("waveStrength",pParams->movement[0].y);
			pMovementNode->GetAttribute("stretchScale",pParams->movement[0].z);
			pMovementNode->GetAttribute("movementWaveFrequency",pParams->movement[0].w);
			pMovementNode->GetAttribute("strengthX",pParams->movement[1].x);
			pMovementNode->GetAttribute("strengthY",pParams->movement[1].y);
			pMovementNode->GetAttribute("noiseSpeed",pParams->movement[1].z);
			pMovementNode->GetAttribute("vignetteStrength",pParams->movement[1].w);
		}

		const IItemParamsNode* pFilterNode = pRootNode->GetChild("filter");
		if(pFilterNode)
		{
			pFilterNode->GetAttribute("backBufferBrightessScalar",pParams->filter.x);
			pFilterNode->GetAttribute("mistAlpha",pParams->filter.y);
			pFilterNode->GetAttribute("noiseStrength",pParams->filter.z);
			pFilterNode->GetAttribute("overChargeStrength",pParams->filter.w);
		}

		const IItemParamsNode* pVignetteNode = pRootNode->GetChild("vignette");
		if(pVignetteNode)
		{
			pVignetteNode->GetAttribute("screenScaleX",pParams->vignette.x);
			pVignetteNode->GetAttribute("screenScaleY",pParams->vignette.y);
			pVignetteNode->GetAttribute("mistSinStrength",pParams->vignette.z);
		}

		LoadStaticFilterParams(&pParams->brightness,pRootNode->GetChild("brightness"));
		LoadStaticFilterParams(&pParams->alpha,pRootNode->GetChild("alpha"));

		const IItemParamsNode* pArmourTypeTransitionNode = pRootNode->GetChild("armourTypeTransition");
		if(pArmourTypeTransitionNode)
		{
			pArmourTypeTransitionNode->GetAttribute("speed",pParams->armourTypeTransitionSpeed);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticFilterParams
// Desc: Loads static filter params
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::LoadStaticFilterParams(SNanoGlassFilterParams* pFilterParams,const IItemParamsNode* pParamsNode)
{
	if(pFilterParams && pParamsNode)
	{
		pParamsNode->GetAttribute("scale",pFilterParams->scale);
		pParamsNode->GetAttribute("fadeInSpeed",pFilterParams->fadeInSpeed);
		pParamsNode->GetAttribute("fadeOutSpeed",pFilterParams->fadeOutSpeed);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticAnimationParams
// Desc: Loads static animation params
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::LoadStaticAnimationParams(SNanoGlassAnimParams* pParams,const IItemParamsNode* pParamsNode)
{
	if(pParams && pParamsNode)
	{
		pParamsNode->GetAttribute("animPos",pParams->animPos);
		pParamsNode->GetAttribute("animSpeed",pParams->animSpeed);
		pParamsNode->GetAttribute("vignettAnimSpeed",pParams->vignettAnimSpeed);
		pParamsNode->GetAttribute("animSaturation",pParams->animSaturation);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReloadStaticData
// Desc: Reloads static data
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::ReloadStaticData(IItemParamsNode* pRootNode)
{
	ReleaseStaticData();
	LoadStaticData(pRootNode);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseStaticData
// Desc: Releases static data
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::ReleaseStaticData()
{
	if(s_nanoGlassGEData.isInitialised)
	{
		for(uint i=0; i<s_nanoGlassGEData.mpNanoSuitMaterial.size(); i++)
		{
			SAFE_RELEASE(s_nanoGlassGEData.mpNanoSuitMaterial[i].pFriendMtl);
			SAFE_RELEASE(s_nanoGlassGEData.mpNanoSuitMaterial[i].pEnemyMtl);
		}

		s_nanoGlassGEData.isInitialised = false;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Release
// Desc: Releases game effect
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::Release()
{
	SetActive(false);
	SetMeshVisible(false);

	CGameEffect::Release();
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Reset
// Desc: Resets effect
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::Reset()
{
	m_hitColourIndex = 0;
	m_currentState = 0;
	m_menuIntroPos = 0.0f;
	m_menuOutroPos = 0.0f;
	m_armourModeIntroPos = 0.0f;
	m_armourModeOutroPos = 0.0f;
	m_hitColorStrength = 0.0f;
	m_hitColorDuration = 0.0f;
	m_alphaOverride = 1.0f;
	m_alienArmourTypeLerp = 0.0f;

	m_brightness.Set(1.0f,1.0f,1.0f,1.0f);
	m_alpha.Set(1.0f,1.0f,1.0f,1.0f);

	Vec4 initVec(0.0f,0.0f,0.0f,0.0f);

	gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Active", 0.0f, true );
	gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Alpha", 0.0f, true );
	gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Brightness", 0.0f, true );
	gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_StartAnimPos", 0.0f, true );
	gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_EndAnimPos", 0.0f, true );
	gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Movement0", initVec, true );
	gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Movement1", initVec, true );
	gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Filter", initVec, true );
	gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Vignette", initVec, true );

	SetMeshVisible(false);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetArmourMode
// Desc: Sets active status of armour mode
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::SetArmourMode(bool bSetActive,bool transition /*= true*/)
{
	if(IsFlagSet(GAME_EFFECT_ACTIVE))
	{
		if(bSetActive)
		{
			if(g_pGameCVars && g_pGameCVars->g_nanoGlassPostEffect)
			{
				// On
				UpdateHitColourIndex();
				SetHitColors();
				m_brightness.SetNewValue(m_armourMode.brightness.scale);
				m_brightness.SetLerpSpeed(m_armourMode.brightness.fadeInSpeed);
				m_alpha.SetNewValue(m_armourMode.alpha.scale);
				m_alpha.SetLerpSpeed(m_armourMode.alpha.fadeInSpeed);

				bool menuIsOff = (IS_FLAG_SET(m_currentState,MENU_ACTIVE)==false) || 
												 (IS_FLAG_SET(m_currentState,MENU_OUTRO));

				if(transition)
				{
					if((IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE)==false) || 
						IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO))
					{
						m_armourModeIntroPos = 0.0f;
						SET_FLAG(m_currentState,ARMOUR_MODE_INTRO,true);
						m_brightness.SetOldValue(1.0f);
						m_alpha.SetOldValue(0.0f);
					}
				}
				else
				{
					SET_FLAG(m_currentState,ARMOUR_MODE_INTRO,false);
					m_armourModeIntroPos = 1.0f;
					if(IS_FLAG_SET(m_currentState,MENU_ACTIVE)==false)
					{
						m_brightness.SetOldValueToNewValue();
						m_alpha.SetOldValueToNewValue();
					}
				}

				m_armourModeOutroPos = 0.0f;
				SET_FLAG(m_currentState,ARMOUR_MODE_ACTIVE,true);
				SET_FLAG(m_currentState,ARMOUR_MODE_OUTRO,false);

				// Fix interpolating with menu
				bool menuActive = IS_FLAG_SET(m_currentState,MENU_ACTIVE);
				if((menuActive==false) || (IS_FLAG_SET(m_currentState,MENU_OUTRO)))
				{
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_StartAnimPos", m_armourModeIntroPos, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_EndAnimPos", m_armourModeOutroPos, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Active", 1.0f, true );
					SetMeshVisible(true);
					if(menuActive==false)
					{
						SetPostEffectParams(&m_armourMode);
					}
				}

				UpdateFilterValues(0.0f);
			}
		}
		else
		{
			// Off
			// Turn off if active...
			if(IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE))
			{
				SET_FLAG(m_currentState,ARMOUR_MODE_OUTRO,true);

				if(IS_FLAG_SET(m_currentState,MENU_ACTIVE)==false)
				{
					if(transition)
					{
						m_armourModeOutroPos = max(m_armourModeOutroPos,m_armourModeIntroPos-m_armourMode.outroAnim.animSaturation);
						SET_FLAG(m_currentState,ARMOUR_MODE_INTRO,false);

						m_brightness.SetNewValue(1.0f);
						m_brightness.SetLerpSpeed(m_armourMode.brightness.fadeOutSpeed);
						m_alpha.SetNewValue(1.0f);
						m_alpha.SetLerpSpeed(m_armourMode.alpha.fadeOutSpeed);
					}
					else
					{
						gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Active", 0.0f, true );
						SET_FLAG(m_currentState,ARMOUR_MODE_INTRO,false);
						SET_FLAG(m_currentState,ARMOUR_MODE_ACTIVE,false);
						SET_FLAG(m_currentState,ARMOUR_MODE_OUTRO,false);
						SetMeshVisible(false);
					}
				}
				else
				{
					if(!transition)
					{
						SET_FLAG(m_currentState,ARMOUR_MODE_INTRO,false);
						SET_FLAG(m_currentState,ARMOUR_MODE_ACTIVE,false);
						SET_FLAG(m_currentState,ARMOUR_MODE_OUTRO,false);
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetMenu
// Desc: Sets active status of menu
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::SetMenu(bool bSetActive, bool transition /*= true*/)
{
	if(IsFlagSet(GAME_EFFECT_ACTIVE))
	{
		if(bSetActive)
		{
			if(g_pGameCVars && g_pGameCVars->g_nanoGlassPostEffect)
			{
				// On
				SetHitColors();
				m_brightness.SetNewValue(s_nanoGlassGEData.menu.brightness.scale);
				m_brightness.SetLerpSpeed(s_nanoGlassGEData.menu.brightness.fadeInSpeed);
				m_alpha.SetNewValue(s_nanoGlassGEData.menu.alpha.scale);
				m_alpha.SetLerpSpeed(s_nanoGlassGEData.menu.alpha.fadeInSpeed);

				// Force instant fade out of hit effect
				m_hitColorDuration = max(m_hitColorDuration,s_nanoGlassGEData.hitColorDuration);

				bool isMenuOff = (IS_FLAG_SET(m_currentState,MENU_ACTIVE)==false) || 
													IS_FLAG_SET(m_currentState,MENU_OUTRO);

				if(transition)
				{
					if(isMenuOff)
					{
						m_menuIntroPos = 0.0f;
						m_menuOutroPos = 0.0f;
						SET_FLAG(m_currentState,MENU_INTRO,true);
					}
				}
				else
				{
					m_menuIntroPos = 1.0f;
					m_menuOutroPos = 0.0f;
					SetPostEffectParams(&s_nanoGlassGEData.menu);
					m_brightness.SetCurrentLerp(1.0f);
					m_alpha.SetCurrentLerp(1.0f);
					float currentBrightness = m_brightness.GetValue();
					float currentAlpha = m_alpha.GetValue() * m_alphaOverride;
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Brightness", currentBrightness, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Alpha", currentAlpha, true );
				}

				SET_FLAG(m_currentState,MENU_ACTIVE,true);
				SET_FLAG(m_currentState,MENU_OUTRO,false);

				// Fix interpolating with armour mode
				bool isArmourModeOff = (IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE) == false) ||
																(IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO));
				if(isArmourModeOff)
				{
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_StartAnimPos", m_menuIntroPos, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_EndAnimPos", m_menuOutroPos, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Active", 1.0f, true );
					SetMeshVisible(true);
					if(transition && isMenuOff)
					{
						m_brightness.SetOldValue(1.0f);
						m_alpha.SetOldValue(0.0f);
					}
				}
			}
		}
		else
		{
			//If we were on a menu and we're being forced off without finishing the transition
			const uint8 menuFlags = MENU_INTRO|MENU_ACTIVE|MENU_OUTRO;
			if(gEnv->bMultiplayer && !transition && (m_currentState & menuFlags))
			{
				gEnv->pOverloadSceneManager->Reset();
			}

			// Off
			if(IS_FLAG_SET(m_currentState,MENU_ACTIVE))
			{
				SET_FLAG(m_currentState,MENU_OUTRO,true);
			}

			// Force off armour mode if outro is playing
			if(IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO))
			{
				SetArmourMode(false,false);
			}

			if(IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE) && (IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO)==false))
			{
				// Fade from armour menu to armour mode
				SetArmourMode(true,false);
			}
			else
			{
				if(transition)
				{
					m_brightness.SetNewValue(1.0f);
					m_brightness.SetLerpSpeed(s_nanoGlassGEData.menu.brightness.fadeOutSpeed);
					m_alpha.SetNewValue(0.0f);
					m_alpha.SetLerpSpeed(s_nanoGlassGEData.menu.alpha.fadeOutSpeed);
				}
				else
				{
					m_brightness.Set(1.0f,1.0f,1.0f);
					m_alpha.Set(1.0f,0.0f,1.0f);
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Active", 0.0f, true );
					SET_FLAG(m_currentState,MENU_INTRO,false);
					SET_FLAG(m_currentState,MENU_ACTIVE,false);
					SET_FLAG(m_currentState,MENU_OUTRO,false);
					SetMeshVisible(false);
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ApplyDamageToArmourMode
// Desc: Applies damage to armour mode
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::ApplyDamageToArmourMode()
{
	if(IS_FLAG_SET(m_currentState,MENU_ACTIVE) == false) // Don't apply hit effect to menu
	{
		m_hitColorStrength = 1.0f;
		m_hitColorDuration = 0.0f;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReApplyEffectFromCurrentState
// Desc: Re-applies effect using current state, useful for when post effects get reset etc
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::ReApplyEffectFromCurrentState()
{
	const bool bDoTransition = false;

	bool bArmourModeActive = IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE) &&
													 !IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO);

	bool bMenuActive = IS_FLAG_SET(m_currentState,MENU_ACTIVE) &&
										 !IS_FLAG_SET(m_currentState,MENU_OUTRO);

	SetArmourMode(bArmourModeActive,bDoTransition);
	SetMenu(bMenuActive,bDoTransition);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReApplyArmourMode
// Desc: Re-applies armour mode
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::ReApplyArmourMode()
{
	const bool bDoTransition = true;
	const bool bArmourModeActive = IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE) &&
																	!IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO);

	SetArmourMode(bArmourModeActive,bDoTransition);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetAlienArmourType
// Desc: Sets alien armour type
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::SetAlienArmourType(bool bAlienArmourType,bool bDoTransition)
{
	SET_FLAG(m_currentState,ALIEN_ARMOUR_TYPE,bAlienArmourType);

	if(!bDoTransition)
	{
		if(bAlienArmourType)
		{
			m_alienArmourTypeLerp = 1.0f;
			m_armourMode = s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_ALIEN];
		}
		else
		{
			m_alienArmourTypeLerp = 0.0f;
			m_armourMode = s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_DEFAULT];
		}
		ReApplyArmourMode();
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetPostEffectParams
// Desc: Sets post effect params
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::SetPostEffectParams(SNanoGlassPostEffectParams* pParams1,SNanoGlassPostEffectParams* pParams2,float lerpValue)
{
	if(pParams1)
	{
		SNanoGlassPostEffectParams lerpedParams;
		SNanoGlassPostEffectParams* pFinalParams = pParams1;
		
		if(pParams2 && (lerpValue != 0.0f))
		{
			if(lerpValue == 1.0f)
			{
				pFinalParams = pParams2;
			}
			else
			{
				lerpedParams.movement[0] = Vec4::CreateLerp(pParams1->movement[0],pParams2->movement[0],lerpValue);
				lerpedParams.movement[1] = Vec4::CreateLerp(pParams1->movement[1],pParams2->movement[1],lerpValue);
				lerpedParams.filter = Vec4::CreateLerp(pParams1->filter,pParams2->filter,lerpValue);
				lerpedParams.vignette = Vec4::CreateLerp(pParams1->vignette,pParams2->vignette,lerpValue);
				pFinalParams = &lerpedParams;
			}
		}

		gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Movement0", pFinalParams->movement[0], true );
		gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Movement1", pFinalParams->movement[1], true );
		gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Filter", pFinalParams->filter, true );
		gEnv->p3DEngine->SetPostEffectParamVec4( "NanoGlass_Vignette", pFinalParams->vignette, true );
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates effect
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::Update(float frameTime)
{
	CGameEffect::Update(frameTime);

	UpdateAlienArmourTransition(frameTime);
	UpdateHitColorStrength(frameTime);
	UpdatePostEffectAnimation(frameTime);
	UpdateFilterValues(frameTime);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateAlienArmourTransition
// Desc: Updates alien armour transition
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateAlienArmourTransition(float frameTime)
{
	bool bTransitionNeedUpdate = false;
	if(IS_FLAG_SET(m_currentState,ALIEN_ARMOUR_TYPE))
	{
		if(m_alienArmourTypeLerp < 1.0f)
		{
			bTransitionNeedUpdate = true;
			const float transitionSpeed = s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_ALIEN].armourTypeTransitionSpeed;
			m_alienArmourTypeLerp = min(m_alienArmourTypeLerp + (frameTime * transitionSpeed),1.0f);
		}
	}
	else
	{
		if(m_alienArmourTypeLerp > 0.0f)
		{
			bTransitionNeedUpdate = true;
			const float transitionSpeed = s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_DEFAULT].armourTypeTransitionSpeed;
			m_alienArmourTypeLerp = max(m_alienArmourTypeLerp - (frameTime * transitionSpeed),0.0f);
		}
	}

	if(bTransitionNeedUpdate)
	{
		LerpAlienArmourParams();
		ReApplyArmourMode();
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LerpAlienArmourParams
// Desc: Lerps all alien armour params
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::LerpAlienArmourParams()
{
	const SNanoGlassPostEffectParams& defaultArmour = s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_DEFAULT];
	const SNanoGlassPostEffectParams& alienArmour = s_nanoGlassGEData.armourMode[ARMOUR_MODE_TYPE_ALIEN];
	
	m_armourMode.alpha.fadeInSpeed = LERP(defaultArmour.alpha.fadeInSpeed,alienArmour.alpha.fadeInSpeed,m_alienArmourTypeLerp);
	m_armourMode.alpha.fadeOutSpeed = LERP(defaultArmour.alpha.fadeOutSpeed,alienArmour.alpha.fadeOutSpeed,m_alienArmourTypeLerp);
	m_armourMode.alpha.scale = LERP(defaultArmour.alpha.scale,alienArmour.alpha.scale,m_alienArmourTypeLerp);

	m_armourMode.brightness.fadeInSpeed = LERP(defaultArmour.brightness.fadeInSpeed,alienArmour.brightness.fadeInSpeed,m_alienArmourTypeLerp);
	m_armourMode.brightness.fadeOutSpeed = LERP(defaultArmour.brightness.fadeOutSpeed,alienArmour.brightness.fadeOutSpeed,m_alienArmourTypeLerp);
	m_armourMode.brightness.scale = LERP(defaultArmour.brightness.scale,alienArmour.brightness.scale,m_alienArmourTypeLerp);

	m_armourMode.filter = Vec4::CreateLerp(defaultArmour.filter,alienArmour.filter,m_alienArmourTypeLerp);

	m_armourMode.introAnim.animPos = LERP(defaultArmour.introAnim.animPos,alienArmour.introAnim.animPos,m_alienArmourTypeLerp);
	m_armourMode.introAnim.animSpeed = LERP(defaultArmour.introAnim.animSpeed,alienArmour.introAnim.animSpeed,m_alienArmourTypeLerp);
	m_armourMode.introAnim.vignettAnimSpeed = LERP(defaultArmour.introAnim.vignettAnimSpeed,alienArmour.introAnim.vignettAnimSpeed,m_alienArmourTypeLerp);

	for(uint i=0; i<NANO_GLASS_VAR_MOVEMENT_COUNT; i++)
	{
		m_armourMode.movement[i] = Vec4::CreateLerp(defaultArmour.movement[i],alienArmour.movement[i],m_alienArmourTypeLerp);
	}
	
	m_armourMode.outroAnim.animPos = LERP(defaultArmour.outroAnim.animPos,alienArmour.outroAnim.animPos,m_alienArmourTypeLerp);
	m_armourMode.outroAnim.animSpeed = LERP(defaultArmour.outroAnim.animSpeed,alienArmour.outroAnim.animSpeed,m_alienArmourTypeLerp);
	m_armourMode.outroAnim.vignettAnimSpeed = LERP(defaultArmour.outroAnim.vignettAnimSpeed,alienArmour.outroAnim.vignettAnimSpeed,m_alienArmourTypeLerp);

	m_armourMode.vignette = Vec4::CreateLerp(defaultArmour.vignette,alienArmour.vignette,m_alienArmourTypeLerp);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateFilterValues
// Desc: Updates filter values
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateFilterValues(float frameTime)
{
	// Update Brightness
	if(m_brightness.HasFinishedLerping() == false)
	{
		m_brightness.UpdateLerp(frameTime);
		float currentBrightness = m_brightness.GetValueEaseInEaseOut();
		gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Brightness", currentBrightness, true );
	}

	// Update alpha
	if((m_alpha.HasFinishedLerping() == false) || (m_alphaOverride != 1.0f))
	{
		m_alpha.UpdateLerp(frameTime);
	
		float currentAlpha = m_alpha.GetValueEaseInEaseOut() * m_alphaOverride;
		gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Alpha", currentAlpha, true );
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateHitColorStrength
// Desc: Updates hit color strength
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateHitColorStrength(float frameTime)
{
	if(m_hitColorStrength > 0.0f)
	{
		m_hitColorDuration += frameTime;
		if(m_hitColorDuration > s_nanoGlassGEData.hitColorDuration)
		{
			// Fade out hit color
			float fadeOutSpeed = s_nanoGlassGEData.hitColorFadeOutSpeed;
			if(IS_FLAG_SET(m_currentState,MENU_ACTIVE))
			{
				fadeOutSpeed = s_nanoGlassGEData.hitColorMenuFadeOutSpeed;
			}

			m_hitColorStrength = max(m_hitColorStrength-(frameTime*fadeOutSpeed),0.0f);
		}
		SetHitColors();
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdatePostEffectAnimation
// Desc: Updates post effect animation
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdatePostEffectAnimation(float frameTime)
{
	UpdateMenuIntroAnim(frameTime);
	UpdateMenuOutroAnim(frameTime);
	UpdateArmourModeIntroAnim(frameTime);
	UpdateArmourModeOutroAnim(frameTime);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateMenuIntroAnim
// Desc: Updates menu intro animation
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateMenuIntroAnim(float frameTime)
{
	// Armour menu intro
	if(IS_FLAG_SET(m_currentState,MENU_INTRO))
	{
		bool isMovingAnim = ((IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE)==false) ||
												 (IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO)));

		if(m_menuIntroPos < 1.0f)
		{
			float animSpeed = 0.0f;
			if(isMovingAnim)
			{
				animSpeed = s_nanoGlassGEData.menu.introAnim.animSpeed;
			}
			else
			{
				animSpeed = s_nanoGlassGEData.menu.introAnim.vignettAnimSpeed;
			}
			m_menuIntroPos += (frameTime * animSpeed);
			if(m_menuIntroPos >= 1.0f)
			{
				SET_FLAG(m_currentState,MENU_INTRO,false);
				m_menuIntroPos = 1.0f;
			}
		}
		// Set start anim pos
		if(isMovingAnim)
		{
			gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_StartAnimPos", m_menuIntroPos, true );
			SetPostEffectParams(&s_nanoGlassGEData.menu);
		}
		else
		{
			SetPostEffectParams(&m_armourMode,&s_nanoGlassGEData.menu,m_menuIntroPos);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateMenuOutroAnim
// Desc: Updates menu outro animation
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateMenuOutroAnim(float frameTime)
{
	// Armour menu outro
	if(IS_FLAG_SET(m_currentState,MENU_OUTRO))
	{
		bool isMovingAnim = (IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE)==false);

		// If outro is still interpolating
		if(m_menuOutroPos < 1.0f)
		{
			// Get anim speed
			float animSpeed = 0.0f;
			if(isMovingAnim)
			{
				animSpeed = s_nanoGlassGEData.menu.outroAnim.animSpeed;
			}
			else
			{
				animSpeed = s_nanoGlassGEData.menu.outroAnim.vignettAnimSpeed;
			}

			// Update outro pos
			m_menuOutroPos += (frameTime * animSpeed);

			// If outro has finished then...
			if(m_menuOutroPos >= 1.0f)
			{
				SET_FLAG(m_currentState,MENU_OUTRO,false);
				SET_FLAG(m_currentState,MENU_ACTIVE,false);
				m_menuOutroPos = 1.0f;
				if(IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE)==false)
				{
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Active", 0.0f, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_StartAnimPos", 0.0f, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_EndAnimPos", 0.0f, true );
					SetMeshVisible(false);
				}
				if(gEnv->bMultiplayer)
				{
					gEnv->pOverloadSceneManager->Reset();
				}
			}
		}
		
		// Set end anim pos
		if(isMovingAnim)
		{
			SetPostEffectParams(&s_nanoGlassGEData.menu);
			gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_EndAnimPos", m_menuOutroPos, true );
		}
		else
		{
			if(IS_FLAG_SET(m_currentState,ARMOUR_MODE_INTRO))
			{
				SetPostEffectParams(&m_armourMode);
			}
			else
			{
				SetPostEffectParams(&s_nanoGlassGEData.menu,&m_armourMode,m_menuOutroPos);
			}
		}

		// Reset anim positions
		if(IS_FLAG_SET(m_currentState,MENU_ACTIVE)==false)
		{
			m_menuIntroPos = 0.0f;
			m_menuOutroPos = 0.0f;
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateArmourModeIntroAnim
// Desc: Updates armour mode intro animation
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateArmourModeIntroAnim(float frameTime)
{
	// Armour mode intro
	if(IS_FLAG_SET(m_currentState,ARMOUR_MODE_INTRO))
	{
		//  If intro is still interpolating...
		if(m_armourModeIntroPos < 1.0f)
		{
			m_armourModeIntroPos += (frameTime * m_armourMode.introAnim.animSpeed);
			
			// Apply saturation to animation to clamp the time it is active
			if(m_armourModeIntroPos >= m_armourMode.introAnim.animSaturation)
			{
				m_armourModeIntroPos = 1.0f;
			}

			// If intro has finished then...
			if(m_armourModeIntroPos >= 1.0f)
			{
				SET_FLAG(m_currentState,ARMOUR_MODE_INTRO,false);
				m_armourModeIntroPos = 1.0f;
			}
		}

		// Set start anim pos
		if((IS_FLAG_SET(m_currentState,MENU_ACTIVE) == false) || 
			 (IS_FLAG_SET(m_currentState,MENU_INTRO) && 
			 (IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO) == false )) ||
			 (IS_FLAG_SET(m_currentState,MENU_OUTRO)))
		{
			gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_StartAnimPos", m_armourModeIntroPos, true );
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateArmourModeOutroAnim
// Desc: Updates armour mode outro animation
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateArmourModeOutroAnim(float frameTime)
{
	// Armour mode outro
	if(IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO))
	{
		// If outro is still interpolating
		if(m_armourModeOutroPos < 1.0f)
		{
			// Update outro pos
			m_armourModeOutroPos += (frameTime * m_armourMode.outroAnim.animSpeed);

			// If outro has finished then...
			if(m_armourModeOutroPos >= 1.0f)
			{
				SET_FLAG(m_currentState,ARMOUR_MODE_OUTRO,false);
				SET_FLAG(m_currentState,ARMOUR_MODE_ACTIVE,false);
				m_armourModeOutroPos = 1.0f;
				if(IS_FLAG_SET(m_currentState,MENU_ACTIVE) == false)
				{
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_Active", 0.0f, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_StartAnimPos", 0.0f, true );
					gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_EndAnimPos", 0.0f, true );
					SetMeshVisible(false);
				}
				m_armourModeIntroPos = 0.0f;
				m_armourModeOutroPos = 0.0f;
			}
		}

		// Set end anim pos
		if(IS_FLAG_SET(m_currentState,MENU_ACTIVE) == false)
		{
			gEnv->p3DEngine->SetPostEffectParam( "NanoGlass_EndAnimPos", m_armourModeOutroPos, true );
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateHitColourIndex
// Desc: Updates hit colour index
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateHitColourIndex()
{
	CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if(gEnv->bMultiplayer)
	{
		m_hitColourIndex = static_cast<uint8>(CGameRules::eFriendly);

		if(pClientPlayer)
		{
			CRecordingSystem* pRecordingSystem = g_pGame->GetRecordingSystem();
			if(pRecordingSystem != NULL)
			{
				const SPlaybackInfo& playbackInfo = pRecordingSystem->GetPlaybackInfo(); 
				EntityId killerId = playbackInfo.m_request.kill.killerId;
				if(killerId && killerId != pClientPlayer->GetEntityId())
				{
					const uint8 killerTeam = g_pGame->GetGameRules()->GetTeam(killerId);
					const uint8 clientTeam = pClientPlayer->GetTeamWhenKilled(); 
					CGameRules::eThreatRating threatRating = g_pGame->GetGameRules()->GetThreatRatingByTeam(clientTeam, killerTeam); 
					m_hitColourIndex = static_cast<uint8>(threatRating);
				}
			}
		}
	}
	else
	{
		if (pClientPlayer != NULL)
		{
			m_hitColourIndex = (pClientPlayer->IsPerkActive(ePerk_ArmorEfficiency) || pClientPlayer->IsPerkActive(ePerk_HeavyArmor)) ? 1 : 0;
		}
		else
		{
			m_hitColourIndex = 0;
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetHitColors
// Desc: Sets hit colors
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::SetHitColors()
{
	CRY_ASSERT_MESSAGE(m_hitColourIndex>=0 && m_hitColourIndex<MAX_HITCOLOUR_COUNT,"hit colour index out of range");

	SNanoGlassHitColorParams* pHitColor = &s_nanoGlassGEData.hitColor[m_hitColourIndex];

	const float hitStrength = LERP(pHitColor->defaultStrength,pHitColor->hitStrength,m_hitColorStrength);
	Vec4 hitColor = Vec4(pHitColor->color,hitStrength);
		
	gEnv->p3DEngine->SetPostEffectParamVec4("NanoGlass_HexColor",hitColor,true);

}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetMeshVisible
// Desc: Sets visible status of mesh
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::SetMeshVisible(bool bVisible)
{
	SHUDEvent showNanoGlassEvent(eHUDEvent_ShowNanoGlass);
	showNanoGlassEvent.AddData(bVisible);
	CHUDEventDispatcher::CallEvent(showNanoGlassEvent);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateMPNanoSuitMaterials
// Desc: Updates multiplayer nano suit materials
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::UpdateMPNanoSuitMaterials(IEntity* pEntity, int teamIndex, bool isFriendlyToLocalClient)
{
	if(s_nanoGlassGEData.useTeamColors == false)
		return;

	if(teamIndex > 0) // In Instant action teamNum=0, in team games teamNum = 1 or 2
	{
		teamIndex--; // Change team number to be array index
	}
	assert(teamIndex >= 0 && teamIndex < 2);
	if((uint)teamIndex < s_nanoGlassGEData.mpNanoSuitMaterial.size())
	{
		SMPNanoSuitMaterials* pNewNanoSuitMaterials = &s_nanoGlassGEData.mpNanoSuitMaterial[teamIndex];
		if(pNewNanoSuitMaterials)
		{
			IMaterial* pCurrentMaterial = NULL;
			IMaterial* pNewMaterial = NULL;
			if(isFriendlyToLocalClient)
			{
				pCurrentMaterial = pNewNanoSuitMaterials->pEnemyMtl;
				pNewMaterial = pNewNanoSuitMaterials->pFriendMtl;
			}
			else
			{
				pCurrentMaterial = pNewNanoSuitMaterials->pFriendMtl;
				pNewMaterial = pNewNanoSuitMaterials->pEnemyMtl;
			}

			// Set new material on character
			SEntitySlotInfo slotInfo;
			bool gotSlotInfo = pEntity->GetSlotInfo(0, slotInfo);
			if(gotSlotInfo)
			{
				if(slotInfo.pCharacter)
				{
					IAttachmentManager* pAttachmentManager = slotInfo.pCharacter->GetIAttachmentManager();
					if(pAttachmentManager)
					{
						int attachmentCount = pAttachmentManager->GetAttachmentCount();
						for(int i=0; i<attachmentCount; i++)
						{
							IAttachment* pAttachment = pAttachmentManager->GetInterfaceByIndex(i);
							if(pAttachment)
							{
								IAttachmentObject* pAttachmentObj = pAttachment->GetIAttachmentObject();
								if(pAttachmentObj)
								{
									IMaterial* pAttachmentMaterial = (IMaterial*)pAttachmentObj->GetBaseMaterial();
									// Only set the new material on attachments with have the previous material set on them
									if(pAttachmentMaterial == pCurrentMaterial)
									{
										pAttachmentObj->SetReplacementMaterial(pNewMaterial);
									}
								}
							}
						}
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

#if DEBUG_GAME_FX_SYSTEM
//--------------------------------------------------------------------------------------------------
// Name: DebugOnInputEvent
// Desc: Called when input events happen in debug builds
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::DebugOnInputEvent(int keyId)
{
	if(s_nanoGlassGEData.isInitialised)
	{
		if(g_pGame)
		{
			CNanoGlassGameEffect* pNanoGlassEffect = g_pGame->GetNanoGlassGameEffect();

			if(pNanoGlassEffect)
			{
				// Read input
				switch(keyId)
				{
					case eKI_NP_1:
					{
						pNanoGlassEffect->SetArmourMode(true);
						break;
					}
					case eKI_NP_2:
					{
						pNanoGlassEffect->SetArmourMode(false);
						break;
					}
					case eKI_NP_3:
					{
						pNanoGlassEffect->ApplyDamageToArmourMode();
						break;
					}
					case eKI_NP_4:
					{
						pNanoGlassEffect->SetMenu(true);
						break;
					}
					case eKI_NP_5:
					{
						pNanoGlassEffect->SetMenu(false);
						break;
					}
					case eKI_NP_6:
					{
						pNanoGlassEffect->SetAlienArmourType(!pNanoGlassEffect->IsAlienArmourType());
						break;
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DebugDisplay
// Desc: Display when this effect is selected to debug through the game effects system
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep)
{
	ColorF textCol(1.0f,1.0f,0.0f,1.0f);
	Vec2 currentTextPos = textStartPos;

	if(s_nanoGlassGEData.isInitialised)
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Armour Mode on: NumPad 1");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Armour Mode off: NumPad 2");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Apply Damage: NumPad 3");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Menu on: NumPad 4");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Menu off: NumPad 5");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Toggle alien armour: NumPad 6");
	}
	else
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Effect failed to load data");
	}

	// Draw Effects's debug display
	if(g_pGame)
	{
		CNanoGlassGameEffect* pNanoGlassEffect = g_pGame->GetNanoGlassGameEffect();
		if(pNanoGlassEffect)
		{
			pNanoGlassEffect->DrawEffectDebugDisplay();
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DrawEffectDebugDisplay
// Desc: Draws effect's debug display
//--------------------------------------------------------------------------------------------------
void CNanoGlassGameEffect::DrawEffectDebugDisplay()
{
	ColorF activeTextCol(0.0f,1.0f,0.0f,1.0f);
	ColorF deActiveTextCol(1.0f,0.0f,0.0f,1.0f);
	ColorF* textCol = NULL;

	static Vec2 textPos(380.0f,10.0f);
	static float textYStep = 18.0f;
	static float textSize = 1.4f;

	Vec2 currentTextPos = textPos;

	textCol = (IS_FLAG_SET(m_currentState,ARMOUR_MODE_INTRO)) ? &activeTextCol : &deActiveTextCol;
	gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol->r,false,"Armour Mode Intro %f",m_armourModeIntroPos);
	currentTextPos.y += textYStep;
	textCol = (IS_FLAG_SET(m_currentState,ARMOUR_MODE_ACTIVE)) ? &activeTextCol : &deActiveTextCol;
	gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol->r,false,"Armour Mode Active");
	currentTextPos.y += textYStep;
	textCol = (IS_FLAG_SET(m_currentState,ARMOUR_MODE_OUTRO)) ? &activeTextCol : &deActiveTextCol;
	gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol->r,false,"Armour Mode Outro %f",m_armourModeOutroPos);
	currentTextPos.y += textYStep+textYStep;
	textCol = (IS_FLAG_SET(m_currentState,MENU_INTRO)) ? &activeTextCol : &deActiveTextCol;
	gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol->r,false,"Menu Intro %f",m_menuIntroPos);
	currentTextPos.y += textYStep;
	textCol = (IS_FLAG_SET(m_currentState,MENU_ACTIVE)) ? &activeTextCol : &deActiveTextCol;
	gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol->r,false,"Menu Active");
	currentTextPos.y += textYStep;
	textCol = (IS_FLAG_SET(m_currentState,MENU_OUTRO)) ? &activeTextCol : &deActiveTextCol;
	gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol->r,false,"Menu Outro %f",m_menuOutroPos);
	currentTextPos.y += textYStep + textYStep;
}//-------------------------------------------------------------------------------------------------

#endif