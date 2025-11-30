
#include "StdAfx.h"
#include "HUD_PerkIcons.h"
#include "PerkIconData.h"
#include "Player.h"
#include "HUD/HUDCVars.h"
#include "HUD/IHUDAsset.h"
#include "Utility/CryDebugLog.h"

//////////////////////////////////////////////////////////////////////

CHUD_PerkIcons* g_pPerkIcons = NULL;

//////////////////////////////////////////////////////////////////////

void CmdPerkSetFrame(IConsoleCmdArgs *pArgs);

//////////////////////////////////////////////////////////////////////

CHUD_PerkIcons::CHUD_PerkIcons()
{
	g_pPerkIcons = this;
	REGISTER_COMMAND("hud_perks_setFrame",CmdPerkSetFrame,VF_CHEAT,"Set the frame for the perk display.");

	m_perksAsset=NULL;
	m_fatalityPerkAsset=NULL;
	//m_teamPerkAsset=NULL;

	m_rootClip=NULL;
	//m_teamPerkRootClip=NULL;
	m_fatalityPerkRootClip=NULL;
	
#if !HUD_PERKS_PLAY_IN_FLASH
	m_frameAdvanceRemainder=0.f;
#endif

	m_state=PERK_ASSET_STATE_NOT_STARTED;
}

CHUD_PerkIcons::~CHUD_PerkIcons()
{
	g_pPerkIcons = NULL;
	IConsole* pConsole = gEnv->pConsole;
	if( pConsole )
	{
		pConsole->RemoveCommand("hud_perks_setFrame");
	}
}

void CHUD_PerkIcons::Init()
{
	// for using 2d asset
	//const char *perkFlashRoot="_root";
	//const char *teamPerkFlashRoot="_root";
	//const char *fatalityPerkFlashRoot="_root";
	
	// for all in one 3d asset
	const char *perkFlashRoot="PerkIcons";
	//const char *teamPerkFlashRoot="PerkIconsTeam";
	const char *fatalityPerkFlashRoot="PerkIconsFatality";

	m_perksAsset = GetAsset( "perkicons" );
	//m_teamPerkAsset = GetAsset( "teamperkicon" );
	m_fatalityPerkAsset = GetAsset( "fatalityperkicon" );

	HUD_FLASHVAROBJ_REG( m_perksAsset, perkFlashRoot, m_rootClip );
	//HUD_FLASHVAROBJ_REG( m_teamPerkAsset, teamPerkFlashRoot, m_teamPerkRootClip );
	HUD_FLASHVAROBJ_REG( m_fatalityPerkAsset, fatalityPerkFlashRoot, m_fatalityPerkRootClip );

	// move the asset to frame 10 so all the perk icon slots will exist to be setup below

	for( int i=0; i<HUD_PERK_SLOTS; i++ )
	{
		const int perkIdx = i+1;
		m_perkReps[i].Init( m_perksAsset, perkFlashRoot, "Message", perkIdx, CHUD_PerkIcon::ePerkIconFlag_hasPerkType );
	}

	//for( int i=0; i<HUD_TEAM_PERK_SLOTS; i++ )
	//{
	//	const int perkIdx = i+1;
	//	m_teamPerkReps[i].Init( m_teamPerkAsset, teamPerkFlashRoot, "TeamPerk", perkIdx, CHUD_PerkIcon::ePerkIconFlag_stopAtOutroStart|CHUD_PerkIcon::ePerkIconFlag_playOnGettingPerk|CHUD_PerkIcon::ePerkIconFlag_playAndWaitOnRemove|CHUD_PerkIcon::ePerkIconFlag_hasButton );
	//}

	for( int i=0; i<HUD_FATALITY_PERK_SLOTS; i++ )
	{
		const int perkIdx = i+1;
		m_fatalityPerkReps[i].Init( m_fatalityPerkAsset, fatalityPerkFlashRoot, "Message", perkIdx, CHUD_PerkIcon::ePerkIconFlag_stopAtOutroStart|CHUD_PerkIcon::ePerkIconFlag_playOnGettingPerk|CHUD_PerkIcon::ePerkIconFlag_hasPerkType|CHUD_PerkIcon::ePerkIconFlag_playAndWaitOnRemove|CHUD_PerkIcon::ePerkIconFlag_hasTimer );
	}	

	// reset counts
	for(int i=0; i<EPIT_NUM_TYPES; i++)
	{
		m_perkCounts[i] = 0;
	}
}

