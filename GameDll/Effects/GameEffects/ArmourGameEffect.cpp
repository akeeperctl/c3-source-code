//==================================================================================================
// Name: CArmourGameEffect
// Desc: Armour visual effects
// Author: James Chilvers
//==================================================================================================

// Includes
#include "StdAfx.h"
#include "ArmourGameEffect.h"
#include "ItemParams.h"
#include "ICryAnimation.h"
#include "Actor.h"
#include <CryProfileMarker.h>

REGISTER_EFFECT_DEBUG_DATA(CArmourGameEffect::DebugOnInputEvent,CArmourGameEffect::DebugDisplay,Armour);
REGISTER_DATA_CALLBACKS(CArmourGameEffect::LoadStaticData,CArmourGameEffect::ReleaseStaticData,CArmourGameEffect::ReloadStaticData,ArmourData);
REGISTER_GAME_CALLBACKS(CArmourGameEffect::EnteredGame,ArmourGame);

// Soft-coding: 
IMPLEMENT_TYPE(CArmourGameEffect); // Provides the factory creation and access to reflection

//--------------------------------------------------------------------------------------------------
// Desc: Static data
//--------------------------------------------------------------------------------------------------
const char* ARMOUR_GAME_EFFECT_NAME = "Armour";
const uint	BONE_NAME_MAX_LENGTH = 32;

#if DEBUG_GAME_FX_SYSTEM
	static int	s_debugBoneIndex = 0;
	const char* s_debugBoneName = NULL;
#endif
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SArmourGameEffectBoneData
// Desc: Bone data
//--------------------------------------------------------------------------------------------------
struct SArmourGameEffectBoneData
{
	SArmourGameEffectBoneData()
	{
		jointId = 0;
	}

	string jointName;
	int16 jointId;
};//------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SArmourGameEffectData
// Desc: Data loaded from xml to control armour game effect
//--------------------------------------------------------------------------------------------------
struct SArmourGameEffectData
{
	SArmourGameEffectData()
	{
		lightColor.Set(0.0f,0.0f,0.0f);
		pulseSpeed = 0.0f;
		pulseStrengthScale = 0.0f;
		pulseMinFalloffScale = 0.0f;
		randDirStrength = 0.0f;
		randDirStrengthPow = 0.0f;
		randDirStrengthMin = 0.0f;
		entityVelStrength = 0.0f;
		lightRadius = 0.0f;
		lightSpecular = 0.0f;
		falloffStartDist = 0.0f;
		pSmashParticleEffect = NULL;
		pEnemySmashParticleEffect = NULL;
		pRefractionParticleEffect = NULL;
		pulseSoundFpID = INVALID_AUDIOSIGNAL_ID;
		pulseSound3pID = INVALID_AUDIOSIGNAL_ID;
		shatterSoundFpID = INVALID_AUDIOSIGNAL_ID;
		shatterSound3pID = INVALID_AUDIOSIGNAL_ID;
		isInitialised = false;
	}


