//==================================================================================================
// Name: CHologramGameEffect
// Desc: Hologram game effect - applies hologram effects to an entity
// Author: James Chilvers
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "HologramGameEffect.h"
#include "GeomQuery.h"
#include "Weapon.h"
#include "ICryAnimation.h"
#include "Actor.h"
#include "GameRules.h"
#include "TeamVisualizationManager.h"

REGISTER_EFFECT_DEBUG_DATA(CHologramGameEffect::DebugOnInputEvent,CHologramGameEffect::DebugDisplay,Hologram);
REGISTER_DATA_CALLBACKS(CHologramGameEffect::LoadStaticData,CHologramGameEffect::ReleaseStaticData,CHologramGameEffect::ReloadStaticData,HologramData);

const int	HOLOGRAM_MAX_TEAM_COUNT = 2;

//--------------------------------------------------------------------------------------------------
// Name: EHologramMaterial
// Desc: Enum for hologram materials
//--------------------------------------------------------------------------------------------------
enum EHologramMaterial
{
	eHologramMaterial_default = 0,
	eHologramMaterial_vertexDeform,
	eHologramMaterial_VertexDeformCloak,
	eMAX_HologramMaterials
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SHologramParticleEffectData
// Desc: Data used for hologram particle effects
//--------------------------------------------------------------------------------------------------
struct SHologramParticleEffectData
{
	SHologramParticleEffectData()
	{
		particleEffect = NULL;
		particleCount = 0;
		particleFrequency = 0.0f;
		shutdownParticleCount = 0;
	}

	IParticleEffect* particleEffect;
	int particleCount;
	float particleFrequency;
	int shutdownParticleCount;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SHologramMaterialData
// Desc: Data used for hologram materials
//--------------------------------------------------------------------------------------------------
struct SHologramMaterialData
{
	SHologramMaterialData()
	{
		minToggleTime = 0;
		maxToggleTime = 0;
	}

	CryFixedArray<IMaterial*,HOLOGRAM_MAX_TEAM_COUNT>	material;
	float minToggleTime;
	float maxToggleTime;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SHologramGameEffectData
// Desc: Data loaded from xml to control hologram game effect
//--------------------------------------------------------------------------------------------------
struct SHologramGameEffectData
{
	SHologramGameEffectData()
	{
		shutdownTime = 0.0f;
		startupInterferenceEndTime = 0.0f;
		interferenceTime = 0.0f;
		minHideToggleTime = 0.0f;
		maxHideToggleTime = 0.0f;
		hiddenTime = 0.0f;
		isInitialised = false;
	}

