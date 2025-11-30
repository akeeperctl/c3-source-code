#include "StdAfx.h"

#include "HUD_Tagnames_TagInfo.h"

#include "HUD/HUD.h"
#include "HUD/HUDAsset.h"
#include "HUD/HUDCVars.h"
#include "HUD/UI/UITagNames.h" // TODO : Remove

#include "GameRules.h"
#include "GameRulesModules/GameRulesObjective_Predator.h"

#include "Actor.h"
#include "Player.h"

#include "RecordingSystem.h"
#include "ReplayActor.h"
#include "PlayerVisTable.h"
#include "PlayerProgression.h"
#include "IVehicleSystem.h"

//////////////////////////////////////////////////////////////////////////

//////////////////////////////////////////////////////////////////////////

STagInfo::STagInfo()
: m_pos(0.0f,0.0f,0.0f)
, m_prevWorldPosition(ZERO)
, m_prevWorldDistance(0.0f)
, m_entityId(0)
, m_ownerId(0)
, m_distance(0)
, m_timeUntilIgnoreEnds(-1.0f)
, m_health(0)
, m_rankId(-1)
, m_reincarnationsNum(0)
, m_timeUntilLock(0.0f)
, m_timeUntilLockLost(0.0f)
, m_throughGeomOveride(0) 
#if ENABLE_HUD_EXTRA_DEBUG
, m_alpha(1.0f) 
, m_scale(0)
#endif // ENABLE_HUD_EXTRA_DEBUG
, m_canSee(eTCSS_No)
, m_entityType(eET_Actor)
, m_friendly(false)
, m_dead(false)
, m_ignore(false)
, m_locked(false)
, m_isSquadMate(false)
, m_isSpeaking(false)
, m_isOccluded(false)
, m_onScreen(false)
, m_alwaysShowHealth(false)
, m_bHidden(false)
, m_bWaitingNewRound(false)
{
}

void STagInfo::PreDelete( void )
{
	m_flash.PreDelete();
}

/*const CHUD_Tagnames::STagInfo& STagInfo::operator=( const STagInfo& _info )
{
	m_entityId = _info.m_entityId;
	m_friendly = _info.m_friendly;
	m_size     = _info.m_size;
	m_distance = _info.m_distance;
	di_tagname = _info.di_tagname;
	return *this;
}*/

void STagInfo::Init(IHUDAsset* pAsset, const int tagidx)
{
	m_flash.Init(pAsset, tagidx);

	Clear();
	const CActor* pClientActor = static_cast<CActor*>(gEnv->pGame->GetIGameFramework()->GetClientActor());
	Update(0,0, false, pClientActor, 0, false);
}

void STagInfo::Clear( void )
{
	m_flash.SetOverallVisible(false);
	m_flash.SetNameVisible(false);
	m_flash.SetHealthVisible(false);
	m_flash.SetVehicleHealthVisible(false);
	m_flash.SetRankVisible(true);
	m_flash.SetFrame(STagInfoFlashRep::eTIF_Friendly);
	m_flash.SetVehicleHealth(0);
	m_flash.SetHealth(0);

	m_pos.Set(0.f,0.f,0.f);
	m_prevWorldPosition = ZERO;
	m_prevWorldDistance = 0.f;
	m_entityId = 0;
	m_ownerId = 0;
#if ENABLE_HUD_EXTRA_DEBUG
	m_scale     = 0.0f;
	m_alpha     = 0.0f;
#endif // ENABLE_HUD_EXTRA_DEBUG
	m_distance = 0.0f;
	m_timeUntilIgnoreEnds = -1.0f;
	m_health   = 0;
	m_rankId	 = -1;
	m_timeUntilLock = 0.0f;
	m_timeUntilLockLost = 0.0f;
	m_throughGeomOveride = 0;

	m_canSee = eTCSS_No;
	m_entityType = eET_Actor;
	m_friendly = false;
	m_dead     = false;
	m_ignore = false;
	m_locked = false;
	m_isSquadMate = false;
	m_isSpeaking = false;
	m_isOccluded = false;
	m_onScreen = false;
}