void CHUD_PerkIcons::PreDelete()
{
	for( int i=0; i<HUD_PERK_SLOTS; i++ )
	{
		m_perkReps[i].PreDelete();
	}

	//for( int i=0; i<HUD_TEAM_PERK_SLOTS; i++ )
	//{
	//	m_teamPerkReps[i].PreDelete();
	//}

	for( int i=0; i<HUD_FATALITY_PERK_SLOTS; i++ )
	{
		m_fatalityPerkReps[i].PreDelete();
	}

	HUD_FLASHOBJ_SAFERELEASE( m_rootClip ); 
	//HUD_FLASHOBJ_SAFERELEASE( m_teamPerkRootClip );
	HUD_FLASHOBJ_SAFERELEASE( m_fatalityPerkRootClip );
}

void CHUD_PerkIcons::Draw( void )
{
	m_perksAsset->Draw();
	//m_teamPerkAsset->Draw();
	m_fatalityPerkAsset->Draw();
}

void CHUD_PerkIcons::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
		case eHUDEvent_OnSpawn:
			{
				CRY_DEBUG_LOG(jim, "CHUD_PerkIcons::OnHUDEvent() - eHUDEvent_OnSpawn - need to look for any perk icons that are disappearing and kill them straight away ");
				CGameRules *pGameRules = g_pGame->GetGameRules();
				for( int i=0; i<HUD_PERK_SLOTS; i++ )
				{
					if (pGameRules && pGameRules->IsKickVoteActive())
					{
						// If we are displaying vote kick, don't show perk icons (except fatality) 
						m_perkReps[i].Finished();
					}
					else
					{
						m_perkReps[i].HandlePlayerSpawning();
					}
				}
				//for( int i=0; i<HUD_TEAM_PERK_SLOTS; i++ )
				//{
				//	m_teamPerkReps[i].HandlePlayerSpawning();
				//}
				for( int i=0; i<HUD_FATALITY_PERK_SLOTS; i++ )
				{
					m_fatalityPerkReps[i].HandlePlayerSpawning();
				}


				CRY_DEBUG_LOG(jim, "CHUD_PerkIcons::OnHUDEvent() - eHUDEvent_OnSpawn - restarting the anim");

#if HUD_PERKS_PLAY_IN_FLASH
				GotoAndPlay(1);
#else
				GotoAndStop(1);
#endif

				//m_teamPerkRootClip->GotoAndPlay(1);	// has no actual anim so this is probably not needed atm

				CRY_DEBUG_LOG(jim, "HUD_PerkIcons::OnHudEvent() - eHUDEvent_OnSpawn - showing our perks asset");
				m_state = PERK_ASSET_STATE_DISPLAYING;
				m_perksTimeout = 5.5f;
				SetVisible(true);

				//GotoAndStop(21);
			}
			break;
		//case eHUDEvent_OnPlayerDeath:
			// this is coming through before the player is killed and losing his perks so isn't useful
			//break;

		case eHUDEvent_OnPerkIconChanged:
			{
				OnPerkIconChanged((EPerks) event.GetData(0).GetInt(), event.GetData(1).GetBool(), event.GetData(2).GetBool());
			}
			break;
		case eHUDEvent_OnVotingStarted:
			{
				// If we are displaying vote kick, hide perk icons immediately
				if (m_state == PERK_ASSET_STATE_DISPLAYING)
				{
					for( int i=0; i<HUD_PERK_SLOTS; i++ )
					{
						m_perkReps[i].Finished();
					}
				}
			}
			break;
		case eHUDEvent_OnMaxSuitRadarChanged:
			{
				CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
				const CPerkManager::SPerkVars * perkVars = CPerkManager::GetInstance()->GetVars();
				UpdatePerkIcons(ePerk_TeamSuitBoost, pClientPlayer, m_fatalityPerkReps, HUD_FATALITY_PERK_SLOTS, EPIT_TEAM_PERK, event.GetData(0).GetBool(), perkVars->perk_teamSuitBoost_timeUntilDeactivate, false);
			}
			break;
		default:
			HUDWarning( "HUD: PerkIcons : OnHUDEvent() received unexpected eventType=%d", event.eventType);
			break;
	}
}

