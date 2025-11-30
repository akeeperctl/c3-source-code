#include "StdAfx.h"
#include "EMPBlastPerk.h"

#include "Player.h"
#include "Audio/Announcer.h"
#include "PlayerPluginEventDistributor.h"
#include "Effects/GameEffects//HudInterferenceGameEffect.h"
#include "HUD/HUDEventDispatcher.h"
#include "HUD/HUD_BootSystem.h"
#include "Weapon.h"
#include "ScreenEffects.h"
#include "Battlechatter.h"
#include "PlayerProgression.h"
#include "AntiCheat/ServerCheatMonitor.h"

#define EMP_BLAST_SOUND_ACTIVATE_FP "EMP_Activate_FP"
#define EMP_BLAST_SOUND_ACTIVATE_TP "EMP_Activate_3P"
#define EMP_BLAST_SOUND_ATTACKED_FP "EMP_Attacked_FP"
#define EMP_BLAST_SOUND_ATTACKED_TP	"EMP_Attacked_3P"

#define EMP_BLAST_ANNOUNCE_READY "EMPBlastAvailable"
#define EMP_BLAST_ANNOUNCE_ACTIVATED "EMPBlastActivated"

TMFXEffectId CEMPBlastPerk::s_empEffectId = InvalidEffectId;

#if !defined(_RELEASE)
#define DbgLog(...) CryLog((string().Format(__VA_ARGS__)).c_str());
#else
#define DbgLog(...) (void)0
#endif


CEMPBlastPerk::CEMPBlastPerk() : m_state(EBPS_Initial), m_timer(0.f)
{
	if(s_empEffectId == InvalidEffectId)
	{
		if(IMaterialEffects * pMFX = g_pGame->GetIGameFramework()->GetIMaterialEffects())
		{
			s_empEffectId = pMFX->GetEffectIdByName("player_fx", "player_focus_ping");
		}
	}	
}

CEMPBlastPerk::~CEMPBlastPerk()
{
}

void CEMPBlastPerk::Enter( CPlayerPluginEventDistributor* pEventDist )
{
	CBasePerk::Enter(pEventDist);

	QueueUpAvailableAnnouncement();

	m_timer = 0.f;

	if(m_ownerPlayer->IsClient())
	{
		OnSetState(EBPS_Initial);
	}

	pEventDist->RegisterEvent(this, EPE_ActivateTeamPerk);
}

void CEMPBlastPerk::Leave()
{
	if(m_state == EBPS_Active)
	{
		OnSetState(EBPS_Finished);
	}

	CBasePerk::Leave();
}

void CEMPBlastPerk::HandleEvent( EPlayerPlugInEvent perkEvent, void* data )
{
	if(perkEvent == EPE_ActivateTeamPerk && CanBeTriggered())
	{
		OnSetState(EBPS_Charging);
	}
}

void CEMPBlastPerk::ApplyRadarInterference()
{
	CPlayer* pLocalPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());

	if(pLocalPlayer && pLocalPlayer != m_ownerPlayer)
	{
		CGameRules * pGameRules = g_pGame->GetGameRules();
		bool bDifferentTeams = (pGameRules->GetTeamCount() < 2) || (pGameRules->GetTeam(m_ownerPlayer->GetEntityId()) != pGameRules->GetTeam(pLocalPlayer->GetEntityId()));

		if(bDifferentTeams)
		{
			if(CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect())
			{
				const bool bApplyInterferenceFilter = true;
				pHudInterferenceGameEffect->SetInterference(1.0f, bApplyInterferenceFilter);
			}
		}
	}
}

void CEMPBlastPerk::Update( const float dt )
{
	if( m_state == EBPS_Active )
	{
		ApplyRadarInterference();
	}

	if(m_timer)
	{
		m_timer -= dt;
		if(m_timer <= 0.f && m_ownerPlayer->IsClient())
		{
			if(m_state == EBPS_Charging)
			{
				OnSetState(EBPS_Active);
			}
			else if(m_state == EBPS_Active)
			{
				OnSetState(EBPS_Finished);
			}
		}
	}

	if (UpdateQueuedAvailableAnnouncement(dt))
	{
		CAnnouncer::GetInstance()->Announce(m_ownerPlayer->GetEntityId(), EMP_BLAST_ANNOUNCE_READY, CAnnouncer::eAC_inGame);
	}
}

