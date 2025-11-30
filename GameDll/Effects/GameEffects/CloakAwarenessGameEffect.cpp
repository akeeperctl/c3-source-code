//==================================================================================================
// Name: CCloakAwarenessGameEffect
// Desc: Cloak Awareness visual effect
// Author: James Chilvers
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "CloakAwarenessGameEffect.h"
#include "ItemParams.h"
#include "ICryAnimation.h"
#include "IAnimatedCharacter.h"
#include "Actor.h"
#include "ParticleParams.h"
#include "ItemSharedParams.h"

REGISTER_EFFECT_DEBUG_DATA(CCloakAwarenessGameEffect::DebugOnInputEvent,CCloakAwarenessGameEffect::DebugDisplay,CloakAwareness);
REGISTER_DATA_CALLBACKS(CCloakAwarenessGameEffect::LoadStaticData,CCloakAwarenessGameEffect::ReleaseStaticData,CCloakAwarenessGameEffect::ReloadStaticData,CloakAwarenessData);

//--------------------------------------------------------------------------------------------------
// Name: SCloakAwarenessTierData
// Desc: Tier data for cloak awareness game effect
//--------------------------------------------------------------------------------------------------
struct SCloakAwarenessTierData
{
	SCloakAwarenessTierData()
	{
		pEffect = NULL;
		startUpDuration = 0.0f;
		interferenceDuration = 0.0f;
	}
	IParticleEffect*	pEffect;
	float							startUpDuration;
	float							interferenceDuration;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SCloakAwarenessGameEffectData
// Desc: Data loaded from xml to control game effect
//--------------------------------------------------------------------------------------------------
struct SCloakAwarenessGameEffectData
{
	SCloakAwarenessGameEffectData()
	{
		clonedEntityLifeRatio = 1.0f;
		hasClonedEntity = false;
		isInitialised = false;
	}

