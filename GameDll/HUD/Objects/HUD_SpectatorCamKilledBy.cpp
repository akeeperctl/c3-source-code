#include "StdAfx.h"

#include "HUD_SpectatorCamKilledBy.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDCVars.h"
#include "HUD/IHUDAsset.h"

#include "Player.h"
#include "Dogtag.h"
#include "PersistantStats.h"
#include "HUD/ScreenLayoutManager.h"
#include "LocalPlayerComponent.h"
#include "Utility/CryWatch.h"

#include "Network/Lobby/GameLobby.h"

///////////////////////////////////////////////////////////////////////////////

CHUD_SpectatorCamKilledBy::CHUD_SpectatorCamKilledBy()
	: m_playerNameText(NULL)
	, m_playerScoreText(NULL)
	, m_killerNameText(NULL)
	, m_killerName2Text(NULL)
	, m_killerScoreText(NULL)
	, m_healthBar(NULL)
	, m_healthBarValue(NULL)
	, m_armourBar(NULL)
	, m_armourBarValue(NULL)
	, m_killerName("")
	, m_valid(false)
{
}

CHUD_SpectatorCamKilledBy::~CHUD_SpectatorCamKilledBy()
{
}

void CHUD_SpectatorCamKilledBy::Init( void )
{
	IHUDAsset* pStats = GetAsset("Stats");
	
	// Init the strings.
	HUD_FLASHVAROBJ_REG( pStats, "text2.PlayerName", m_playerNameText );
	HUD_FLASHVAROBJ_REG( pStats, "text2.PlayerScore", m_playerScoreText );

	HUD_FLASHVAROBJ_REG( pStats, "text1.EnemyName1", m_killerNameText );
	HUD_FLASHVAROBJ_REG( pStats, "text2.EnemyName2", m_killerName2Text );
	HUD_FLASHVAROBJ_REG( pStats, "text2.EnemyScore", m_killerScoreText );

	HUD_FLASHVAROBJ_REG( pStats, "text1.HealthBar", m_healthBar );
	HUD_FLASHVAROBJ_REG( pStats, "text1.HealthBar.Text2", m_healthBarValue );
	HUD_FLASHVAROBJ_REG( pStats, "text1.ArmorBar", m_armourBar );
	HUD_FLASHVAROBJ_REG( pStats, "text1.ArmorBar.Text2", m_armourBarValue );
}

void CHUD_SpectatorCamKilledBy::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_playerNameText );
	HUD_FLASHOBJ_SAFERELEASE( m_playerScoreText );

	HUD_FLASHOBJ_SAFERELEASE( m_killerNameText );
	HUD_FLASHOBJ_SAFERELEASE( m_killerName2Text );
	HUD_FLASHOBJ_SAFERELEASE( m_killerScoreText );

	HUD_FLASHOBJ_SAFERELEASE( m_healthBar );
	HUD_FLASHOBJ_SAFERELEASE( m_healthBarValue );
	HUD_FLASHOBJ_SAFERELEASE( m_armourBar );
	HUD_FLASHOBJ_SAFERELEASE( m_armourBarValue );
}

void CHUD_SpectatorCamKilledBy::StateActivated( const bool active )
{
	if(!active)
	{
		m_valid = false;
	}
	else
	{
		// Prepare
		if(!m_valid)
		{
			IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
			if( pActor )
			{
				// Update the stats.
				CPlayer* pPlayer = static_cast<CPlayer*>( pActor );
				const EntityId playerId = pPlayer->GetEntityId();
				const EntityId killerId = pPlayer->GetSpectatorTarget();
				m_valid = RetrieveStatsAndUpdateStrings( playerId, killerId );
			}
		}
	}

	THOSpectatorKilledByParent::StateActivated(active);
}