void CEMPBlastPerk::NetSerialize( TSerialize ser, EEntityAspects aspect, uint8 profile, int flags )
{
	const EEMPBlastPerkState prevState = m_state;
	int newState = (int)m_state;
	ser.Value("m_state", newState, 'ui2');
	m_state = (EEMPBlastPerkState)newState;

	if(ser.IsReading() && m_state != prevState)
	{
		bool bRequestAccepted = true;
		if(prevState == EBPS_Initial && m_state == EBPS_Charging)
		{
			if(CServerCheatMonitor * pServerCheatMonitor = g_pGame->GetServerSideCheatMonitor())
			{
				bRequestAccepted = pServerCheatMonitor->AttemptTeamPerkActivation(m_ownerPlayer, ePerk_EMPBlast);
			}
		}

		if(bRequestAccepted)
		{
			OnSetState(m_state);
		}
	}
}

void CEMPBlastPerk::OnSetState( const EEMPBlastPerkState state )
{
	const bool isClientPerk = m_ownerPlayer->IsClient();

	switch(state)
	{
	case EBPS_Charging:
		{
			if(isClientPerk)
			{
				STeamPerkActivated perkdata(m_perkId);
				m_ownerPlayer->SendPerkEvent(EPE_TeamPerkActivated, &perkdata);
				CPlayerProgression::GetInstance()->Event(EPP_EMPBlast);

				m_timer = CPerkManager::GetInstance()->GetVars()->perk_EMPBlast_WarningDelay;
			}
		}
		break;
	case EBPS_Active:
		{
			if(isClientPerk)
			{
				m_timer = CPerkManager::GetInstance()->GetVars()->perk_EMPBlast_Length;
			}

			CPlayer* pLocalPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
			ApplyEMPEffects(true, pLocalPlayer);

			const EntityId ownerId = m_ownerPlayer->GetEntityId();
			if(pLocalPlayer && pLocalPlayer->GetEntityId() == ownerId)
			{
				CAudioSignalPlayer::JustPlay(EMP_BLAST_SOUND_ACTIVATE_FP, ownerId);
			}
			else
			{
				CAudioSignalPlayer::JustPlay(EMP_BLAST_SOUND_ACTIVATE_TP, ownerId);
			}

			CAnnouncer::GetInstance()->Announce(m_ownerPlayer->GetEntityId(), EMP_BLAST_ANNOUNCE_ACTIVATED, CAnnouncer::eAC_inGame);
			CancelQueuedAvailableAnnouncement(); // no need to announce this perk now we've just used it!
		}
		break;
	case EBPS_Finished:
		{
			m_ownerPlayer->SetPerkActive(m_perkId, false);
			m_timer = 0.f;

			CPlayer* pLocalPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
			ApplyEMPEffects(false, pLocalPlayer);

			if(pLocalPlayer)
			{
				if(CHudInterferenceGameEffect* pHudInterferenceGameEffect = g_pGame->GetHudInterferenceGameEffect())
				{
					const bool bApplyInterferenceFilter = false;
					pHudInterferenceGameEffect->SetInterference(0.0f, bApplyInterferenceFilter);
				}
			}
		}
		break;
	}

	m_state = state;

	if(isClientPerk)
	{
		CHANGED_NETWORK_STATE(m_ownerPlayer, CPlayer::ASPECT_PERK_TEAMPERK_CLIENT);
	}
}

