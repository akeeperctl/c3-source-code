//==================================================================================================
// Name: CCloakInterferenceGameEffect
// Desc: Visual effect for when cloak is force deactivated eg when you are shot whilst cloaked
// Author: James Chilvers
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "CloakInterferenceGameEffect.h"
#include "ItemParams.h"
#include "Actor.h"
#include "Item.h"

REGISTER_EFFECT_DEBUG_DATA(CCloakInterferenceGameEffect::DebugOnInputEvent,CCloakInterferenceGameEffect::DebugDisplay,CloakInterference);
REGISTER_DATA_CALLBACKS(CCloakInterferenceGameEffect::LoadStaticData,CCloakInterferenceGameEffect::ReleaseStaticData,CCloakInterferenceGameEffect::ReloadStaticData,CloakInterferenceData);

// Soft-coding: 
IMPLEMENT_TYPE(CCloakInterferenceGameEffect); // Provides the factory creation and access to reflection

//--------------------------------------------------------------------------------------------------
// Desc: Static data
//--------------------------------------------------------------------------------------------------
const char* CLOAK_INTERFERENCE_GAME_EFFECT_NAME = "Cloak Interference";
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ECloakInterferenceState
// Desc: Enum for cloak interference
//--------------------------------------------------------------------------------------------------
enum ECloakInterferenceState
{
	eCloakInterference_flashing = 0,
	eCloakInterference_electricity
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SCloakInterferenceGameEffectData
// Desc: Data loaded from xml to control game effect
//--------------------------------------------------------------------------------------------------
struct SCloakInterferenceGameEffectData
{
	SCloakInterferenceGameEffectData()
	{
		cloakToggleTiming = 0.05f;
		cloakFlashTiming = 0.3f;
		effectFlashingDuration = 1.5f;
		effectElectricityDuration = 1.0f;
		electricityStrength = 1.0f;
		scaleCloakToggleFallOff = 0.4f;
		isInitialised = false;
	}