void CHUD_PerkIcons::SetVisible( const bool show )
{
	inherited::SetVisible(show);

	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (show && ((m_state == PERK_ASSET_STATE_HIDDEN) || (pGameRules && pGameRules->IsKickVoteActive())))
	{
		m_perksAsset->SetVisible(false);
	}


	//if (m_teamPerkAsset)
	//{
	//	if (show && !m_teamPerkReps[0].GetVisible())
	//	{
	//		m_teamPerkAsset->SetVisible(false);
	//	}
	//}
	
	if (m_fatalityPerkAsset)
	{
		if (show && !m_fatalityPerkReps[0].GetVisible())
		{
			m_fatalityPerkAsset->SetVisible(false);
		}
	}
}

void CHUD_PerkIcons::Update( float frameDtime )
{
	//CRY_DEBUG_LOG(jim, "CHUD_PerkIcons::Update() frameDtime=%f", frameDtime);

	CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if( !pLocalActor )
	{
		return;
	}

	if (m_state == PERK_ASSET_STATE_DISPLAYING)
	{
		HUDPERKSDEBUGWATCH("Displaying perks timeOut=%f", m_perksTimeout);
		m_perksTimeout -= frameDtime;
		if (m_perksTimeout <= 0.f)
		{
			m_state = PERK_ASSET_STATE_HIDDEN;
			CRY_DEBUG_LOG(jim, "CHUD_PerkIcons::Update() has finished displaying perks hiding them now");
			m_perksAsset->SetVisible(false);
		}
	}

	int framesToIncrementAnim=0;

#if !HUD_PERKS_PLAY_IN_FLASH
	static const int kFlashFrameRate = 30;
	static const float kFlashFrameDuration = 1.0f / kFlashFrameRate;

	CHUDCVars* pVars = g_pGame->GetHUD()->GetCVars();
	float frameAdvanceRemainderWas=m_frameAdvanceRemainder;
	float timeToIncrementAnim = m_frameAdvanceRemainder + (frameDtime * pVars->hud_perk_speedMuliplier);
	framesToIncrementAnim = static_cast<int>(floor(timeToIncrementAnim * kFlashFrameRate)); // == timeToIncrementAnim / kFlashFrameDuration;
	float frameIncrementDuration = framesToIncrementAnim * kFlashFrameDuration;
	m_frameAdvanceRemainder = timeToIncrementAnim - frameIncrementDuration;

	//CRY_DEBUG_LOG(jim, "CHUD_PerkIcons::Update() frameDtime=%f; frameAdvanceRemainderWas=%f; timeToIncrementAnim=%f; framesToIncrementAnim=%d; frameIncrementDuration=%f; m_frameAdvanceRemainder=%f;", frameDtime, frameAdvanceRemainderWas, timeToIncrementAnim, framesToIncrementAnim, frameIncrementDuration, m_frameAdvanceRemainder);
#endif // HUD_PERKS_PLAY_IN_FLASH
 
	for( int i=0; i<HUD_PERK_SLOTS; i++ )
	{
		m_perkReps[i].Update(frameDtime, framesToIncrementAnim);
	}

 	//for( int i=0; i<HUD_TEAM_PERK_SLOTS; i++ )
 	//{
 	//	m_teamPerkReps[i].Update(frameDtime, framesToIncrementAnim);
 	//}

	for( int i=0; i<HUD_FATALITY_PERK_SLOTS; i++ )
	{
		m_fatalityPerkReps[i].Update(frameDtime, framesToIncrementAnim);
	}
// 
// 	m_teamPerkAsset->Update(frameDtime);
// 	m_fatalityPerkAsset->Update(frameDtime);

}

