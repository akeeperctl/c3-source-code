#include "StdAfx.h"
#include "HUD_Tagnames.h"

#include "HUD/HUDDefines.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUD_Crosshair.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/IHUDAsset.h"

#include "GameRules.h"

#include "Actor.h"
#include "Player.h"
#include "Network/Squad/SquadManager.h"
#include "ReplayActor.h"
#include "RecordingSystem.h"
#include <IVehicleSystem.h>
#include "Network/Lobby/SessionNames.h"

//////////////////////////////////////////////////////////////////////////

/*static*/ STagInfo* CHUD_Tagnames::sm_ptrSortRef=NULL;

//////////////////////////////////////////////////////////////////////////

CHUD_Tagnames::CHUD_Tagnames()
:m_tagsCount(0)
,m_lookAt(0) // needed?
,m_enemyToLockOnTo(0)
,m_tagnamesRoot(NULL)
,m_scaleFactor(0.0f)
,m_alpha(0.f)
{
	memset( m_tagInfo,             0, HUD_MAX_TAGNAMES*sizeof(m_tagInfo[HUD_MAX_TAGNAMES]));
	memset( m_ignoreEnts,          0, HUD_MAX_TAGNAMES*sizeof(m_ignoreEnts[HUD_MAX_TAGNAMES]));

	for(int i=0; i<HUD_MAX_TAGNAMES; ++i)
	{
		m_zsortedTagInfos.push_back(i); // 0 near, HUD_MAX_TAGNAMES far
		m_zsortedTagInfosPrev.push_back(HUD_MAX_TAGNAMES-i-1); // invert of m_zsortedTagInfos
	}
}

CHUD_Tagnames::~CHUD_Tagnames()
{
}

void CHUD_Tagnames::PreDelete( void )
{
	HUD_FLASHOBJ_SAFERELEASE( m_tagnamesRoot );

#if ENABLE_HUD_EXTRA_DEBUG
	// Reset tagnames so that the flash reps are owned by the 
	// same data infos as they were when initialised (for 
	// memory tracking).
	for(int i=0; i<HUD_MAX_TAGNAMES; ++i)
	{
		m_zsortedTagInfos[i] = i;
	}

	ReaddressTaginfoFlashReps();
#endif // ENABLE_HUD_EXTRA_DEBUG

	for( int i=0; i<HUD_MAX_TAGNAMES; ++i )
	{
		m_tagInfo[i].PreDelete( );
	}
}

void CHUD_Tagnames::Init( void )
{
	IHUDAsset* pAsset = GetAsset( "Tagnames" );
	HUD_FLASHVAROBJ_REG( pAsset, "Tagnames", m_tagnamesRoot );
	for( int i=0; i<HUD_MAX_TAGNAMES; ++i )
	{
		m_tagInfo[i].Init( pAsset, i+1 );
	}
	pAsset->GetFlashPlayer()->StereoEnforceFixedProjectionDepth(true);
}