	CryFixedArray<SCloakAwarenessTierData,3>	tierData;
	float																			clonedEntityLifeRatio;
	bool																			hasClonedEntity;
	bool																			isInitialised;
};
static SCloakAwarenessGameEffectData s_cloakAwarenessGEData;
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CCloakAwarenessGameEffect
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CCloakAwarenessGameEffect::CCloakAwarenessGameEffect()
{
	m_pParticleEmitter = NULL;
	m_entityId = 0;
	m_clonedEntityId = 0;
	m_clonedWeaponEntityId = 0;
	m_effectCountDownTimer = 0.0f;
	m_clonedEntityIsCloaked = false;
	m_tierIndex = 0;
	m_hasClonedEntity = false;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CCloakAwarenessGameEffect
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CCloakAwarenessGameEffect::~CCloakAwarenessGameEffect()
{
	
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticData
// Desc: Loads static data for game effect
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::LoadStaticData(IItemParamsNode* pRootNode)
{
	const IItemParamsNode* pParamNode = pRootNode->GetChild("CloakAwareness");

	if(pParamNode)
	{
		if(s_cloakAwarenessGEData.tierData.size() != s_cloakAwarenessGEData.tierData.max_size())
		{
			for(uint32 i=0; i<s_cloakAwarenessGEData.tierData.max_size(); i++)
			{
				s_cloakAwarenessGEData.tierData.push_back();
			}
		}

		LoadStaticTierEffectParams(pParamNode,&s_cloakAwarenessGEData.tierData[0],"tier1");
		LoadStaticTierEffectParams(pParamNode,&s_cloakAwarenessGEData.tierData[1],"tier2");
		LoadStaticTierEffectParams(pParamNode,&s_cloakAwarenessGEData.tierData[2],"tier3");
		
		const IItemParamsNode* pParamsNode = pParamNode->GetChild("params");
		if(pParamsNode)
		{
			int hasClonedEntity = false;
			pParamsNode->GetAttribute("hasClonedEntity",hasClonedEntity);
			s_cloakAwarenessGEData.hasClonedEntity = (hasClonedEntity) ? true : false;

			pParamsNode->GetAttribute("clonedEntityMaxLifeRatio",s_cloakAwarenessGEData.clonedEntityLifeRatio);
		}

		s_cloakAwarenessGEData.isInitialised = true;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReloadStaticData
// Desc: Reloads static data for game effect
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::ReloadStaticData(IItemParamsNode* pRootNode)
{
	ReleaseStaticData();
	LoadStaticData(pRootNode);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticTierEffectParams
// Desc: Loads static tier effect params
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::LoadStaticTierEffectParams(const IItemParamsNode* pParamNode,SCloakAwarenessTierData* pTierData,const char* pEffectNameRef)
{
	if(pParamNode && pTierData)
	{
		const IItemParamsNode* pTierNode = pParamNode->GetChild(pEffectNameRef);
		if(pTierNode)
		{
			const char* pParticleEffectName = pTierNode->GetAttribute("effect");
			pTierData->pEffect = gEnv->pParticleManager->FindEffect(pParticleEffectName);
			if(pTierData->pEffect)
			{
				pTierData->pEffect->AddRef();
			}
			else
			{
				GameWarning("Cloak awareness game effect failed to find particle effect %s",pParticleEffectName);
			}

			pTierNode->GetAttribute("startUpDuration",pTierData->startUpDuration);
			pTierNode->GetAttribute("interferenceDuration",pTierData->interferenceDuration);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseStaticData
// Desc: Releases static data
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::ReleaseStaticData()
{
	if(s_cloakAwarenessGEData.isInitialised)
	{
    size_t count = s_cloakAwarenessGEData.tierData.size();
		for(size_t i = 0; i < count; ++i)
		{
			SAFE_RELEASE(s_cloakAwarenessGEData.tierData[i].pEffect);
		}
		s_cloakAwarenessGEData.isInitialised = false;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Initialise
// Desc: Initializes game effect
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::Initialise(const SGameEffectParams* gameEffectParams)
{
	if(gameEffectParams && s_cloakAwarenessGEData.isInitialised)
	{
		CGameEffect::Initialise(gameEffectParams);

		SCloakAwarenssGameEffectParams* cloakAwarenssGameEffectParams = (SCloakAwarenssGameEffectParams*)gameEffectParams;
	
		m_entityId = cloakAwarenssGameEffectParams->entityId;
		FX_ASSERT_MESSAGE(m_entityId!=0,"Invalid entity id passed to cloak awareness game effect");
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Release
// Desc: Releases game effect
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::Release()
{
	ReleaseEmitter();

	CGameEffect::Release();
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CreateEmitter
// Desc: Creates a particle emitter for an effect passed in
//--------------------------------------------------------------------------------------------------
IParticleEmitter* CCloakAwarenessGameEffect::CreateEmitter(IParticleEffect* pParticleEffect) const
{
	IParticleEmitter* pParticleEmitter = NULL;
	if(pParticleEffect)
	{
		IEntity* pEntity = GetEntity();
		if(pEntity)
		{
			const ParticleParams& particleParams = pParticleEffect->GetParticleParams();

			EGeomType geomType = GeomType_Physics;
			EGeomForm geomForm = particleParams.eAttachForm;
			SpawnParams spawnParams( geomType,geomForm );

			Matrix34 loc;
			loc.SetIdentity();
			pParticleEmitter = pParticleEffect->Spawn(false,loc);

			if(pParticleEmitter)
			{
				pParticleEmitter->AddRef();
				
				// Set spawn params so that the emitter spawns particles all over the character's physics mesh
				ICharacterInstance* pCharacterInstance = pEntity->GetCharacter(0);
				if(pCharacterInstance)
				{
					ISkeletonPose* pSkelPose = pCharacterInstance->GetISkeletonPose();

					GeomRef geomRef;
					geomRef.m_pChar = pCharacterInstance;
					geomRef.m_pPhysEnt = (pSkelPose) ? pSkelPose->GetCharacterPhysics() : NULL;

					pParticleEmitter->SetSpawnParams(spawnParams,geomRef);
				}
				else
				{
					pParticleEmitter->SetEntity(pEntity, 0);
					pParticleEmitter->SetSpawnParams(spawnParams);
				}
			}
		}
	}
	return pParticleEmitter;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseEmitter
// Desc: Releases emitter
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::ReleaseEmitter()
{
	if(m_pParticleEmitter)
	{
		m_pParticleEmitter->Activate(false);
		SAFE_RELEASE(m_pParticleEmitter);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetActive
// Desc: Sets effect active
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::SetActive(bool isActive)
{
	FX_ASSERT_MESSAGE(s_cloakAwarenessGEData.isInitialised || (!isActive),"Cloak Awareness Game Effect: Trying to change active status without intialised data");

	if(s_cloakAwarenessGEData.isInitialised)
	{
		if(isActive)
		{
			if(IsFlagSet(GAME_EFFECT_ACTIVE) == false)
			{
				m_effectCountDownTimer = s_cloakAwarenessGEData.tierData[m_tierIndex].interferenceDuration;
				m_clonedEntityIsCloaked = false;
				ReleaseEmitter();
				m_pParticleEmitter = CreateEmitter(s_cloakAwarenessGEData.tierData[m_tierIndex].pEffect);
			}
		}
		else
		{
			if(IsFlagSet(GAME_EFFECT_ACTIVE))
			{
				ReleaseEmitter();
				if(m_hasClonedEntity)
				{
					gEnv->pEntitySystem->RemoveEntity(m_clonedEntityId);
					m_clonedEntityId = 0;
					gEnv->pEntitySystem->RemoveEntity(m_clonedWeaponEntityId);
					m_clonedWeaponEntityId = 0;
					m_hasClonedEntity = false;
				}
			}
		}

		CGameEffect::SetActive(isActive);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: HideClonedEntity
// Desc: Hides cloned entity
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::HideClonedEntity(bool hide)
{
	IEntity* pClonedEntity = GetClonedEntity();
	if(pClonedEntity)
	{
		pClonedEntity->Hide(hide);
	}

	IEntity* pWeaponEntity = GetClonedWeaponEntity();
	if(pWeaponEntity)
	{
		pWeaponEntity->Hide(hide);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetTier
// Desc: Sets effect tier
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::SetTier(uint32 tierIndex)
{
	m_tierIndex = (uint8)clamp_tpl<uint8>(tierIndex,0,s_cloakAwarenessGEData.tierData.size()-1);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: StartMainEffect
// Desc: Starts main cloack awareness effect
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::StartMainEffect(uint32 tierIndex)
{
	SetTier(tierIndex);
	if(IsFlagSet(GAME_EFFECT_ACTIVE) == false)
	{
		if(s_cloakAwarenessGEData.hasClonedEntity)
		{
			SpawnClonedEntity();
			SyncEntityPose();
			SpawnClonedWeaponEntity();
			m_hasClonedEntity = true;
		}
	}
	SetActive(true);
	m_effectCountDownTimer = s_cloakAwarenessGEData.tierData[m_tierIndex].startUpDuration;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ApplyInterference
// Desc: Applies interference effect
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::ApplyInterference(uint32 tierIndex)
{
	SetTier(tierIndex);
	SetActive(true);
	m_effectCountDownTimer = s_cloakAwarenessGEData.tierData[m_tierIndex].interferenceDuration;
	m_hasClonedEntity = false;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates effect
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::Update(float frameTime)
{
	CGameEffect::Update(frameTime);
	m_effectCountDownTimer -= frameTime;

	// Update particle emitters
	IEntity* pEntity = GetEntity();
	if(pEntity && m_pParticleEmitter)
	{
		IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);
		if(pActor)
		{
			IAnimatedCharacter* pAnimatedChar = pActor->GetAnimatedCharacter();
			if(pAnimatedChar)
			{
				QuatT animLoc = pAnimatedChar->GetAnimLocation();
				Matrix34 worldTM(animLoc);
				m_pParticleEmitter->SetMatrix(worldTM);
			}
		}
	}

	if(m_hasClonedEntity)
	{
		// Cloak cloned entity
		if((m_clonedEntityIsCloaked==false) && (m_effectCountDownTimer <= 0.0f))
		{
			CloakClonedEntity(true,true);
		}
	}

	// Kill effect when time is up
	if(m_effectCountDownTimer <= 0.0f)
	{
		SetActive(false);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetEntity
// Desc: Gets entity
//--------------------------------------------------------------------------------------------------
IEntity* CCloakAwarenessGameEffect::GetEntity() const
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	return pEntity;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetClonedEntity
// Desc: Gets cloned entity
//--------------------------------------------------------------------------------------------------
IEntity* CCloakAwarenessGameEffect::GetClonedEntity()
{
	IEntity* pClonedEntity = gEnv->pEntitySystem->GetEntity(m_clonedEntityId);

	if(gEnv->IsEditor() && (pClonedEntity==NULL) && (m_hasClonedEntity))
	{
		SpawnClonedEntity();
		CloakClonedEntity(false,false);
		pClonedEntity = gEnv->pEntitySystem->GetEntity(m_clonedEntityId);
	}

	return pClonedEntity;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetClonedWeaponEntity
// Desc: Gets cloned weapon entity
//--------------------------------------------------------------------------------------------------
IEntity* CCloakAwarenessGameEffect::GetClonedWeaponEntity()
{
	IEntity* pClonedWeaponEntity = gEnv->pEntitySystem->GetEntity(m_clonedWeaponEntityId);

	if(gEnv->IsEditor() && (pClonedWeaponEntity==NULL) && (m_hasClonedEntity))
	{
		SpawnClonedWeaponEntity();
		CloakClonedEntity(false,false);
		pClonedWeaponEntity = gEnv->pEntitySystem->GetEntity(m_clonedWeaponEntityId);
	}

	return pClonedWeaponEntity;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnClonedEntity
// Desc: Spawns cloned entity
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::SpawnClonedEntity()
{
	IEntity* pEntity = GetEntity();

	if(pEntity)
	{
		ICharacterInstance *pCharInst = pEntity->GetCharacter(0);

		if(pCharInst)
		{
			IEntityClass* pEntityClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Default");

			SEntitySpawnParams params;
			params.pClass = pEntityClass;
			params.sName = "CloakAwarenessClone";
			params.vPosition = pEntity->GetPos();
			params.qRotation = pEntity->GetRotation();
			params.nFlags |= (ENTITY_FLAG_NEVER_NETWORK_STATIC|ENTITY_FLAG_CLIENT_ONLY);

			IEntity* pCloneEntity = gEnv->pEntitySystem->SpawnEntity(params, true);
			FX_ASSERT_MESSAGE(pCloneEntity,"Cloak awareness game effect failed to spawn cloned entity");

			if(pCloneEntity)
			{
				m_clonedEntityId = pCloneEntity->GetId();

				pCloneEntity->LoadCharacter(0, pCharInst->GetFilePath());
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnClonedWeaponEntity
// Desc: Spawn cloned entity's weapon
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::SpawnClonedWeaponEntity()
{
	IEntity* pEntity = GetEntity();
	IEntity* pCloneEntity = GetClonedEntity();

	if(pEntity && pCloneEntity)
	{
		CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);

		if(pActor)
		{
			EntityId weaponId = pActor->GetCurrentItemId(false);
			IEntity* pWeaponEntity = gEnv->pEntitySystem->GetEntity(weaponId);
			if(pWeaponEntity)
			{
				IEntityClass* pEntityClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Default");

				SEntitySpawnParams entitySpawnParams;
				entitySpawnParams.sName = "CloakAwarenessWeapon";
				entitySpawnParams.pClass = pEntityClass;
				entitySpawnParams.nFlags |= (ENTITY_FLAG_NO_PROXIMITY|ENTITY_FLAG_NEVER_NETWORK_STATIC|ENTITY_FLAG_CLIENT_ONLY);
				entitySpawnParams.vPosition = pWeaponEntity->GetPos();
				entitySpawnParams.qRotation = pWeaponEntity->GetRotation();
					
				IEntity* pClonedWeapon = gEnv->pEntitySystem->SpawnEntity(entitySpawnParams);

				FX_ASSERT_MESSAGE(pClonedWeapon,"Cloak awareness game effect failed to spawn cloned entity weapon");

				if(pClonedWeapon)
				{
					m_clonedWeaponEntityId = pClonedWeapon->GetId();

					CItemSharedParams* pItemSharedParams = g_pGame->GetGameSharedParametersStorage()->GetItemSharedParameters(pWeaponEntity->GetClass()->GetName(), false);
					if(pItemSharedParams)
					{
						const SGeometryDef* pGeomDef = pItemSharedParams->GetGeometryForSlot(eIGS_ThirdPerson);
						if(pGeomDef)
						{
							pClonedWeapon->LoadCharacter(0, pGeomDef->modelPath.c_str());
						}
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SyncEntityPose
// Desc: Syncs entity pose
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::SyncEntityPose()
{
	IEntity* pEntity = GetEntity();
	IEntity* pCloneEntity = GetClonedEntity();

	if(pEntity != NULL && pCloneEntity != NULL)
	{
		// Sync position
		IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);
		QuatT entityQuatT;
		if(pActor != NULL)
		{
			IAnimatedCharacter* pAnimatedCharacter = pActor->GetAnimatedCharacter();
			if(pAnimatedCharacter != NULL)
			{
				entityQuatT = pAnimatedCharacter->GetAnimLocation();
				Matrix34 worldTM(entityQuatT);
				pCloneEntity->SetWorldTM(worldTM);
			}
		}

		// Sync pose
		ICharacterInstance* pClonedCharInst = pCloneEntity->GetCharacter(0);
		ICharacterInstance* pCharInst = pEntity->GetCharacter(0);
		if(pClonedCharInst != NULL && pCharInst != NULL)
		{
			pClonedCharInst->CopyPoseFrom(*pCharInst);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CloakClonedEntity
// Desc: Cloaks cloned entity
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::CloakClonedEntity(bool applyCloak,bool fade)
{
	if(m_clonedEntityIsCloaked != applyCloak)
	{
		m_clonedEntityIsCloaked = applyCloak;

		CloakEntity(GetClonedEntity(),applyCloak,fade);
		CloakEntity(GetClonedWeaponEntity(),applyCloak,fade);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CloakEntity
// Desc: Cloaks entity
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::CloakEntity(IEntity* pEntity,bool applyCloak,bool fade)
{
	if(pEntity)
	{
		IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
		if(pRenderProxy)
		{
			uint8 mask = pRenderProxy->GetMaterialLayersMask();
			if (applyCloak)
			{
				mask = mask|MTL_LAYER_CLOAK;
			}
			else
			{
				mask = mask&~MTL_LAYER_CLOAK;
			}
			pRenderProxy->SetMaterialLayersMask(mask);

			uint32 blend = pRenderProxy->GetMaterialLayersBlend();
			if (!fade)
			{
				blend = (blend & 0xffff00ff) | (applyCloak?0xff00 : 0x0000);
			}
			else
			{
				blend = (blend & 0xffff00ff) | (applyCloak?0x0000 : 0xff00);
			}
			pRenderProxy->SetMaterialLayersBlend(blend);
		}
	}
}//-------------------------------------------------------------------------------------------------

void CCloakAwarenessGameEffect::OnReused( const EntityId ownerId )
{
	SetActive(false);

	m_entityId = ownerId;
}

#if DEBUG_GAME_FX_SYSTEM
//--------------------------------------------------------------------------------------------------
// Name: DebugOnInputEvent
// Desc: Called when input events happen in debug builds
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::DebugOnInputEvent(int keyId)
{
	if(s_cloakAwarenessGEData.isInitialised)
	{
		static CCloakAwarenessGameEffect cloakAwarenessEffect;
		static uint32 tier = 0;
		if(cloakAwarenessEffect.IsFlagSet(GAME_EFFECT_INITIALISED)==false)
		{
			IActor* playerActor = gEnv->pGame->GetIGameFramework()->GetClientActor();

			if(playerActor)
			{
				SCloakAwarenssGameEffectParams cloakAwarenessInitParams;
				cloakAwarenessInitParams.autoRelease = true;
				cloakAwarenessInitParams.entityId = playerActor->GetEntityId();
				cloakAwarenessEffect.Initialise(&cloakAwarenessInitParams);
				cloakAwarenessEffect.SetFlag(GAME_EFFECT_DEBUG_EFFECT,true);
			}
		}

		// Read input
		switch(keyId)
		{
			case eKI_NP_1:
			{
				tier = 0;
				break;
			}
			case eKI_NP_2:
			{
				tier = 1;
				break;
			}
			case eKI_NP_3:
			{
				tier = 2;
				break;
			}
			case eKI_NP_4:
			{
				cloakAwarenessEffect.StartMainEffect(tier);
				break;
			}
			case eKI_NP_5:
			{
				cloakAwarenessEffect.ApplyInterference(tier);
				break;
			}
			case GAME_FX_INPUT_ReleaseDebugEffect:
			{
				cloakAwarenessEffect.Release();
				break;
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DebugDisplay
// Desc: Display when this effect is selected to debug through the game effects system
//--------------------------------------------------------------------------------------------------
void CCloakAwarenessGameEffect::DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep)
{
	ColorF textCol(1.0f,1.0f,0.0f,1.0f);
	Vec2 currentTextPos = textStartPos;

	if(s_cloakAwarenessGEData.isInitialised)
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Set tier 1: NumPad 1");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Set tier 2: NumPad 2");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Set tier 3: NumPad 3");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Start main effect: NumPad 4");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Apply interference: NumPad 5");
	}
	else
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Effect missing data");
	}
}//-------------------------------------------------------------------------------------------------

#endif