STagInfo::TCanSeeState STagInfo::CanSee( void )
{
	const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();

#if ENABLE_HUD_EXTRA_DEBUG
	if(pCvars->hud_tagnames_ForceDraw==1)
	{
		return eTCSS_Yes;
	}
	else if( pCvars->hud_tagnames_ForceDraw==2 )
	{
		return eTCSS_Arrow;
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	// If force ignoring actor or if they're not on screen then hide/keep hidden
	if( m_ignore || !m_onScreen )
	{
		return eTCSS_No;
	}

	if( m_dead )
	{
		if(!pCvars->hud_tagnames_showOverCorpses)
		{
			// don't show tagnames for any dead.
			return eTCSS_No;
		}
		else if( !m_friendly ) // dead enemies
		{
			// don't show tagnames for dead enemies.
			return eTCSS_No;
		}
	}

	CPlayerVisTable::SVisibilityParams targetQueryParams(m_entityId);
	targetQueryParams.queryParams = eVQP_IgnoreGlass;
	if(m_entityType == eET_Vehicle)
	{
		IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle( m_entityId );
		if(pVehicle && pVehicle->GetMovement()->GetMovementType() == IVehicleMovement::eVMT_Walker)
		{
			targetQueryParams.queryParams |= eVQP_UseCenterAsReference;
		}
	}

	if(m_entityType == eET_FakedPlayer)
	{
		CGameRules * pGameRules = g_pGame->GetGameRules();
		if(pGameRules && pGameRules->GetTeam(g_pGame->GetClientActorId()) == CGameRulesObjective_Predator::TEAM_SOLDIER)
		{
			return eTCSS_Yes;
		}
		return eTCSS_No; 
	}

	const bool isVisible = g_pGame->GetPlayerVisTable()->CanLocalPlayerSee(targetQueryParams, 5);

	if( m_friendly && (m_entityType != eET_Vehicle || m_ownerId) )
	{
		if( isVisible )
		{
			if (m_isOccluded)
			{
				return pCvars->hud_tagnames_occludedFriendlyShowArrows > 0 ? eTCSS_Arrow : eTCSS_No;
			}
			else
			{
				return eTCSS_Yes;
			}
		}
		else if( pCvars->hud_tagnames_ThroughGeom_friendies>0 )
		{
			return eTCSS_Arrow;
		}
		else
		{
			return eTCSS_No;
		}
	}

	if( m_dead )
	{
		if( isVisible )
		{
			return eTCSS_Yes;
		}
		else if( pCvars->hud_tagnames_ThroughGeom_dead>0 )
		{
			return eTCSS_Arrow;
		}
		else
		{
			return eTCSS_No;
		}
	}

	// Dealing with  enemy
	if( m_locked || m_entityType == eET_Replay || m_entityType == eET_Vehicle /* TODO : || m_tagged */ )
	{
		if( isVisible )
		{
			if (m_isOccluded)
			{
#if defined(_RELEASE)
				return eTCSS_No;
#else
				return pCvars->hud_tagnames_occludedEnemyShowArrows > 0 ? eTCSS_Arrow : eTCSS_No;
#endif
			}
			else
			{
				return eTCSS_Yes;
			}
		}
		else
		{
			if( m_throughGeomOveride
#if !defined(_RELEASE)
				|| pCvars->hud_tagnames_ThroughGeom_enemies
#endif
				)			
			{
				return eTCSS_Arrow;
			}
			else
			{
				return eTCSS_No;
			}
		}
	}

	return eTCSS_No;
}

void STagInfo::UpdateLocks( const float frameDeltaTime, const EntityId lookingAt, const IActor * pActor )
{
	if( m_ignore )
	{
		if( m_timeUntilIgnoreEnds >= 0.0f )
		{
			m_timeUntilIgnoreEnds -= frameDeltaTime;
			if( m_timeUntilIgnoreEnds <= 0.0f )
			{
				m_ignore = false;
				m_timeUntilIgnoreEnds = -1.0f;
			}
		}
	}
	else if( !m_friendly && !m_dead )
	{// Enemy, only draws if locked

		if( lookingAt == m_entityId )
		{
			if( m_locked )
			{// locked, reset lock timeout.
				const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
				m_timeUntilLockLost = MAX(m_timeUntilLockLost, pCvars->hud_tagnames_EnemyLockOnDuration);
			}
			else
			{// not locked, start or complete lock

				const CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();

				bool bShouldUpdateLock = m_timeUntilLock <= 0.0f;
				if(!bShouldUpdateLock)
				{
					if(pActor)
					{
						const CPlayer* pPlayer = static_cast<const CPlayer*>(pActor);
						const float asyncTime = gEnv->pTimer->GetCurrTime(ITimer::ETIMER_GAME);

						// If recently damaged show on HUD....!! I don't think this is right (ask design and fix in a later commit)
						bShouldUpdateLock = (pPlayer->GetLastDamageSeconds() + pCvars->hud_tagnames_EnemyLockOnDuration > asyncTime);
					}
				}

				if(bShouldUpdateLock)
				{
					m_locked = true;
					m_timeUntilLock = pCvars->hud_tagnames_EnemyTimeUntilLockObtained;
				}
				else
				{
					m_timeUntilLock -= frameDeltaTime;
				}
			}
		}
		else
		{// not looking at entity, start or increment lock count down.
			if( m_locked )
			{
				if( m_timeUntilLockLost<=0.0f )
				{// lock lost
					m_locked=false;
					m_throughGeomOveride = 0; // reset geom over-ride.
				}
				else
				{// decrement lock lost timer
					m_timeUntilLockLost-= frameDeltaTime;
				}
			}
		}
	}
}

const bool STagInfo::Update( const float    frameDeltaTime, 
                             const EntityId lookingAt,
                             const bool     bVisorActive,
                             const CActor*  pClientActor,
                             const int      idx,
														 const bool			bAlwaysShowHealth )
{
	IActor*  pActor  = NULL; // will be NULL if replaying.
	IEntity* pEntity = NULL; // will be NULL if entity has been deleted.
	IVehicle* pVehicle = NULL;
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	assert(pCvars);
	bool isDead = false;
	int newHealth = 100;
	int newRankId = 1;
	int newReincarnationsNum = 0;
	bool isLocal = false;
	bool isFriendly = true;
	bool drawStatus = true;
	Vec3 worldPosition = ZERO;
	float worldDistance = 0.f;
	bool drawTagName = false;
	bool isSquadMember = false;
	bool isSpeaking = false;
	bool hasDeflection = false;

	const EntityId localActorId = pClientActor ? pClientActor->GetEntityId() : 0;

	switch(m_entityType)
	{
	case eET_Actor:
		{
			pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_entityId);

			if( pActor != NULL && pActor->IsPlayer() )
			{
				pEntity = pActor->GetEntity();
				assert(pEntity);

				newHealth = pActor->GetHealthAsRoundedPercentage(); // Percentage for flash...
				isDead = pActor->IsDead();

				CPlayer* pPlayer = static_cast<CPlayer*>(pActor);
				pPlayer->GetPlayerProgressions(NULL, &newRankId, NULL, NULL, NULL, NULL, NULL, NULL, &newReincarnationsNum);

				isFriendly = (pClientActor->IsFriendlyEntity(m_entityId) != 0) || (isDead && pPlayer->WasFriendlyWhenKilled(localActorId));
				isLocal = (m_entityId == localActorId);

				m_alwaysShowHealth = bAlwaysShowHealth;

				drawStatus = (bVisorActive && m_friendly) || (!m_friendly && m_alwaysShowHealth);
				m_drawStatus = drawStatus;

				isSpeaking = GetIsSpeaking(pActor);

				drawTagName = GetTagNamePositionWorld(pEntity, &worldPosition, &worldDistance);
				isSquadMember = m_isSquadMate;

				hasDeflection = pPlayer->IsPerkActive(ePerk_Deflection);
			}
			else
			{
				// the actor that m_entity points to is invalid, return false
				return false;
			}
		}
		break;
	case eET_Replay:
		{
			m_drawStatus = false;
			CRecordingSystem* pRecordingSystem = g_pGame->GetRecordingSystem();
			CGameRules *pGameRules = g_pGame->GetGameRules();
			int localTeam = pGameRules ? pGameRules->GetTeam(localActorId) : 0;
			if (pRecordingSystem)
			{
				CReplayActor* pReplayActor = pRecordingSystem->GetReplayActor(m_entityId, false);
				if (pReplayActor)
				{
					isFriendly = (g_pGame->GetGameRules()->GetTeamCount() > 1) && (pReplayActor->GetTeam() == localTeam);
					isLocal = pReplayActor->IsClient();
					isDead = pReplayActor->m_flags & eRAF_Dead;
					newHealth = pReplayActor->GetHealthPercentage();
					newRankId = pReplayActor->GetRank();
					newReincarnationsNum = pReplayActor->GetReincarnations();
					pEntity = pReplayActor->GetEntity();
					worldPosition = m_prevWorldPosition;
					worldDistance = m_prevWorldDistance;
					isSquadMember = pReplayActor->GetIsOnClientsSquad() && !pReplayActor->IsClient(); // Local Client just shows as a friendly instead of a squaddie as there's no 'self' state at the moment.
					drawTagName = GetTagNamePositionWorld(pEntity,
						&m_prevWorldPosition,
						&m_prevWorldDistance,
						pReplayActor);
				}
			}
		}
		break;
	case eET_Vehicle:
		{
			pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle( m_entityId );
			if( pVehicle )
			{
				IActor* pVehicleOwnerActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(m_ownerId);
				if(pVehicleOwnerActor)
				{
					bool bDriverIsClient = pVehicleOwnerActor == pClientActor;

					pEntity = pVehicle->GetEntity();
					assert(pEntity);

					newHealth = int_round(100.0f * (1.0f - pVehicle->GetDamageRatio(false)));
					isDead = (newHealth <= 0);

					CPlayer* pPlayer = static_cast<CPlayer*>(pVehicleOwnerActor);
					pPlayer->GetPlayerProgressions(NULL, &newRankId, NULL, NULL, NULL, NULL, NULL, NULL, &newReincarnationsNum);

					isFriendly = (pClientActor->IsFriendlyEntity(m_ownerId) != 0);
					isLocal = (m_ownerId == localActorId);

					drawStatus = bVisorActive && m_friendly;

					//Vehicle health
					bool showVehicleHealth = !bDriverIsClient && (m_alwaysShowHealth || drawStatus);
					m_flash.SetVehicleHealthVisible(showVehicleHealth);

					m_drawStatus = !showVehicleHealth && drawStatus;
					drawStatus = showVehicleHealth;

					isSpeaking = GetIsSpeaking(pVehicleOwnerActor);

					drawTagName = !bDriverIsClient ? GetTagNamePositionWorldForVehicle(pVehicle, &worldPosition, &worldDistance) : false;
					isSquadMember = m_isSquadMate;

					hasDeflection = pPlayer->IsPerkActive(ePerk_Deflection);
					m_flash.SetRankVisible(drawStatus);
				}
				else if(m_alwaysShowHealth)
				{
					newHealth = int_round(100.0f * (1.0f - pVehicle->GetDamageRatio(false)));
					isDead = (newHealth <= 0);
					drawStatus = m_alwaysShowHealth;
					m_flash.SetVehicleHealthVisible(true);
					m_drawStatus = false;
					drawTagName = GetTagNamePositionWorldForVehicle(pVehicle, &worldPosition, &worldDistance);
					isSquadMember = false;
					m_flash.SetRankVisible(false);
				}
				else
				{
					// the player that m_ownerId points to is invalid, return false
					return false;
				}
			}
			else
			{
				// the vehicle that m_entity points to is invalid, return false
				return false;
			}
		}
		break;
	case eET_FakedPlayer:
		{
			pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
			if( pEntity ) // This is the entity we use to provide a position at which to render player info
			{
				// Grab the session name we are displaying data for
				const uint32 sessionNameIdxToTrack = static_cast<uint32>(m_ownerId);

				CGameLobby *pGameLobby = g_pGame->GetGameLobby();
				const SSessionNames& sessionNames = pGameLobby->GetSessionNames();
				unsigned int numPlayers	= sessionNames.Size();
				if(sessionNameIdxToTrack < numPlayers)
				{
					const SSessionNames::SSessionName& sessionName = sessionNames.m_sessionNames[sessionNameIdxToTrack];
					
					newHealth = 100; 
					isDead		= false;

					newRankId							  = sessionName.m_userData[eLUD_Rank]; 
					newReincarnationsNum		= sessionName.GetReincarnations();
		
					isFriendly							= true;
					isLocal									= false;
					m_drawStatus						= false;
					isSpeaking							= false;
					hasDeflection						= false;

					drawTagName = GetTagNamePositionWorld(pEntity, &worldPosition, &worldDistance);						
				}
			}
		}
		break;
	}

	m_bHidden &= (isDead || m_bWaitingNewRound);
	drawTagName &= !m_bHidden;

#if ENABLE_HUD_EXTRA_DEBUG
		if(pCvars->hud_tagnames_debugdata)
		{
			const int modFive = idx%5;
			const bool odd = (idx%2)!=0;
			newHealth = (modFive==4) ? 50 : 100;
			isDead = (modFive==3) ? true : false;
			isFriendly = odd;
			m_drawStatus = (modFive==1);
			isSpeaking = (modFive==1);
			drawTagName = true;
			isSquadMember = (modFive==2);
			m_locked = true;

			TPlayerDisplayName descriptiveName;
			descriptiveName.Format("%d/%d/%d:%s:%s:%s:%s:%s", m_entityId, idx, modFive, (isFriendly?"F":"E"), (isDead?"D":"A"), (isSpeaking?"S":"-"), (isSquadMember?"SQUAD":""), (pEntity?pEntity->GetName():"NONAME"));
			m_flash.SetName(descriptiveName);
		}
#endif // ENABLE_HUD_EXTRA_DEBUG

	Vec3 drawPos(0.0f, 0.0f, 0.0f);
	float scale=0.0f;
	const bool onScreen = GetTagNamePositionScreen(m_entityType, worldPosition, &drawPos, &scale, worldDistance);
	m_distance = worldDistance;
	m_onScreen = (onScreen && drawTagName);
	if( drawTagName && onScreen )
	{
		m_dead = isDead;
		m_friendly = isFriendly;

		assert( (newHealth<=0 && isDead) || (newHealth>0 && !isDead) );

#if ENABLE_HUD_EXTRA_DEBUG
		if(pCvars->hud_tagnames_incrementFrame)
		{
			bool update = (pCvars->hud_tagnames_incrementFrame==3) ? true : false;

			if( !update && pCvars->hud_tagnames_incrementFrame>1)
			{
				update = true;
				pCvars->hud_tagnames_incrementFrame = 1;
			}

			if(update)
			{
				STagInfoFlashRep::ETagInfoFrame frameId = (STagInfoFlashRep::ETagInfoFrame)((int)m_flash.m_curFrame+1);
				if(frameId>=STagInfoFlashRep::eTIF_Max)
				{
					frameId = STagInfoFlashRep::eTIF_Friendly;
				}
				m_flash.SetFrame( frameId );
			}

		} else
#endif //ENABLE_HUD_EXTRA_DEBUG
		// Update Frame
		if(isDead)
		{
			const STagInfoFlashRep::ETagInfoFrame frameId = STagInfoFlashRep::eTIF_Dead;
			m_flash.SetFrame(frameId);
		}
		else if(isLocal)
		{
			m_flash.SetFrame(STagInfoFlashRep::eTIF_LocalClient);
		}
		else if(isFriendly)
		{
			// currently only friends have Squad differentiation.
			STagInfoFlashRep::ETagInfoFrame frameId;
			if(!isSquadMember)
			{
				frameId = STagInfoFlashRep::eTIF_Friendly;
			}
			else
			{
				frameId = STagInfoFlashRep::eTIF_FriendlySquad;
			}
			m_flash.SetFrame(frameId);
		}
		else
		{
			m_flash.SetFrame(STagInfoFlashRep::eTIF_Enemy);
		}

		m_flash.SetDeflection(hasDeflection && m_flash.m_nameVisible);

		// Visible?
		if( pActor || pVehicle)
		{
			UpdateLocks( frameDeltaTime, lookingAt, pActor );
		}

		SetIsSpeaking(isSpeaking);
		SetAlpha(pCvars, isFriendly, lookingAt);

		CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance();

		// Needed for deferred updating of flash movie
		m_newDrawStatus = drawStatus;
		m_newHealth = newHealth;
		//Cap the rank to maximum display rank
		m_newRankId = min(newRankId, pPlayerProgression->GetMaxDisplayableRank());
		m_newReincarnationsNum = newReincarnationsNum;
		m_newDrawPos = drawPos;
		m_newDrawPos.z = worldDistance;
		m_newScale = scale;

#if ENABLE_HUD_EXTRA_DEBUG
		if( pCvars->hud_tagnames_debug )
		{	
			string renderState;
			renderState = (m_canSee==eTCSS_Yes ? "Rendering" : (m_canSee==eTCSS_Arrow ? "Arrow    " : "Hiding   " ) );

			string lockStatus("");
			if( !m_friendly && m_locked )
			{
				lockStatus.Format( "locked for %.2fs", m_timeUntilLockLost );
			}
			else
			{
				lockStatus.Format( "not locked on %s", (m_canSee==eTCSS_Yes ? " but rendering anyway" : (m_canSee==eTCSS_Arrow ? " but rendering arrow anyway" : " and not showing" ) ) );
			}

			string healthStatus("");
			if( m_flash.m_nameVisible && m_flash.m_healthVisible )
			{
				healthStatus = "shown";
			}
			else if( m_flash.m_nameVisible && m_canSee>0 )
			{
				healthStatus = "health not shown, name is";
			}
			else
			{
				healthStatus = "not shown";
			}

			string info;
			info.Format( " |(%s) %s E%d %s rank %d reincarnations %d at s(%d,%d) fs(%d,%d) ",  (m_friendly ? "F" : "E"), renderState.c_str(), pEntity->GetId(), pEntity->GetName(), m_rankId, m_reincarnationsNum, int_round(drawPos.x), int_round(drawPos.y), int_round(m_pos.x), int_round(m_pos.y) );
			DEBUG_TAGNAMES( "%s", info.c_str() );
			info.Format( "       s%0.2f/a%0.2f : %s, with %d%% health (%s:%s): Z%d, %.2fm - %s", scale, m_alpha, (isSpeaking?" S":"NS"), m_health, healthStatus.c_str(), (m_dead?"D":"A"), m_flash.m_curDepth, m_distance, lockStatus.c_str() );
			DEBUG_TAGNAMES( "%s", info.c_str() );

			if( m_canSee )
			{			
				gEnv->pRenderer->GetIRenderAuxGeom()->DrawSphere( worldPosition, 0.03f, COLOR_DEBUG_TagNames, true );
			}
		}
#endif // ENABLE_HUD_EXTRA_DEBUG
	}
	else
	{
#if ENABLE_HUD_EXTRA_DEBUG
		if( m_entityId!=0 )
		{
			DEBUG_TAGNAMES( "Invalid Actor for entId %d : '%s' : %sonScreen : %sdrawTagname : %spActor : %spActor->IsPlayer()", m_entityId, ( pEntity ? pEntity->GetName() : "unknown" ), (onScreen ? "" : "not"), (drawTagName ? "" : "!"), (pActor ? "" : "!"), ( pActor && pActor->IsPlayer() ? "" : "!") );
		}
#endif // ENABLE_HUD_EXTRA_DEBUG
		SetVisible( eTCSS_No );
	}


	// Actor/Replay is ok return true
	return true;
}