	DynArray<SArmourGameEffectBoneData>			boneArray;
	PodArray<uint8>													boneLookupArray;
	PodArray<int>														particleCountArray;
	Vec3																		lightColor;
	TAudioSignalID													pulseSoundFpID;
	TAudioSignalID													pulseSound3pID;
	TAudioSignalID													shatterSoundFpID;
	TAudioSignalID													shatterSound3pID;
	IParticleEffect*												pSmashParticleEffect;
	IParticleEffect*												pEnemySmashParticleEffect;
	IParticleEffect*												pRefractionParticleEffect;
	float																		pulseSpeed;
	float																		pulseStrengthScale;
	float																		pulseMinFalloffScale;
	float																		randDirStrength;
	float																		randDirStrengthPow;
	float																		randDirStrengthMin;
	float																		entityVelStrength;
	float																		lightRadius;
	float																		lightSpecular;
	float																		falloffStartDist;
	bool																		isInitialised;
};
static SArmourGameEffectData s_armourGEData;
//--------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CArmourGameEffect
// Desc: Constructor
//--------------------------------------------------------------------------------------------------
CArmourGameEffect::CArmourGameEffect()
{
	m_entityId = 0;
	m_pulseAge = 0.0f;
	m_minPulseStrength = 0.0f;
	m_falloffScale = 1.0f;
	m_bSpawnParticleEffect = false;
	m_pRefractionParticleEmitter = NULL;
	m_pLightSource = NULL;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ~CArmourGameEffect
// Desc: Destructor
//--------------------------------------------------------------------------------------------------
CArmourGameEffect::~CArmourGameEffect()
{
	
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadStaticData
// Desc: Loads static data for armour game effect
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::LoadStaticData(IItemParamsNode* pRootNode)
{
	const IItemParamsNode* paramNode = pRootNode->GetChild("Armour");

	if(paramNode)
	{
		const IItemParamsNode* pPulseXmlNode = paramNode->GetChild("pulse");
		if(pPulseXmlNode)
		{
			pPulseXmlNode->GetAttribute("speed",s_armourGEData.pulseSpeed);
			pPulseXmlNode->GetAttribute("strengthScale",s_armourGEData.pulseStrengthScale);
			pPulseXmlNode->GetAttribute("minFalloffScale",s_armourGEData.pulseMinFalloffScale);
			s_armourGEData.pulseMinFalloffScale = clamp_tpl<float>(s_armourGEData.pulseMinFalloffScale,0.0f,1.0f);
		}

		const IItemParamsNode* pShatterXmlNode = paramNode->GetChild("shatter");
		if(pShatterXmlNode)
		{
			pShatterXmlNode->GetAttribute("randDirStrength",s_armourGEData.randDirStrength);
			pShatterXmlNode->GetAttribute("randDirStrengthPow",s_armourGEData.randDirStrengthPow);
			pShatterXmlNode->GetAttribute("randDirStrengthMin",s_armourGEData.randDirStrengthMin);
			pShatterXmlNode->GetAttribute("entityVelStrength",s_armourGEData.entityVelStrength);
			s_armourGEData.pSmashParticleEffect = LoadParticleEffect(pShatterXmlNode->GetAttribute("particleEffect"));
			s_armourGEData.pEnemySmashParticleEffect = LoadParticleEffect(pShatterXmlNode->GetAttribute("enemyParticleEffect"));
			s_armourGEData.pRefractionParticleEffect = LoadParticleEffect(pShatterXmlNode->GetAttribute("refractionParticleEffect"));
			LoadSkeletonData(pShatterXmlNode->GetChild("skeleton"));

			// read particle counts for emitters
			const IItemParamsNode* pParticleCountXmlNode = pShatterXmlNode->GetChild("particleCount");
			if(pParticleCountXmlNode)
			{
				const int particleFXCount = pParticleCountXmlNode->GetChildCount();
				s_armourGEData.particleCountArray.resize(particleFXCount);
				for(int i=0; i<particleFXCount; i++)
				{
					const IItemParamsNode* pCountXmlNode = pParticleCountXmlNode->GetChild(i);
					if(pCountXmlNode)
					{
						int particleCount = 0;
						pCountXmlNode->GetAttribute("value",particleCount);
						s_armourGEData.particleCountArray[i] = particleCount;
					}
				}
			}
		}

		const IItemParamsNode* pLightXmlNode = paramNode->GetChild("light");
		if(pLightXmlNode)
		{
			pLightXmlNode->GetAttribute("radius",s_armourGEData.lightRadius);
			pLightXmlNode->GetAttribute("specular",s_armourGEData.lightSpecular);
			pLightXmlNode->GetAttribute("color",s_armourGEData.lightColor);
		}

		if(g_pGame)
		{
			CGameAudio* pGameAudio = g_pGame->GetGameAudio();
			if(pGameAudio)
			{
				const IItemParamsNode* pSoundFXXmlNode = paramNode->GetChild("soundFX");
				if(pSoundFXXmlNode)
				{
					s_armourGEData.shatterSoundFpID = pGameAudio->GetSignalID(pSoundFXXmlNode->GetAttribute("shatterFP"));
					s_armourGEData.shatterSound3pID = pGameAudio->GetSignalID(pSoundFXXmlNode->GetAttribute("shatter3P"));
					s_armourGEData.pulseSoundFpID = pGameAudio->GetSignalID(pSoundFXXmlNode->GetAttribute("pulseFP"));
					s_armourGEData.pulseSound3pID = pGameAudio->GetSignalID(pSoundFXXmlNode->GetAttribute("pulse3P"));
				}
			}
		}

		const IItemParamsNode* pFalloffXmlNode = paramNode->GetChild("falloff");
		if(pFalloffXmlNode)
		{
			pFalloffXmlNode->GetAttribute("falloffStartDist",s_armourGEData.falloffStartDist);
			s_armourGEData.falloffStartDist = max(s_armourGEData.falloffStartDist,0.001f); // avoid div by 0
		}

		s_armourGEData.isInitialised = true;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReloadStaticData
// Desc: Reloads static data
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::ReloadStaticData(IItemParamsNode* pRootNode)
{
	ReleaseStaticData();
	LoadStaticData(pRootNode);
	EnteredGame();
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseStaticData
// Desc: Releases static data
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::ReleaseStaticData()
{
	if(s_armourGEData.isInitialised)
	{
		SAFE_RELEASE( s_armourGEData.pSmashParticleEffect );
		SAFE_RELEASE( s_armourGEData.pEnemySmashParticleEffect );
		SAFE_RELEASE( s_armourGEData.pRefractionParticleEffect );
		stl::free_container(s_armourGEData.boneArray);
		s_armourGEData.boneLookupArray.Free();
		s_armourGEData.particleCountArray.Free();
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: LoadSkeletonData
// Desc: Loads skeleton data
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::LoadSkeletonData(const IItemParamsNode* pSkeletonNode)
{
	if(pSkeletonNode)
	{
		const int jointCount = pSkeletonNode->GetChildCount();

		s_armourGEData.boneArray.resize(jointCount);

		for(int i=0; i<jointCount; i++)
		{
			const IItemParamsNode* pJointNode = pSkeletonNode->GetChild(i);
			if(pJointNode)
			{
				const char* pJointName = pJointNode->GetAttribute("name");
				s_armourGEData.boneArray[i].jointName = pJointName;
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: EnteredGame
// Desc: Entered game
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::EnteredGame()
{
	// Get bone data using the client skeleton now that it has spawned into game
	IActor* pActor = gEnv->pGame->GetIGameFramework()->GetClientActor();
	if(pActor)
	{
		IEntity* pEntity = pActor->GetEntity();
		if(pEntity)
		{
			ICharacterInstance* pCharacter = pEntity->GetCharacter(0);
			if(pCharacter)
			{
				ISkeletonPose* pPose = pCharacter->GetISkeletonPose();
				IDefaultSkeleton& rIDefaultSkeleton = pCharacter->GetIDefaultSkeleton();
				if(pPose)
				{
					const float minBoneSize = 0.01f;
					const uint boneCount = s_armourGEData.boneArray.size();
					uint randLookupTableSize = 0;
					PodArray<uint8> randTableEntryCountArray;
					randTableEntryCountArray.resize(boneCount);
					
					for(uint i=0; i<boneCount; i++)
					{
						SArmourGameEffectBoneData* pBoneData = &s_armourGEData.boneArray[i];
						if(pBoneData)
						{
							// Get joint Id
							const char* pJointName = pBoneData->jointName.c_str();
							int16 jointId = rIDefaultSkeleton.GetJointIDByName(pJointName);
							pBoneData->jointId = jointId;

							// Get bone length
							int16 parentJointId = rIDefaultSkeleton.GetJointParentIDByID(jointId);
							QuatT jointQuat = pPose->GetAbsJointByID(jointId);
							QuatT parentJointQuat= pPose->GetAbsJointByID(parentJointId);
							
							const float boneLength = (parentJointQuat.t - jointQuat.t).GetLength();

							uint8 randTableEntryCount = (uint8)(boneLength / minBoneSize);
							randTableEntryCountArray[i] = randTableEntryCount;
							randLookupTableSize += randTableEntryCount;
						}
					}

					// Iterate loop again, this time using the total bone length to calculate the rand lookup table
					s_armourGEData.boneLookupArray.resize(randLookupTableSize);
					uint currentTableEntry = 0;
					for(uint i=0; i<boneCount; i++)
					{
						const uint8 currentEntryCount = randTableEntryCountArray[i];
						const uint currentEndTableEntry = currentTableEntry+currentEntryCount;
						for(uint e=currentTableEntry; e<currentEndTableEntry; e++)
						{
							s_armourGEData.boneLookupArray[e] = i;
						}
						currentTableEntry += currentEntryCount;
					}

					randTableEntryCountArray.Free();
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Initialise
// Desc: Initializes game effect
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::Initialise(const SGameEffectParams* pGameEffectParams)
{
	const SArmourGameEffectParams* pArmourGameEffectParams = static_cast<const SArmourGameEffectParams*>(pGameEffectParams);
	if(pArmourGameEffectParams)
	{
		CGameEffect::Initialise(pGameEffectParams);

		m_entityId = pArmourGameEffectParams->entityId;

		CreateLightSource();

		m_pulseSoundFP.SetSignal(s_armourGEData.pulseSoundFpID);
		m_pulseSound3P.SetSignal(s_armourGEData.pulseSound3pID);
		m_shatterSoundFP.SetSignal(s_armourGEData.shatterSoundFpID);
		m_shatterSound3P.SetSignal(s_armourGEData.shatterSound3pID);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Release
// Desc: Releases game effect
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::Release()
{
	SetActive(false);
	ReleaseLightSource();

	CGameEffect::Release();
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetName
// Desc: Gets effect's name
//--------------------------------------------------------------------------------------------------
const char* CArmourGameEffect::GetName() const 
{ 
	return ARMOUR_GAME_EFFECT_NAME; 
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: Update
// Desc: Updates game effect
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::Update(float frameTime)
{
	if (s_armourGEData.boneLookupArray.Size() == 0)
	{
		return;
	}

	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);

	if(pEntity)
	{
		UpdateEffectFalloffValue(pEntity);
		UpdateParticleEmitters(pEntity);

		float prevPulseAge = m_pulseAge;
		m_pulseAge += (frameTime * s_armourGEData.pulseSpeed);

		if(m_bSpawnParticleEffect)
		{
			if((prevPulseAge<0.5f) && (m_pulseAge>=0.5f))
			{
				// Spawn particle effect at peak of pulse
				SpawnDrainedParticleEffect(pEntity);
				m_bSpawnParticleEffect = false;
			}
		}

		if(m_pulseAge>0.5f)
		{
			m_minPulseStrength = 0.0f; // Fading out so min pulse doesn't matter anymore

			// If pulse has finished...
			if(m_pulseAge > 1.0f)
			{
				m_pulseAge = 1.0f;

				if(m_pRefractionParticleEmitter)
				{
					if(m_pRefractionParticleEmitter->IsAlive() == false)
					{
						// Pulse and emitter have finished so turn off effect
						SAFE_RELEASE(m_pRefractionParticleEmitter);
						m_pulseAge = 0.0f;
						SetActive(false);
					}
				}
				else
				{
					// Pulse has finished and there's no emitter so just turn off effect
					m_pulseAge = 0.0f;
					SetActive(false);
				}
			}
		}

		const float pulseStrength = GetPulseStrength();
		const float characterPulseStrength = pulseStrength * s_armourGEData.pulseStrengthScale;
		SetHitPulse(pEntity,characterPulseStrength);

		UpdateLightSource(pulseStrength,pEntity);
	}
	else
	{
		m_pLightSource->SetRndFlags(ERF_HIDDEN,true);
		SAFE_RELEASE(m_pRefractionParticleEmitter);
		m_pulseAge = 0.0f;
		SetActive(false);
	}

	// Debug draw skeleton
#if DEBUG_GAME_FX_SYSTEM
	switch(GAME_FX_SYSTEM.GetDebugView())
	{
		case eGAME_FX_DEBUG_VIEW_BoundingBox:
		{
			SetActive(true);
			DebugDrawSkeleton();
			break;
		}
	}	
#endif
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: CreateLightSource
// Desc: Creates light source
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::CreateLightSource()
{
	if(m_pLightSource == NULL)
	{
		m_pLightSource = gEnv->p3DEngine->CreateLightSource();
		if(m_pLightSource)
		{
			m_pLightSource->SetRndFlags(ERF_HIDDEN,true);

			IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
			const bool bForceLightUpdate = true;
			const float initialLightStrengthScale = 0.0f;
			UpdateLightSource(initialLightStrengthScale,pEntity,bForceLightUpdate); // Light source must be valid before registering
			gEnv->p3DEngine->RegisterEntity(m_pLightSource);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ReleaseLightSource
// Desc: Releases light source
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::ReleaseLightSource()
{
	if(m_pLightSource)
	{
		gEnv->p3DEngine->UnRegisterEntityDirect(m_pLightSource);
		gEnv->p3DEngine->DeleteLightSource(m_pLightSource);
		m_pLightSource = NULL;
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateLightSource
// Desc: Updates light source
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::UpdateLightSource(float lightStrength,IEntity* pEntity,bool bForceUpdate)
{
	if(m_pLightSource)
	{
		const bool bLightIsVisible = (lightStrength > 0.0f) ? true : false;
		if(bLightIsVisible || bForceUpdate)
		{
			if(bLightIsVisible)
			{
				m_pLightSource->SetRndFlags(ERF_HIDDEN,false);
			}

			ColorF lightColor = s_armourGEData.lightColor * lightStrength;

			CDLight lightParams;
			lightParams.SetLightColor(lightColor);
			lightParams.SetSpecularMult(s_armourGEData.lightSpecular);

			lightParams.m_fRadius = s_armourGEData.lightRadius;
			lightParams.m_Flags |= DLF_POINT;
			lightParams.m_sName = "Armour Drain Light";

			m_pLightSource->SetLightProperties(lightParams);

			const bool bAddOffsetTowardsCamera=false;
			Matrix34 worldMatrix;
			GetEmitterWorldTM(pEntity,worldMatrix,bAddOffsetTowardsCamera);
			m_pLightSource->SetMatrix(worldMatrix);
		}
		else
		{
			m_pLightSource->SetRndFlags(ERF_HIDDEN,true);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ApplyHit
// Desc: Applies hit to armour effect
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::ApplyHit(bool bPlaySound)
{
	if(m_pulseAge > 0.0f)
	{
		m_minPulseStrength = GetPulseStrength(); // Store current pulse value so doesn't "pop" out
	}
	m_pulseAge = 0.0f;

	// Play sound
	if(bPlaySound)
	{
		const bool bIs3rdPerson = IsEntity3rdPerson(m_entityId);
		CAudioSignalPlayer& pulseSound = bIs3rdPerson ? m_pulseSound3P : m_pulseSoundFP;
		pulseSound.Play(m_entityId);
	}

	SetActive(true);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetPulseStrength
// Desc: Gets pulse strength
//--------------------------------------------------------------------------------------------------
float	CArmourGameEffect::GetPulseStrength() const
{
	return max(sin_tpl(m_pulseAge*gf_PI),m_minPulseStrength);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateEffectFalloffValue
// Desc: Updates effect falloff value
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::UpdateEffectFalloffValue(IEntity* pEntity)
{
	if(pEntity)
	{
		// Add fall-off to effect when close to camera
		const CCamera& camera = gEnv->p3DEngine->GetRenderingCamera();
		const Vec3 cameraPos = camera.GetPosition();
		const Vec3 entityPos = pEntity->GetPos();

		const float entityDistFromCameraSq = (cameraPos - entityPos).GetLengthSquared();
		const float falloffStartDistSq = s_armourGEData.falloffStartDist * s_armourGEData.falloffStartDist;

		if(entityDistFromCameraSq < falloffStartDistSq)
		{
			const float entityDistFromCamera = sqrt_tpl(entityDistFromCameraSq);
			m_falloffScale = entityDistFromCamera / s_armourGEData.falloffStartDist;
		}
		else
		{
			m_falloffScale = 1.0f;
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SetHitPulse
// Desc: Sets hit pulse value
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::SetHitPulse(IEntity* pEntity,float newHitPulse)
{
	if(pEntity)
	{
		IEntityRenderProxy* pOwnerRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
		if(pOwnerRenderProxy)
		{
			// Apply falloff to pulse
			newHitPulse =  clamp_tpl(newHitPulse,0.0f,1.0f);
			newHitPulse *= LERP(s_armourGEData.pulseMinFalloffScale,1.0f,m_falloffScale);

			// Add hit pulse to "Z" channel of layer params
			uint32 currentEffectLayerParams = pOwnerRenderProxy->GetEffectLayerParams();
			const float conversionScale = (1.0f / 255.0f);

			Vec4 layerParams;
			layerParams.x = float((currentEffectLayerParams&0xff000000)>>24) * conversionScale;
			layerParams.y = float((currentEffectLayerParams&0x00ff0000)>>16 ) * conversionScale;
			layerParams.z = newHitPulse;
			layerParams.w = float((currentEffectLayerParams&0x000000ff) ) * conversionScale;

			pOwnerRenderProxy->SetEffectLayerParams(layerParams);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: ApplyArmourDrained
// Desc: Applies armour drained effect
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::ApplyArmourDrained()
{
	m_bSpawnParticleEffect = true;

	const bool bPlayPulseSound = false;
	ApplyHit(bPlayPulseSound);

	// Play sound
	const bool bIs3rdPerson = IsEntity3rdPerson(m_entityId);
	CAudioSignalPlayer& shatterSound = bIs3rdPerson ? m_shatterSound3P : m_shatterSoundFP;
	shatterSound.Play(m_entityId);
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnDrainedParticleEffect
// Desc: Spawn drained particle effect
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::SpawnDrainedParticleEffect(IEntity* pEntity)
{
	if(pEntity)
	{
		const bool bIndependent = false;
		
		// Spawn smash
		IParticleEffect* pSmashParticleEffect = GetSmashParticleEffect(pEntity);
		if(pSmashParticleEffect)
		{
			// Get entity velocity
			Vec3 entityVel(0.0f,0.0f,1.0f);
			IPhysicalEntity* pPhysicalEntity = pEntity->GetPhysics();
			if(pPhysicalEntity && (pPhysicalEntity->GetType() == PE_LIVING))
			{
				pe_status_living physicsParams;
				pPhysicalEntity->GetStatus(&physicsParams);
				entityVel = physicsParams.vel * s_armourGEData.entityVelStrength;
			}

			// Spawn particles
			const int particleEffectCount = pSmashParticleEffect->GetChildCount();
			for(int i=0; i<particleEffectCount; i++)
			{
				IParticleEmitter* pParticleEmitter = NULL;
				IParticleEffect* pChildParticleEffect = pSmashParticleEffect->GetChild(i);
				if(pChildParticleEffect &&(pParticleEmitter=pChildParticleEffect->Spawn(bIndependent, IParticleEffect::ParticleLoc(pEntity->GetWorldPos()))))
				{
					const int particleCount = s_armourGEData.particleCountArray[i];

					// Spawn particles
					GAME_FX_PROFILE_BEGIN(ArmourShatterParticles);
					SpawnParticlesOnBones(pEntity,pParticleEmitter,particleCount,entityVel,s_armourGEData.randDirStrength);
					GAME_FX_PROFILE_END(ArmourShatterParticles);
				}
			}
		}

		// Spawn Refraction
		if(s_armourGEData.pRefractionParticleEffect)
		{
			Matrix34 emitterWorldTM;
			GetEmitterWorldTM(pEntity,emitterWorldTM);

			m_pRefractionParticleEmitter = s_armourGEData.pRefractionParticleEffect->Spawn(bIndependent,emitterWorldTM);
			if(m_pRefractionParticleEmitter)
			{
				m_pRefractionParticleEmitter->AddRef();
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetSmashParticleEffect
// Desc: Gets smash particle effect
//--------------------------------------------------------------------------------------------------
IParticleEffect* CArmourGameEffect::GetSmashParticleEffect(IEntity* pEntity) const
{
	IParticleEffect* pParticleEffect = s_armourGEData.pSmashParticleEffect; // SP always use friendly particle effect
	if(gEnv->bMultiplayer)
	{
		if(g_pGame && pEntity)
		{
			if(CGameRules* pGameRules = g_pGame->GetGameRules())
			{
				const CGameRules::eThreatRating threat = pGameRules->GetThreatRating(g_pGame->GetClientActorId(), pEntity->GetId());
				pParticleEffect = (threat==CGameRules::eFriendly) ? s_armourGEData.pSmashParticleEffect : s_armourGEData.pEnemySmashParticleEffect;
			}
		}
	}
	return pParticleEffect;
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: UpdateParticleEmitters
// Desc: Updates particle emitters
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::UpdateParticleEmitters(IEntity* pEntity)
{		
	if(pEntity)
	{
		Matrix34 emitterWorldTM;
		GetEmitterWorldTM(pEntity,emitterWorldTM);

		if(m_pRefractionParticleEmitter)
		{
			m_pRefractionParticleEmitter->SetMatrix(emitterWorldTM);
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: GetEmitterWorldTM
// Desc: Gets emitter world TM
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::GetEmitterWorldTM(IEntity* pEntity, Matrix34& worldTM,bool bAddOffsetTowardsCamera) const
{
	worldTM.SetIdentity();

	if(pEntity)
	{
		Vec3 emitterPos(0.0f,0.0f,0.0f);

		AABB bbox;
		pEntity->GetLocalBounds(bbox);

		emitterPos = bbox.GetCenter();

		// Convert to World Space
		emitterPos = pEntity->GetWorldTM().TransformPoint(emitterPos);

		// Add offset towards camera so particles will spawn in-front of character
		if(bAddOffsetTowardsCamera)
		{
			Vec3 dirToCamera = -(emitterPos - gEnv->pRenderer->GetCamera().GetPosition()).GetNormalized();
			emitterPos += dirToCamera * bbox.GetRadius();
		}

		worldTM.AddTranslation(emitterPos);
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: SpawnParticlesOnBones
// Desc: Spawns particles on bones
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::SpawnParticlesOnBones(IEntity* pEntity, IParticleEmitter* pParticleEmitter, uint numParticles,const Vec3& entityVel,float randDirStrength) const
{
	if((pEntity) && (numParticles>0) && (pParticleEmitter))
	{
		ICharacterInstance* pCharacter = pEntity->GetCharacter(0);
		if(pCharacter)
		{
			ISkeletonPose* pPose = pCharacter->GetISkeletonPose();
			IDefaultSkeleton& rIDefaultSkeleton = pCharacter->GetIDefaultSkeleton();
			if(pPose)
			{
				Vec3 animPos;
				Quat animRot;

				IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
				if(pActor) // First try to get animation data
				{
					QuatT animLoc = pActor->GetAnimatedCharacter()->GetAnimLocation();
					animPos = animLoc.t;
					animRot = animLoc.q;
				}
				else // If no actor, then use entity data
				{
					animPos = pEntity->GetWorldPos();
					animRot = pEntity->GetWorldRotation();
				}

				animRot.Invert();

				const uint32 jointCount = rIDefaultSkeleton.GetJointCount();
				const uint randLookupSize = s_armourGEData.boneLookupArray.Size();

				for(uint i=0; i<numParticles; i++)
				{
					uint randLookupIndex = Random(randLookupSize);
					uint8 boneIndex = s_armourGEData.boneLookupArray[randLookupIndex];

					int16 jointId = s_armourGEData.boneArray[boneIndex].jointId;
					int16 parentJointId = rIDefaultSkeleton.GetJointParentIDByID(jointId);

					const QuatT boneQuat = pPose->GetAbsJointByID(jointId);
					const QuatT parentBoneQuat= pPose->GetAbsJointByID(parentJointId);
					const float lerpScale = cry_frand();

					EmitParticleData emit;
					emit.Location.q.SetIdentity();
					emit.Location.t = LERP(boneQuat.t,parentBoneQuat.t,lerpScale);
					emit.Location.s = 1.0f;

					// Move to world space
					emit.Location.t = emit.Location.t * animRot;
					emit.Location.t = emit.Location.t + animPos;

					// Set vel
					emit.Velocity.vLin.SetRandomDirection();
					float randOne = cry_frand();
					randOne = powf(randOne,s_armourGEData.randDirStrengthPow);
					float particleRandDirStrength = max((randOne * randDirStrength),s_armourGEData.randDirStrengthMin);
					emit.Velocity.vLin *= particleRandDirStrength;
					emit.Velocity.vLin += entityVel;

					emit.bHasLocation = emit.bHasVel = true;
					pParticleEmitter->EmitParticle(&emit);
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
void CArmourGameEffect::DebugOnInputEvent(int keyId)
{
	if(s_armourGEData.isInitialised)
	{
		CArmourGameEffect* pArmourEffect = (CArmourGameEffect*)GAME_FX_SYSTEM.GetDebugEffect(ARMOUR_GAME_EFFECT_NAME);

		// Create debug effect for development
		if((keyId==eKI_NP_1) && (pArmourEffect==NULL))
		{
			pArmourEffect = CREATE_GAME_FX_SOFT_CODE_INSTANCE(CArmourGameEffect);
			if(pArmourEffect)
			{
				SArmourGameEffectParams armourParams;
				armourParams.entityId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
				armourParams.autoDelete = true;

				pArmourEffect->Initialise(&armourParams);
				pArmourEffect->SetFlag(GAME_EFFECT_DEBUG_EFFECT,true);
			}
		}

		// Read input
		if(pArmourEffect && !pArmourEffect->IsFlagSet(GAME_EFFECT_RELEASED))
		{
			switch(keyId)
			{
				case eKI_NP_2:
				{
					SAFE_DELETE_GAME_EFFECT(pArmourEffect);
					break;
				}
				case eKI_NP_3:
				{
					// Toggle armour
					IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pArmourEffect->m_entityId);
					if(pEntity)
					{
						IEntityRenderProxy* pOwnerRenderProxy = static_cast<IEntityRenderProxy*>(pEntity->GetProxy(ENTITY_PROXY_RENDER));
						if(pOwnerRenderProxy)
						{
							uint32 currentEffectLayerParams = pOwnerRenderProxy->GetEffectLayerParams();
							const float conversionScale = (1.0f / 255.0f);
							const uint8 currentArmourValue = ((currentEffectLayerParams&0x00ff0000)>>16);

							Vec4 layerParams;
							layerParams.x = float((currentEffectLayerParams&0xff000000)>>24) * conversionScale;
							layerParams.y = (currentArmourValue>0) ? 0.0f : 1.0f;
							layerParams.z = float((currentEffectLayerParams&0x0000ff00)>>8 ) * conversionScale;
							layerParams.w = float((currentEffectLayerParams&0x000000ff) ) * conversionScale;

							pOwnerRenderProxy->SetEffectLayerParams(layerParams);
						}
					}
					break;
				}
				case eKI_NP_4:
				{
					pArmourEffect->ApplyHit();
					break;
				}
				case eKI_NP_5:
				{
					IEntity* pEntity = gEnv->pEntitySystem->GetEntity(pArmourEffect->m_entityId);
					if(pEntity)
					{
						pArmourEffect->SpawnDrainedParticleEffect(pEntity);
					}
					break;
				}
				case eKI_NP_6:
				{
					pArmourEffect->ApplyArmourDrained();
					break;
				}
				case eKI_NP_7:
				{
					IncrementDebugBoneIndex(-1,pArmourEffect->m_entityId);
					break;
				}
				case eKI_NP_8:
				{
					IncrementDebugBoneIndex(1,pArmourEffect->m_entityId);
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
void CArmourGameEffect::DebugDisplay(const Vec2& textStartPos,float textSize,float textYStep)
{
	ColorF textCol(1.0f,1.0f,0.0f,1.0f);
	Vec2 currentTextPos = textStartPos;

	if(s_armourGEData.isInitialised)
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Create Effect: NumPad 1");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Destroy Effect: NumPad 2");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Toggle Armour: NumPad 3");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Apply Hit: NumPad 4");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Spawn Drained particle effect: NumPad 5");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Armour Drained: NumPad 6");
		currentTextPos.y += textYStep;
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Select bone: NumPad 7/8  : %d %s",s_debugBoneIndex,s_debugBoneName);
	}
	else
	{
		gEnv->pRenderer->Draw2dLabel(currentTextPos.x,currentTextPos.y,textSize,&textCol.r,false,"Effect failed to load data");
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: IncrementDebugBoneIndex
// Desc: Increments debug bone index
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::IncrementDebugBoneIndex(int incrementAmount,EntityId entityId)
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(entityId);
	if(pEntity)
	{
		ICharacterInstance* pCharacter = pEntity->GetCharacter(0);
		if(pCharacter)
		{
			IDefaultSkeleton& rIDefaultSkeleton = pCharacter->GetIDefaultSkeleton();
			{
				int jointCount = rIDefaultSkeleton.GetJointCount();

				s_debugBoneIndex += incrementAmount;

				if(s_debugBoneIndex < 0)
				{
					s_debugBoneIndex = jointCount-1;
				}
				else if(s_debugBoneIndex >=jointCount)
				{
					s_debugBoneIndex = 0;
				}

				s_debugBoneName = rIDefaultSkeleton.GetJointNameByID(s_debugBoneIndex);
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

//--------------------------------------------------------------------------------------------------
// Name: DebugDrawSkeleton
// Desc: Debug draws skeleton
//--------------------------------------------------------------------------------------------------
void CArmourGameEffect::DebugDrawSkeleton()
{
	static float skeletonLineThickness = 1.0f;
	static ColorB skeletonLineColor = Col_Green;
	static ColorB debugJointColor = Col_Red;

	IRenderAuxGeom* pAuxRenderer = gEnv->pRenderer->GetIRenderAuxGeom();
	if(pAuxRenderer)
	{
		SAuxGeomRenderFlags renderFlags;
		renderFlags.SetDepthTestFlag(e_DepthTestOff);
		pAuxRenderer->SetRenderFlags(renderFlags);

		IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
		if(pEntity)
		{
			Vec3 animPos;
			Quat animRot;

			IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(pEntity->GetId());
			if(pActor) // First try to get animation data
			{
				QuatT animLoc = pActor->GetAnimatedCharacter()->GetAnimLocation();
				animPos = animLoc.t;
				animRot = animLoc.q;
			}
			else // If no actor, then use entity data
			{
				animPos = pEntity->GetWorldPos();
				animRot = pEntity->GetWorldRotation();
			}

			animRot.Invert();

			ICharacterInstance* pCharacter = pEntity->GetCharacter(0);
			if(pCharacter)
			{
				ISkeletonPose* pPose = pCharacter->GetISkeletonPose();
				IDefaultSkeleton& rIDefaultSkeleton = pCharacter->GetIDefaultSkeleton();
				if(pPose)
				{
					uint32 jointCount = rIDefaultSkeleton.GetJointCount();
					for(uint32 jointId=0; jointId<jointCount; jointId++)
					{
						int16 parentJointId = rIDefaultSkeleton.GetJointParentIDByID(jointId);

						QuatT jointQuat = pPose->GetAbsJointByID(jointId);
						QuatT parentJointQuat= pPose->GetAbsJointByID(parentJointId);

						jointQuat.t = jointQuat.t * animRot;
						jointQuat.t = jointQuat.t + animPos;

						parentJointQuat.t = parentJointQuat.t * animRot;
						parentJointQuat.t = parentJointQuat.t + animPos;

						ColorB lineColor = (jointId == s_debugBoneIndex) ? debugJointColor : skeletonLineColor;
						pAuxRenderer->DrawLine(jointQuat.t,lineColor,parentJointQuat.t,lineColor,skeletonLineThickness);
					}
				}
			}
		}
	}
}//-------------------------------------------------------------------------------------------------

#endif