void CHUD_Tagnames::Update( float frameTime )
{
	DEBUG_TAGNAMES("alpha=%f", m_alpha);

	CActor* pClientActor = static_cast<CActor*>( gEnv->pGame->GetIGameFramework()->GetClientActor() );
	if (!pClientActor)
	{
		DEBUG_TAGNAMES("Not Entering update (%s)", pClientActor == NULL ? "Null Client Actor" : "Valid Client Actor");
		return;
	}

	CHUD* pHud = g_pGame->GetHUD();
	const CHUDCVars* const pCvars = pHud->GetCVars();

#if ENABLE_HUD_EXTRA_DEBUG
	if (pCvars->hud_tagnames_disable>0)
	{
		DEBUG_TAGNAMES("Not Entering update, hud_tagnames_disable is %d", pCvars->hud_tagnames_disable );
		return;
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	CPlayer* pClientPlayer = static_cast<CPlayer*>(pClientActor);	
	bool bVisorActive		= pClientPlayer->GetActorSuitGameParameters().IsSuitFlagSet(eNanoSuitFlag_VisorOn);
	const CBasePerk* pPerk = pClientPlayer->GetPerkInstance(ePerk_Scout);
	const bool bAlwaysShowHealth = pPerk && pPerk->IsTier(CBasePerk::eTierThree);

	// set the layout manager to use full screen (i.e. not additional shifting of tagnames)
	ScreenLayoutManager* pScreenLayout = pHud->GetLayoutManager();
	pScreenLayout->SetState(eSLO_FullScreen);

	// first update data : visibility, distance, screen space pos, etc.
	for( int idx=0; idx<HUD_MAX_TAGNAMES; idx++ )
	{
		STagInfo& sti = m_tagInfo[idx];
		const bool entityValid = sti.Update(frameTime, m_lookAt, bVisorActive, pClientActor, idx, bAlwaysShowHealth );

		if( sti.m_entityId && !entityValid )
		{	// entity was invalid, untrack
			sti.Clear();
		}
	}

	// ZSort based on distance.
	ZSort();

	// Update date after ZSort (variable object pointers may be obsolete).
	for( int idx=0; idx<HUD_MAX_TAGNAMES; idx++ )
	{
		STagInfo& sti = m_tagInfo[m_zsortedTagInfos[idx]]; // each info needs to bet updated as this is where the flash will be touched.
		sti.PostZSortUpdate( pCvars, m_tagInfo, m_zsortedTagInfos, idx);
	}

	IHUDAsset* pAsset = GetAsset( "Tagnames" );
	pAsset->Update(frameTime);
}

void CHUD_Tagnames::Draw( )
{
	CHUD* pHud = g_pGame->GetHUD();
	const CHUDCVars* pCvars = pHud->GetCVars();

#if ENABLE_HUD_EXTRA_DEBUG
	if( pCvars->hud_tagnames_disable>0 )
	{
		DEBUG_TAGNAMES("Not Entering draw, hud_tagnames_disable is %d", pCvars->hud_tagnames_disable );
		return;
	}

	if( pCvars->hud_tagnames_debug )
	{
		string trackedEnts("");
		int numberOfTrackedEnts = 0;
		for( int i=0; i<HUD_MAX_TAGNAMES; i++ )
		{
			if( m_tagInfo[i].m_entityId )
			{
				numberOfTrackedEnts++;
				IEntity* pEntity = gEnv->pEntitySystem->GetEntity(m_tagInfo[i].m_entityId);
				trackedEnts.Format( "%s, %s", trackedEnts.c_str(), (pEntity ? pEntity->GetName() : string().Format( "Unkown Actor #%d", m_tagInfo[i].m_entityId ).c_str() ) );
			}
		}
		DEBUG_TAGNAMES( "Tracking %d entities: %s", numberOfTrackedEnts, trackedEnts.c_str() );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	GetAsset("Tagnames")->Draw();
}

void CHUD_Tagnames::UpdateLookAtOrHit( const EntityId lookingAtOrJustHit )
{
	switch( CHUD_Crosshair::GetLookAtType(lookingAtOrJustHit) )
	{
	case CHUD_Crosshair::eTT_Enemy :
		if( m_enemyToLockOnTo != lookingAtOrJustHit )
		{
			// looking at some-one/thing else
			m_enemyToLockOnTo = lookingAtOrJustHit;
		}
		break;
	default :
		m_enemyToLockOnTo = 0;
		// not looking at an enemy allow timer reduction.
		break;
	}

	m_lookAt = lookingAtOrJustHit;
}

void CHUD_Tagnames::ForceTagnameLock( const EntityId enemyId, const float timeToLock, const int throughGeomOveride )
{
	int tagIdx = -1;
	const bool trackingEnt = GetTagIdxForEntity(enemyId, &tagIdx);
	if(tagIdx>=0 && trackingEnt)
	{
		STagInfo& tagInfo = m_tagInfo[tagIdx];
		assert( !tagInfo.m_friendly ); 
		tagInfo.ForceShow( timeToLock, throughGeomOveride );
	}
}

void CHUD_Tagnames::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnLookAtChanged :
		{
			const EntityId lookingAt = (EntityId)event.GetData(0).GetInt();

			CGameRules *pGameRules = g_pGame->GetGameRules();
			CActor* pTargetActor = pGameRules ? static_cast<CActor*>( pGameRules->GetActorByEntityId( lookingAt ) ) : NULL;
			CNanoSuit* pNanosuit = pTargetActor ? pTargetActor->GetNanoSuit() : NULL;
			if( !pTargetActor // the object being looked at is _not_ an actor (i.e. turn off locks if previously looking at actor)
				  || ( pNanosuit && pNanosuit->GetGameParams().GetMode() != eNanoSuitMode_Stealth ) // in classic mode, don't highlight if they have the nanosuit in stealth mode
					|| ( pTargetActor && !pNanosuit ) ) // it's an actor without a nano suit.
			{//  non-actors or actors-not-cloaked
				UpdateLookAtOrHit( lookingAt );
			}
		}
		break;
	case eHUDEvent_TemporarilyTrackEntity :
		{
			const bool showOnRadarOnly = event.GetData(2).GetBool();
			if( !showOnRadarOnly )
			{
				const EntityId entityToTrackId = static_cast<EntityId>( event.GetData(0).GetInt() );
				const float time = event.GetData(1).GetFloat();

				// Force show on that entity...
				ForceTagnameLock( entityToTrackId, time, 1 );
			}
		}
		break;
	case eHUDEvent_OnHitTarget :
		{
			const EGameRulesTargetType targetType = static_cast<EGameRulesTargetType>( event.GetData(0).GetInt() );
			if( targetType == EGRTT_Hostile )
			{
				CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
				const float time = pCvars->hud_tagnames_EnemyLockOnDuration;

				// event.GetData(1) contains the hitType which we don't need here.
				const EntityId justHitEntityId = event.GetData(2).GetInt();

				// Force show on that player...
				ForceTagnameLock( justHitEntityId, time, 0 );
			}
		}
		break;
	case eHUDEvent_OnIgnoreEntity:
		{
			const EntityId entityId = static_cast<EntityId>(event.GetData(0).GetInt());
			float timeToIgnore = -1.0f;
			if( event.GetDataSize() > 1 )
			{
				timeToIgnore = event.GetData(1).GetFloat();
			}
			IgnoreEntity(entityId, true, timeToIgnore);
		}
		break;
	case eHUDEvent_OnStopIgnoringEntity:
		{
			const EntityId entityId = static_cast<EntityId>(event.GetData(0).GetInt());
			IgnoreEntity(entityId, false, -1.0f);
		}
		break;
	case eHUDEvent_OnKillCamStartPlay:
		{
			UntrackAll();
			const TReplayActorMap* pReplayActors = static_cast<const TReplayActorMap*>(event.GetData(0).GetPtr());
			EntityId killerId = event.GetData(1).GetInt();
			TReplayActorMap::const_iterator itReplayActor;
			for (itReplayActor = pReplayActors->begin(); itReplayActor != pReplayActors->end(); ++itReplayActor)
			{
				if (itReplayActor->first != killerId)
				{
					TrackEntity(itReplayActor->second, STagInfo::eET_Replay);
				}
			}
		}
		break;
	case eHUDEvent_OnKillCamStopPlay:
		{
			UntrackAll();
			TrackActors(false);
		}
		break;
	case eHUDEvent_OnEndBlind : // Fall through intentional
	case eHUDEvent_OnSpawn :
		{
			SFlashDisplayInfo di;
			di.Clear();
			m_alpha=100.0f;
			di.SetAlpha(m_alpha);
			m_tagnamesRoot->SetDisplayInfo(di);
		}
		break;
	case eHUDEvent_OnRemotePlayerDeath: 
		{
			const EntityId playerId = (EntityId)event.GetData(0).GetInt();

			int playerIdx = -1;
			const bool isTracking = GetTagIdxForEntity(playerId, &playerIdx);
			CRY_ASSERT_MESSAGE(isTracking, "Tagnames: Received a death for a an entity that isn't being tracked!");

			if( isTracking && playerIdx >= 0)
			{
				m_tagInfo[playerIdx].m_ignore = false;               // reset ignores
				m_tagInfo[playerIdx].m_timeUntilIgnoreEnds = -1.0f;  // reset ignore timer
				m_tagInfo[playerIdx].m_locked=false;                 // rest lock state
				m_tagInfo[playerIdx].m_timeUntilLockLost = 0.0f;		 // stop the very next normal lockon not in binoculars lasting too long
				m_tagInfo[playerIdx].m_throughGeomOveride = 0;       // reset geom over-ride.
			}
		}
		break;
	case eHUDEvent_OnBlind :
		{
			assert( event.eventType == eHUDEvent_OnBlind );
			SFlashDisplayInfo di;
			di.Clear();
			m_alpha = 100.0f*event.GetData(0).GetFloat();
			di.SetAlpha(m_alpha);
			m_tagnamesRoot->SetDisplayInfo(di);
		}
		break;
	case eHUDEvent_OnEnterGame_RemotePlayer :
		{
			const EntityId remotePlayerId = static_cast<EntityId>( event.GetData(0).GetInt() );
			bool isReallyRemote = (remotePlayerId != gEnv->pGame->GetIGameFramework()->GetClientActorId());

			CryLog("CHUD_Tagnames::OnHUDEvent() eHUDEvent_OnEnterGame_RemotePlayer entity=%u isReallyRemote=%s", remotePlayerId, isReallyRemote ? "true" : "false");
			if(isReallyRemote)
			{
				TrackEntity( remotePlayerId, STagInfo::eET_Actor );
			}
		}
		break;
	case eHUDEvent_OnInitLocalPlayer :  // Fall through to eHUDEvent_OnLeaveGame_RemotePlayer desired
	case eHUDEvent_OnLeaveGame_RemotePlayer :
		{
			const EntityId remotePlayerId = static_cast<EntityId>( event.GetData(0).GetInt() );

			CryLog("CHUD_Tagnames::OnHUDEvent() eHUDEvent_OnInitLocalPlayer or eHUDEvent_OnLeaveGame_RemotePlayer entity=%u", remotePlayerId);

			UntrackEntity( remotePlayerId );
		}
		break;
	case eHUDEvent_OnChangeSquadState :
		{
			const EntityId remotePlayerId = static_cast<EntityId>( event.GetData(0).GetInt() );
			SetEntitySquad(remotePlayerId);
		}
		break;
	case  eHUDEvent_OnHUDUnload:
		{
			UntrackAll();
		}
		break;
	case eHUDEvent_OnHUDReload :
		{
#if IS_HUD_DEV
			TrackActors(false);
#endif // IS_HUD_DEV
		}
		break;
	case eHUDEvent_HideHostMigrationScreen:
		// host migration is done, rescan all actors
		CryLog("CHUD_Tagnames::OnHUDEvent() eHUDEvent_HideHostMigrationScreen");
		UntrackAll();
		TrackActors(true);
		break;
	case eHUDEvent_RenamePlayer:
		{
			const EntityId id = (EntityId)event.GetData(0).GetInt();
			const bool isReplay = (EntityId)event.GetData(1).GetBool();
			UpdateName(id, isReplay);
		}
		break;
	case eHUDEvent_PlayerLinkedToVehicle:
		{
			const EntityId playerId = static_cast<EntityId>( event.GetData(0).GetInt() );
			const bool alwaysShowhealth = event.GetData(2).GetBool();
			const bool isRemote = (playerId && playerId != gEnv->pGame->GetIGameFramework()->GetClientActorId());
			if(isRemote)
			{
				const EntityId vehicleId = static_cast<EntityId>( event.GetData(1).GetInt() );
				IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle( vehicleId );
				if(pVehicle)
				{
					IVehicleSeat* pVehicleSeat = pVehicle->GetSeatForPassenger(playerId);
					if(pVehicleSeat && pVehicleSeat->IsDriver())
					{
						TrackEntity(vehicleId, playerId, STagInfo::eET_Vehicle, alwaysShowhealth);
						UntrackEntity(playerId);
					}
				}
			}
			else if(alwaysShowhealth)
			{
				const EntityId vehicleId = static_cast<EntityId>( event.GetData(1).GetInt() );
				TrackEntity(vehicleId, playerId, STagInfo::eET_Vehicle, alwaysShowhealth);
			}
		}
		break;
	case eHUDEvent_PlayerUnlinkedFromVehicle:
		{
			const EntityId playerId = static_cast<EntityId>( event.GetData(0).GetInt() );
			const bool isRemote = (playerId != gEnv->pGame->GetIGameFramework()->GetClientActorId());
			const bool leaveHealth = event.GetData(2).GetBool();
			if(isRemote)
			{
				const EntityId vehicleId = static_cast<EntityId>( event.GetData(1).GetInt() );
				TrackEntity( playerId, STagInfo::eET_Actor );
				if(!leaveHealth)
				{
					UntrackEntity(vehicleId);
				}
				else //Leave tracked but reset driver
				{
					ResetVehicleDriver(vehicleId);
				}
			}
			else if(leaveHealth)
			{
				const EntityId vehicleId = static_cast<EntityId>( event.GetData(1).GetInt() );
				ResetVehicleDriver(vehicleId);
			}
		}
		break;
	case eHUDEvent_OnStartTrackFakePlayerTagname:
		{
			// Track a player's details, displayed at the position of the tag entity
			const EntityId tagEntityId			= static_cast<EntityId>( event.GetData(0).GetInt() );
			const int sessionNameIdxToTrack	= static_cast<EntityId>( event.GetData(1).GetInt() );

			//CryLog("CHUD_Tagnames::OnHUDEvent() eHUDEvent_OnStartTrackFakePlayerTagname tagEntityId=%u sessionNameIdxToTrack=%u", tagEntityId, sessionNameIdxToTrack);
			TrackEntity( tagEntityId, sessionNameIdxToTrack );	
		}
		break;
	case eHUDEvent_OnEndTrackFakePlayerTagname:
		{
			const EntityId tagEntityId = static_cast<EntityId>( event.GetData(0).GetInt() );

			CryLog("CHUD_Tagnames::OnHUDEvent() eHUDEvent_OnEndTrackFakePlayerTagname entity=%u", tagEntityId);

			UntrackEntity( tagEntityId );
		}
		break;
	case eHUDEvent_OnRoundStart:
		{
			for( int idx=0; idx<HUD_MAX_TAGNAMES; idx++ )
			{
				STagInfo& sti = m_tagInfo[idx];
				sti.NewRoundStart();
			}
		}
		break;
	case eHUDEvent_OnRoundEnd:
		{
			for( int idx=0; idx<HUD_MAX_TAGNAMES; idx++ )
			{
				STagInfo& sti = m_tagInfo[idx];
				sti.HideUntilReviveNextRound();
			}
		}
		break;
	case eHUDEvent_ShowEnemyHealthbars:
		{
			const bool healthbarsVisible = event.GetData(0).GetBool();

			for(int i=0; i<HUD_MAX_TAGNAMES; ++i)
			{
				STagInfo& tagInfo = m_tagInfo[i];
				if (tagInfo.m_entityType == STagInfo::eET_Actor && tagInfo.m_entityId)
				{
					m_tagInfo[i].m_alwaysShowHealth = healthbarsVisible;
				}
			}
		}
		break;
	case eHUDEvent_OnRefreshSquadInfo:
		{
			for(int i=0; i<HUD_MAX_TAGNAMES; ++i)
			{
				STagInfo& tagInfo = m_tagInfo[i];
				if (tagInfo.m_entityType == STagInfo::eET_Actor && tagInfo.m_entityId)
				{
					SetEntitySquad(tagInfo.m_entityId, tagInfo);
				}
			}
		}
		break;
	default:
		HUDWarning("Tagnames : Unhandled hud event!");
		break;
	}
}