void STagInfo::DeferredFlashUpdate(const CHUDCVars* const pCvars)
{
	const TCanSeeState seeState = CanSee();
	m_canSee = seeState;
	SetVisible( seeState );

	// status
	if(seeState == eTCSS_Yes)
	{
		// Health 
		if( m_newDrawStatus )
		{
			if(!m_flash.m_vehicleHealthVisible)
			{
				SetHealth(m_newHealth);
			}
			else
			{
				SetVehicleHealth(m_newHealth);
			}
		}
		SetRank(m_newRankId, m_newReincarnationsNum);
	}

	// Position
	if( m_canSee!=eTCSS_No )
	{
		SetPosition(m_newDrawPos, m_newScale, pCvars);
	}
}

void STagInfo::ZSwapWith(STagInfo& inout_ti)
{
	m_flash.ZSwapWith(inout_ti.m_flash);
}

void STagInfo::PostZSortUpdate( const CHUDCVars* const pCvars, STagInfo* tagInfoArray, const TTNZIndexVec& sortedTagInfoArray, int index )
{
	if(m_entityId)
	{
		UpdateOcclusionStatus(pCvars, tagInfoArray, sortedTagInfoArray, index);
	}

	DeferredFlashUpdate(pCvars);

	m_flash.PostZSortUpdate( m_entityId, pCvars );
}

