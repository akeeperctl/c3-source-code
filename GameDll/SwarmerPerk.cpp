#include "StdAfx.h"
#include "SwarmerPerk.h"

#include "PlayerPluginEventDistributor.h"
#include "Player.h"
#include "ItemSystem.h"
#include "Audio/Announcer.h"
#include "Weapon.h"
#include "PlayerProgression.h"
#include "GameRulesModules/IGameRulesObjectivesModule.h"
#include "AntiCheat/ServerCheatMonitor.h"
#include "GameRules.h"

#define SWARMER_ITEM_NAME "swarmer"
#define SWARMER_ANNOUNCE_AVAILABLE "SwarmerAvailable"
#define SWARMER_ANNOUNCE_INCOMING "SwarmerIncoming"

CSwarmerPerk::CSwarmerPerk()
	: m_requested(false)
	, m_activated(false)
{
}

CSwarmerPerk::~CSwarmerPerk()
{
}

void CSwarmerPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	m_requested = false;
	m_activated = false;

	CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_TEAMPERK_CLIENT);

	CBasePerk::Enter(pEventDist);

	QueueUpAvailableAnnouncement();

	pEventDist->RegisterEvent(this, EPE_ActivateTeamPerk);
}

void CSwarmerPerk::HandleEvent( EPlayerPlugInEvent perkEvent, void* data )
{
	if(perkEvent == EPE_ActivateTeamPerk && m_ownerPlayer->IsClient() && !m_requested && CanRequest())
	{
		m_requested = true;
		CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_TEAMPERK_CLIENT);
	}
}

bool CSwarmerPerk::CanRequest() const
{
	IGameRulesObjectivesModule *pObjectivesModule = g_pGame->GetGameRules()->GetObjectivesModule();
	if(pObjectivesModule)
	{
		//Disallow swarmer usage requests whilst using carry objective.
		if(pObjectivesModule->CheckIsPlayerEntityUsingObjective(m_ownerPlayer->GetEntityId()))
		{
			return false;
		}
	}

	//Disallow swarmer usage requests whilst dead, swimming or in a vehicle.
	return	!m_ownerPlayer->IsDead() &&
		!m_ownerPlayer->IsSwimming() &&
		!m_ownerPlayer->GetLinkedVehicle();
}

void CSwarmerPerk::NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags )
{
	if(aspect == CPlayer::ASPECT_PERK_TEAMPERK_CLIENT)
	{
		ser.Value("m_requested", m_requested, 'bool');
	}
}

void CSwarmerPerk::Update( const float dt )
{
	if(m_requested && !m_activated)
	{
		if(m_ownerPlayer->GetPickAndThrowEntity())
		{
			m_ownerPlayer->ExitPickAndThrow();
		}

		if(gEnv->bServer)
		{
			SvActivate();
		}
	}

	if(UpdateQueuedAvailableAnnouncement(dt))
	{
		CAnnouncer::GetInstance()->Announce(SWARMER_ANNOUNCE_AVAILABLE, CAnnouncer::eAC_inGame);
	}
}

void CSwarmerPerk::SvActivate()
{
	// If you can't request it, then you definitely can't activate; cancel.
	if(!CanRequest())
	{
		SvOnComplete(0);
		return;
	}

	CWeapon* pCurrentWeapon = NULL;
	if(IItem* pItem = m_ownerPlayer->GetCurrentItem())
	{
		if(pCurrentWeapon = static_cast<CWeapon*>(pItem->GetIWeapon()))
		{
			// Wait until the player is not firing.
			if(m_ownerPlayer->IsClient() && pCurrentWeapon->IsFiring())
			{
				return;
			}
			if(pCurrentWeapon->AreAnyItemFlagsSet(CItem::eIF_Unholstering))
			{
				return;
			}
		}
	}

	if(SActorStats* pStats = m_ownerPlayer->GetActorStats())
	{
		if(IItem* pMountedGun = g_pGame->GetIGameFramework()->GetIItemSystem()->GetItem(pStats->mountedWeaponID))
		{
			pMountedGun->StopUse( m_ownerPlayer->GetEntityId() );
		}
	}

	if(pCurrentWeapon && pCurrentWeapon->IsHeavyWeapon()) 
	{
		pCurrentWeapon->StopUse( m_ownerPlayer->GetEntityId() );
	}

	if(!m_ownerPlayer->CanSwitchItems())
	{
		return;
	}

	if(pCurrentWeapon && pCurrentWeapon->IsBusy())
	{
		return;
	}

	if(CServerCheatMonitor * pServerCheatMonitor = g_pGame->GetServerSideCheatMonitor())
	{
		if(!pServerCheatMonitor->AttemptTeamPerkActivation(m_ownerPlayer, ePerk_Swarmer))
		{
			// If AntiCheat denies, you get nothing!
			SvOnComplete(0);
			return;
		}
	}

	SEntitySpawnParams params;
	params.sName = SWARMER_ITEM_NAME;
	params.pClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(SWARMER_ITEM_NAME);
	params.nFlags |= (ENTITY_FLAG_NO_PROXIMITY|ENTITY_FLAG_NEVER_NETWORK_STATIC);

	IEntity* pSwarmerEntity = gEnv->pEntitySystem->SpawnEntity(params);
	CRY_ASSERT(pSwarmerEntity);
	
	SvOnComplete(pSwarmerEntity->GetId());
}

void CSwarmerPerk::SvOnComplete( const EntityId swarmerId )
{
	m_requested = false;
	
	if(swarmerId)
		m_activated = true;

	m_ownerPlayer->GetGameObject()->InvokeRMIWithDependentObject( CPlayer::ClSwarmerPerkComplete(), CPlayer::EntityParams(swarmerId), eRMI_ToRemoteClients, swarmerId);
	CommonOnComplete(swarmerId);
}

IMPLEMENT_RMI(CPlayer, ClSwarmerPerkComplete)
{
	if(CSwarmerPerk* pSwarmerPerk = static_cast<CSwarmerPerk*>(this->GetPerkInstance(ePerk_Swarmer)))
	{
		pSwarmerPerk->ClOnComplete(params.entityId);
	}
	return true;
}

void CSwarmerPerk::ClOnComplete(const EntityId swarmerId)
{
	CommonOnComplete(swarmerId);
}

void CSwarmerPerk::CommonOnComplete(const EntityId swarmerId)
{
	if(m_ownerPlayer->IsClient() && swarmerId)
	{
		if(CItem* pSwarmerItem = m_ownerPlayer->GetItem(swarmerId))
		{
			m_ownerPlayer->UseItem(swarmerId);
		}

		CPlayerProgression::GetInstance()->Event(EPP_Swarmer);


		STeamPerkActivated perkdata(m_perkId);
		m_ownerPlayer->SendPerkEvent(EPE_TeamPerkActivated, &perkdata);

		CancelQueuedAvailableAnnouncement();	// no need to announce this perk now we've just used it!
	}


	CAnnouncer::GetInstance()->Announce(m_ownerPlayer->GetEntityId(), SWARMER_ANNOUNCE_INCOMING, CAnnouncer::eAC_inGame);

	m_ownerPlayer->SetPerkActive(m_perkId, false);
}