void CHUD_Tagnames::ResetVehicleDriver(EntityId vehicleId)
{
	int tagIdx = -1;
	const bool trackingEntity = GetTagIdxForEntity( vehicleId, &tagIdx );
	if( trackingEntity && tagIdx >= 0)
	{
		STagInfo& tagInfo = m_tagInfo[tagIdx];
		tagInfo.m_flash.SetName(""); // No name
		tagInfo.m_ownerId = 0;
		SetEntitySquad(0, tagInfo);
	}
}

void CHUD_Tagnames::UntrackAll()
{
	CryLog("CHUD_Tagnames::UntrackAll()");
	for(int i=0; i<HUD_MAX_TAGNAMES; ++i)
	{
		if (m_tagInfo[i].m_entityId)
		{
			CryLog("  untracking entityId %u", m_tagInfo[i].m_entityId);
		}
		m_tagInfo[i].Clear();
	}
}

void CHUD_Tagnames::TrackActors( const bool bCheckForRealActor )
{
	CryLog("CHUD_Tagnames::TrackActors()");
	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		IActorIteratorPtr pIter = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
		IActor *pActor = NULL;
		while( (pActor = pIter->Next()) )
		{
			if( pActor->IsPlayer() && !pActor->IsClient() )
			{
				const EntityId actorId = pActor->GetEntityId();
				if ((!bCheckForRealActor) || (pGameRules->IsRealActor(actorId)))
				{
					CryLog("  tracking entityId %u (%s)", actorId, pActor->GetEntity()->GetName());
					TrackEntity(actorId, STagInfo::eET_Actor);
				}
				else
				{
					CryLog("  NOT TRACKING entityId %u (%s)", actorId, pActor->GetEntity()->GetName());
				}
			}
		}
	}
}