void CHUD_SpectatorCamKilledBy::Update( float fdeltatime )
{
	IActor* pActor = g_pGame->GetIGameFramework()->GetClientActor();
	if( !pActor || !m_valid )
	{
		return;
	}

	CRY_ASSERT_MESSAGE( pActor->GetSpectatorMode()==CActor::eASM_Killer, "Should be in Killer mode." );

	// Update the strings that change per frame.
	CPlayer* pPlayer = static_cast<CPlayer*>( pActor );
	const EntityId playerId = pPlayer->GetEntityId();
	const EntityId killerId = pPlayer->GetSpectatorTarget();
	UpdateChangingStrings( playerId, killerId );


	// Update the hud Assests.
	IHUDAsset* pStats = GetAsset("Stats");
	pStats->Update(fdeltatime);
}

void CHUD_SpectatorCamKilledBy::Draw( void )
{
	IHUDAsset* pStats = GetAsset("Stats");
	pStats->Draw();
}

bool CHUD_SpectatorCamKilledBy::RetrieveStatsAndUpdateStrings(EntityId a, EntityId b)
{
	bool bRet = false;

	CPersistantStats* pPersistantStats = CPersistantStats::GetInstance();
	if( pPersistantStats )
	{
		const CActor* pActorA = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(a));
		if( pActorA )
		{
			//if( !pActorA->IsFriendlyEntity(b) )
			{
				bRet = true;

				char idStringA[32];
				_snprintf(idStringA, sizeof(idStringA),"%d",a);
				char idStringB[32];
				_snprintf(idStringB, sizeof(idStringB),"%d",b);

				CryFixedStringT<DISPLAY_NAME_LENGTH> displayNameA("");
				CryFixedStringT<DISPLAY_NAME_LENGTH> displayNameB("");
				if (CGameLobby *pGameLobby = g_pGame->GetGameLobby())
				{
					if (!pGameLobby->GetPlayerDisplayNameFromEntity(a, displayNameA))
					{
#ifndef _RELEASE
						// If we're tracking an actor then the name lookup should have succeeded - show error text
						if (!g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(a))
#endif
						{
							displayNameA = "";
							bRet = false;
						}
					}
					if (!pGameLobby->GetPlayerDisplayNameFromEntity(b, displayNameB))
					{
#ifndef _RELEASE
						// If we're tracking an actor then the name lookup should have succeeded - show error text
						if (!g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(b))
#endif
						{
							displayNameB = "";
							bRet = false;
						}
					}
				}

				m_playerNameText->SetText(displayNameA.c_str());
				m_killerNameText->SetText(displayNameB.c_str());
				m_killerName2Text->SetText(displayNameB.c_str());
				m_killerName = displayNameB;

				char scoreString[32];
				int score = 0;

				score = pPersistantStats->GetStatForActorThisSession(EMPS_EnemyKilled,idStringB,a);
				_snprintf(scoreString, sizeof(scoreString),"%d",score);
				m_playerScoreText->SetText(scoreString);

				score = pPersistantStats->GetStatForActorThisSession(EMPS_EnemyKilled,idStringA,b);
				_snprintf(scoreString, sizeof(scoreString),"%d",score);
				m_killerScoreText->SetText(scoreString);
			}
		}
	}

	return bRet;
}

void CHUD_SpectatorCamKilledBy::UpdateChangingStrings( EntityId a, EntityId b )
{
	const CActor* pActorB = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(b));
	if( pActorB )
	{
		const int health = pActorB->GetHealthAsRoundedPercentage();
		int armour = 0;

		if(health!=0 && !pActorB->IsDead())
		{
			if(CNanoSuit* pNanoSuit = pActorB->GetNanoSuit())
			{
				const SNanoSuitEnergy& energy = pNanoSuit->GetGameParams().GetSpecificEnergy(eNEB_Default);
				const float maxEnergy = energy.GetMaxEnergy();
				if( maxEnergy>0.01f )
				{
					armour = int_round((energy.Get()/maxEnergy)*100.f);
				}
			}
		}

		m_healthBar->GotoAndStop(health<1?1:health>100?100:health);
		m_armourBar->GotoAndStop(armour<1?1:armour>100?100:armour);

		CryFixedStringT<32> text;
		text.Format("%.3d", health);
		m_healthBarValue->SetText(text.c_str());
		text.Format("%.3d", armour);
		m_armourBarValue->SetText(text.c_str());
	}
}


