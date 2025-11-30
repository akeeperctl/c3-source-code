/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios, 2009.
-------------------------------------------------------------------------
$Id$
$DateTime$

-------------------------------------------------------------------------
History:
- 04:12:2009   10:30 : Created by Ben Parbury

*************************************************************************/
#include "StdAfx.h"
#include "Dogtag.h"

#include "Player.h"
#include "GameRules.h"
#include "PlayerProgression.h"
#include "DogTagProgression.h"
#include "Network/Lobby/GameAchievements.h"
#include "Network/Lobby/GameLobbyData.h"
#include "Network/Lobby/GameLobby.h"
#include "HUD/HUD.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUDCVars.h"
#include "Utility/StringUtils.h"
#include "ItemResourceCache.h"
#include "RecordingSystem.h"

const static float k_dogtagLifetimeTimer = 30.0f;

#define DOGTAG_CLASS_NAME "Dogtag"

//====================================================

//----------------------------------------------------
void CDogtag::STagInfo::Clear()
{
	memset(this, 0, sizeof(*this));
}

//----------------------------------------------------
void CDogtag::STagInfo::AssignFromEntity(EntityId eid)
{
	m_ownerId = eid;

	if (IEntity* e=gEnv->pEntitySystem->GetEntity(eid))
	{
		cry_strncpy(m_ownerName, e->GetName(), sizeof(m_ownerName));

		IActor*  actor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(eid);

		CPlayer*  player = ((actor != NULL && actor->IsPlayer()) ? (CPlayer*)actor : NULL);
		CRY_ASSERT(!gEnv->bMultiplayer || player);
		if (player)
		{
			// Get clan name from game lobby
			CryFixedStringT<CLAN_TAG_LENGTH> clanTag;

			if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
			{
				pGameLobby->GetClanTagFromChannelId(actor->GetChannelId(), clanTag);
			}
			
			cry_strncpy(m_clanName, clanTag.c_str(), sizeof(m_clanName));

			int  xp, rank, defaultMode, stealth, armour, dtstyle, dtid, special, reincarnations;
			player->GetPlayerProgressions(&xp, &rank, &defaultMode, &stealth, &armour, &dtstyle, &dtid, &special, &reincarnations);

			m_xp = xp;
			m_rank = min( rank, CPlayerProgression::GetMaxDisplayableRank() );
			m_reincarnations = reincarnations;
			m_currentSkinStyle = dtstyle;
			m_currentSkin = dtid;
			m_special = special;
		}
	}
}

string CDogtag::STagInfo::GetTexturePath( const bool forFlash ) const
{
	if (m_currentSkin >= 0)
	{
		return string().Format("%sTextures/HUD/c3_HUD_Dog_Tags/%s/skin%03d.dds", forFlash?"img://":"", CDogtag::GetStyleName(m_currentSkinStyle), m_currentSkin);
	}
	else
	{
		return string();
	}
}

#ifndef _RELEASE
//----------------------------------------------------
void CDogtag::STagInfo::OutputLog()
{
	CryLog("Dogtag Info: %s %s %s", m_ownerName?m_ownerName:"<null>", m_clanName?m_clanName:"<null>", m_localPlayer?"local":"not local");
	CryLog("\txp: %u, rank:%u, reincarnations:%u", m_xp, m_rank, m_reincarnations );
	CryLog("\tdogtag id: %u, style:%u", m_currentSkin, m_currentSkinStyle);
}
#endif

//====================================================

//----------------------------------------------------
CDogtag::CDogtag()
{
	m_info.Clear();
	m_inairFxSlot = -1;
	m_ongroundFxSlot = -1;
	m_timer = k_dogtagLifetimeTimer;
	m_pickedUp = false;
}

//----------------------------------------------------
CDogtag::~CDogtag()
{
}