void STagInfo::UpdateOcclusionStatus( const CHUDCVars* const pCvars, const STagInfo* const tagInfoArray, const TTNZIndexVec& sortedTagInfoArray, const int& index )
{
	assert(pCvars);
	assert(tagInfoArray);

#if HUD_ENABLE_NON_RELEASE_CVARS
	if( !pCvars || pCvars->hud_tagnames_useOcclusion == 0 )
	{
		m_isOccluded = false;
	}
	else
#endif
	{
		DoEntityDotProdOcclusion( pCvars, tagInfoArray, sortedTagInfoArray, index );
	}
}

void STagInfo::DoEntityDotProdOcclusion( const CHUDCVars* const pCvars, const STagInfo* const tagInfoArray, const TTNZIndexVec& sortedTagInfoArray, const int& index )
{
	const IGameFramework* const pGameFramework = gEnv->pGame->GetIGameFramework();

	IActor* pLocalActor = pGameFramework->GetClientActor();
	IEntity* pLocalActorEntity = pLocalActor ? pLocalActor->GetEntity() : NULL;
	if (!pLocalActorEntity)
		return;

	const Vec3 localPlayerPosition = pLocalActorEntity->GetWorldPos();

	IEntity* const pEntity = gEnv->pEntitySystem->GetEntity(m_entityId);
	IEntity* pNearerEntity = NULL;

	bool bIsOccluded = false;

	// If the tagname isn't on screen, then we don't need to do occlusion tests.
	// If the tagname has already been occluded, we should test to see if it still is.
	// [Optimization] Add a timer so the occlusion testing is only done once per second.
	if (pEntity != NULL && (m_onScreen || m_isOccluded))
	{
		Vec3 targetEntityDirection = localPlayerPosition - pEntity->GetWorldPos();

		// [Optimization] Could store a few predefined angles based on distance instead of
		// calculating this, if this becomes an issue.
		float cosTheta = 0.0f;
		const float distance = targetEntityDirection.GetLength();
		if(distance>0.01f)
		{
			const float inverseDistance = __fres(distance);
			cosTheta = cos( atan( pCvars->hud_tagnames_occlusionCylinderWidth * inverseDistance ) );
			targetEntityDirection *= inverseDistance; // Normalize
		}
		
		// Iterate over all tagnames that are nearer to the player
		for( int j = index + 1; j < HUD_MAX_TAGNAMES; ++j)
		{
			const STagInfo& nearerTag = tagInfoArray[sortedTagInfoArray[j]];

			if(nearerTag.m_entityId && nearerTag.m_entityId != m_entityId)
			{
				if (pCvars->hud_tagnames_occludeBoxTest && nearerTag.m_onScreen && m_onScreen)
				{
					if (Do2DBoxOcclusionTest(nearerTag))
					{
						bIsOccluded = true;
						break;
					}
				}
				pNearerEntity = gEnv->pEntitySystem->GetEntity(nearerTag.m_entityId);

				// Test occlusion only against entities on the same team (unless cvar is active)
				if (pNearerEntity &&
					(pCvars->hud_tagnames_occludeAll > 0 || m_friendly == nearerTag.m_friendly))
				{
					Vec3 occludingEntityDirection = localPlayerPosition - pNearerEntity->GetWorldPos();
					occludingEntityDirection.Normalize();

					const float dot = targetEntityDirection.dot(occludingEntityDirection);
					if ( dot > cosTheta )
					{
						DEBUG_TAGNAME_OCCLUSION("%s (%.2fm) occluded by %s (%.2fm) : dot%.2f, cosTheta%.2f", pEntity->GetName(), m_distance, pNearerEntity->GetName(), nearerTag.m_distance, dot, cosTheta );
						bIsOccluded = true;
						break;
					}
				}
			}
		}

#if ENABLE_HUD_EXTRA_DEBUG
		if( pCvars->hud_tagnames_occlude_debugGraphics )
		{
			Vec3 worldPos(0.0f,0.0f,0.0f);
			float unused=0.0f;
			if(pEntity != NULL)
			{
				const Vec3 entWorldPos = pEntity->GetWorldPos();
				ColorB colour = ColorB(0,255,0,50);// not occluded
				if(bIsOccluded)
				{
					colour = ColorB(255,0,0,50); // can't call set, won't compile.
				}

				if(IRenderAuxGeom* pAuxGeom = gEnv->pRenderer->GetIRenderAuxGeom())
				{
					if( pCvars->hud_tagnames_occlude_debugGraphics == 1 )
					{
						pAuxGeom->DrawCylinder( entWorldPos, Vec3(0,0,1.0f), pCvars->hud_tagnames_occlusionCylinderWidth, 3.0f, colour, true );
					}
					else
					{
						const Vec3 coneDir = targetEntityDirection.GetNormalized();
						const Vec3 coneBasePos = localPlayerPosition-(coneDir*distance);
						const float coneRadius = pCvars->hud_tagnames_occlusionCylinderWidth;
						const float coneHeight = distance;
						pAuxGeom->DrawCone( coneBasePos, coneDir, coneRadius, coneHeight, colour, true );
					}
				}
			}
		}
#endif //ENABLE_HUD_EXTRA_DEBUG
	}

	m_isOccluded = bIsOccluded;
}