void CEMPBlastPerk::ApplyEMPEffects( bool disable, CPlayer* pLocalPlayer )
{
	DbgLog("CEMPBlastPerk::ApplyEMPEffects() disable=%d; pLocalPlayer=%s", disable, pLocalPlayer ? pLocalPlayer->GetEntity()->GetName() : "NULL");

	if(CGameRules* pGameRules = g_pGame->GetGameRules())
	{
		IActorSystem* pActorSystem = g_pGame->GetIGameFramework()->GetIActorSystem();

		const EntityId ownerId = m_ownerPlayer->GetEntityId();
		const int ownerTeam = pGameRules->GetTeam(ownerId);

		//Do HUD Effects
		if(pLocalPlayer && pLocalPlayer != m_ownerPlayer)
		{
			EntityId localPlayerEntityId = pLocalPlayer->GetEntityId();
			bool bDifferentTeams = (ownerTeam != pGameRules->GetTeam(localPlayerEntityId)) || (pGameRules->GetTeamCount() < 2);
			
			//Do other HUD effect
			if(disable && bDifferentTeams)
			{				
				if(IMaterialEffects * pMFX = g_pGame->GetIGameFramework()->GetIMaterialEffects())
				{
					SMFXRunTimeEffectParams params;
					params.pos = pLocalPlayer->GetEntity()->GetWorldPos();
					pMFX->ExecuteEffect(s_empEffectId, params);
				}
			}

			if(CSuitVisorLayer * pVisor = pLocalPlayer->GetSuitVisor())
			{
				if(disable && bDifferentTeams)
				{
					pVisor->DrainEnergy();
				}

				pVisor->AllowRecharge(!(disable && bDifferentTeams));
			}

			//Update crosshair visibility (if we're not in pro mode). Always turn them back on, even if we're on the same team, to
			//	avoid any issues with team switching mid way through an EMP blast.
			if(bDifferentTeams || !disable)
			{
				if(!g_pGameCVars->g_modevarivar_proHud)
				{
					SHUDEvent event(eHUDEvent_OnCrosshairModeChanged);
					event.AddData(SHUDEventData(disable ? (int)CWeapon::eWeaponCrossHair_ForceOff : (int)CWeapon::eWeaponCrossHair_Default));
					CHUDEventDispatcher::CallEvent(event);
				}

				SHUDEvent hudEvent(eHUDEvent_HUDBoot);
				hudEvent.AddData(SHUDEventData(disable ? eBootAction_Malfunction : eBootAction_NormalState));
				CHUDEventDispatcher::CallEvent(hudEvent);
			}			

			if (disable && bDifferentTeams)
			{
				DbgLog("CEMPBlastPerk::ApplyEMPEffects() local player is a victim and we're disabling player.. playing sound attacked signal");
				CAudioSignalPlayer::JustPlay(EMP_BLAST_SOUND_ATTACKED_FP, localPlayerEntityId);
			}
		}

		SNanoSuitEvent empSuitEvent;
		empSuitEvent.event = eNanoSuitEvent_EMP_BLAST;
		empSuitEvent.bParam = disable;

		CGameRules::TPlayers players;
		if(!ownerTeam)
		{
			pGameRules->GetPlayers(players);
		}
		else
		{
			pGameRules->GetTeamPlayers(3 - ownerTeam, players);
		}

		CPlayer *nearestVictimPlayer=NULL;
		float nearestVictimDistance=FLT_MAX;
		Vec3 localPlayerPos;
		if (pLocalPlayer)
		{
			localPlayerPos = pLocalPlayer->GetEntity()->GetWorldPos();
		}

		CGameRules::TPlayers::const_iterator iter = players.begin();
		CGameRules::TPlayers::const_iterator end = players.end();
		while(iter != end)
		{
			if(*iter != ownerId)
			{
				if(CPlayer* pPlayer = static_cast<CPlayer*>(pActorSystem->GetActor(*iter)))
				{
					if (disable && pLocalPlayer)
					{
						Vec3 diff = localPlayerPos - pPlayer->GetEntity()->GetWorldPos();
						float lenSq = diff.GetLengthSquaredFloat();
						if (lenSq < nearestVictimDistance)
						{
							DbgLog("CEMPBlastPerk::ApplyEMPEffects() found a new victim player %s who is closer (%f) to the local player %s", pPlayer->GetEntity()->GetName(), lenSq, pLocalPlayer->GetEntity()->GetName());
							nearestVictimPlayer = pPlayer;
							nearestVictimDistance = lenSq;
						}
					}

					pPlayer->SendActorSuitEvent(empSuitEvent);
				}
			}

			++iter;
		}

		if(disable && pLocalPlayer)
		{
			if (nearestVictimPlayer)
			{
				DbgLog("CEMPBlastPerk::ApplyEMPEffects() found a valid nearestVictimPlayer playing sound attacked signal from that player");
				CAudioSignalPlayer::JustPlay(EMP_BLAST_SOUND_ATTACKED_TP, nearestVictimPlayer->GetEntityId());
			}

			if(CBattlechatter* pBattlechatter = pGameRules->GetBattlechatter())
			{
				const EntityId localPlayerEntityId = pLocalPlayer->GetEntityId();
				const bool isFriendly = (!ownerTeam && ownerId == localPlayerEntityId) || (ownerTeam && ownerTeam == pGameRules->GetTeam(localPlayerEntityId));
				pBattlechatter->EMPBlastActivated(ownerTeam, ownerTeam, isFriendly);
			}

			pLocalPlayer->SetClientSoundmood(CPlayer::ESoundmood_EMPBlasted);
		}
		else if(!disable && pLocalPlayer)
		{
			pLocalPlayer->SetClientSoundmood(pLocalPlayer->FindClientSoundmoodBestFit());
		}
	}
}

#undef DbgLog