//----------------------------------------------------
void CDogtag::PostInit( IGameObject * pGameObject )
{
	CItem::PostInit(pGameObject);

	if(g_pGameCVars->i_dogtag_useparticlephysics)
	{
		pe_params_particle particleParams;
	
		ISurfaceType* pSurfaceType = gEnv->p3DEngine->GetMaterialManager()->GetSurfaceTypeManager()->GetSurfaceTypeByName("mat_metal_hollow");

		particleParams.flags = particle_no_impulse | particle_no_self_collisions;

		if(g_pGameCVars->i_dogtag_nospin)
		{
			particleParams.flags |= particle_no_spin;
		}

		if(g_pGameCVars->i_dogtag_noroll)
		{
			particleParams.flags |= particle_no_roll;
		}

		if(g_pGameCVars->i_dogtag_constantorientation)
		{
			particleParams.flags |= particle_constant_orientation;
		}

		if(g_pGameCVars->i_dogtag_nopathalign)
		{
			particleParams.flags |= particle_no_path_alignment;
		}
		
		particleParams.mass = m_sharedparams->params.mass;
		particleParams.size = g_pGameCVars->i_dogtag_size;
		particleParams.thickness = g_pGameCVars->i_dogtag_thickness;
		particleParams.surface_idx = pSurfaceType ? pSurfaceType->GetId() : 0;
		particleParams.gravity = Vec3(0.f, 0.f, g_pGameCVars->i_dogtag_gravity);
		particleParams.waterGravity = Vec3(0.f, 0.f, g_pGameCVars->i_dogtag_gravity);
		particleParams.minBounceVel = g_pGameCVars->i_dogtag_minBounceVel;
		particleParams.minVel = g_pGameCVars->i_dogtag_minVel;
		particleParams.iPierceability = g_pGameCVars->i_dogtag_pierceability;
		particleParams.normal = Vec3(g_pGameCVars->i_dogtag_normalX, g_pGameCVars->i_dogtag_normalY, g_pGameCVars->i_dogtag_normalZ);
		particleParams.collTypes = ent_static | ent_terrain;

		SEntityPhysicalizeParams params;
		params.type = PE_PARTICLE;
		params.mass = m_sharedparams->params.mass;
		params.pParticle = &particleParams;	

		GetEntity()->Physicalize(params);
	}
	else
	{
	
		Physicalize(true, true);
		SetAspectProfile(eEA_Physics, eIPhys_PhysicalizedRigid);
	
		IEntityPhysicalProxy *pPhysics = GetPhysicalProxy();
		if (pPhysics)
		{
			if (IPhysicalEntity* pPhyEnt=pPhysics->GetPhysicalEntity())
			{
				// turn off all collisions except with background (note: by leaving pe_params_part.ipart undefined, all the geom flags will changed)
				pe_params_part  pp;
				pp.flagsAND = geom_colltype_solid;
				pPhyEnt->SetParams(&pp);
			}
		}	
	}

	GetEntity()->EnablePhysics(true);

	EnableUpdate(true, eIUS_General);
	EnableUpdate(false, eIUS_Scheduler);

	if(!m_sharedparams->pDogTagParams)
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "DOGTAG PARAMS: Item of type CDogtag is missing it's dogtag params!");
		return;
	}

	if (IParticleEffect* pParticle=g_pGame->GetGameSharedParametersStorage()->GetItemResourceCache().GetParticleEffectCache().GetCachedParticle(m_sharedparams->pDogTagParams->inairFxName.c_str()))
	{
		m_inairFxSlot = GetEntity()->LoadParticleEmitter(m_inairFxSlot, pParticle);
	}
	else
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "DOGTAG PARAMS:Unable to get effect %s!", m_sharedparams->pDogTagParams->inairFxName.c_str());
	}

	if (IParticleEffect* pParticle=g_pGame->GetGameSharedParametersStorage()->GetItemResourceCache().GetParticleEffectCache().GetCachedParticle(m_sharedparams->pDogTagParams->ongroundFxName.c_str()))
	{
		m_ongroundFxSlot = GetEntity()->LoadParticleEmitter(m_ongroundFxSlot, pParticle);
		if (m_ongroundFxSlot != -1)
		{
			if (IParticleEmitter* pEmitter=GetEntity()->GetParticleEmitter(m_ongroundFxSlot))
			{
				pEmitter->Activate(false);
			}
		}
	}
	else
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "DOGTAG PARAMS:Unable to get effect %s!", m_sharedparams->pDogTagParams->ongroundFxName.c_str());
	}

	if( g_pGameCVars->i_dogtag_lifetime != 0.0f )
	{
		m_timer = g_pGameCVars->i_dogtag_lifetime;
	}
}

//----------------------------------------------------
void CDogtag::PickUp(EntityId pickerId, bool sound, bool select, bool keepHistory, const char *setup)
{
	CRY_ASSERT(pickerId == gEnv->pGame->GetIGameFramework()->GetClientActorId());

	if (m_pickedUp)
	{
		return;
	}
	
	if(!m_sharedparams->pDogTagParams)
	{
		CryWarning(VALIDATOR_MODULE_GAME, VALIDATOR_ERROR, "DOGTAG PARAMS: Item of type CDogtag is missing it's dogtag params!");
		return;
	}
	
	CPlayer* pPlayer = static_cast<CPlayer*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
	if(pPlayer)
	{
		CDogTagProgression::UDTPEventData  dtpdata;
		dtpdata.pickedUp.tagInfo = &m_info;
		CDogTagProgression::GetInstance()->Event(eDTPE_PickedUp, &dtpdata);

		CPlayerProgression::GetInstance()->Event(EPP_DogtagCollection, false, &m_info);

		pPlayer->SendPerkEvent(EPE_DogtagPickedUp);
	}

	CAudioSignalPlayer::JustPlay(m_sharedparams->pDogTagParams->pickupAudio, GetEntity()->GetWorldPos());

	if (m_inairFxSlot != -1)
	{
		if (IParticleEmitter* pEmitter=GetEntity()->GetParticleEmitter(m_inairFxSlot))
		{
			pEmitter->Activate(false);
		}
	}

	if (m_ongroundFxSlot != -1)
	{
		if (IParticleEmitter* pEmitter=GetEntity()->GetParticleEmitter(m_ongroundFxSlot))
		{
			pEmitter->Activate(false);
		}
	}

	gEnv->pEntitySystem->RemoveEntity(GetEntityId());
	m_pickedUp = true;  // because the RemoveEntity() call won't necessarily be immediate
}