const bool STagInfo::Do2DBoxOcclusionTest(const STagInfo& tagInfo) const
{
	// const Vec2 myDimensions = m_flash.RetDimensions();
	// const Vec2 testDimensions = tagInfo.m_flash.RetDimensions();

	// Needs implemented.

	return false;
}

void STagInfo::ForceShow( const float forceLockDuration, const int throughGeom ) 
{
	// don't care about locked state, we just know we want to show this guy's tagname
	m_locked = true;
	m_timeUntilLockLost = forceLockDuration;
	m_throughGeomOveride = throughGeom;
}

void STagInfo::SetVisible( const TCanSeeState visible )
{
	const bool bVisible = visible > 0;
	const bool fullyVisible = (visible == eTCSS_Yes);

	m_flash.SetOverallVisible(bVisible);

	if( visible != eTCSS_Yes )
	{
		// health and name are only shown when the TN can be fully seen.
		m_flash.SetHealthVisible(false);
		m_flash.SetNameVisible(false);
	}
	else //if( visible == eTCSS_Yes )
	{
		m_flash.SetNameVisible(true);

		const bool drawHealth = m_drawStatus;
		if(!m_flash.m_vehicleHealthVisible)
		{
			m_flash.SetHealthVisible(drawHealth);
		}
	}
}