	float		cloakToggleTiming;
	float		cloakFlashTiming;
	float		scaleCloakToggleFallOff;
	float		effectFlashingDuration;
	float		effectElectricityDuration;
	float		electricityStrength;
	bool		isInitialised;
};
static SCloakInterferenceGameEffectData s_forceCloakOffGEData;
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CCloakInterferenceGameEffect
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CCloakInterferenceGameEffect::CCloakInterferenceGameEffect()
:
m_entityId(0),
m_life(0.0f),
m_timer(0.0f),
m_cloakEnabled(true),
m_restoreSteath(false),
m_overrideElectricalTimer(0.0f),
m_currentState(eCloakInterference_flashing)
{
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CCloakInterferenceGameEffect
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CCloakInterferenceGameEffect::~CCloakInterferenceGameEffect()
{
	
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticData
// Desc: Loads static data for game effect
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::LoadStaticData(IItemParamsNode* pRootNode)
{
	const IItemParamsNode* pParamNode = pRootNode->GetChild("CloakInterference");

	if(pParamNode)
	{
		// cloakToggleTiming
		if(const IItemParamsNode* cloakToggleTimingNode = pParamNode->GetChild("cloakToggleTiming"))
			cloakToggleTimingNode->GetAttribute("value",s_forceCloakOffGEData.cloakToggleTiming);

		// cloakFlashTiming
		if(const IItemParamsNode* cloakToggleTimingNode = pParamNode->GetChild("cloakFlashTiming"))
			cloakToggleTimingNode->GetAttribute("value",s_forceCloakOffGEData.cloakFlashTiming);

		// scaleCloakToggleFallOff
		if(const IItemParamsNode* scaleCloakToggleFallOffNode = pParamNode->GetChild("scaleCloakToggleFallOff"))
			scaleCloakToggleFallOffNode->GetAttribute("value",s_forceCloakOffGEData.scaleCloakToggleFallOff);

		// effectFlashingDuration
		if(const IItemParamsNode* effectFlashingDurationNode = pParamNode->GetChild("effectFlashingDuration"))
			effectFlashingDurationNode->GetAttribute("value",s_forceCloakOffGEData.effectFlashingDuration);

		// effectElectricityDuration
		if(const IItemParamsNode* effectElectricityDurationNode = pParamNode->GetChild("effectElectricityDuration"))
			effectElectricityDurationNode->GetAttribute("value",s_forceCloakOffGEData.effectElectricityDuration);

		// electricityStrength
		if(const IItemParamsNode* electricityStrengthNode = pParamNode->GetChild("electricityStrength"))
			electricityStrengthNode->GetAttribute("value",s_forceCloakOffGEData.electricityStrength);

		s_forceCloakOffGEData.isInitialised = true;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReloadStaticData
// Desc: Reloads static data for game effect
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::ReloadStaticData(IItemParamsNode* pRootNode)
{
	ReleaseStaticData();
	LoadStaticData(pRootNode);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseStaticData
// Desc: Releases static data
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::ReleaseStaticData()
{
	if(s_forceCloakOffGEData.isInitialised)
	{
		
		s_forceCloakOffGEData.isInitialised = false;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Initialise
// Desc: Initializes game effect
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::Initialise(const SGameEffectParams* gameEffectParams)
{
	if(gameEffectParams && s_forceCloakOffGEData.isInitialised)
	{
		CGameEffect::Initialise(gameEffectParams);

		SCloakInterferenceGameEffectParams* cloakInterferenceGEParams = (SCloakInterferenceGameEffectParams*)gameEffectParams;
	
		m_entityId = cloakInterferenceGEParams->entityId;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetActive
// Desc: Sets effect active
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::SetActive(bool isActive)
{
	if(s_forceCloakOffGEData.isInitialised && (m_entityId != 0))
	{
		if((isActive != IsFlagSet(GAME_EFFECT_ACTIVE)) && !IsFlagSet(GAME_EFFECT_RELEASING))
		{
			UpdateNanoSuitFlag(isActive);
	
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
			if(pEntity)
			{
				IEntityRenderProxy* pRenderProxy = (IEntityRenderProxy*)pEntity->GetProxy(ENTITY_PROXY_RENDER);
				if(pRenderProxy)
				{
					if(isActive)
					{
						m_life = 0.0f;
						m_timer = m_mode == eCIM_FlickerThenDeactivate ? s_forceCloakOffGEData.cloakToggleTiming : s_forceCloakOffGEData.cloakFlashTiming;
						m_cloakEnabled = true;
						m_currentState = eCloakInterference_flashing;
						pRenderProxy->SetCloakInterferenceState(true);
					}
					else
					{
						// Turn off effect layer params
						pRenderProxy->SetEffectLayerParams(Vec4(0.0f,0.0f,0.0f,0.0f));
						pRenderProxy->SetCloakInterferenceState(false);

						if( m_restoreSteath )
						{
							CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);

							// restore stealth if we set the flag AND we didn't change mode in the meantime AND we have energy.
							if(pActor)
							{
								CNanoSuit* pNanoSuit = pActor->GetNanoSuit();
								if (pNanoSuit)
								{
									const SNanoSuitGameParameters& params = pActor->GetActorSuitGameParameters();
									if( params.GetMode() != eNanoSuitMode_Armor && params.GetEnergy().Get() > 0.0f )
									{
										pNanoSuit->ActivateMode(eNanoSuitMode_Stealth);
									}
								}
							}
						}
						m_restoreSteath = false;
						m_overrideElectricalTimer = 0.0f;
					}
				}
			}
		}

		CGameEffect::SetActive(isActive);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateNanoSuitFlag
// Desc: Updates nano suit flag
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::UpdateNanoSuitFlag(bool isActive)
{
	if (m_mode == eCIM_FlickerThenDeactivate)
	{
		CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);
		if(pActor)
		{
			CNanoSuit* pNanoSuit = pActor->GetNanoSuit();
			if(pNanoSuit)
			{
				if(isActive)
				{
					pNanoSuit->SetSuitFlag(eNanoSuitFlag_ForceDecloak);
				}
				else
				{
					pNanoSuit->ClearSuitFlag(eNanoSuitFlag_ForceDecloak);
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates effect
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::Update(float frameTime)
{
	CGameEffect::Update(frameTime);

	m_timer -= frameTime;
	m_life += frameTime;

	switch(m_currentState)
	{
		case eCloakInterference_flashing:
		{
			UpdateFlashing();
			break;
		}
		case eCloakInterference_electricity:
		{
			UpdateElectricity();
			break;
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateFlashing
// Desc: Updates flashing effect
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::UpdateFlashing()
{
	// Force stealth mode whist flashing
	SetNanoSuitMode(eNanoSuitMode_Stealth);

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	if(pEntity)
	{
		IEntityRenderProxy* pRenderProxy = (IEntityRenderProxy*)pEntity->GetProxy(ENTITY_PROXY_RENDER);
		if(pRenderProxy)
		{
			if(m_timer <= 0.0f)
			{
				// Toggle effect
				Vec4 effectParams(0.0f,0.01f,0.0f,Random(s_forceCloakOffGEData.electricityStrength));
				pRenderProxy->SetEffectLayerParams(effectParams);

				SetCloak(m_cloakEnabled,true);
				m_cloakEnabled = !m_cloakEnabled;

				if (m_mode == eCIM_FlickerThenDeactivate)
				{
					// Allow time for fade from cloaked to non-cloak
					if(m_cloakEnabled)
					{
						m_timer = s_forceCloakOffGEData.cloakToggleTiming;
						m_timer += (m_life * m_life) * s_forceCloakOffGEData.scaleCloakToggleFallOff;
					}
				}
				else
				{
					m_timer = s_forceCloakOffGEData.cloakFlashTiming;
				}
			}

			// If end of flashing...
			if ((m_mode == eCIM_FlickerThenDeactivate) && (m_life >= s_forceCloakOffGEData.effectFlashingDuration))
			{
				if( m_overrideElectricalTimer > 0.0f )
				{
					m_timer = m_overrideElectricalTimer;
				}
				else
				{
					m_timer = s_forceCloakOffGEData.effectElectricityDuration;
				}

				m_currentState = eCloakInterference_electricity;
				CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);
				if(pActor)
				{
					CNanoSuit* pNanoSuit = pActor->GetNanoSuit();
					if(pNanoSuit)
					{
						if(gEnv->bMultiplayer)
						{
							if(pNanoSuit->GetGameParams().GetMode() == eNanoSuitMode_Stealth && pNanoSuit->GetNanosuitType() == eNanoSuitType_Hunter)
							{
								SetCloak(true, true);
							}
							else
							{
								SetNanoSuitMode(eNanoSuitMode_Default);
							}
						}
						else
						{
							// Turn stealth mode off
							SetNanoSuitMode(eNanoSuitMode_Default);
						}
					}
				}
				Vec4 effectParams(0.0f,0.01f,0.0f,s_forceCloakOffGEData.electricityStrength);
				pRenderProxy->SetEffectLayerParams(effectParams);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateElectricity
// Desc: Updates electricity effect
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::UpdateElectricity()
{
	// Force default mode whist still playing
	SetNanoSuitMode(eNanoSuitMode_Default);

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	if(pEntity)
	{
		IEntityRenderProxy* pRenderProxy = (IEntityRenderProxy*)pEntity->GetProxy(ENTITY_PROXY_RENDER);
		if(pRenderProxy)
		{
			Vec4 effectParams(0.0f,0.01f,0.0f,s_forceCloakOffGEData.electricityStrength);
			pRenderProxy->SetEffectLayerParams(effectParams);

			if(m_timer <= 0.0f)
			{
				SetActive(false);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetNanoSuitMode
// Desc: Sets nano suit mode
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::SetNanoSuitMode(ENanoSuitMode nanoSuitMode)
{
	CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);
	if(pActor)
	{
		CNanoSuit* pNanoSuit = pActor->GetNanoSuit();
		if(pNanoSuit)
		{
			const bool suitEnabled = pNanoSuit->GetGameParams().IsStateNormal() && (pNanoSuit->GetGameParams().GetEnergy().Get() > 0.0f);
			const bool allowModeChange = (nanoSuitMode == eNanoSuitMode_Default) || suitEnabled;
			if(allowModeChange)
			{
				pNanoSuit->ActivateMode(nanoSuitMode);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetCloak
// Desc: Sets cloak state of player
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::SetCloak(bool enableCloak,bool applyFade)
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	if(pEntity)
	{
		IEntityRenderProxy* pRenderProxy = (IEntityRenderProxy*)(pEntity->GetProxy(ENTITY_PROXY_RENDER));
		if(pRenderProxy)
		{
			uint8 mask = pRenderProxy->GetMaterialLayersMask();
			uint32 blend = pRenderProxy->GetMaterialLayersBlend();

			if(applyFade)
			{
				blend = (blend & 0xffff00ff) | (enableCloak?0x0000 : 0xff00);
			}
			else
			{
				blend = (blend & 0xffff00ff) | (enableCloak?0xff00 : 0x0000);
			}

			mask = (enableCloak) ? (mask|MTL_LAYER_CLOAK) : (mask&~MTL_LAYER_CLOAK);
			pRenderProxy->SetMaterialLayersMask(mask);
			pRenderProxy->SetMaterialLayersBlend(blend);
		}

		CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
		if(pActor)
		{
			CItem* pCurrentItem = (CItem*)pActor->GetCurrentItem();
			if(pCurrentItem)
			{
				pCurrentItem->CloakSync(applyFade);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetCloak
// Desc: Sets cloak state of player
//--------------------------------------------------------------------------------------------------
const char* CCloakInterferenceGameEffect::GetName() const 
{ 
	return CLOAK_INTERFERENCE_GAME_EFFECT_NAME; 
}//-------------------------------------------------------------------------------------------------

#if DEBUG_GAME_FX_SYSTEM
//--------------------------------------------------------------------------------------------------
// Name: DebugOnInputEvent
// Desc: Called when input events happen in debug builds
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::DebugOnInputEvent(int keyId)
{
	if(s_forceCloakOffGEData.isInitialised)
	{
		CCloakInterferenceGameEffect* pCloakInterferenceEffect = (CCloakInterferenceGameEffect*)GAME_FX_SYSTEM.GetDebugEffect(CLOAK_INTERFERENCE_GAME_EFFECT_NAME);

		// Create debug effect for development
		if(pCloakInterferenceEffect == NULL)
		{
			SCloakInterferenceGameEffectParams cloakInterferenceInitParams;
			cloakInterferenceInitParams.autoDelete = true;
			cloakInterferenceInitParams.entityId = gEnv->pGame->GetIGameFramework()->GetClientActorId();

			// put GameFX Debug code to global heap
			ScopedSwitchToGlobalHeap GlobalHeap;

			pCloakInterferenceEffect = CREATE_GAME_FX_SOFT_CODE_INSTANCE(CCloakInterferenceGameEffect);
			if(pCloakInterferenceEffect)
			{
				pCloakInterferenceEffect->Initialise(&cloakInterferenceInitParams);
				pCloakInterferenceEffect->SetFlag(GAME_EFFECT_DEBUG_EFFECT,true);
			}
		}

		if(pCloakInterferenceEffect)
		{
			// Read input
			switch(keyId)
			{
				case eKI_NP_1:
				{
					pCloakInterferenceEffect->SetActive(true);
					break;
				}
				case eKI_NP_2:
				{
					pCloakInterferenceEffect->SetActive(false);
					break;
				}
				case GAME_FX_INPUT_ReloadEffectData:
				{
					// Release effect so on reload it will use new data
					pCloakInterferenceEffect->Release();
					break;
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DebugDisplay
// Desc: Display when this effect is selected to debug through the game effects system
//--------------------------------------------------------------------------------------------------
void CCloakInterferenceGameEffect::DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep)
{
	ColorF textCol(1.0f,1.0f,0.0f,1.0f);
	Vec2 currentTextPos = textStartPos;

	if(s_forceCloakOffGEData.isInitialised)
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Turn on effect: NumPad 1");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Turn off effect: NumPad 2");
	}
	else
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Effect missing data");
	}
}//-------------------------------------------------------------------------------------------------
#endif