/*static*/ bool CHUD_Tagnames::ZSortCmp( const int a, const int b )
{
	STagInfo& aInfo = sm_ptrSortRef[a];
	STagInfo& bInfo = sm_ptrSortRef[b];

	const bool aIsFurther = aInfo.m_distance > bInfo.m_distance;
	return aIsFurther;
}

void CHUD_Tagnames::ZSort( void )
{

	// z sort

	sm_ptrSortRef = m_tagInfo;

	TTNZIndexVec::iterator firstTag = m_zsortedTagInfos.begin();
	TTNZIndexVec::iterator lastTag = m_zsortedTagInfos.end();

	m_zsortedTagInfosPrev = m_zsortedTagInfos;
	std::stable_sort( firstTag, lastTag, ZSortCmp );

#if ENABLE_HUD_EXTRA_DEBUG

	for(int i = 0; i < HUD_MAX_TAGNAMES; i++)
	{
		const int iIdx = m_zsortedTagInfos[i];
		CRY_ASSERT( (iIdx < HUD_MAX_TAGNAMES) && (iIdx >= 0) );
		STagInfo& iInfo = m_tagInfo[iIdx];
		for(int j=i+1; j<HUD_MAX_TAGNAMES; j++)
		{
			const int jIdx = m_zsortedTagInfos[j];
			const STagInfo& jInfo = m_tagInfo[jIdx];
			if(iInfo.m_entityId && jInfo.m_entityId)
			{
				assert(iInfo.m_distance>=jInfo.m_distance);
			}
			CRY_ASSERT_MESSAGE(m_zsortedTagInfos[i] != m_zsortedTagInfos[j], "Post-ZSort is broken.");
		}
	}

	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	if( pCvars->hud_tagnames_debug )
	{
		string curZ;
		string prevZ;
		for(int i = 0; i < HUD_MAX_TAGNAMES; i++)
		{
			curZ.Format( "%s, %d", curZ.c_str(), m_zsortedTagInfos[i] );
			prevZ.Format( "%s, %d", prevZ.c_str(), m_zsortedTagInfosPrev[i] );
		}
		DEBUG_TAGNAMES( "%s", curZ.c_str() );
		DEBUG_TAGNAMES( "%s", prevZ.c_str() );
	}

	if( pCvars->hud_tagnames_forceZSwap )
	{
		for(int i = 0; i < HUD_MAX_TAGNAMES; i++)
		{
			// flip tagnames
			m_zsortedTagInfosPrev[HUD_MAX_TAGNAMES-i-1] = m_zsortedTagInfos[i];
		}

		if( pCvars->hud_tagnames_forceZSwap == 1 )
		{
			pCvars->hud_tagnames_forceZSwap = 0;
		}
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	ReaddressTaginfoFlashReps();
}

void CHUD_Tagnames::ReaddressTaginfoFlashReps()
{
	// update flash depths
	for(int i = 0; i < HUD_MAX_TAGNAMES; i++)
	{
		const int newTagRepresentationDepth  = m_zsortedTagInfos[i];
		int prevTagRepresentationDepth = m_zsortedTagInfosPrev[i];
		if( newTagRepresentationDepth != prevTagRepresentationDepth )
		{
			const int flashDepthId = (i+1);

			CRY_ASSERT(newTagRepresentationDepth >= 0 && newTagRepresentationDepth < HUD_MAX_TAGNAMES);
			if( m_tagInfo[newTagRepresentationDepth].m_flash.m_curDepth != flashDepthId )
			{
				if( flashDepthId != m_tagInfo[prevTagRepresentationDepth].m_flash.m_curDepth )
				{// need to find the correct element to swap with
					for(int k = 0; k < HUD_MAX_TAGNAMES; k++)
					{
						if( m_tagInfo[k].m_flash.m_curDepth == flashDepthId )
						{
							//if( i!=k )
							{
								prevTagRepresentationDepth = k;
								break;
							}
						}
					}
				}

				// this call simply readdressed the flash rep used for this flag.
				m_tagInfo[newTagRepresentationDepth].ZSwapWith(m_tagInfo[prevTagRepresentationDepth] );
			}
		}
	}
}

void CHUD_Tagnames::RecalcScaleFactor( void )
{
	// Assuming that the asset was designed at a specific resolution
	// set the scale factor for the Tagnames contained within so that 
	// the tagnames appear a consistent size across resolutions.
	m_scaleFactor = HUDTN_ORIGHEIGHT / gEnv->pRenderer->GetHeight();
}

// returns true if the entity was found
const bool CHUD_Tagnames::GetTagIdxForEntity( const EntityId entityId, int* outIndex ) 
{
	int firstFree = -1;
	for(int i=0; i<HUD_MAX_TAGNAMES; ++i)
	{
		if( m_tagInfo[i].m_entityId == entityId )
		{
			*outIndex = i;
			return true;
		}
		else if( firstFree==-1 && m_tagInfo[i].m_entityId == 0 )
		{
			firstFree = i;
		}
	}

	*outIndex = firstFree;
	return false;
}

void CHUD_Tagnames::TrackEntity( const EntityId remotePlayerId, STagInfo::EEntityType entityType )
{
	bool alwaysShowHealth = false;
	if(entityType == STagInfo::eET_Actor)
	{
		const CPlayer* pClientActor = static_cast<CPlayer*>( gEnv->pGame->GetIGameFramework()->GetClientActor());
		if(pClientActor)
		{
			const CBasePerk* pPerk = pClientActor->GetPerkInstance(ePerk_Scout);
			if(pPerk && pPerk->IsTier(CBasePerk::eTierThree))
			{
				alwaysShowHealth = true;
			}
		}
	}

	TrackEntity(remotePlayerId, remotePlayerId, entityType, alwaysShowHealth);	//use the name of the entity we are adding
}

void CHUD_Tagnames::TrackEntity( const EntityId entityId, const EntityId nameId, STagInfo::EEntityType entityType, bool alwaysShowHealth )
{
	int playerIdx = 0;
	const bool alreadyTracking = GetTagIdxForEntity( entityId, &playerIdx );
	if(entityType == STagInfo::eET_Vehicle && playerIdx>=0 && alreadyTracking) //Need to update vehicle nameId
	{
		STagInfo& playerTagInfo = m_tagInfo[playerIdx];
		playerTagInfo.m_flash.SetName(nameId?GetPlayerDisplayName(nameId):"");
		playerTagInfo.m_ownerId = nameId;
		SetEntitySquad(nameId, playerTagInfo);
		return;
	}

	assert(!alreadyTracking);
	if( playerIdx >= 0)
	{
		STagInfo& playerTagInfo = m_tagInfo[playerIdx];
		playerTagInfo.Clear();
		playerTagInfo.m_entityId = entityId;
		playerTagInfo.m_entityType = entityType;
		playerTagInfo.m_flash.SetName(nameId?GetPlayerDisplayName(nameId):"");
		playerTagInfo.m_alwaysShowHealth = alwaysShowHealth;
		if(entityType == STagInfo::eET_Actor)
		{
			SetEntitySquad(entityId, playerTagInfo);
		}
		else if(entityType == STagInfo::eET_Vehicle)
		{
			playerTagInfo.m_ownerId = nameId;
			SetEntitySquad(nameId, playerTagInfo);
		}
	}
	else
	{
		HUDWarning( "Could not track entity '%d'", entityId );
	}
}

void CHUD_Tagnames::TrackEntity( const EntityId entityId, const int sessionNameIdxToTrack )
{
	int playerIdx = 0;
	const bool alreadyTracking = GetTagIdxForEntity( entityId, &playerIdx );
	if( playerIdx >= 0)
	{
		CGameLobby *pGameLobby = g_pGame->GetGameLobby();
		const SSessionNames& sessionNames = pGameLobby->GetSessionNames();
		int numPlayers	= (int)sessionNames.Size();
		if(sessionNameIdxToTrack < numPlayers)
		{
			const SSessionNames::SSessionName& sessionName = sessionNames.m_sessionNames[sessionNameIdxToTrack];
			if(sessionName.m_userDataReceived)
			{
				
				STagInfo& playerTagInfo = m_tagInfo[playerIdx];
				playerTagInfo.Clear();
				playerTagInfo.m_entityId = entityId;
				playerTagInfo.m_entityType = STagInfo::eET_FakedPlayer;

				CryFixedStringT<DISPLAY_NAME_LENGTH> displayNameTemp;
				sessionName.GetDisplayName(displayNameTemp);
				playerTagInfo.m_flash.SetName(displayNameTemp.c_str());

				playerTagInfo.m_alwaysShowHealth = false;
	
				playerTagInfo.m_ownerId = (EntityId)sessionNameIdxToTrack; // Store this in here for now sneakily
				SetEntitySquad(sessionName, playerTagInfo);
			}
		}
	}
	
	HUDWarning( "Could not track entity '%d'", entityId );
}


void CHUD_Tagnames::UntrackEntity( const EntityId remotePlayerId )
{
	int playerIdx = -1;
	const bool trackingEntity = GetTagIdxForEntity( remotePlayerId, &playerIdx );
	//CRY_ASSERT_MESSAGE(trackingEntity, "Tagnames: Trying to untrack an entity that isn't being tracked!");
	
	if( trackingEntity && playerIdx >= 0)
	{
		m_tagInfo[playerIdx].Clear();
	}
}

void CHUD_Tagnames::IgnoreEntity( const EntityId entityId, const bool ignore, const float time )
{
	int playerIdx = -1;
	const bool isTracking = GetTagIdxForEntity(entityId, &playerIdx);
	CRY_ASSERT_MESSAGE(isTracking, "Tagnames: Trying to ignore an entity that isn't being tracked!");

	if( isTracking && playerIdx >= 0)
	{
		m_tagInfo[playerIdx].m_ignore = ignore;
		m_tagInfo[playerIdx].m_timeUntilIgnoreEnds = time;
	}
}

void CHUD_Tagnames::SetEntitySquad( const EntityId remotePlayerID )
{
	int playerIdx = -1;
	const bool isTracking = GetTagIdxForEntity(remotePlayerID, &playerIdx);
	CRY_ASSERT_MESSAGE(isTracking, "Tagnames: Trying to change the squad of an entity that isn't being tracked!");

	if(isTracking && playerIdx>=0 )
	{
		STagInfo& playerTagInfo = m_tagInfo[playerIdx];
		assert(playerTagInfo.m_entityId == remotePlayerID || playerTagInfo.m_ownerId == remotePlayerID);
		SetEntitySquad(remotePlayerID, playerTagInfo);
	}
}

void CHUD_Tagnames::SetEntitySquad( const EntityId remotePlayerID, STagInfo& outPlayerTagInfo )
{
	CGameLobby* pLobby = g_pGame->GetGameLobby();
	if(pLobby)
	{
		CSquadManager* pSM = g_pGame->GetSquadManager();
		if(pSM)
		{
			IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(remotePlayerID);
			if(pActor)
			{
				uint16 channelId = pActor->GetChannelId();
				CryUserID userId = pLobby->GetUserIDFromChannelID(channelId);
				const bool isSquadMember = pSM->IsSquadMateByUserId( userId );
				outPlayerTagInfo.m_isSquadMate = isSquadMember;
			}
		}
	}
}

void CHUD_Tagnames::SetEntitySquad( const SSessionNames::SSessionName& sessionName, STagInfo& outPlayerTagInfo ) const
{
	CGameLobby* pLobby = g_pGame->GetGameLobby();
	if(pLobby)
	{
		CSquadManager* pSM = g_pGame->GetSquadManager();
		if(pSM)
		{
			const bool isSquadMember = pSM->IsSquadMateByUserId( sessionName.m_userId );
			outPlayerTagInfo.m_isSquadMate = isSquadMember;
		}
	}
}

void CHUD_Tagnames::UpdateName( const EntityId remotePlayerId, const bool isReplay )
{
	int playerIdx = 0;

	EntityId playerId = remotePlayerId;

	const bool alreadyTracking = GetTagIdxForEntity( playerId, &playerIdx );
	assert(alreadyTracking);
	if( playerIdx >= 0)
	{
		STagInfo& playerTagInfo = m_tagInfo[playerIdx];

		if (isReplay)
		{
			CRecordingSystem *pRecordingSystem = g_pGame->GetRecordingSystem();
			if (pRecordingSystem)
			{
				const CReplayActor* pReplayActor = pRecordingSystem->GetReplayActor(remotePlayerId, false);
				if (pReplayActor)
				{
					playerTagInfo.m_flash.SetName(pReplayActor->GetName());
				}
			}
		}
		else
		{
			playerTagInfo.m_flash.SetName(GetPlayerDisplayName(playerId));
		}
	}
	else
	{
		HUDWarning( "Could not update name for player '%d'", playerId );
	}
}

STagInfo::TPlayerDisplayName CHUD_Tagnames::GetPlayerDisplayName( const EntityId playerId )
{
	STagInfo::TPlayerDisplayName playerDisplayname = "";

	CGameLobby* pLobby = g_pGame->GetGameLobby();
	if( pLobby )
	{
		pLobby->GetPlayerDisplayNameFromEntity(playerId, playerDisplayname);
	}

	return playerDisplayname;
}
