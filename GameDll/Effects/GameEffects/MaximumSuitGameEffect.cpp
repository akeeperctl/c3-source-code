//==================================================================================================
// Name: CMaximumSuitGameEffect
// Desc: Maximum suit game effect
//			 - Gets the nano suit to glow
// Author: James Chilvers
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "MaximumSuitGameEffect.h"
#include "ItemParams.h"
#include "GameRules.h"

REGISTER_EFFECT_DEBUG_DATA(CMaximumSuitGameEffect::DebugOnInputEvent,CMaximumSuitGameEffect::DebugDisplay,MaximumSuit);
REGISTER_DATA_CALLBACKS(CMaximumSuitGameEffect::LoadStaticData,CMaximumSuitGameEffect::ReleaseStaticData,CMaximumSuitGameEffect::ReloadStaticData,MaximumSuitData);

//--------------------------------------------------------------------------------------------------
// Name: SMaximumSuitGameEffectData
// Desc: Data loaded from xml to control game effect
//--------------------------------------------------------------------------------------------------
struct SMaximumSuitGameEffectData
{
	SMaximumSuitGameEffectData()
	{
		pulseStrength = 1.0f;
		superChargeStrengthMin = 0.2f;
		superChargeStrengthMax = 0.4f;
		isInitialised = false;
	}

