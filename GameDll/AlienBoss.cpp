#include "StdAfx.h"
#include "AlienBoss.h"
#include "AlienBoss_DrillHead.h"
#include "ScriptBind_AlienBoss.h"

#include "Player.h"
#include "NanoSuitDefs.h"
#include "GameRules.h"
#include "BodyManager.h"
#include "GameConstantCVars.h"

#include <ICryMannequin.h>

#include "EntityUtility/EntityScriptCalls.h"
#include "Audio/AudioSignalPlayer.h"

DEFINE_STATE_MACHINE( CAlienBoss, Behavior );

namespace AlienBoss
{
	void RegisterEvents( IGameObjectExtension& goExt, IGameObject& gameObject )
	{
		const int eventID = eGFE_ScriptEvent;
		gameObject.UnRegisterExtForEvents( &goExt, NULL, 0 );
		gameObject.RegisterExtForEvents( &goExt, &eventID, 1 );
	}

	int GetEntitiesAround( IPhysicalEntity*** pPhysicalEntities, const Vec3& refPosition, const float areaRadius )
	{
		const Vec3 radius(areaRadius);
		const Vec3 minPos = refPosition - radius;
		const Vec3 maxPos = refPosition + radius;

		return  gEnv->pPhysicalWorld->GetEntitiesInBox(minPos, maxPos, *pPhysicalEntities, ent_living|ent_static|ent_rigid|ent_sleeping_rigid);
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBossPingEffect::LoadFromXml( const XmlNodeRef rootNode )
{
	assert(rootNode != NULL);

	const XmlNodeRef pingNode = rootNode->findChild( "Ping" );
	if (pingNode != NULL)
	{
		const char* effectName = pingNode->getAttr("effectName");
		if ((effectName != NULL) && (effectName[0]))
		{
			m_waveEffect.m_pParticleEffect.reset( gEnv->pParticleManager->FindEffect( effectName, "AlienBoss" ) );
		}

		pingNode->getAttr("effectScale", m_waveEffect.m_effectScale);
		m_waveEffect.m_effectAttachment = pingNode->getAttr("attachment");

		const XmlNodeRef waveNode = pingNode->findChild( "Wave" );
		if (waveNode != NULL)
		{
			waveNode->getAttr( "time", m_waveParams.m_time );
			waveNode->getAttr( "tick", m_waveParams.m_tick );
			waveNode->getAttr( "radius", m_waveParams.m_radius );
			waveNode->getAttr( "pressure", m_waveParams.m_pressure );
			waveNode->getAttr( "speed", m_waveParams.m_speed );
		}
	}
}

void CAlienBossPingEffect::Ping( const EntityId alienBossId, ICharacterInstance* pCharacter, const Vec3& position, const Vec3& focusDirection )
{
	// Play effect
	if ((pCharacter != NULL) && (m_waveEffect.m_pParticleEffect != NULL))
	{
		IAttachment* pAttachment = pCharacter->GetIAttachmentManager()->GetInterfaceByName( m_waveEffect.m_effectAttachment.c_str() );
		if (pAttachment != NULL)
		{
			CEffectAttachment* pEffectAttachment = new CEffectAttachment( m_waveEffect.m_pParticleEffect, ZERO, FORWARD_DIRECTION, m_waveEffect.m_effectScale );

			pAttachment->SetAttRelativeDefault( QuatT(ZERO, IDENTITY) );
			pAttachment->AddBinding( pEffectAttachment );
		}
		else
		{
			Matrix34 effectTM;
			effectTM.SetIdentity();
			effectTM.SetTranslation( position );

			m_waveEffect.m_pParticleEffect->Spawn( effectTM );
		}
	}

	// EMP player suit
	CActor* pClientActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
	if (pClientActor != NULL)
	{
		SNanoSuitEvent nanoEvent;
		nanoEvent.event = eNanoSuitEvent_EMP_DISCHARGE;
		pClientActor->SendActorSuitEvent(nanoEvent);
	}

	m_waveStartPosition = position + (focusDirection * 3.0f);
	m_waveDirection = focusDirection;
	m_currentWaveTime = 0.0f;
	m_nextWaveTickTimeOut = m_waveParams.m_tick;
	m_active = true;

	GenerateExplosionWave( alienBossId );
}

void CAlienBossPingEffect::Update( const EntityId alienBossId, const float frameTime )
{
	if (m_active == false)
		return;

	const float newWaveTime = m_currentWaveTime + frameTime;
	const float newWaveTickTimeOut = m_nextWaveTickTimeOut - frameTime;

	m_active = (newWaveTime < m_waveParams.m_time);
	m_currentWaveTime = newWaveTime;

	if (newWaveTickTimeOut <= 0.0f)
	{
		GenerateExplosionWave( alienBossId );
		m_nextWaveTickTimeOut = max(m_waveParams.m_tick + newWaveTickTimeOut, 0.1f);
	}
	else
	{
		m_nextWaveTickTimeOut = newWaveTickTimeOut;
	}
}

void CAlienBossPingEffect::GenerateExplosionWave( const EntityId alienBossId )
{
	const Vec3 explosionPosition = m_waveStartPosition + (m_waveDirection * m_currentWaveTime * m_waveParams.m_speed);

	ExplosionInfo explosionInfo( alienBossId, alienBossId, 0, 0.0f, explosionPosition, m_waveDirection,
		m_waveParams.m_radius * 0.65f, m_waveParams.m_radius, m_waveParams.m_radius * 0.65f, m_waveParams.m_radius,
		0.0f, m_waveParams.m_pressure, 0.0f, CGameRules::EHitType::Explosion);
	explosionInfo.firstPassPhysicsEntities = 0;	// disable players being hit by the explosion

	CGameRules* pGameRules = g_pGame->GetGameRules();
	if (pGameRules != NULL)
	{
		pGameRules->QueueExplosion(explosionInfo);
	}

	//IPersistantDebug*  pPersistantDebug = g_pGame->GetIGameFramework()->GetIPersistantDebug();
	//pPersistantDebug->Begin("PingWaveExplosion", false);

	//pPersistantDebug->AddSphere( explosionPosition, m_waveParams.m_radius, Col_PaleGreen, m_waveParams.m_tick );
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBossMaterialAndLightControl::LoadFromXml( const XmlNodeRef rootNode )
{
	assert( rootNode != NULL );

	const XmlNodeRef materialControlNode = rootNode->findChild( "MaterialControl" );
	if (materialControlNode != NULL)
	{
		const XmlNodeRef weakSpotNode = materialControlNode->findChild( "WeakSpot" );
		if (weakSpotNode != NULL)
		{
			weakSpotNode->getAttr( "baseGlow", m_weakSpotParams.m_baseGlow );
			weakSpotNode->getAttr( "minGlowExposed", m_weakSpotParams.m_minGlowExposed );
			weakSpotNode->getAttr( "maxGlowExposed", m_weakSpotParams.m_maxGlowExposed );
			weakSpotNode->getAttr( "hitIncrease", m_weakSpotParams.m_hitIncrease );
			weakSpotNode->getAttr( "decay", m_weakSpotParams.m_decay );
		}

		const XmlNodeRef drillHeadNode = materialControlNode->findChild( "DrillHead" );
		if (drillHeadNode != NULL)
		{
			drillHeadNode->getAttr( "baseGlow", m_drillHeadParams.m_baseGlow );
			drillHeadNode->getAttr( "maxGlow", m_drillHeadParams.m_maxGlow );
			drillHeadNode->getAttr( "increaseSpeed", m_drillHeadParams.m_increaseSpeed );
			drillHeadNode->getAttr( "decaySpeed", m_drillHeadParams.m_decaySpeed );

			const int lightCount = min(drillHeadNode->getChildCount(), (int)eDrillHead_Count);
			for(int i = 0; i < lightCount; ++i)
			{
				XmlNodeRef lightNode = drillHeadNode->getChild(i);

				LightInfo& lightInfo = m_drillHeadParams.m_weaponLightInfo[i];

				lightInfo.m_attachmentName = lightNode->getAttr("attachment");
				lightNode->getAttr("minRadius", lightInfo.m_minRadius);
				lightNode->getAttr("maxRadius", lightInfo.m_maxRadius);
				lightInfo.m_minRadius = max(lightInfo.m_minRadius, 0.01f);
			}
		}

		const XmlNodeRef secondaryLightsNode = materialControlNode->findChild( "SecondaryLights" );
		if (secondaryLightsNode != NULL)
		{
			const int lightCount = secondaryLightsNode->getChildCount();
			for(int i = 0; i < lightCount; ++i)
			{
				XmlNodeRef lightNode = secondaryLightsNode->getChild(i);

				LightInfo lightInfo;

				lightInfo.m_attachmentName = lightNode->getAttr("attachment");
				lightNode->getAttr("minRadius", lightInfo.m_minRadius);
				lightNode->getAttr("maxRadius", lightInfo.m_maxRadius);
				lightInfo.m_minRadius = max(lightInfo.m_minRadius, 0.01f);

				m_drillHeadParams.m_secondaryLights.push_back(lightInfo);
			}
		}
	}
}

void CAlienBossMaterialAndLightControl::PrepareResources( ICharacterInstance* pCharacterInstance )
{
	IF_UNLIKELY(pCharacterInstance == NULL)
		return;

	IMaterial* pBaseMaterial = pCharacterInstance->GetIMaterial();
	if (pBaseMaterial != NULL)
	{
		const int kSubMaterialCount = eDrillHead_Count + 1;
		struct 
		{
			int subMaterialId;
			const char* subMaterialName;
		} tempSubMaterialTable[kSubMaterialCount] = 
		{
			{ 7, "drill_tip_left" },
			{ 6, "drill_tip_right" },
			{ 4, "drill_tip_upper" },
			{ 3, "drill_arms_with_weakSpots" }
		};

		const int baseSubMaterialCount = pBaseMaterial->GetSubMtlCount();
		for (int i = 0; i < eDrillHead_Count; ++i)
		{
			IMaterial* pSubMaterial = pBaseMaterial->GetSubMtl( tempSubMaterialTable[i].subMaterialId );
			if ((pSubMaterial != NULL) && (stricmp(pSubMaterial->GetName(), tempSubMaterialTable[i].subMaterialName) == 0))
			{
				m_pDrillHeadTips[i].reset( pSubMaterial );
				m_pDrillHeadTips[i]->SetGetMaterialParamFloat("glow", m_drillHeadParams.m_baseGlow, false);
			}
		}

		IMaterial* pWeakSpotMaterial = pBaseMaterial->GetSubMtl( tempSubMaterialTable[eDrillHead_Count].subMaterialId );
		if ((pWeakSpotMaterial != NULL) && (stricmp(pWeakSpotMaterial->GetName(), tempSubMaterialTable[eDrillHead_Count].subMaterialName) == 0))
		{
			m_pWeakSpot.reset( pWeakSpotMaterial );
			m_pWeakSpot->SetGetMaterialParamFloat("glow", m_weakSpotParams.m_baseGlow, false);
		}
	}

	ResetLights( pCharacterInstance );
}

void CAlienBossMaterialAndLightControl::FlushResources( ICharacterInstance* pCharacterInstance )
{
	for (int i = 0; i < eDrillHead_Count; ++i)
	{
		if (m_pDrillHeadTips[i] != NULL)
		{
			m_pDrillHeadTips[i]->SetGetMaterialParamFloat("glow", m_drillHeadParams.m_baseGlow, false);
			m_pDrillHeadTips[i].reset();
		}
	}

	if (m_pWeakSpot != NULL)
	{
		m_pWeakSpot->SetGetMaterialParamFloat("glow", m_weakSpotParams.m_baseGlow, false);
		m_pWeakSpot.reset();
	}

	if (pCharacterInstance != NULL)
	{
		ResetLights( pCharacterInstance );
	}
}

void CAlienBossMaterialAndLightControl::OnDrillHeadStartsFiring( const EAlienBossDrillHead drillHeadId )
{
	if ((drillHeadId >= 0) && (drillHeadId < eDrillHead_Count))
	{
		m_drillHeadStatus[drillHeadId].m_active = true;
		m_drillHeadStatus[drillHeadId].m_targetGlow = m_drillHeadParams.m_maxGlow;
		m_drillHeadStatus[drillHeadId].m_currentGlow = m_drillHeadParams.m_baseGlow;
	}
}

void CAlienBossMaterialAndLightControl::OnDrillHeadStopsFiring( const EAlienBossDrillHead drillHeadId )
{
	if ((drillHeadId >= 0) && (drillHeadId < eDrillHead_Count))
	{
		m_drillHeadStatus[drillHeadId].m_active = true;
		m_drillHeadStatus[drillHeadId].m_targetGlow = m_drillHeadParams.m_baseGlow;
	}
}

void CAlienBossMaterialAndLightControl::OnCoolDownStart()
{
	m_weakSpotStatus.m_active = true;
	m_weakSpotStatus.m_targetGlow = m_weakSpotParams.m_minGlowExposed;
	m_weakSpotStatus.m_currentGlow = m_weakSpotParams.m_baseGlow;
}

void CAlienBossMaterialAndLightControl::OnCoolDownEnd()
{
	m_weakSpotStatus.m_active = true;
	m_weakSpotStatus.m_targetGlow = 0.0f;
}

void CAlienBossMaterialAndLightControl::OnHit()
{
	if (m_weakSpotStatus.m_active)
	{
		const float newGlow = min(m_weakSpotStatus.m_currentGlow + m_weakSpotParams.m_hitIncrease, m_weakSpotParams.m_maxGlowExposed);
		m_weakSpotStatus.m_currentGlow = newGlow;
	}
}

void CAlienBossMaterialAndLightControl::EnableSecondaryLights( ICharacterInstance* pCharacterInstance, const bool enable )
{
	IAttachmentManager* pAttachmentManager = (pCharacterInstance != NULL) ? pCharacterInstance->GetIAttachmentManager() : NULL;

	const size_t secondaryLightCount = m_drillHeadParams.m_secondaryLights.size();
	for(size_t i = 0; i < secondaryLightCount; ++i)
	{
		const LightInfo& lightInfo = m_drillHeadParams.m_secondaryLights[i];
		ILightSource* pLightSource = (pAttachmentManager != NULL) ? GetLightFromAttachment( pAttachmentManager, lightInfo.m_attachmentName.c_str() ) : NULL;
		if (pLightSource != NULL)
		{
			CDLight& lightProperties = pLightSource->GetLightProperties();
			if(enable)
			{
				lightProperties.m_Flags &= ~DLF_DISABLED;
			}
			else
			{
				lightProperties.m_Flags |= DLF_DISABLED;
			}
		}
	}
}

void CAlienBossMaterialAndLightControl::Update( ICharacterInstance* pCharacterInstance, const float frameTime )
{
	IAttachmentManager* pAttachmentManager = (pCharacterInstance != NULL) ? pCharacterInstance->GetIAttachmentManager() : NULL;

	if (m_weakSpotStatus.m_active)
	{
		float newGlow = (float)__fsel( (m_weakSpotStatus.m_currentGlow - m_weakSpotStatus.m_targetGlow), 
			max(m_weakSpotStatus.m_currentGlow - (m_weakSpotParams.m_decay * frameTime), m_weakSpotStatus.m_targetGlow), 
			min(m_weakSpotStatus.m_currentGlow + (m_weakSpotStatus.m_targetGlow * frameTime), m_weakSpotStatus.m_targetGlow));

		m_weakSpotStatus.m_active = (newGlow > (m_weakSpotParams.m_baseGlow + 0.001f));
		m_weakSpotStatus.m_currentGlow = newGlow;
		
		if (m_pWeakSpot != NULL)
		{
			m_pWeakSpot->SetGetMaterialParamFloat( "glow", newGlow, false );
		}

		const size_t secondaryLightCount = m_drillHeadParams.m_secondaryLights.size();
		for(size_t i = 0; i < secondaryLightCount; ++i)
		{
			const LightInfo& lightInfo = m_drillHeadParams.m_secondaryLights[i];
			ILightSource* pLightSource = (pAttachmentManager != NULL) ? GetLightFromAttachment( pAttachmentManager, lightInfo.m_attachmentName.c_str() ) : NULL;
			if (pLightSource != NULL)
			{
				const float lightFactor = (m_weakSpotStatus.m_currentGlow - m_weakSpotParams.m_baseGlow) / (m_weakSpotParams.m_minGlowExposed - m_weakSpotParams.m_baseGlow);
				const float newLightRadius = LERP(lightInfo.m_minRadius, lightInfo.m_maxRadius, (1.0f - lightFactor));

				CDLight& lightProperties = pLightSource->GetLightProperties();
				lightProperties.m_fRadius = newLightRadius;
			}
		}
	}

	for (int i = 0; i < eDrillHead_Count; ++i)
	{
		if (m_drillHeadStatus[i].m_active == false)
			continue;

		float newGlow = (float)__fsel( (m_drillHeadStatus[i].m_currentGlow - m_drillHeadStatus[i].m_targetGlow), 
			max(m_drillHeadStatus[i].m_currentGlow - (m_drillHeadParams.m_decaySpeed * frameTime), m_drillHeadStatus[i].m_targetGlow), 
			min(m_drillHeadStatus[i].m_currentGlow + (m_drillHeadParams.m_increaseSpeed * frameTime), m_drillHeadStatus[i].m_targetGlow));

		m_drillHeadStatus[i].m_active = (newGlow > (m_drillHeadParams.m_baseGlow + 0.001f));
		m_drillHeadStatus[i].m_currentGlow = newGlow;

		if (m_pDrillHeadTips[i] != NULL)
		{
			m_pDrillHeadTips[i]->SetGetMaterialParamFloat( "glow", newGlow, false );
		}

		const LightInfo& lightInfo = m_drillHeadParams.m_weaponLightInfo[i];
		ILightSource* pLightSource = (pAttachmentManager != NULL) ? GetLightFromAttachment( pAttachmentManager, lightInfo.m_attachmentName.c_str() ) : NULL;
		if (pLightSource != NULL)
		{
			const float lightFactor = (m_drillHeadStatus[i].m_currentGlow - m_drillHeadParams.m_baseGlow) / (m_drillHeadParams.m_maxGlow - m_drillHeadParams.m_baseGlow);
			const float newLightRadius = LERP(lightInfo.m_minRadius, lightInfo.m_maxRadius, lightFactor);

			CDLight& lightProperties = pLightSource->GetLightProperties();
			lightProperties.m_fRadius = newLightRadius;
		}
	}
}

void CAlienBossMaterialAndLightControl::ResetLights( ICharacterInstance* pCharacterInstance )
{
	IAttachmentManager* pAttachmentManager = (pCharacterInstance != NULL) ? pCharacterInstance->GetIAttachmentManager() : NULL;
	for(int i = 0; i < eDrillHead_Count; ++i)
	{
		const LightInfo& lightInfo = m_drillHeadParams.m_weaponLightInfo[i];
		ILightSource* pLightSource = (pAttachmentManager != NULL) ? GetLightFromAttachment( pAttachmentManager, lightInfo.m_attachmentName.c_str() ) : NULL;
		if (pLightSource != NULL)
		{
			CDLight& lightProperties = pLightSource->GetLightProperties();
			lightProperties.m_fRadius = lightInfo.m_minRadius;
		}
	}

	const size_t secondaryLightCount = m_drillHeadParams.m_secondaryLights.size();
	for(size_t i = 0; i < secondaryLightCount; ++i)
	{
		const LightInfo& lightInfo = m_drillHeadParams.m_secondaryLights[i];
		ILightSource* pLightSource = (pAttachmentManager != NULL) ? GetLightFromAttachment( pAttachmentManager, lightInfo.m_attachmentName.c_str() ) : NULL;
		if (pLightSource != NULL)
		{
			CDLight& lightProperties = pLightSource->GetLightProperties();
			lightProperties.m_fRadius = lightInfo.m_maxRadius;
			lightProperties.m_Flags &= ~DLF_DISABLED;
		}
	}
}

ILightSource* CAlienBossMaterialAndLightControl::GetLightFromAttachment( IAttachmentManager *pAttachmentManager, const char* attachmentName ) const
{
	CRY_ASSERT(pAttachmentManager != NULL);

	IAttachment *pAttachment = pAttachmentManager->GetInterfaceByName(attachmentName);
	if (pAttachment)
	{
		IAttachmentObject *pAttachmentObject = pAttachment->GetIAttachmentObject();
		if (pAttachmentObject != NULL && (pAttachmentObject->GetAttachmentType() == IAttachmentObject::eAttachment_Light))
		{
			return static_cast<CLightAttachment *>(pAttachmentObject)->GetLightSource();
		}
	}

	return NULL;
}
//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBossLightParams::LoadFromXml( const XmlNodeRef rootNode )
{
	assert( rootNode != NULL );

	const XmlNodeRef lightAttachmentsNode = rootNode->findChild( "LightAttachments" );
	if (lightAttachmentsNode != NULL)
	{
		const int lightCount = lightAttachmentsNode->getChildCount();
		m_lightAttachments.reserve( lightCount );

		for (int i = 0; i < lightCount; ++i)
		{
			const XmlNodeRef lightNode = lightAttachmentsNode->getChild(i);

			LightInfo lightInfo;
			lightInfo.m_attachment = lightNode->getAttr("attachment");
			lightNode->getAttr("diffuse", lightInfo.m_diffuseColor);
			lightNode->getAttr("diffuseMultiplier", lightInfo.m_diffuseMultiplier);
			lightNode->getAttr("specularMultiplier", lightInfo.m_specularMultiplier);
			lightNode->getAttr("hdrDynamic", lightInfo.m_hdrDynamic);
			lightNode->getAttr("radius", lightInfo.m_radius);

			m_lightAttachments.push_back(lightInfo);
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBoss::SLocalPlayerInfo::Init()
{
	IEntity* pEntity = gEnv->pEntitySystem->GetEntity(g_pGame->GetIGameFramework()->GetClientActorId());
	if (pEntity != NULL)
	{
		m_entityId = pEntity->GetId();
		m_location = QuatT(pEntity->GetWorldTM());
	}
}

void CAlienBoss::SLocalPlayerInfo::Update( const Matrix34& alienBossWorldTM )
{
	// Delayed init, because the client might not exist when the alien boss entity is created
	if (m_entityId == 0)
	{
		Init();
	}
	
	IEntity* pLocalPlayerEntity = gEnv->pEntitySystem->GetEntity( m_entityId );
	if (pLocalPlayerEntity != NULL)
	{
		m_location = QuatT(pLocalPlayerEntity->GetWorldTM());

		Vec3 bossToPlayerDirectionFlat = (m_location.t - alienBossWorldTM.GetTranslation());
		bossToPlayerDirectionFlat.z = 0.0f;
		bossToPlayerDirectionFlat.Normalize();

		Vec3 alienBossDirectionFlat = alienBossWorldTM.GetColumn1();
		alienBossDirectionFlat.z = 0.0f;
		alienBossDirectionFlat.Normalize();

		m_angleDeviation = Ang3::CreateRadZ( alienBossDirectionFlat, bossToPlayerDirectionFlat );
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBoss::SHitReactionGateTrigger::LoadFromXml( const XmlNodeRef& xmlNode )
{
	const XmlNodeRef hitReactionsNode = xmlNode->findChild("HitReactions");
	IF_UNLIKELY (hitReactionsNode == NULL)
		return;

	hitReactionsNode->getAttr("damageThreshold", m_damageThreshold);

	const int gateCount = hitReactionsNode->getChildCount();
	m_healthGates.reserve(gateCount);
	for(int i = 0; i < gateCount; ++i)
	{
		const XmlNodeRef gateNode = hitReactionsNode->getChild(i);
		int gateValue =  0;
		if(gateNode->getAttr("value", gateValue))
		{
			m_healthGates.push_back(gateValue);
		}

		std::sort(m_healthGates.begin(), m_healthGates.end(), compareHealthGates());
	}
}

bool CAlienBoss::SHitReactionGateTrigger::EvaluateHitReactionGate( const int previousHealthPercent, const int currentHealthPercent, const float totalDamage )
{
	bool triggerReaction = false;

	if (m_currentGate < m_healthGates.size())
	{
		const int healthGate = m_healthGates[m_currentGate];
		triggerReaction = (previousHealthPercent > healthGate) && (currentHealthPercent <= healthGate);

		if (triggerReaction)
		{
			m_currentGate++;
			for(; m_currentGate < (uint32)m_healthGates.size(); ++m_currentGate)
			{
				if(m_healthGates[m_currentGate] < currentHealthPercent)
					break;
			}
		}
	}
	
	triggerReaction |= (totalDamage > m_damageThreshold);

	return triggerReaction;
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

void CAlienBoss::SParams::LoadFromFile(	const XmlNodeRef rootNode )
{
	assert(rootNode != NULL);

	const XmlNodeRef geometryNode = rootNode->findChild( "Geometry" );
	if (geometryNode != NULL)
	{
		m_geometry.m_modelPath = geometryNode->getAttr("model");
		geometryNode->getAttr("slot", m_geometry.m_slot);
	}

	const XmlNodeRef mannequinNode = rootNode->findChild( "Mannequin" );
	if (mannequinNode != NULL)
	{
		m_mannequin.m_adb = mannequinNode->getAttr("adb");
		m_mannequin.m_controllerDef = mannequinNode->getAttr("controllerDef");
		m_mannequin.m_context = mannequinNode->getAttr("context");
	}

	const XmlNodeRef movementNode = rootNode->findChild( "MovementParams" );
	if (movementNode != NULL)
	{
		movementNode->getAttr("minDeviationAngle", m_movement.m_minDeviationAngle);
		movementNode->getAttr("angleCompensationDisabled", m_movement.m_angleCompensationDisabled);
		movementNode->getAttr("deviationTimeThreshold", m_movement.m_deviationTimeThreshold);
		movementNode->getAttr("turnSpeed", m_movement.m_turnSpeed);
		movementNode->getAttr("turnAcceleration", m_movement.m_turnAcceleration);
		movementNode->getAttr("turnDeceleration", m_movement.m_turnDeceleration);

		m_movement.m_minDeviationAngle = DEG2RAD(m_movement.m_minDeviationAngle);
		m_movement.m_angleCompensationDisabled = DEG2RAD(m_movement.m_angleCompensationDisabled);
		m_movement.m_turnSpeed = DEG2RAD(m_movement.m_turnSpeed);
		m_movement.m_turnAcceleration = DEG2RAD(m_movement.m_turnAcceleration);
		m_movement.m_turnDeceleration = DEG2RAD(m_movement.m_turnDeceleration);
	}

	const XmlNodeRef weaponNode = rootNode->findChild( "Weapon" );
	if (weaponNode != NULL)
	{
		stack_string tempString = weaponNode->getAttr("class");
		m_weaponConfig.m_pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass( tempString.c_str() );
		
		const int childCount = weaponNode->getChildCount();
		for (int i = 0; (i < childCount) && (m_weaponConfig.m_fireModes.size() < m_weaponConfig.m_fireModes.max_size()); ++i)
		{
			m_weaponConfig.m_fireModes.push_back();
			SAlienBossWeaponConfig::SFireModeInfo& fireModeInfo = m_weaponConfig.m_fireModes.back();

			XmlNodeRef fireModeNode = weaponNode->getChild(i);
			fireModeInfo.m_name = fireModeNode->getAttr("name");
			
			fireModeNode->getAttr("startFireDelay", fireModeInfo.m_startFireDelay);
			fireModeNode->getAttr("shotTime", fireModeInfo.m_shotTime);

			tempString = fireModeNode->getAttr("type");
			if (tempString.compare( "Rapid" ) == 0)
			{
				fireModeInfo.m_type = SAlienBossWeaponConfig::eFireMode_Rapid;
			}
			else if (tempString.compare( "Charge" ) == 0)
			{
				fireModeInfo.m_type = SAlienBossWeaponConfig::eFireMode_Charge;
			}
		}
	}
}

//////////////////////////////////////////////////////////////////////////
//////////////////////////////////////////////////////////////////////////

CAlienBoss::CAlienBoss()
	: m_pActionController(NULL)
	, m_pAnimationContext(NULL)
	, m_fightStage(eAlienBossStage_01)
	, m_damageProfileId(INVALID_BODYDAMAGEPROFILEID)
	, m_stateMachineReleased(false)
	, m_playerEnslavement()
	, m_playerMindGameHandsSappingBeamEffect()
	, m_playerMindGameHandsDischargeBeamEffect()
	, m_playerMindGameTractorBeamEffect()
	, m_2dHitFeebackShell(INVALID_AUDIOSIGNAL_ID)
	, m_2dHitFeedbackElectronics(INVALID_AUDIOSIGNAL_ID)
	, m_2dHitFeedbackNoDamage(INVALID_AUDIOSIGNAL_ID)
{
	memset( m_pDrillHeads, NULL, sizeof(m_pDrillHeads) );

#if defined(SONY_ANTI_TAMPER_ENABLED)
	dwResult	= 128; //inital value
	dwFailedValue = 45345;
#endif
}

CAlienBoss::~CAlienBoss()
{
	StateMachineReleaseBehavior();

	m_stateMachineReleased = true;

	CScriptBind_AlienBoss* pScriptBindAlienBoss = g_pGame ? g_pGame->GetAlienBossScriptBind() : NULL;
	if (pScriptBindAlienBoss != NULL)
	{
		pScriptBindAlienBoss->DettachFrom( this );
	}

	for (int i = 0; i < eDrillHead_Count; ++i)
	{
		SAFE_DELETE(m_pDrillHeads[i]);
	}

	m_pActionController->Reset();

	SAFE_DELETE( m_pAnimationContext );
	SAFE_RELEASE( m_pActionController );
}

bool CAlienBoss::Init( IGameObject * pGameObject )
{
	SetGameObject(pGameObject);

	CScriptBind_AlienBoss* pScriptBindAlienBoss = g_pGame->GetAlienBossScriptBind();
	if (pScriptBindAlienBoss != NULL)
	{
		pScriptBindAlienBoss->AttachTo( this );
	}

	m_effectsController.InitWithEntity( GetEntity() );

#if defined(SONY_ANTI_TAMPER_ENABLED)
	//Sony::DataDirectoryCheck(1, &dwResult, dwFailedValue);
	Sony::EASectionCheck(2, &dwResult, dwFailedValue);
#endif

	return true;
}

void CAlienBoss::PostInit( IGameObject * pGameObject )
{
	AlienBoss::RegisterEvents( *this, *pGameObject );
	RegisterEvent( ENTITY_EVENT_PREPHYSICSUPDATE, true );

	const char* xmlFilePath = "Scripts/Entities/AI/Characters/Xml/AlienBoss.xml";
	XmlNodeRef	rootNode = gEnv->pSystem->LoadXmlFromFile( xmlFilePath );
	if (rootNode != NULL)
	{
		m_params.LoadFromFile( rootNode );
		m_pingEffect.LoadFromXml( rootNode ); 
		m_materialControl.LoadFromXml( rootNode );
		m_lightParams.LoadFromXml( rootNode );
		m_hitReactionGateTrigger.LoadFromXml( rootNode );
	}
	else
	{
		GameWarning( "AlienBoss '%s' data file could not be loaded", xmlFilePath );
	}

	SetupAlienBoss();

	StateMachineInitBehavior();
}

bool CAlienBoss::ReloadExtension( IGameObject * pGameObject, const SEntitySpawnParams &params )
{
	ResetGameObject();

	AlienBoss::RegisterEvents( *this, *pGameObject );

	CRY_ASSERT_MESSAGE(false, "CSmartMine::ReloadExtension not implemented");

	return false;
}

bool CAlienBoss::GetEntityPoolSignature( TSerialize signature )
{
	CRY_ASSERT_MESSAGE(false, "CSmartMine::GetEntityPoolSignature not implemented");

	return true;
}

void CAlienBoss::Release()
{
	delete this;
}

void CAlienBoss::FullSerialize( TSerialize ser )
{

	float health   = m_health.GetHealth();
	int fightStage = (int)m_fightStage;

	ser.Value( "bodyHealth", health );
	ser.Value( "fightStage", fightStage);

	if (ser.IsReading())
	{
		m_health.SetHealth( health );
		m_fightStage = (EAlienBossStages)fightStage;

		if (m_pActionController != NULL)
		{
			m_pActionController->Reset();
		}

		g_pGame->GetBodyDamageManager()->ResetInstance( *GetEntity(), m_destructibilityInstance );

		m_hitReactionGateTrigger.Reset();
	}

	StateMachineSerializeBehavior( SStateEventSerialize( ser ) );

	stack_string drillHeadGroup;
	for (int i = 0; i < eDrillHead_Count; ++i)
	{
		drillHeadGroup.Format("DrillHead_%d", i);
		
		ser.BeginGroup( drillHeadGroup.c_str() );
		{
			m_pDrillHeads[i]->FullSerialize( ser );
		}
		ser.EndGroup();
	}
}

void CAlienBoss::PostSerialize()
{
	HitInfo dummyReplayHit( m_localPlayerInfo.m_entityId, GetEntityId(), m_localPlayerInfo.m_entityId, 1.0f, 0.0f, 0, -1, CGameRules::EHitType::Normal );

	for (uint32 i = 0; i < eDrillHead_Count; ++i)
	{
		m_pDrillHeads[i]->PostSerialize();

		if(m_pDrillHeads[i]->IsDamaged())
		{
			TriggerDrillHeadDestructionEvent( EAlienBossDrillHead(i), dummyReplayHit );
		}
	}

	for(uint32 i = eAlienBossStage_01; i < (uint32)m_fightStage; ++i)
	{
		TriggerPlayerFightDestructionEvent( i );
	}

	m_lookAtPlayerReference.PostSerialize();
	m_lookAtPlayerReference.AttachToCharacter(GetCharacterInstance());

	// Safety-code.
	m_playerMindGameHandsSappingBeamEffect.Disable();
	m_playerMindGameHandsDischargeBeamEffect.Disable();
	m_playerMindGameTractorBeamEffect.Disable();
}

void CAlienBoss::Update( SEntityUpdateContext& ctx, int slot )
{

}

void CAlienBoss::HandleEvent( const SGameObjectEvent& gameObjectEvent )
{

}

void CAlienBoss::ProcessEvent( SEntityEvent& entityEvent )
{
	switch(entityEvent.event)
	{

	case ENTITY_EVENT_RESET:
		{
			if (gEnv->IsEditor())
			{
				const bool leavingGameMode = (entityEvent.nParam[0] == 0);
				if (leavingGameMode)
				{
					if (m_pActionController != NULL)
					{
						m_pActionController->Reset();
					}

					g_pGame->GetBodyDamageManager()->ResetInstance( *GetEntity(), m_destructibilityInstance );

					GetGameObject()->EnablePrePhysicsUpdate( ePPU_Never );

					for (int i = 0; i < eDrillHead_Count; ++i)
					{
						m_pDrillHeads[i]->Reset();
					}

					StateMachineResetBehavior();

					UpdateFightStage( eAlienBossStage_01 );

					m_health.SetHealth( m_health.GetHealthMax() );
					m_hitReactionGateTrigger.Reset();
				}
				else
				{
					GetGameObject()->EnablePrePhysicsUpdate( ePPU_Always );
				}
			}
		}
		break;

	case ENTITY_EVENT_HIDE:
		{
			GetGameObject()->EnablePrePhysicsUpdate( ePPU_Never );
			if (m_pActionController != NULL)
			{
				m_pActionController->Reset();
			}
		}
		break;

	case  ENTITY_EVENT_UNHIDE:
		{
			GetGameObject()->EnablePrePhysicsUpdate( ePPU_Always );
		}
		break;

	case ENTITY_EVENT_PRE_SERIALIZE:
		{
			ICharacterInstance* pCharacterInstance = GetCharacterInstance();
			if(pCharacterInstance != NULL)
			{
				pCharacterInstance->KillAllSkeletonEffects();
			}

			m_lookAtPlayerReference.PreSerialize();
		}
		break;

	case ENTITY_EVENT_PREPHYSICSUPDATE:
		{
			const float frameTime = gEnv->pTimer->GetFrameTime();

			m_localPlayerInfo.Update( GetEntity()->GetWorldTM() );

			StateMachineHandleEventBehavior( SAlienBossStateEventUpdate( frameTime ) );

			if (m_pActionController != NULL)
			{
				m_pActionController->Update( frameTime );
			}

			m_pingEffect.Update( GetEntityId(), frameTime );
			m_materialControl.Update( GetCharacterInstance(), frameTime );

			if(GetGameConstCVar(g_SystemXDebug_State) != 0)
			{
				StateMachineUpdateBehavior( frameTime, true );
			}

			m_playerMindGameHandsSappingBeamEffect.Update();
			m_playerMindGameHandsDischargeBeamEffect.Update();
			m_playerMindGameTractorBeamEffect.Update();

		}
		break;

	case ENTITY_EVENT_ANIM_EVENT:
		{
			if (m_pActionController != NULL)
			{
				const AnimEventInstance* pAnimEvent = reinterpret_cast<const AnimEventInstance*>(entityEvent.nParam[0]);
				ICharacterInstance* pCharacter = reinterpret_cast<ICharacterInstance*>(entityEvent.nParam[1]);
				if ((pAnimEvent != NULL) && (pCharacter != NULL))
				{
					m_pActionController->OnAnimationEvent(pCharacter, *pAnimEvent);
				}
			}
		}
		break;
	}
}

IComponent::ComponentEventPriority CAlienBoss::GetEventPriority(const int eventID) const
{
	return ENTITY_PROXY_USER;
}

void CAlienBoss::GetMemoryUsage( ICrySizer *pSizer ) const
{

}

void CAlienBoss::OnHit( const HitInfo& hitInfo )
{
	if((m_health.GetHealthAsRoundedPercentage() > 0) && m_flags.AreAllFlagsActive( eFlag_CanBeDamaged ))
	{
		float damageMultiplier = 0.0f;
		if (m_damageProfileId != INVALID_BODYDAMAGEPROFILEID)
		{
			if (hitInfo.explosion == false)
			{
				damageMultiplier = g_pGame->GetBodyDamageManager()->GetDamageMultiplier( m_damageProfileId, *GetEntity(), hitInfo );
			}
			else
			{
				damageMultiplier = g_pGame->GetBodyDamageManager()->GetExplosionDamageMultiplier( m_damageProfileId, *GetEntity(), hitInfo );
			}

#if defined(SONY_ANTI_TAMPER_ENABLED)			
			if(dwResult != dwFailedValue) {
				//good action
				damageMultiplier=damageMultiplier;
			}else{
				//trigger action
				damageMultiplier=0;				
			}
#endif
			const float totalDamage = hitInfo.damage * damageMultiplier;


			if (totalDamage > FLT_EPSILON)
			{
				const int previousHealthPercent = m_health.GetHealthAsRoundedPercentage();
				m_health.SetHealth( max(m_health.GetHealth() - totalDamage, 0.0f) );

				const int currentHealthPercent = m_health.GetHealthAsRoundedPercentage();

				if (m_hitReactionGateTrigger.EvaluateHitReactionGate( previousHealthPercent, currentHealthPercent, totalDamage ))
				{
					SStateEvent damageReactionEvent(STATE_EVENT_ALIENBOSS_DAMAGE_REACTION);
					StateMachineHandleEventBehavior( damageReactionEvent );

					EntityScripts::CallScriptFunction( GetEntity(), GetEntity()->GetScriptTable(), "OnHeavyDamaged" );
				}

				DoFeedbackHit2DSounds( hitInfo );

				if (m_health.GetHealthAsRoundedPercentage() == 0)
				{
					EntityScripts::CallScriptFunction( GetEntity(), GetEntity()->GetScriptTable(), "OnLowHealth" );
				}
			}
			else
			{
				if(hitInfo.explosion == false)
				{
					CAudioSignalPlayer::JustPlay( m_2dHitFeedbackNoDamage, hitInfo.pos );
				}
			}
		}
	}
	
	SAlienBossStateEventHit stateEventHit( &hitInfo );
	StateMachineHandleEventBehavior( stateEventHit );
}

void CAlienBoss::OnDrillHeadDamaged( const EAlienBossDrillHead drillHeadID, const HitInfo& lastHitInfo )
{
	TriggerDrillHeadDestructionEvent( drillHeadID, lastHitInfo );

	SAlienBossStateEventDrillHead stateEventDrillHead( drillHeadID, STATE_EVENT_ALIENBOSS_DRILLHEAD_DAMAGED );
	StateMachineHandleEventBehavior( stateEventDrillHead );
}

void CAlienBoss::OnPing( const Vec3& position )
{
	const Vec3 targetLocation = m_localPlayerInfo.m_location.t;
	const Vec3 startPosition(position.x, position.y, position.z + ((targetLocation.z - position.z) * 0.5f)); 
	m_pingEffect.Ping( GetEntityId(), GetCharacterInstance(), startPosition, (targetLocation - startPosition).GetNormalized() );

	EntityScripts::CallScriptFunction( GetEntity(), GetEntity()->GetScriptTable(), "OnPing" );
}

void CAlienBoss::OnStomp( const Vec3& position )
{
	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules != NULL)
	{
		const float stompDamage = 1000000.0f;

		IPhysicalEntity** pPhysicalEntities;
		const int entityCount = AlienBoss::GetEntitiesAround( &pPhysicalEntities, position, GetGameConstCVar(g_SystemX_Stomp_Radius) );
		for(int i = 0; i < entityCount; ++i)
		{
			IEntity* pTargetEntity = (&pPhysicalEntities[i] != NULL) ? gEnv->pEntitySystem->GetEntityFromPhysics(pPhysicalEntities[i]) : NULL;
			if(pTargetEntity != NULL)
			{
				// Skip itself
				if(pTargetEntity == GetEntity())
					continue;

				const HitInfo hitInfo( GetEntityId(), pTargetEntity->GetId(), GetEntityId(), 
					stompDamage, GetGameConstCVar(g_SystemX_Stomp_Radius), 0, -1, CGameRules::EHitType::Punish, position, -Vec3Constants<float>::fVec3_OneZ, Vec3Constants<float>::fVec3_OneZ );

				pGameRules->ClientHit(hitInfo);
			}
		}
	}

	EntityScripts::CallScriptFunction( GetEntity(), GetEntity()->GetScriptTable(), "OnStomp" );
}

void CAlienBoss::OnSweep( )
{
	EntityScripts::CallScriptFunction( GetEntity(), GetEntity()->GetScriptTable(), "OnSweep" );
}

void CAlienBoss::OnSweepTick( const Vec3& position )
{
	CGameRules* pGameRules = g_pGame->GetGameRules();
	if(pGameRules != NULL)
	{
		const float sweepDamage = 1000000.0f;
		const EntityId clientId = m_localPlayerInfo.m_entityId;

		const Vec3 finalPosition = position + (Vec3Constants<float>::fVec3_OneZ * GetGameConstCVar(g_SystemX_Sweep_ZOffset));

		IPhysicalEntity** pPhysicalEntities;
		const int entityCount =  AlienBoss::GetEntitiesAround( &pPhysicalEntities, finalPosition, GetGameConstCVar(g_SystemX_Sweep_Radius) );
		for(int i = 0; i < entityCount; ++i)
		{
			IEntity* pTargetEntity = (pPhysicalEntities[i] != NULL) ? gEnv->pEntitySystem->GetEntityFromPhysics(pPhysicalEntities[i]) : NULL;
			if(pTargetEntity != NULL)
			{
				// Skip itself
				if(pTargetEntity == GetEntity())
					continue;

				if (pTargetEntity->GetId() == clientId)
				{
					CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
					const bool avoidAttack = (pClientPlayer != NULL) && (pClientPlayer->IsSliding());
					if(avoidAttack)
						continue;
				}

				const HitInfo hitInfo( GetEntityId(), pTargetEntity->GetId(), GetEntityId(), 
					sweepDamage, GetGameConstCVar(g_SystemX_Sweep_Radius), 0, -1, CGameRules::EHitType::Punish, position, -Vec3Constants<float>::fVec3_OneZ, Vec3Constants<float>::fVec3_OneZ );

				pGameRules->ClientHit(hitInfo);
			}
		}
	}
}

void CAlienBoss::OnStartCombatSequenceDone()
{
	SStateEvent stateEvent( STATE_EVENT_ALIENBOSS_START_COMBAT );
	StateMachineHandleEventBehaviorSafe( stateEvent );
}

void CAlienBoss::OnNextStageBegins()
{
	if(m_fightStage < (eAlienBossStage_Count - 1))
	{
		const int nextStage = (int)(m_fightStage) + 1;
		UpdateFightStage( (EAlienBossStages)nextStage );

		for (int i = 0; i < eDrillHead_Count; ++i)
		{
			m_pDrillHeads[i]->OnNextStageStart();
		}
	}

	m_health.SetHealth( m_health.GetHealthMax() );
	m_hitReactionGateTrigger.Reset();
}

void CAlienBoss::OnTauntDone()
{
	SStateEvent stateEvent( STATE_EVENT_ALIENBOSS_TAUNT_DONE );
	StateMachineHandleEventBehaviorSafe( stateEvent );

	EntityScripts::CallScriptFunction( GetEntity(), GetEntity()->GetScriptTable(), "OnTauntDone" );
}

void CAlienBoss::OnHitReactionDone()
{
	SStateEvent stateEvent( STATE_EVENT_ALIENBOSS_DAMAGE_REACTION_DONE );
	StateMachineHandleEventBehaviorSafe( stateEvent );
}

void CAlienBoss::OnPlayerWinsFight()
{
	assert((m_fightStage >= 0) && (m_fightStage < eAlienBossStage_Count));

	TriggerPlayerFightDestructionEvent( m_fightStage );
}

void CAlienBoss::UpdateFightStage( const EAlienBossStages newStage )
{
	assert((newStage >= 0) && (newStage < eAlienBossStage_Count));

	m_fightStage = newStage;

	if(m_pActionController != NULL)
	{
		CTagState &tagState = m_pActionController->GetContext().state;
		
		CMannequinUserParamsManager& mannequinUserParams = g_pGame->GetIGameFramework()->GetMannequinInterface().GetMannequinUserParamsManager();
		const SMannequinAlienBossParams* pParams = mannequinUserParams.FindOrCreateParams<SMannequinAlienBossParams>(m_pActionController);

		if((pParams != NULL) && pParams->tagGroupIDs.HealthStages.IsValid())
		{
			const TagID stageTagIDs[eAlienBossStage_Count] = { pParams->tagIDs.Stage1, pParams->tagIDs.Stage2, pParams->tagIDs.Stage3 };

			tagState.SetGroup( pParams->tagGroupIDs.HealthStages, stageTagIDs[newStage] );
		}
	}
}

void CAlienBoss::StateMachineHandleEventBehaviorSafe( const SStateEvent& event )
{
	if(m_stateMachineReleased == false)
	{
		StateMachineHandleEventBehavior( event );
	}
}

void CAlienBoss::EnslavePlayer(const bool enslave)
{
	m_playerEnslavement.EnslavePlayer(GetActionController(), enslave);
}

void CAlienBoss::EnablePlayerHandsSappingEnergyLinkEffect(const bool enableFlag)
{
	if (enableFlag)
	{
		m_playerMindGameHandsSappingBeamEffect.Enable(GetEntityId(), CPlayerMindGameBeamEffect::ConnectionPositionOnPlayer_Hands);
	}
	else
	{
		m_playerMindGameHandsSappingBeamEffect.Disable();
	}
}

void CAlienBoss::EnablePlayerHandsDischargeEnergyLinkEffect(const bool enableFlag)
{
	if (enableFlag)
	{
		m_playerMindGameHandsDischargeBeamEffect.Enable(GetEntityId(), CPlayerMindGameBeamEffect::ConnectionPositionOnPlayer_Hands);
	}
	else
	{
		m_playerMindGameHandsDischargeBeamEffect.Disable();
	}
}

void CAlienBoss::EnablePlayerTractorBeamLinkEffect(const bool enableFlag)
{
	if (enableFlag)
	{
		m_playerMindGameTractorBeamEffect.Enable(GetEntityId(), CPlayerMindGameBeamEffect::ConnectionPositionOnPlayer_WaistArea);
	}
	else
	{
		m_playerMindGameTractorBeamEffect.Disable();
	}
}

void CAlienBoss::SetupAlienBoss()
{
	// Model and physics
	GetEntity()->LoadCharacter( m_params.m_geometry.m_slot, m_params.m_geometry.m_modelPath.c_str() );

	SEntityPhysicalizeParams physicalizeParams;
	physicalizeParams.nSlot = m_params.m_geometry.m_slot;
	physicalizeParams.type = PE_RIGID;
	physicalizeParams.mass = 0.0f;

	GetEntity()->Physicalize( physicalizeParams );

	// Enable physics callback (update will be handled there)
	if (gEnv->IsEditor() == false)
	{
		GetGameObject()->EnablePrePhysicsUpdate( ePPU_Always );
	}

	// Mannequin setup
	ICharacterInstance* pCharacterInstance = GetCharacterInstance();

	IMannequin& mannequinInterface = g_pGame->GetIGameFramework()->GetMannequinInterface();
	IAnimationDatabaseManager& animationDatabaseManager = mannequinInterface.GetAnimationDatabaseManager();

	// Preload slaved dba
	m_playerEnslavement.PreLoadADB( ALIEN_BOSS_PLAYERENSLAVE_ADB );	

	const SControllerDef* pControllerDef = animationDatabaseManager.LoadControllerDef( m_params.m_mannequin.m_controllerDef.c_str() );
	if ( pControllerDef != NULL )
	{
		assert( m_pAnimationContext == NULL );
		assert( m_pActionController == NULL );

		m_pAnimationContext = new SAnimationContext( *pControllerDef );
		m_pActionController = mannequinInterface.CreateActionController( GetEntity(), *m_pAnimationContext );

		const ActionScopes scopeBoss = m_pAnimationContext->controllerDef.m_scopeContexts.Find( m_params.m_mannequin.m_context.c_str() );
		if ( pCharacterInstance != NULL )
		{
			const IAnimationDatabase* pAnimationDatabaseAlienBoss = animationDatabaseManager.Load( m_params.m_mannequin.m_adb.c_str() );
			assert( pAnimationDatabaseAlienBoss != NULL );
			m_pActionController->SetScopeContext( scopeBoss, *GetEntity(), pCharacterInstance, pAnimationDatabaseAlienBoss );

			pCharacterInstance->GetISkeletonAnim()->SetAnimationDrivenMotion( 1 );
		}
	}

	// Body damage and destruction
	const char* configTable = "Body";

	float health = 0.0f;
	EntityScripts::GetEntityProperty( GetEntity(), configTable, "health", health );
	m_health.SetHealthMax( health );
	m_health.SetHealth( health );

	CBodyDamageManager* pBodyDamageManager = g_pGame->GetBodyDamageManager();
	CRY_ASSERT( pBodyDamageManager );

	const TBodyDamageProfileId bodyDamageProfileId = pBodyDamageManager->GetBodyDamage( *GetEntity(), configTable );

	const bool hasValidDamageProfile = ( bodyDamageProfileId != INVALID_BODYDAMAGEPROFILEID );
	const bool hasValidCharacterForBodyDamage = ( pCharacterInstance != NULL );
	if ( hasValidDamageProfile && hasValidCharacterForBodyDamage )
	{
		pBodyDamageManager->PhysicalizePlayer( bodyDamageProfileId, *GetEntity() );

		m_damageProfileId = bodyDamageProfileId;
	}

	pBodyDamageManager->GetBodyDestructibility( *GetEntity(), m_destructibilityInstance, configTable);

	// Drill heads
	assert(m_pDrillHeads[eDrillHead_Left] == NULL);

	m_pDrillHeads[eDrillHead_Left] = new CAlienBossDrillHead( *this, eDrillHead_Left );
	m_pDrillHeads[eDrillHead_Left]->Init( pCharacterInstance, "DrillLeft" );
	m_pDrillHeads[eDrillHead_Right] = new CAlienBossDrillHead( *this, eDrillHead_Right );
	m_pDrillHeads[eDrillHead_Right]->Init( pCharacterInstance, "DrillRight" );
	m_pDrillHeads[eDrillHead_Upper] = new CAlienBossDrillHead( *this, eDrillHead_Upper );
	m_pDrillHeads[eDrillHead_Upper]->Init( pCharacterInstance, "DrillUpper" );

	// Light setup
	const uint32 lightCount = m_lightParams.GetLightCount();
	for (uint32 i = 0; i < lightCount; ++i)
	{
		const CAlienBossLightParams::LightInfo& lightInfo = m_lightParams.GetLightInfo(i);
		EntityEffects::SLightAttachParams lightParams;
		lightParams.color = lightInfo.m_diffuseColor;
		lightParams.diffuseMultiplier = lightInfo.m_diffuseMultiplier;
		lightParams.specularMultiplier = lightInfo.m_specularMultiplier;
		lightParams.hdrDynamic = lightInfo.m_hdrDynamic;
		lightParams.radius = lightInfo.m_radius;
		lightParams.deferred = true;

		m_effectsController.AttachLight( m_params.m_geometry.m_slot, lightInfo.m_attachment.c_str(), lightParams );
	}

	// Attach look at reference for player during button mashing sequence
	m_lookAtPlayerReference.AttachToCharacter(pCharacterInstance);

	// Audio signals
	m_2dHitFeebackShell  = g_pGame->GetGameAudio()->GetSignalID( "Alien_FeedbackHit2D_Shell" );
	m_2dHitFeedbackElectronics = g_pGame->GetGameAudio()->GetSignalID( "Alien_FeedbackHit2D_Electronics" );
	m_2dHitFeedbackNoDamage = g_pGame->GetGameAudio()->GetSignalID( "NoDamage_FeedbackHit2D" );

	InitEffects();
}

void CAlienBoss::InitEffects()
{
	IScriptTable* pScriptTable = NULL;
	pScriptTable = GetEntity()->GetScriptTable();
	IF_LIKELY (pScriptTable != NULL)
	{
		SmartScriptTable ssMindGamePlayerBeamTable;

		if (pScriptTable->GetValue("MindGamePlayerHandsSappingBeam", ssMindGamePlayerBeamTable))
		{
			m_playerMindGameHandsSappingBeamEffect.SetupFromLuaTable(ssMindGamePlayerBeamTable);
		}
		else
		{
			CryLog("MindGamePlayerHandsSappingBeam table is missing from AlienBoss!");
		}

		if (pScriptTable->GetValue("MindGamePlayerHandsDischargeBeam", ssMindGamePlayerBeamTable))
		{
			m_playerMindGameHandsDischargeBeamEffect.SetupFromLuaTable(ssMindGamePlayerBeamTable);
		}
		else
		{
			CryLog("MindGamePlayerHandsDischargeBeam table is missing from AlienBoss!");
		}

		if (pScriptTable->GetValue("MindGamePlayerTractorBeam", ssMindGamePlayerBeamTable))
		{
			m_playerMindGameTractorBeamEffect.SetupFromLuaTable(ssMindGamePlayerBeamTable);
		}
		else
		{
			CryLog("MindGamePlayerTractorBeam table is missing from AlienBoss!");
		}
	}
}

void CAlienBoss::DoFeedbackHit2DSounds( const HitInfo& hitInfo )
{
	IF_UNLIKELY(hitInfo.explosion)
		return;

	const uint32 hitPartFlags = g_pGame->GetBodyDamageManager()->GetPartFlags( m_damageProfileId, *GetEntity(), hitInfo );
	bool nonArmoredPart = ((hitPartFlags&eBodyDamage_PID_WeakSpot) != 0);
	
	ISurfaceType *pSurfaceType = gEnv->p3DEngine->GetMaterialManager()->GetSurfaceType(hitInfo.material);
	nonArmoredPart |= (pSurfaceType != NULL) && stricmp(pSurfaceType->GetType(), "metal"); 

	if(nonArmoredPart)
	{
		CAudioSignalPlayer::JustPlay( m_2dHitFeedbackElectronics, hitInfo.pos );
	}
	else
	{
		CAudioSignalPlayer::JustPlay( m_2dHitFeebackShell, hitInfo.pos );
	}
}

void CAlienBoss::TriggerDrillHeadDestructionEvent( const EAlienBossDrillHead drillHeadID, const HitInfo& lastHitInfo )
{
	const char* DESTRUCTION_EVENT_NAMES[eDrillHead_Count] = { "drillLeft_damaged", "drillRight_damaged", "drillUpper_damaged" };
	const char* DESTRUCTION_EVENT_BONES[eDrillHead_Count] = {  "Def_L_Gun_JNT", "Def_R_Gun_JNT", "Def_UpperGun_JNT" };

	g_pGame->GetBodyDamageManager()->ProcessDestructionEventByName( DESTRUCTION_EVENT_NAMES[drillHeadID], DESTRUCTION_EVENT_BONES[drillHeadID], *GetEntity(), m_destructibilityInstance, lastHitInfo );
}

void CAlienBoss::TriggerPlayerFightDestructionEvent( const uint32 stage )
{
	assert(stage < eAlienBossStage_Count);

	const char* DESTRUCTION_EVENT_NAMES[eAlienBossStage_Count] = { "playerFight_stage1", "playerFight_stage2", "playerFight_stage3" };

	HitInfo dummyHit( m_localPlayerInfo.m_entityId, GetEntityId(), m_localPlayerInfo.m_entityId, 1.0f, 0.0f, 0, -1, CGameRules::EHitType::Normal );
	g_pGame->GetBodyDamageManager()->ProcessDestructionEventByName( DESTRUCTION_EVENT_NAMES[stage], "", *GetEntity(), m_destructibilityInstance, dummyHit );

}

#if ALIEN_BOSS_DEBUG_ENABLED

void CAlienBoss::DebugDraw( )
{
	if (GetGameConstCVar(g_SystemXDebug_HealthStatus) == 0)
		return;

	ICharacterInstance* pCharacter = GetCharacterInstance();
	int16 boneId = pCharacter ? pCharacter->GetIDefaultSkeleton().GetJointIDByName("Def_Face_JNT") : -1;
	if (boneId < 0)
		return;

	const Vec3 localDebugLocation = pCharacter->GetISkeletonPose()->GetAbsJointByID((int32)boneId).t;
	const Vec3 woldDebugLocation = GetEntity()->GetWorldTM().TransformPoint( localDebugLocation );

	gEnv->pRenderer->DrawLabel( woldDebugLocation, 1.5f, "Health %.2f - Max(%.2f)\nStage: %d", 
		m_health.GetHealth(), m_health.GetHealthMax(), ((int)m_fightStage) + 1 );
}

#endif