//-----------------------------------------------------
void CDogtag::PickUpAmmo(EntityId pickerId)
{
	PickUp(pickerId);
}

//----------------------------------------------------
void CDogtag::Update( SEntityUpdateContext& ctx, int slot)
{
	CRY_ASSERT_MESSAGE(slot == eIUS_General, "CDogtag::Update should only be general");
	m_timer -= ctx.fFrameTime;
	if (m_timer >= 0.0f)
	{
		if (IEntityPhysicalProxy* pPhysics=GetPhysicalProxy())
		{
			pe_status_awake  phyAwake;
			if (pPhysics->GetPhysicalEntity()->GetStatus(&phyAwake) == 0)  // dogtag has landed (hopefully)
			{
				if (m_inairFxSlot != -1)
				{
					if (IParticleEmitter* pEmitter=GetEntity()->GetParticleEmitter(m_inairFxSlot))
					{
						pEmitter->Activate(false);
					}
				}

				const CRecordingSystem* pRecordingSystem = g_pGame->GetRecordingSystem();
				const bool killCamPlayback = pRecordingSystem ? (pRecordingSystem->IsPlayingBack() || pRecordingSystem->IsPlaybackQueued()) : false;

				if (m_ongroundFxSlot != -1 && !killCamPlayback)
				{
					if (IParticleEmitter* pEmitter=GetEntity()->GetParticleEmitter(m_ongroundFxSlot))
					{
						pEmitter->Activate(true);
					}
				}
			}
		}
	}
	else
	{
		RemoveEntity(true);
	}
}

//----------------------------------------------------
//Static
void CDogtag::SetSpawnParams(SEntitySpawnParams* pOutParams, Vec3* pOutImpulse, IEntity* pSpawnAtEntity, const bool dbgDrawImpulse)
{
	const CHUDCVars*  hudCVars = g_pGame->GetHUD()->GetCVars();

	Vec3  pos;
	AABB  aabb;
	pSpawnAtEntity->GetWorldBounds(aabb);
	pos = aabb.GetCenter();
	pos.z += hudCVars->hud_dogtagsSpawnHeightBump;

	Ang3  rotation = pSpawnAtEntity->GetWorldAngles();

	if (pOutImpulse)
	{
		const float  angRadZ = DEG2RAD(hudCVars->hud_dogtagsSpawnImpulseAngDegZ);

		Matrix33  mtxRotZ = Matrix33::CreateRotationZ(rotation.z);

		Vec3  impulse (0.f, cos_tpl(angRadZ), sin_tpl(angRadZ));
		impulse = (mtxRotZ * impulse);

		pos += (hudCVars->hud_dogtagsSpawnDirectionalBump * impulse);

		impulse = (hudCVars->hud_dogtagsSpawnImpulseMag * impulse);

#ifndef _RELEASE
		if (dbgDrawImpulse)
		{
			if (IRenderAuxGeom* pAux=gEnv->pRenderer->GetIRenderAuxGeom())
			{
				static const int  flags3D = e_Mode3D | e_AlphaBlended | e_DrawInFrontOn | e_FillModeSolid | e_CullModeNone | e_DepthWriteOff | e_DepthTestOff;
				pAux->SetRenderFlags(flags3D);

				const Vec3  p1 = pos;
				const Vec3  p2 = (p1 + impulse);
				const ColorF  col (1.f, 0.f, 0.f, 1.f);
				pAux->DrawLine(p1, col, p2, col, 1.f);
			}
		}
#endif

		(*pOutImpulse) = impulse;
	}

	if (pOutParams)
	{
		static IEntityClass*  pDogtagClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(DOGTAG_CLASS_NAME);

		pOutParams->pClass = pDogtagClass;
		pOutParams->vPosition = pos;
		pOutParams->qRotation = Quat(rotation);
		pOutParams->nFlags |= ENTITY_FLAG_CLIENT_ONLY;
	}
}