void STagInfo::ConvertScreenToFlashSpace( Vec3& inout_pos ) const
{
	// Flash space in this case ranges from (0,0) -> (HUDTN_ORIGWIDTH,HUDTN_ORIGHEIGHT)
	// So normalise first (x,y) in render space first.
	// The multiply by (HUDTN_ORIGWIDTH,HUDTN_ORIGHEIGHT)
	// Martinsh: This only works when the aspect ratio is 16:9. Changed HUDTN_ORIGHEIGHT to be HUDTN_ORIGWIDTH * aspectRatio.

	ScreenLayoutManager* pLayoutManager = g_pGame->GetHUD()->GetLayoutManager(); // should _never_ be null when retrieved from HUD elements.

	// Normalise the coordinates to the range 0 to 1
	inout_pos.x *= pLayoutManager->GetInvVirtualWidth();
	inout_pos.y *= pLayoutManager->GetInvVirtualHeight();

	DEBUG_TAGNAMES_NEW( 2, "in_posN(%.2f, %.2f)", inout_pos.x, inout_pos.y);

	// Get the RT back buffer aspect ratio
	const float rtH = static_cast<float>( gEnv->pRenderer->GetHeight() );
	const float rtW = static_cast<float>( gEnv->pRenderer->GetWidth() );

/* Expected output for the flash space value 
   when a tagname should be rendered at 
   normalised space (1.0f,1.0f) 

	 Note that these value take into consideration
	 a bug in scaleform where the SetDisplayInfo()
	 assumes that the movie view is rendered centre
	 -aligned in the flash viewport when in fact it 
	 is aligned [top,left]

	      |RT Aspect<Flash Aspect |
	Aspect|0.97222222|0.777777778 |
	   Res|700x720   |700x900     |
	      |expected  |expected    |
	     X|1280      |1280        |
	     Y|1020      |1170        |

	      |RT Aspect>Flash Aspect           |
	Aspect|2.222222222 |2.77777777|5        |
	   Res|1600x720    |2500x900  |2500x500 |
	      |expected    |expected  |expected |
	     X|1440        |1640      |2440     |
	     Y|720         |720       |720      |
	*/

	// XBox and PS3 should always have constant back buffers, but they've changed recently.
	// Flash Aspect - 1.77777
	const float invRtAspectRatio = rtH*__fres(rtW);
	if(invRtAspectRatio>HUDTN_INVORIGASPECT)
	{
		AdjustInY(invRtAspectRatio, inout_pos);
	}
	else // PC, any aspect ratio
	{
		AdjustInX(rtW, rtH, inout_pos);
	}

	DEBUG_TAGNAMES_NEW( 2, "rtAspectRatio:%.4f, inv:%f", (rtW*__fres(rtH)), (rtH*__fres(rtW)) );
	DEBUG_TAGNAMES_NEW( 2, "out_pos(%.2f, %.2f)", inout_pos.x, inout_pos.y);
}