	float					pulseStrength;
	float					superChargeStrengthMin;
	float         superChargeStrengthMax;
	bool					isInitialised;
};
static SMaximumSuitGameEffectData s_maximumSuitGEData;
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CMaximumSuitGameEffect
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CMaximumSuitGameEffect::CMaximumSuitGameEffect()
{
	m_entityId = 0;
	m_updateTime = 0.0f;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CMaximumSuitGameEffect
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CMaximumSuitGameEffect::~CMaximumSuitGameEffect()
{
	
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticData
// Desc: Loads static data for game effect
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::LoadStaticData(IItemParamsNode* pRootNode)
{
	const IItemParamsNode* pParamNode = pRootNode->GetChild("MaximumSuit");

	if(pParamNode)
	{
		const IItemParamsNode* pPulseStrengthNode = pParamNode->GetChild("pulseStrength");
		if(pPulseStrengthNode)
		{
			pPulseStrengthNode->GetAttribute("value",s_maximumSuitGEData.pulseStrength);
		}

		const IItemParamsNode* pSuperchargeStrengthNode = pParamNode->GetChild("superChargeStrength");
		if(pSuperchargeStrengthNode)
		{
			pSuperchargeStrengthNode->GetAttribute("valueMin",s_maximumSuitGEData.superChargeStrengthMin);
			pSuperchargeStrengthNode->GetAttribute("valueMax",s_maximumSuitGEData.superChargeStrengthMax);
		}

		s_maximumSuitGEData.isInitialised = true;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReloadStaticData
// Desc: Reloads static data for game effect
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::ReloadStaticData(IItemParamsNode* pRootNode)
{
	ReleaseStaticData();
	LoadStaticData(pRootNode);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseStaticData
// Desc: Releases static data
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::ReleaseStaticData()
{
	if(s_maximumSuitGEData.isInitialised)
	{
		s_maximumSuitGEData.isInitialised = false;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Initialise
// Desc: Initializes game effect
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::Initialise(const SGameEffectParams* gameEffectParams)
{
	if(gameEffectParams && s_maximumSuitGEData.isInitialised)
	{
		CGameEffect::Initialise(gameEffectParams);

		SMaximumSuitGameEffectParams* maximumSuitGameEffectParams = (SMaximumSuitGameEffectParams*)gameEffectParams;
	
		m_entityId = maximumSuitGameEffectParams->entityId;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetActive
// Desc: Sets effect active
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::SetActive(bool isActive)
{
	FX_ASSERT_MESSAGE(s_maximumSuitGEData.isInitialised || (!isActive),"Maximum suit Game Effect: Trying to change active status without intialised data");

	if(s_maximumSuitGEData.isInitialised)
	{
		if (gEnv->bMultiplayer)
		{
			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
			if(pEntity)
			{
				IEntityRenderProxy* pOwnerRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
				if(pOwnerRenderProxy)
				{
					uint32 currentEffectLayerParams = pOwnerRenderProxy->GetEffectLayerParams();
					const float scale = (1.0f / 255.0f);

					Vec4 layerParams;
					layerParams.x = (isActive) ?  s_maximumSuitGEData.pulseStrength : 0.0f;
					layerParams.y = float((currentEffectLayerParams&0x00ff0000)>>16) * scale;
					layerParams.z = float((currentEffectLayerParams&0x0000ff00)>>8 ) * scale;
					layerParams.w = float((currentEffectLayerParams&0x000000ff) ) * scale;

					pOwnerRenderProxy->SetEffectLayerParams(layerParams);
				}
			}
		}
		else
		{
			m_updateTime = 0.0f;
		}

		CGameEffect::SetActive(isActive);
	}
}//-------------------------------------------------------------------------------------------------


//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates effect when active
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::Update(float frameTime)
{
	CRY_ASSERT(gEnv->bMultiplayer == false);

	const float newTime = m_updateTime + frameTime;
	const float fxStrength = clamp_tpl( fabsf( cos_tpl(newTime * ((float)g_PI * 0.5f))) , s_maximumSuitGEData.superChargeStrengthMin, s_maximumSuitGEData.superChargeStrengthMax) ;

	m_updateTime = newTime;

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	if(pEntity)
	{
		IEntityRenderProxy* pOwnerRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
		if(pOwnerRenderProxy)
		{
			const uint32 currentEffectLayerParams = pOwnerRenderProxy->GetEffectLayerParams();
			const float scale = (1.0f / 255.0f);

			Vec4 layerParams;
			layerParams.x = float((currentEffectLayerParams&0xff000000)>>24) * scale;
			layerParams.y = float((currentEffectLayerParams&0x00ff0000)>>16) * scale;
			layerParams.z = float((currentEffectLayerParams&0x0000ff00)>>8 ) * scale;
			layerParams.w = fxStrength;

			pOwnerRenderProxy->SetEffectLayerParams(layerParams);
		}
	}

}

#if DEBUG_GAME_FX_SYSTEM
//--------------------------------------------------------------------------------------------------
// Name: DebugOnInputEvent
// Desc: Called when input events happen in debug builds
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::DebugOnInputEvent(int keyId)
{
	if(s_maximumSuitGEData.isInitialised)
	{
		static CMaximumSuitGameEffect maximumSuitEffect;
		if(maximumSuitEffect.IsFlagSet(GAME_EFFECT_INITIALISED)==false)
		{
			SMaximumSuitGameEffectParams maximumSuitInitParams;
			maximumSuitInitParams.autoRelease = true;
			maximumSuitInitParams.entityId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
			maximumSuitEffect.Initialise(&maximumSuitInitParams);
			maximumSuitEffect.SetFlag(GAME_EFFECT_DEBUG_EFFECT,true);
		}

		// Read input
		switch(keyId)
		{
			case eKI_NP_1:
			{
				maximumSuitEffect.SetActive(true);
				break;
			}
			case eKI_NP_2:
			{
				maximumSuitEffect.SetActive(false);
				break;
			}
			case GAME_FX_INPUT_ReloadEffectData:
			{
				// Release effect so on reload it will use new data
				maximumSuitEffect.Release();
				break;
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DebugDisplay
// Desc: Display when this effect is selected to debug through the game effects system
//--------------------------------------------------------------------------------------------------
void CMaximumSuitGameEffect::DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep)
{
	ColorF textCol(1.0f,1.0f,0.0f,1.0f);
	Vec2 currentTextPos = textStartPos;

	if(s_maximumSuitGEData.isInitialised)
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