void CHUD_PerkIcons::OnPerkIconChanged( const EPerks perkId, const bool active, const bool allowMultipleOfSamePerk)
{
	CPlayer* pClientPlayer = static_cast<CPlayer*>(g_pGame->GetIGameFramework()->GetClientActor());
	if( pClientPlayer )
	{
		const SPerkData* pPerkData = CPerkManager::GetInstance()->GetPerkData(perkId);

		if( pPerkData != NULL && !pPerkData->IsDefault() )
		{
			CHUD_PerkIcon* perkArray = NULL;
			int arraySize = 0;
			EPIT type = EPIT_UNKNOWN;
			EPerks perkIdToUse = perkId;
			float timer = 0.f;
			switch( pPerkData->m_validity )
			{
			case ePerkValid_Players :
				perkArray = m_perkReps;
				arraySize = HUD_PERK_SLOTS;
				type = EPIT_PLAYER_PERK;
				break;
			//case ePerkValid_Rewards :
			//	perkArray = m_teamPerkReps;
			//	arraySize = HUD_TEAM_PERK_SLOTS;
			//	type = EPIT_TEAM_PERK;
			//	break;
			case ePerkValid_FatalityBonus :
				//Only setting first fatality Bonus perk (you get 3 perks but want to show it to the player as only one)
				if((m_perkCounts[EPIT_FATALITY] == 0 && active) || (m_perkCounts[EPIT_FATALITY] == 1 && !active))
				{
					perkArray = m_fatalityPerkReps;
					arraySize = HUD_FATALITY_PERK_SLOTS;
					type = EPIT_FATALITY;
					perkIdToUse = ePerk_Deflection; //Fatality Bonus perk needs to always pass the same perk, otherwise it can end up deactivating the wrong icon leaving one on screen
					timer = CPerkManager::GetInstance()->GetVars()->perk_FatalityBonus_timeToStop;
				}
				break;
			}

			if( type != EPIT_UNKNOWN )
			{
				CRY_DEBUG_LOG(jim, "HUD_PerkIcons::OnPerkIconChanged - %s %d", pPerkData->GetIDName(), active);

				UpdatePerkIcons( perkIdToUse, pClientPlayer, perkArray, arraySize, type, active, timer, allowMultipleOfSamePerk );
			}
		}
	}
}