void STagInfo::AdjustInY(const float invRtAspectRatio, Vec3& inout_pos ) const
{
	DEBUG_TAGNAMES_NEW( 2, "Modifying Y");

	// Modify Y
	const float totalWidthOfFlashStage = HUDTN_ORIGWIDTH; 
	const float totalHeightOfFlashStage = totalWidthOfFlashStage * invRtAspectRatio; // similar tri

	const float curflashStageDeltaY = totalHeightOfFlashStage-HUDTN_ORIGHEIGHT; // assumes totalHeightOfFlashStage is always larger than the original height.
	const float positionalOffsetForDisplayInfo = curflashStageDeltaY*0.5f; // SetDisplayInfo() assumes that the stage is centered in the viewport when in fact it is top aligned :(

	inout_pos.x *= HUDTN_ORIGWIDTH;
	inout_pos.y *= totalHeightOfFlashStage;
	inout_pos.y -= positionalOffsetForDisplayInfo;
}

void STagInfo::AdjustInX(const float renderTargetWidth, const float renderTargetHeight, Vec3& inout_pos ) const
{
	DEBUG_TAGNAMES_NEW( 2, "Modifying X");

	const float rtAspectRatio = renderTargetWidth*__fres(renderTargetHeight);

	// Modify X
	const float totalHeightOfFlashStage = HUDTN_ORIGHEIGHT; 
	const float totalWidthOfFlashStage = totalHeightOfFlashStage * rtAspectRatio; // similar tri

	const float curflashStageDeltaX = totalWidthOfFlashStage-HUDTN_ORIGWIDTH; // assumes totalWeightOfFlashStage is always wider than the original width.
	const float positionalOffsetForDisplayInfo = curflashStageDeltaX*0.5f; // SetDisplayInfo() assumes that the stage is centered in the viewport when in fact it is left aligned :(

	inout_pos.x *= totalWidthOfFlashStage;
	inout_pos.x -= positionalOffsetForDisplayInfo;
	inout_pos.y *= HUDTN_ORIGHEIGHT;
}