	PodArray<ItemString>	bodyAttachmentNameArray; 
	SHologramParticleEffectData refractionParticleData;
	SHologramParticleEffectData flashParticleData;
	SHologramParticleEffectData noiseParticleData;
	SHologramParticleEffectData starParticleData;
	CryFixedArray<SHologramMaterialData,eMAX_HologramMaterials>	materialData;
	float shutdownTime;
	float startupInterferenceEndTime;
	float interferenceTime;
	float minHideToggleTime;
	float maxHideToggleTime;
	float hiddenTime;
	bool isInitialised;
};
static SHologramGameEffectData s_hologramGEData;
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CHologramGameEffect
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CHologramGameEffect::CHologramGameEffect()
	: m_bIsReplay(false)
{
	m_entityId = 0;
	m_interferenceTimer = 0.0f;
	m_nextMaterialToggleTime = 0.0f;
	m_nextHideToggleTime = 0.0f;
	m_refractionParticleSpawnTimer = 0.0f;
	m_flashParticleSpawnTimer = 0.0f;
	m_noiseParticleSpawnTimer = 0.0f;
	m_starParticleSpawnTimer = 0.0f;
	m_shutdownTimer = 0.0f;
	m_isHidden = false;
	m_currentMaterialIndex = eHologramMaterial_default;
	m_currentState = eHologramGameEffectState_default;
	m_flashesParticleEmitter = NULL;
	m_refractionParticleEmitter = NULL;
	m_noiseParticleEmitter = NULL;
	m_starParticleEmitter = NULL;
	m_teamMaterialIndex = 0;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CHologramGameEffect
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CHologramGameEffect::~CHologramGameEffect()
{
	
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticData
// Desc: Loads static data for hologram
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::LoadStaticData(IItemParamsNode* rootNode)
{
	const IItemParamsNode* paramNode = rootNode->GetChild("Hologram");

	if(paramNode)
	{
		// Initialise array for materials
		for(size_t i = 0; i < s_hologramGEData.materialData.max_size(); i++)
		{
			s_hologramGEData.materialData.push_back(SHologramMaterialData());
		}

		ReadStaticMaterialData(paramNode->GetChild("defaultMaterial"),eHologramMaterial_default);
		ReadStaticMaterialData(paramNode->GetChild("vertexDeformMaterial"),eHologramMaterial_vertexDeform);
		ReadStaticMaterialData(paramNode->GetChild("vertexDeformCloakMaterial"),eHologramMaterial_VertexDeformCloak);

		// shutdownTime
		if(const IItemParamsNode* shutdownTimeNode = paramNode->GetChild("shutdownTime"))
		{
			shutdownTimeNode->GetAttribute("value",s_hologramGEData.shutdownTime);
			s_hologramGEData.shutdownTime = MAX(s_hologramGEData.shutdownTime,0.0001f); // Avoid division by 0 later in code
		}
		// startupInterferenceEndTime
		if(const IItemParamsNode* startupInterferenceEndTimeNode = paramNode->GetChild("startupInterferenceEndTime"))
		{
			startupInterferenceEndTimeNode->GetAttribute("value",s_hologramGEData.startupInterferenceEndTime);
		}
		// interferenceTime
		if(const IItemParamsNode* interferenceTimeNode = paramNode->GetChild("interferenceTime"))
		{
			interferenceTimeNode->GetAttribute("value",s_hologramGEData.interferenceTime);
		}
		// hideToggleTime
		if(const IItemParamsNode* hideToggleTimeNode = paramNode->GetChild("hideToggleTime"))
		{
			hideToggleTimeNode->GetAttribute("min",s_hologramGEData.minHideToggleTime);
			hideToggleTimeNode->GetAttribute("max",s_hologramGEData.maxHideToggleTime);
		}
		// hiddenTime
		if(const IItemParamsNode* hiddenTimeNode = paramNode->GetChild("hiddenTime"))
		{
			hiddenTimeNode->GetAttribute("value",s_hologramGEData.hiddenTime);
		}

		ReadStaticParticleEffectData(paramNode->GetChild("refractionParticleEffect"),&s_hologramGEData.refractionParticleData);
		ReadStaticParticleEffectData(paramNode->GetChild("noiseParticleEffect"),&s_hologramGEData.noiseParticleData);
		ReadStaticParticleEffectData(paramNode->GetChild("flashParticleEffect"),&s_hologramGEData.flashParticleData);
		ReadStaticParticleEffectData(paramNode->GetChild("starsParticleEffect"),&s_hologramGEData.starParticleData);

		ReadAttachmentNames(paramNode->GetChild("bodyAttachments"),&s_hologramGEData.bodyAttachmentNameArray);

		s_hologramGEData.isInitialised = true;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReadStaticMaterialData
// Desc: Reads static material data
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::ReadStaticMaterialData(const IItemParamsNode* paramNode,int materialIndex)
{
	if(paramNode)
	{
		SHologramMaterialData* materialData = &s_hologramGEData.materialData[materialIndex];

		paramNode->GetAttribute("minToggleTime",materialData->minToggleTime);
		paramNode->GetAttribute("maxToggleTime",materialData->maxToggleTime);

		const char* materialTeamRefName[HOLOGRAM_MAX_TEAM_COUNT] = { "nameMP","name" };

		for(uint32 i=0; i<HOLOGRAM_MAX_TEAM_COUNT; i++)
		{
			materialData->material.push_back(NULL);
			const char* materialName = paramNode->GetAttribute(materialTeamRefName[i]);
			if(materialName)
			{
				IMaterial* material = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial(materialName);
				materialData->material[i] = material;
				if(material)
				{
					material->AddRef();
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReadStaticParticleEffectData
// Desc: Reads static particle effect data
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::ReadStaticParticleEffectData(const IItemParamsNode* paramNode,SHologramParticleEffectData* particleEffectData)
{
	if(paramNode)
	{
		paramNode->GetAttribute("particleCount",particleEffectData->particleCount);
		paramNode->GetAttribute("particleFrequency",particleEffectData->particleFrequency);
		paramNode->GetAttribute("shutdownParticleCount",particleEffectData->shutdownParticleCount);

		const char* particleEffectName = paramNode->GetAttribute("name");
		particleEffectData->particleEffect = NULL;

		if(particleEffectName)
		{
			particleEffectData->particleEffect = gEnv->pParticleManager->FindEffect(particleEffectName);
			if(particleEffectData->particleEffect)
			{
				particleEffectData->particleEffect->AddRef();
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseStaticData
// Desc: Release static data loaded for hologram
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::ReleaseStaticData()
{
	if(s_hologramGEData.isInitialised)
	{
		for (size_t i = 0; i < s_hologramGEData.materialData.size(); i++)
		{
			for (size_t t = 0; t < HOLOGRAM_MAX_TEAM_COUNT; t++)
			{
				SAFE_RELEASE(s_hologramGEData.materialData[i].material[t]);
			}
		}
		SAFE_RELEASE(s_hologramGEData.flashParticleData.particleEffect);
		SAFE_RELEASE(s_hologramGEData.refractionParticleData.particleEffect);
		SAFE_RELEASE(s_hologramGEData.noiseParticleData.particleEffect);
		SAFE_RELEASE(s_hologramGEData.starParticleData.particleEffect);
		for (size_t i = 0; i < s_hologramGEData.bodyAttachmentNameArray.size(); ++i)
		{
			s_hologramGEData.bodyAttachmentNameArray[i].reset();
		}
		s_hologramGEData.bodyAttachmentNameArray.Free();

		for (int i = s_hologramGEData.materialData.max_size()-1; i >= 0; i--)
		{
			for (size_t j = 0; j < s_hologramGEData.materialData[i].material.max_size(); j++)
			{
				s_hologramGEData.materialData[i].material.pop_back();
			}
			s_hologramGEData.materialData.pop_back();
		}
		s_hologramGEData.isInitialised = false;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReloadStaticData
// Desc: Reloads static data
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::ReloadStaticData(IItemParamsNode* rootNode)
{
	ReleaseStaticData();
	LoadStaticData(rootNode);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Initialise
// Desc: Initializes game effect
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::Initialise(const SGameEffectParams* gameEffectParams)
{ 
	if(s_hologramGEData.isInitialised)
	{
		CGameEffect::Initialise(gameEffectParams);
		
		FX_ASSERT_MESSAGE(gameEffectParams,"No initialise params for hologram effect");

		if(gameEffectParams)
		{
			SHologramGameEffectParams* hologramGameEffectParams = (SHologramGameEffectParams*)gameEffectParams;

			FX_ASSERT_MESSAGE(hologramGameEffectParams->entityId != 0,"No entity passed for hologram effect");
			m_entityId = hologramGameEffectParams->entityId;
			m_bIsReplay = hologramGameEffectParams->replay;

			// Create particle emitters
			m_flashesParticleEmitter = CreateEmitter(s_hologramGEData.flashParticleData.particleEffect);
			m_refractionParticleEmitter = CreateEmitter(s_hologramGEData.refractionParticleData.particleEffect);
			m_noiseParticleEmitter = CreateEmitter(s_hologramGEData.noiseParticleData.particleEffect);
			m_starParticleEmitter = CreateEmitter(s_hologramGEData.starParticleData.particleEffect);

			HideKnife();
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetTeamNum
// Desc: Sets team number
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SetTeamNum(int teamNum)
{ 
	m_teamMaterialIndex = teamNum;
	if(m_teamMaterialIndex > 0) // In Instant action teamNum=0, in team games teamNum = 1 or 2
	{
		m_teamMaterialIndex--; // Change team number to be array index
	}
	Limit(m_teamMaterialIndex,0,HOLOGRAM_MAX_TEAM_COUNT-1);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetEntity
// Desc: Gets entity
//--------------------------------------------------------------------------------------------------
IEntity* CHologramGameEffect::GetEntity() const
{
	IEntity* entity = gEnv->pEntitySystem->GetEntity(m_entityId);
	FX_ASSERT_MESSAGE(entity || gEnv->pSystem->IsPaused(),"Hologram game effect missing entity");
	return entity;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CreateEmitter
// Desc: Creates a particle emitter for an effect passed in
//--------------------------------------------------------------------------------------------------
IParticleEmitter* CHologramGameEffect::CreateEmitter(IParticleEffect* particleEffect)
{
	IParticleEmitter* particleEmitter = NULL;
	if(particleEffect)
	{
		Matrix34 loc;
		loc.SetIdentity();
		particleEmitter = particleEffect->Spawn(false,loc);

		if(particleEmitter)
		{
			particleEmitter->AddRef();
		}
	}
	return particleEmitter;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Release
// Desc: Releases game effect
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::Release()
{
	CGameEffect::Release();
	
	SAFE_RELEASE(m_refractionParticleEmitter);
	SAFE_RELEASE(m_noiseParticleEmitter);
	SAFE_RELEASE(m_starParticleEmitter);
	SAFE_RELEASE(m_flashesParticleEmitter);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetInterferenceMaxTime
// Desc: Gets max time for interference
//--------------------------------------------------------------------------------------------------
float CHologramGameEffect::GetInterferenceMaxTime() const
{
	return s_hologramGEData.interferenceTime;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetShutdownMaxTime
// Desc: Gets max time for shutdown
//--------------------------------------------------------------------------------------------------
float CHologramGameEffect::GetShutdownMaxTime() const
{
	return s_hologramGEData.shutdownTime;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates effect
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::Update(float frameTime)
{
	CGameEffect::Update(frameTime);

	UpdateEmitterPositions(); // This needs to be done for new particles and previous ones that follow the emitter

	switch(m_currentState)
	{
		case eHologramGameEffectState_interference:
		{
			UpdateInterference(frameTime);
			break;
		}
		case eHologramGameEffectState_startup:
		{
			UpdateStartup(frameTime);
			break;
		}
		case eHologramGameEffectState_shutdown:
		{
			UpdateShutdown(frameTime);
			break;
		}
	}

#if DEBUG_GAME_FX_SYSTEM
	DrawDebugDisplay();
#endif
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateStartup
// Desc: Updates startup
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::UpdateStartup(float frameTime)
{
	m_shutdownTimer -= frameTime;

	if(m_shutdownTimer <= 0.0f)
	{
		m_shutdownTimer = 0.0f;
		m_currentState = eHologramGameEffectState_default;
		ApplyInterference(s_hologramGEData.startupInterferenceEndTime);
	}
	else
	{
		float maxHeight = 1.0f-(m_shutdownTimer/s_hologramGEData.shutdownTime);
		SpawnRefractionPartices(s_hologramGEData.refractionParticleData.shutdownParticleCount,frameTime,maxHeight,false);
		SpawnFlashPartices(s_hologramGEData.flashParticleData.shutdownParticleCount,frameTime,maxHeight,false);
		SpawnNoisePartices(s_hologramGEData.noiseParticleData.shutdownParticleCount,frameTime,maxHeight,false);
		SpawnStarParticles(s_hologramGEData.starParticleData.shutdownParticleCount,frameTime,maxHeight,maxHeight);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateShutdown
// Desc: Updates shutdown
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::UpdateShutdown(float frameTime)
{
	m_shutdownTimer -= frameTime;

	if(m_shutdownTimer <= 0.0f)
	{
		m_shutdownTimer = 0.0f;
		SetMaterial(eHologramMaterial_default);
		m_currentState = eHologramGameEffectState_default;
	}
	else
	{
		float maxHeight = m_shutdownTimer/s_hologramGEData.shutdownTime;
		SpawnRefractionPartices(s_hologramGEData.refractionParticleData.shutdownParticleCount,frameTime,maxHeight,false);
		SpawnFlashPartices(s_hologramGEData.flashParticleData.shutdownParticleCount,frameTime,maxHeight,false);
		SpawnNoisePartices(s_hologramGEData.noiseParticleData.shutdownParticleCount,frameTime,maxHeight,false);
		SpawnStarParticles(s_hologramGEData.starParticleData.shutdownParticleCount,frameTime,maxHeight,maxHeight);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateInterference
// Desc: Updates interference
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::UpdateInterference(float frameTime)
{
	if(m_currentState == eHologramGameEffectState_interference)
	{
		m_interferenceTimer -= frameTime;

		bool finishedInterference = (m_interferenceTimer < 0.0f);
		if(finishedInterference)
		{
			SetMaterial(eHologramMaterial_default);
			Hide(false);
			m_interferenceTimer = 0.0f;
			m_currentState = eHologramGameEffectState_default;
		}
		else
		{
			if(m_currentMaterialIndex != eHologramMaterial_default)
			{
				SpawnRefractionPartices(s_hologramGEData.refractionParticleData.particleCount,frameTime);
				SpawnFlashPartices(s_hologramGEData.flashParticleData.particleCount,frameTime);
				SpawnNoisePartices(s_hologramGEData.noiseParticleData.particleCount,frameTime);
				SpawnStarParticles(s_hologramGEData.starParticleData.particleCount,frameTime,0.0f,1.0f);
			}

			if(m_interferenceTimer <= m_nextMaterialToggleTime)
			{
				uint32 materialIndex = eHologramMaterial_default;
				if(m_currentMaterialIndex != eHologramMaterial_default)
				{
					// Randomize any material when the default material isn't set
					materialIndex = Random(eMAX_HologramMaterials);
				}
				else
				{
					// Force a new random material not to be the default one if its already set
					materialIndex = Random(eMAX_HologramMaterials-1)+1;
				}
				SetMaterial(materialIndex);
				CalcNextMaterialToggleTime();
			}
			if(m_interferenceTimer <= m_nextHideToggleTime)
			{
				Hide(!m_isHidden);
				CalcNextHideToggleTime();
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateEmitterPositions
// Desc: Updates emitter positions
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::UpdateEmitterPositions()
{
	IEntity* entity = GetEntity();
	if(entity)
	{
		if(m_flashesParticleEmitter)
		{
			m_flashesParticleEmitter->SetMatrix(entity->GetWorldTM());
		}
		if(m_refractionParticleEmitter)
		{
			m_refractionParticleEmitter->SetMatrix(entity->GetWorldTM());
		}
		if(m_noiseParticleEmitter)
		{
			m_noiseParticleEmitter->SetMatrix(entity->GetWorldTM());
		}
		if(m_starParticleEmitter)
		{
			m_starParticleEmitter->SetMatrix(entity->GetWorldTM());
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnFlashPartices
// Desc: Spawns flash particles
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SpawnFlashPartices(uint32 particleCount,float frameTime,float maxHeightScale,bool onSkeleton)
{
	if(particleCount > 0)
	{
		m_flashParticleSpawnTimer -= frameTime;
		if(m_flashParticleSpawnTimer <= 0.0f)
		{
			m_flashParticleSpawnTimer = s_hologramGEData.flashParticleData.particleFrequency;
			if(onSkeleton)
			{
				SpawnParticlesOnSkeleton(GetEntity(),m_flashesParticleEmitter,particleCount,maxHeightScale);
			}
			else
			{
				SpawnParticlesInSkeletonBB(particleCount,m_flashesParticleEmitter,0.0f,maxHeightScale);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnRefractionPartices
// Desc: Spawns refraction particles
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SpawnRefractionPartices(uint32 particleCount,float frameTime,float maxHeightScale,bool onSkeleton)
{
	if(particleCount > 0)
	{
		if(m_currentMaterialIndex != eHologramMaterial_VertexDeformCloak) // Refraction particles don't correctly sort with cloak
		{
			m_refractionParticleSpawnTimer -= frameTime;
			if(m_refractionParticleSpawnTimer <= 0.0f)
			{
				m_refractionParticleSpawnTimer = s_hologramGEData.refractionParticleData.particleFrequency;
				if(onSkeleton)
				{
					SpawnParticlesOnSkeleton(GetEntity(),m_refractionParticleEmitter,particleCount,maxHeightScale);
				}
				else
				{
					SpawnParticlesInSkeletonBB(particleCount,m_refractionParticleEmitter,0.0f,maxHeightScale);
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnNoisePartices
// Desc: Spawns noise particles 
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SpawnNoisePartices(uint32 particleCount,float frameTime,float maxHeightScale,bool onSkeleton)
{
	if(particleCount > 0)
	{
		m_noiseParticleSpawnTimer -= frameTime;
		if(m_noiseParticleSpawnTimer <= 0.0f)
		{
			m_noiseParticleSpawnTimer = s_hologramGEData.noiseParticleData.particleFrequency;
			if(onSkeleton)
			{
				SpawnParticlesOnSkeleton(GetEntity(),m_noiseParticleEmitter,particleCount,maxHeightScale);
			}
			else
			{
				SpawnParticlesInSkeletonBB(particleCount,m_noiseParticleEmitter,0.0f,maxHeightScale);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnStarParticles
// Desc: Spawns star particles
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SpawnStarParticles(uint32 particleCount,float frameTime,float minHeightScale,float maxHeightScale)
{
	if(particleCount > 0)
	{
		m_starParticleSpawnTimer -= frameTime;
		if(m_starParticleSpawnTimer <= 0.0f)
		{
			m_starParticleSpawnTimer = s_hologramGEData.starParticleData.particleFrequency;
			SpawnParticlesInSkeletonBB(particleCount,m_starParticleEmitter,minHeightScale,maxHeightScale);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnParticlesInSkeletonBB
// Desc: Spawns particles inside skeleton bounding box
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SpawnParticlesInSkeletonBB(uint32 numParticles,IParticleEmitter* pParticleEmitter,float minHeightScale,float maxHeightScale)
{
	IEntity* entity = GetEntity();

	if((entity) && (numParticles>0) && (pParticleEmitter))
	{
		AABB bbox;
		entity->GetLocalBounds(bbox);
		float bbHeight = bbox.max.z - bbox.min.z;
		float bbMinHeight = LERP(bbox.min.z,bbox.max.z,minHeightScale);
		float bbMaxHeight = LERP(bbox.min.z,bbox.max.z,maxHeightScale);

		while(numParticles > 0)
		{
			QuatTS loc(IDENTITY);
			loc.t.x = LERP(bbox.min.x,bbox.max.x,Random(1.0f));
			loc.t.y = LERP(bbox.min.y,bbox.max.y,Random(1.0f));
			loc.t.z = LERP(bbMinHeight,bbMaxHeight,Random(1.0f));

			loc.t = entity->GetWorldTM().TransformPoint(loc.t);

			pParticleEmitter->EmitParticle(NULL, NULL, &loc);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Hide
// Desc: Hides hologram
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::Hide(bool enableHide)
{
	IEntity* entity = GetEntity();

	if(entity && m_isHidden != enableHide)
	{
		m_isHidden = enableHide;
		HideEntity(entity,enableHide);
		HideWeapon(enableHide);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: HideWeapon
// Desc: Hides weapon
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::HideWeapon(bool enableHide)
{
	IEntity* entity = GetEntity();

	if(entity)
	{
		CActor* actor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entity->GetId());
		if(actor)
		{
			EntityId itemId = actor->GetCurrentItemId(false);
			CWeapon* weapon = actor->GetWeapon(itemId);

			if(weapon)
			{
				HideEntity(weapon->GetEntity(),enableHide);

				// Hide weapon accessories
				const CItem::TAccessoryArray& accessories = weapon->GetAccessories();
				const int numAccessories = accessories.size();
				
				for (int i = 0; i < numAccessories; i++)
				{
					if(IEntity* attachmentEntity = gEnv->pEntitySystem->GetEntity(accessories[i].accessoryId))
					{
						attachmentEntity->Hide(enableHide);
						HideEntityShadow(attachmentEntity,enableHide);
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: HideEntityShadow
// Desc: Hides entity shadow
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::HideEntityShadow(IEntity* entity,bool enableHide)
{
	if(entity)
	{
		uint32 flags = entity->GetFlags();
		flags = (enableHide) ? (flags&~ENTITY_FLAG_CASTSHADOW) : (flags|ENTITY_FLAG_CASTSHADOW);
		entity->SetFlags(flags);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: HideEntity
// Desc: Hides entity
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::HideEntity(IEntity* entity,bool enableHide)
{
	if(entity)
	{
		HideEntityShadow(entity,enableHide);
		IEntityRenderProxy* renderProxy = static_cast<IEntityRenderProxy*>(entity->GetProxy(ENTITY_PROXY_RENDER));
		if(renderProxy)
		{
			IRenderNode* renderNode = renderProxy->GetRenderNode();
			if(renderNode)
			{
				renderNode->SetRndFlags(ERF_HIDDEN,enableHide);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: HideKnife
// Desc: Hides knife
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::HideKnife()
{
	IEntity* entity = GetEntity();

	if(entity)
	{
		// Set material
		SEntitySlotInfo slotInfo;
		bool gotSlotInfo = entity->GetSlotInfo(0, slotInfo);
		if(gotSlotInfo && slotInfo.pCharacter)
		{
			IAttachmentManager* attachmentManager = slotInfo.pCharacter->GetIAttachmentManager();
			if(attachmentManager)
			{
				IAttachment* knifeAttachment = attachmentManager->GetInterfaceByName("knife");
				if(knifeAttachment)
				{
					IAttachmentObject* knifeObject = knifeAttachment->GetIAttachmentObject();
					if(knifeObject)
					{
						IStatObj* knifeStatObj = knifeObject->GetIStatObj();
						if(knifeStatObj)
						{
							knifeStatObj->SetMaterial(NULL);
						}
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetMaterial
// Desc: Sets material on the entity
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SetMaterial(uint32 materialIndex)
{
	m_currentMaterialIndex = materialIndex;
	
	IMaterial* material = s_hologramGEData.materialData[m_currentMaterialIndex].material[m_teamMaterialIndex];

	if(material)
	{
		SetCloak(false);

		if(materialIndex == eHologramMaterial_VertexDeformCloak)
		{
			SetMaterialOnEntity(material,m_entityId,&s_hologramGEData.bodyAttachmentNameArray);
		}
		else
		{
			CTeamVisualizationManager* pTeamVisManager = g_pGame->GetGameRules()->GetTeamVisualizationManager();
			if(pTeamVisManager)
			{
				pTeamVisManager->RefreshPlayerTeamMaterial(m_entityId);
			}
		}
	}
	else
	{
		SetCloak(true);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Startup
// Desc: Starts up hologram
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::Startup(float startPointScale)
{
	FX_ASSERT_MESSAGE(s_hologramGEData.isInitialised,"Hologram Game Effect: Trying to startup without intialised data");

	if(s_hologramGEData.isInitialised)
	{
		Limit(startPointScale,0.0f,1.0f);
		m_currentState = eHologramGameEffectState_startup;
		SetMaterial(eHologramMaterial_vertexDeform);
		Hide(true);
		m_shutdownTimer = LERP(s_hologramGEData.shutdownTime,0.0f,startPointScale);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Shutdown
// Desc: Shutdowns hologram
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::Shutdown(float startPointScale)
{
	FX_ASSERT_MESSAGE(s_hologramGEData.isInitialised,"Hologram Game Effect: Trying to shutdown without intialised data");

	if(s_hologramGEData.isInitialised)
	{
		Limit(startPointScale,0.0f,1.0f);
		m_currentState = eHologramGameEffectState_shutdown;
		SetMaterial(eHologramMaterial_vertexDeform);
		Hide(true);
		m_shutdownTimer = LERP(s_hologramGEData.shutdownTime,0.0f,startPointScale);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ApplyInterference
// Desc: Applies interference to hologram
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::ApplyInterference(float startPointScale)
{
	FX_ASSERT_MESSAGE(s_hologramGEData.isInitialised,"Hologram Game Effect: Trying to apply interference without intialised data");

	if(s_hologramGEData.isInitialised)
	{
		if((m_currentState == eHologramGameEffectState_default) || (m_currentState == eHologramGameEffectState_interference))
		{
			m_currentState = eHologramGameEffectState_interference;
			Limit(startPointScale,0.0f,1.0f);
			m_interferenceTimer = s_hologramGEData.interferenceTime * (1.0f - startPointScale);
			CalcNextMaterialToggleTime();
			
			// Hide straight away to show instantly that interference is being applied
			m_nextHideToggleTime = m_interferenceTimer;
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CalcNextMaterialToggleTime
// Desc: Calculates the time of the next material toggle
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::CalcNextMaterialToggleTime()
{
	float min = s_hologramGEData.materialData[m_currentMaterialIndex].minToggleTime;
	float max = s_hologramGEData.materialData[m_currentMaterialIndex].maxToggleTime;
	m_nextMaterialToggleTime = MAX(0.0f,m_interferenceTimer - Random(min,max));
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CalcNextHideToggleTime
// Desc: Calculates the time of the next visibility toggle
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::CalcNextHideToggleTime()
{
	if(m_isHidden)
	{
		m_nextHideToggleTime = MAX(0.0f,m_interferenceTimer-s_hologramGEData.hiddenTime);
	}
	else
	{
		m_nextHideToggleTime = MAX(0.0f,m_interferenceTimer - Random(s_hologramGEData.minHideToggleTime,s_hologramGEData.maxHideToggleTime));
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetCloak
// Desc: Sets cloak state of player
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::SetCloak(bool enableCloak)
{
	IEntity* pEntity = GetEntity();
	if(pEntity)
	{
		IEntityRenderProxy* pRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
		if (pRenderProxy)
		{
			uint8 mask = pRenderProxy->GetMaterialLayersMask();
			uint32 blend = pRenderProxy->GetMaterialLayersBlend();
			blend = (blend & 0xffff00ff) | (enableCloak?0xff00 : 0x0000);
			mask = (enableCloak) ? (mask|MTL_LAYER_CLOAK) : (mask&~MTL_LAYER_CLOAK);
			pRenderProxy->SetMaterialLayersMask(mask);
			pRenderProxy->SetMaterialLayersBlend(blend);
		}

		CActor* pActor = (CActor*)gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
		if(pActor)
		{
			EntityId itemId = pActor->GetCurrentItemId(false);
			CWeapon* pWeapon = pActor->GetWeapon(itemId);
			if(pWeapon)
			{
				pWeapon->CloakSync(false);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

#if DEBUG_GAME_FX_SYSTEM
//--------------------------------------------------------------------------------------------------
// Name: DrawDebugDisplay
// Desc: Draws debug display
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::DrawDebugDisplay()
{
	IEntity* entity = GetEntity();
	if(entity)
	{
		switch(GAME_FX_SYSTEM.GetDebugView())
		{
			case eGAME_FX_DEBUG_VIEW_BoundingBox:
			{
				// Draw bounding box
				if(entity)
				{
					AABB bbox;
					entity->GetWorldBounds(bbox);
					gEnv->pRenderer->GetIRenderAuxGeom()->DrawAABB(bbox,false,Col_White,eBBD_Faceted);
				}
				break;
			}
			case eGAME_FX_DEBUG_VIEW_Particles:
			{
				// Draw skeleton
				if(entity)
				{
					// Turn depth test off so will draw through character
					SAuxGeomRenderFlags renderFlags = gEnv->pRenderer->GetIRenderAuxGeom()->GetRenderFlags();
					renderFlags.SetDepthTestFlag(e_DepthTestOff);
					gEnv->pRenderer->GetIRenderAuxGeom()->SetRenderFlags(renderFlags);

					ColorB lineCol(255,255,255,255);

					ICharacterInstance* character = entity->GetCharacter(0);
					if(character)
					{
						ISkeletonPose* pose = character->GetISkeletonPose();
						IDefaultSkeleton& rIDefaultSkeleton = character->GetIDefaultSkeleton();
						if(pose)
						{
							IActor* actor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entity->GetId());
							if(actor)
							{
								QuatT animLoc = actor->GetAnimatedCharacter()->GetAnimLocation();
								Quat animRot = animLoc.q;
								animRot.Invert();
								const int numJoints = rIDefaultSkeleton.GetJointCount();

								for(int j=0; j<numJoints; j++)
								{
									int parentId = rIDefaultSkeleton.GetJointParentIDByID(j);
									if(parentId>0)
									{
										QuatT boneQuat = pose->GetAbsJointByID(j);
										QuatT parentBoneQuat= pose->GetAbsJointByID(parentId);

										// Apply rotation to bones
										boneQuat.t = boneQuat.t * animRot;
										parentBoneQuat.t = parentBoneQuat.t * animRot;

										// Apply position to bones
										boneQuat.t = boneQuat.t + animLoc.t;
										parentBoneQuat.t = parentBoneQuat.t + animLoc.t;

										gEnv->pRenderer->GetIRenderAuxGeom()->DrawLine(boneQuat.t,lineCol,parentBoneQuat.t,lineCol);
									}
								}
							}
						}
					}
				}
				break;
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DebugOnInputEvent
// Desc: Called when input events happen in debug builds
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::DebugOnInputEvent(int keyId)
{
	if(s_hologramGEData.isInitialised)
	{
		static CHologramGameEffect hologramEffect;
		if(hologramEffect.IsFlagSet(GAME_EFFECT_INITIALISED)==false)
		{
			IActor* playerActor = gEnv->pGame->GetIGameFramework()->GetClientActor();

			if(playerActor)
			{
				SHologramGameEffectParams hologramInitParams;
				hologramInitParams.entityId = playerActor->GetEntityId();
				hologramInitParams.autoRelease = true;
				hologramEffect.Initialise(&hologramInitParams);
				hologramEffect.SetFlag(GAME_EFFECT_DEBUG_EFFECT,true);

				CGameRules* gameRules = g_pGame->GetGameRules();
				if(gameRules)
				{
					int teamNum = gameRules->GetTeam(playerActor->GetEntityId());
					hologramEffect.SetTeamNum(teamNum);
				}

				hologramEffect.SetActive(true);
				hologramEffect.ApplyInterference(1.0f);
			}
		}

		// Read input
		switch(keyId)
		{
			case eKI_NP_1:
			{
				hologramEffect.Startup();
				break;
			}
			case eKI_NP_2:
			{
				hologramEffect.Shutdown();
				break;
			}
			case eKI_NP_3:
			{
				hologramEffect.ApplyInterference();
				break;
			}
			case eKI_NP_4:
			{
				CGameRules* gameRules = g_pGame->GetGameRules();
				IActor* playerActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
				if(gameRules != NULL && playerActor != NULL)
				{
					int teamNum = gameRules->GetTeam(playerActor->GetEntityId());
					hologramEffect.SetTeamNum(teamNum);
				}
				break;
			}
			case eKI_NP_5:
			{
				static bool cloakToggle = true;
				hologramEffect.SetCloak(cloakToggle);
				cloakToggle = !cloakToggle;
				break;
			}
			case GAME_FX_INPUT_ReloadEffectData:
			case GAME_FX_INPUT_ReleaseDebugEffect:
			{
				hologramEffect.Release();
				break;
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DebugDisplay
// Desc: Display when this effect is selected to debug through the game effects system
//--------------------------------------------------------------------------------------------------
void CHologramGameEffect::DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep)
{
	ColorF textCol(1.0f,1.0f,0.0f,1.0f);
	Vec2 currentTextPos = textStartPos;

	if(s_hologramGEData.isInitialised)
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Startup: NumPad 1");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Shutdown: NumPad 2");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Apply interference: NumPad 3");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Update team: NumPad 4");
	}
	else
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Effect failed to load data");
	}
}//-------------------------------------------------------------------------------------------------
#endif