//----------------------------------------------------
//Static
void CDogtag::SpawnDogtag(EntityId shooterId, EntityId victimId)
{
	const EntityId clientId = gEnv->pGame->GetIGameFramework()->GetClientActorId();
	if(ShouldSpawnDogtag(clientId, shooterId, victimId))
	{
			IEntity *pSpawnAtEntity = gEnv->pEntitySystem->GetEntity(victimId);
			if (pSpawnAtEntity)
			{
				// Spawn entity

				SEntitySpawnParams  params;
				Vec3  impulse;
				SetSpawnParams(&params, &impulse, pSpawnAtEntity, false);

				CryFixedStringT<16>  sName;
				sName.Format("Dogtag_%i", pSpawnAtEntity->GetId());
				params.sName = sName.c_str();

				IEntity *pSpawnedEntity = gEnv->pEntitySystem->SpawnEntity(params, true);
				if (pSpawnedEntity)
				{
					CryLog("Spawned dogtag - %s, %d", pSpawnedEntity->GetName(), pSpawnedEntity->GetId());

					if (CDogtag* pDogtag=static_cast<CDogtag*>(g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(pSpawnedEntity->GetId())))
					{
						pDogtag->m_info.AssignFromEntity(victimId);

						if(ShouldAutoCollectDogtag(clientId))
						{
							AutoCollectDogtag(pDogtag, clientId);
						}
						else
						{
							if (IEntityPhysicalProxy* pPhysics=pDogtag->GetPhysicalProxy())
							{
								pPhysics->AddImpulse(-1, Vec3(0.0f,0.0f,0.0f), impulse, false, 1.0f);
							}
						}
					}
				}
		}
	}
}

/*static */const char* CDogtag::GetStyleName(SStyle::EEnum style)
{
	switch (style)
	{
		
	case CDogtag::SStyle::general:
		return "general";
	case CDogtag::SStyle::nanosuit:
		return "nanosuit";
	case CDogtag::SStyle::weapons:
		return "weapons";
	case CDogtag::SStyle::challenges:
		return "challenges";
	case CDogtag::SStyle::social1:
		return "social1";
	case CDogtag::SStyle::social2:
		return "social2";
	case CDogtag::SStyle::levels:
		return "levels";
	case CDogtag::SStyle::special:
		return "special";

	default:
		CRY_ASSERT_MESSAGE(0,"Unknwon dogtag style");
		break;
	};

	return 0;
}

//Static
bool CDogtag::ShouldSpawnDogtag(const EntityId clientId, const EntityId shooterId, const EntityId victimId)
{
	CGameRules *pGameRules = g_pGame->GetGameRules();
	EGameMode gameMode = pGameRules->GetGameMode();
	if ( (gameMode == eGM_Assault) ||	(gameMode == eGM_AllOrNothing) || (gameMode == eGM_Gladiator) || (!g_pGameCVars->g_allowTeamPerks) || !pGameRules->HasGameActuallyStarted() )
	{
		return false;
	}

	if(shooterId == clientId && victimId != clientId && g_pGame->GetHUD()->GetCVars()->hud_dogtagsEnable == 1 && gEnv->bMultiplayer)
	{
		CActor* pTargetActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(victimId));
		if (pTargetActor && !pTargetActor->IsFriendlyEntity(shooterId))
		{
			return true;
		}
	}

	return false;
}

//Static
bool CDogtag::ShouldAutoCollectDogtag(const EntityId clientId)
{
	if (CActor* pClientActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(clientId)))
	{
		if(pClientActor->IsPlayer())
		{
			CPlayer* pClientPlayer = static_cast<CPlayer*>(pClientActor);
			if(pClientPlayer->IsPerkActive(ePerk_Dogtag))
			{
				return true;
			}
		}
	}

	return false;
}

//Static
void CDogtag::AutoCollectDogtag(CDogtag* pDogtag, const EntityId clientId)
{
	pDogtag->PickUp(clientId);
}

//Static
void CDogtag::CacheDogtagGeometry()
{
	// Precache dogtag geometry / textures
	CGameSharedParametersStorage* pGameParamsStorage = g_pGame->GetGameSharedParametersStorage();
	IEntityClass* pItemClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(DOGTAG_CLASS_NAME);
	if (pItemClass)
	{
		CItemSharedParams *pSharedParams = pGameParamsStorage->GetItemSharedParameters(DOGTAG_CLASS_NAME, false);
		if(pSharedParams)
		{
			pSharedParams->CacheResources(pGameParamsStorage->GetItemResourceCache(), pItemClass);
		}
		else
		{
			GameWarning("Failed to find item params for dogtag");
		}
	}
}

#ifndef _RELEASE
//Static
void	CDogtag::DbgDrawDogtagImpulse(IEntity* pSpawnAtEntity)
{
	if (pSpawnAtEntity)
	{
		Vec3  impulse;
		SetSpawnParams(NULL, &impulse, pSpawnAtEntity, true);
	}
}
#endif

#undef DOGTAG_CLASS_NAME