const bool STagInfo::GetIsSpeaking(IActor* pActor)
{

#if ENABLE_HUD_EXTRA_DEBUG
	if(CHUD* pHud = g_pGame->GetHUD() )
	{
		if(CHUDCVars* pCvars = pHud->GetCVars())
		{
			if( pCvars->hud_tagnames_randomiseIsSpeaking )
			{
				return ((rand()%10)>3); // true 70% of the time
			}
		}
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	CGameLobby* pGameLobby = g_pGame->GetGameLobby();
	if(pGameLobby)
	{
		const int playersChannelId = pActor->GetChannelId();
		ELobbyVOIPState voiceState = pGameLobby->GetVoiceState(playersChannelId);
		return (voiceState==eLVS_speaking);
	}
	

	return false;
}


void STagInfo::SetIsSpeaking( const bool isSpeaking )
{
	// Speaking?
	if(isSpeaking != m_isSpeaking)
	{
		m_flash.SetIsSpeaking(isSpeaking);
		m_isSpeaking = isSpeaking;
	}
}

void STagInfo::SetRank(const int newRankId, const int newReincarnationsNum)
{
	// Rank
	if((m_rankId != newRankId) || (m_reincarnationsNum != newReincarnationsNum))
	{
		m_rankId = newRankId;
		m_reincarnationsNum = newReincarnationsNum;
		m_flash.SetRank(newRankId, newReincarnationsNum);
	}
}

void STagInfo::SetAlpha(const CHUDCVars* const pCvars, const bool isFriendly, const EntityId lookingAt )
{
	// alpha
	float alpha = 1.0f;
	if( !isFriendly && pCvars->hud_tagnames_FadeInOutDuringEnemyLock && !m_alwaysShowHealth )
	{
		if(m_locked)
		{// fading out
			const float maxT = MAX(m_timeUntilLockLost, pCvars->hud_tagnames_EnemyLockOnDuration);
			if(maxT>0.0f)
			{
				alpha = m_timeUntilLockLost * __fres(pCvars->hud_tagnames_EnemyLockOnDuration);
			}
		}
		else
		{
			const bool isLocking = ( lookingAt == m_entityId );
			if(isLocking)
			{
				alpha = (pCvars->hud_tagnames_EnemyTimeUntilLockObtained-m_timeUntilLock) * __fres(pCvars->hud_tagnames_EnemyTimeUntilLockObtained);
			}
		}
	}

#if ENABLE_HUD_EXTRA_DEBUG
	m_alpha = alpha;
#endif // ENABLE_HUD_EXTRA_DEBUG
	m_flash.SetAlpha(alpha);
}

void STagInfo::SetHealth(const int newHealth)
{
	if( m_health != newHealth )
	{
		m_health = newHealth;
		m_flash.SetHealth(newHealth);
	}
}

void STagInfo::SetVehicleHealth(const int newHealth)
{
	if( m_health != newHealth )
	{
		m_health = newHealth;
		m_flash.SetVehicleHealth(newHealth);
	}
}

void STagInfo::SetPosition(const Vec3& drawPos, const float scale, const CHUDCVars* const pCvars)
{
	Vec3 pos = drawPos;
	m_pos		= drawPos;
#if ENABLE_HUD_EXTRA_DEBUG
	m_scale	= scale;
#endif // ENABLE_HUD_EXTRA_DEBUG
	ConvertScreenToFlashSpace( pos );
	m_flash.SetPosition(pos);
	m_flash.SetScale(scale, pCvars);
}