void CHUD_PerkIcons::UpdatePerkIcons( const EPerks perkId, CPlayer* pLocalPlayer, CHUD_PerkIcon* perkArray, const int arraySize, const EPIT type, const bool active, float timeRemaining, const bool allowMultipleOfSamePerk )
{
	assert(perkArray);// should always be valid
	assert(pLocalPlayer);// should also always be valid

	CHUD_PerkIcon* flashIcon = (!active || !allowMultipleOfSamePerk) ? IsPerkUsed( perkId, perkArray, arraySize ) : NULL;

#if 0 // spammy - !defined(_RELEASE)
	const SPerkData* pPerkData = CPerk::GetInstance()->GetPerkData(perkId);
	if(pPerkData )
	{
		const char* perkName = pPerkData->GetIDName();
		CRY_DEBUG_LOG(jim, "CHUD_PerkIcons::UpdatePerkIcons() perkId=%d (%s); active=%d; flashIcon=%p; type=%d", perkId, perkName, active, flashIcon, type);
	}
#endif

	if( flashIcon != NULL && !active )
	{
		flashIcon->SetPerk(ePerk_Null);
		flashIcon = NULL;
	}
	else if( active && !flashIcon )
	{
		flashIcon = GetFirstFreeIcon( perkArray, arraySize );
		if( flashIcon )
		{
			flashIcon->SetPerk( perkId );
			flashIcon->SetTimer(timeRemaining);
		}
		else if (perkId == ePerk_TeamSuitBoost) //This one has priority over the existing one
		{
			flashIcon = perkArray;
			flashIcon->SetPerk( perkId );
			flashIcon->SetTimer(timeRemaining);
		}
		else
		{
#if !defined(_RELEASE)
			const char* perkTypeName;
			switch( type )
			{
				case EPIT_PLAYER_PERK:
					perkTypeName = "Player's perks";
					break;
				case EPIT_TEAM_PERK:
					perkTypeName = "Player's Team perks";
					break;
				case EPIT_FATALITY:
					perkTypeName = "Player's Fatality Bonuses perks";
					break;
			}
				
			CRY_ASSERT_MESSAGE( 0, string().Format( "HUDPERKS: Not Enough slots for perk type \"%s\"(%d) have %d so far!", perkTypeName, type, m_perkCounts[type] ).c_str() );
#endif
		}
	}

	/*
	if( flashIcon )
	{
		CPerkIconData* playersPerkRenderInfos = CPerkIconData::GetLocalDataToRender();
		CPerkIconData::SSinglePerkIconInfo* perkInfo = playersPerkRenderInfos->Find(perkId);
		CRY_ASSERT(perkInfo != NULL);
		if (perkInfo != NULL)
		{
			flashIcon->Update(perkInfo->m_drainAmount, perkInfo->m_alpha);
		}
	}
	*/

	if( active )
	{
		m_perkCounts[type] ++;
	}
	else
	{
		m_perkCounts[type] --;
	}
}

CHUD_PerkIcon* CHUD_PerkIcons::IsPerkUsed( const EPerks perkId, CHUD_PerkIcon* perkArray, const int arraySize ) const 
{
	for( int i=0; i<arraySize; i++ )
	{
		if( perkArray[i].GetAssociatedPerk() == perkId )
		{
			return &perkArray[i];
		}
	}

	return NULL;
}

CHUD_PerkIcon* CHUD_PerkIcons::GetFirstFreeIcon( CHUD_PerkIcon* perkArray, const int arraySize ) const 
{
	for( int i=0; i<arraySize; i++ )
	{
		if( perkArray[i].GetAssociatedPerk() == ePerk_Null )
		{
			return &perkArray[i];
		}
	}

	return NULL;
}

void CHUD_PerkIcons::GotoAndStop( const int frameId )
{
	for( int i=0; i<HUD_PERK_SLOTS; i++ )
	{
		m_perkReps[i].GotoAndStop( frameId );
	}

	//for( int i=0; i<HUD_TEAM_PERK_SLOTS; i++ )
	//{
	//	m_teamPerkReps[i].GotoAndStop( frameId );
	//}

	for( int i=0; i<HUD_FATALITY_PERK_SLOTS; i++ )
	{
		m_fatalityPerkReps[i].GotoAndStop( frameId );
	}
	
	m_perksAsset->Update(0.f);
	//m_teamPerkAsset->Update(0.f);
	m_fatalityPerkAsset->Update(0.f);
}

void CHUD_PerkIcons::GotoAndPlay( const int frameId )
{
	for( int i=0; i<HUD_PERK_SLOTS; i++ )
	{
		m_perkReps[i].GotoAndPlay( frameId );
	}

	//for( int i=0; i<HUD_TEAM_PERK_SLOTS; i++ )
	//{
	//	m_teamPerkReps[i].GotoAndPlay( frameId );
	//}

	for( int i=0; i<HUD_FATALITY_PERK_SLOTS; i++ )
	{
		m_fatalityPerkReps[i].GotoAndPlay( frameId );
	}
}

void CmdPerkSetFrame(IConsoleCmdArgs *pArgs)
{
	if( !g_pPerkIcons )
	{
		return;
	}

	if (pArgs->GetArgCount()>1 && g_pGame->GetFlashMenu())
	{
		//g_pPerkIcons->Init();
		g_pPerkIcons->GotoAndStop(atoi(pArgs->GetArg(1)));
	}
}
