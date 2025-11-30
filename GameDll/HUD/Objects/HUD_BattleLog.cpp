/************************************************************************/
/* UI BattleLog Refactored for Flash, Frank Harrison, 2010							*/
/* UI BattleLog for Component HUD, Tim Furnish, 2009										*/
/************************************************************************/

#include "StdAfx.h"
#include "HUD_BattleLog.h"

#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/ScreenLayoutManager.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"

#include "Graphics/2DRenderUtils.h"

#include "GameCVars.h"
#include "IViewSystem.h"
#include "Game.h"
#include "GameRules.h"
#include "GameRulesTypes.h"
#include "Utility/StringUtils.h"
#include "PerkDbgDisplay.h"
#include "PlayerProgression.h"
#include "Network/Lobby/GameLobby.h"
#include "GameRulesTypes.h"
#include "IVehicleSystem.h"

//--------------------------------------------------------------------------------

#if ENABLE_HUD_EXTRA_DEBUG
#include "HUD/HUDCVars.h"
#include "HUD/HUDObjectManager.h"
#include "Utility/CryDebugLog.h"
#include "Utility/CryWatch.h"
#define HUDBATTLELOGWATCH(...) { HUD_CRYDEBUGWATCH(hud_battlelog_debug, "BATTLELOG", __VA_ARGS__ ); }
#else // ENABLE_HUD_EXTRA_DEBUG
#define HUDBATTLELOGWATCH(...) {}
#endif // ENABLE_HUD_EXTRA_DEBUG

//--------------------------------------------------------------------------------

IEntityClass* CHUD_BattleLog::s_playerClass = NULL;
IEntityClass* CHUD_BattleLog::s_dummyPlayerClass = NULL;

//--------------------------------------------------------------------------------

#define BATTLE_LOG_DEBUGGING ENABLE_HUD_EXTRA_DEBUG

//--------------------------------------------------------------------------------
CHUD_BattleLog::CHUD_BattleLog( )
: m_pAsset(NULL)
, m_flashRoot(NULL)
, m_battleLogRoot(NULL)
, m_state(eBLS_Closed)
, m_nextMessageToDisplay(-1)
, m_queueFirstFreeIdx(0)
, m_mainAnimFrameIncrement(0.f)
, m_frameIncrement(0.0f)
, m_messagesInQueue(0)
, m_mainAnimCurFrame(1)
, m_curFrame(1)
, m_projectileId_alienGunshipPulseCannon (0)
, m_projectileId_alienGunshipClusterMissiles (0)
, m_projectileId_FragGrenade(0)
, m_projectileId_SmokeGrenade(0)
, m_projectileId_FlashGrenade(0)
, m_projectileId_MicrowaveBeamPerk(0)
, m_projectileId_C4(0)
, m_projectileId_GaussBullet(0)
, m_projectileId_ShotGunShell(0)
, m_projectileId_GrenadeLauncherGrenade(0)
, m_weaponId_Jackal(0)
, m_weaponId_Marshall(0)
, m_weaponId_Gauss(0)
, m_weaponAttachmentClass_LightShotGun(0) 
, m_weaponAttachmentClass_Gauss(0) 
, m_projectileId_swarmermissile(0)
, m_projectileId_JawMissile(0)
, m_active(false)
{
#if BATTLE_LOG_DEBUGGING
	CryLogAlways ("BATTLELOG: Being created now!");
#endif

	for(int i=0; i< HUD_BL_MAX_QUEUE_SIZE; ++i )
	{
		m_battleLogQueue.push_back(new SBattleLogInfo());
	}

	CHUD_BattleLog::s_playerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("Player");
	CHUD_BattleLog::s_dummyPlayerClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("DummyPlayer");
}

CHUD_BattleLog::~CHUD_BattleLog()
{
#if BATTLE_LOG_DEBUGGING
	CryLogAlways ("BATTLELOG: Being destroyed now!");
#endif

	for(int i=0; i< HUD_BL_MAX_QUEUE_SIZE; ++i )
	{
		SAFE_DELETE( m_battleLogQueue[i] );
	}
}

void CHUD_BattleLog::InitProjectiles()
{
	IGameFramework* pGameFramework = g_pGame->GetIGameFramework();
	assert(pGameFramework);
	if (pGameFramework)
	{
		bool success = pGameFramework->GetNetworkSafeClassId(m_projectileId_alienGunshipPulseCannon, "MP_aliengunship_pulsecannon");
		assert(success);

		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_alienGunshipClusterMissiles, "aliengunship_clustermissiles");
		assert(success);
	
		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_FragGrenade, "explosivegrenade");
		assert(success);

		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_SmokeGrenade, "smokegrenade");
		assert(success);

		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_FlashGrenade, "flashbang");
		assert(success);
		
		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_MicrowaveBeamPerk, "PerkMikeBullet");
		assert(success);
	
		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_C4, "c4explosive");
		assert(success);
		
		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_GaussBullet, "GaussBullet");
		assert(success);
		
		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_ShotGunShell, "shotgunshell");
		assert(success);	

		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_GrenadeLauncherGrenade, "GrenadeLauncherGrenade");
		assert(success);	

		success = pGameFramework->GetNetworkSafeClassId(m_weaponId_Jackal, "Jackal");
		assert(success);	
		
		success = pGameFramework->GetNetworkSafeClassId(m_weaponId_Marshall, "Marshall");
		assert(success);	

		success = pGameFramework->GetNetworkSafeClassId(m_weaponId_Gauss, "Gauss");
		assert(success);	

		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_swarmermissile,"swarmermissile");
		assert(m_projectileId_swarmermissile);

		success = pGameFramework->GetNetworkSafeClassId(m_projectileId_JawMissile,"rocket");
		assert(m_projectileId_JawMissile);

		m_weaponAttachmentClass_LightShotGun = gEnv->pEntitySystem->GetClassRegistry()->FindClass("LightShotgun");
		assert(m_weaponAttachmentClass_LightShotGun);
		m_weaponAttachmentClass_Gauss = gEnv->pEntitySystem->GetClassRegistry()->FindClass("GaussAttachment");
		assert(m_weaponAttachmentClass_Gauss);
	}
}

void CHUD_BattleLog::Init(void)
{
	m_pAsset = GetAsset("BattleLog");
	HUD_FLASHVAROBJ_REG( m_pAsset, "BattleLog", m_flashRoot );
	HUD_FLASHVAROBJ_REG( m_pAsset, "BattleLog.BattleLog", m_battleLogRoot );

	for(int i=0; i< HUD_BL_NUMBER_OF_FLASH_ELEMENTS; ++i )
	{
		const string rootPath = string().Format( "BattleLog.BattleLog.Message%d", i+1 );
		m_flashElements[i].Init(m_pAsset, i+1, rootPath.c_str());
		m_flashElements[i].SetVisible(false);
	}

	InitProjectiles();
}

void CHUD_BattleLog::PreDelete(void)
{
	HUD_FLASHOBJ_SAFERELEASE(m_battleLogRoot);
	HUD_FLASHOBJ_SAFERELEASE(m_flashRoot);

	for(int i=0; i< HUD_BL_NUMBER_OF_FLASH_ELEMENTS; ++i )
	{
		m_flashElements[i].PreDelete();
	}
}

void CHUD_BattleLog::StateActivated(const bool active)
{
	THOBattleLogParent::StateActivated(active);

	if (active)
	{
		if (m_state == eBLS_Closed)
		{
			SetVisible(false);
		}
	}

	m_active = active;
}

IEntity * CHUD_BattleLog::GetEntityForMessage(EntityId eid)
{
	IEntity * pWho = gEnv->pEntitySystem->GetEntity(eid);
	bool validClass = false;
	if( pWho )
	{
		const IEntityClass* clasType = pWho->GetClass();
		if( CHUD_BattleLog::s_playerClass == clasType )
		{
			validClass = true;
		}
		else if( CHUD_BattleLog::s_dummyPlayerClass == clasType )
		{
			validClass = true;
		}
	}

	return validClass ? pWho : NULL;
}

void CHUD_BattleLog::NewJoinMessage(EntityId eid)
{
	if (IEntity * pWho = GetEntityForMessage(eid))
	{
		CryFixedStringT<DISPLAY_NAME_LENGTH> playerName("");
		g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity( eid, playerName );

		CHUDUtils::EFriendState friendlyState = CHUDUtils::GetFriendlyState(eid);
		m_newMsgBuffer = CHUDUtils::LocalizeString( "@ui_battlelog_player_join", playerName.c_str() );
		NewGenericLogMessage( m_newMsgBuffer.c_str(), eid, friendlyState );
	}
}

void CHUD_BattleLog::NewLeaveMessage(EntityId eid)
{
	if (IEntity * pWho = GetEntityForMessage(eid))
	{
		CryFixedStringT<DISPLAY_NAME_LENGTH> playerName("");
		g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity( eid, playerName );

		CHUDUtils::EFriendState friendlyState = CHUDUtils::GetFriendlyState(eid);
		m_newMsgBuffer = CHUDUtils::LocalizeString( "@ui_battlelog_player_leave", playerName.c_str() );
		NewGenericLogMessage( m_newMsgBuffer.c_str(), eid, friendlyState );
	}
}

void CHUD_BattleLog::NewPromotedMessage(EntityId eid, uint8 rank, const char* name)
{
	if (IEntity * pWho = GetEntityForMessage(eid))
	{
		CryFixedStringT<DISPLAY_NAME_LENGTH> playerName("");
		g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity( eid, playerName );

		CHUDUtils::EFriendState friendlyState = CHUDUtils::GetFriendlyState(eid);
		int rankInt=rank;
		string rankStr = CryStringUtils::toString(rankInt);
		wstring rankStrW;
		rankStrW = CHUDUtils::LocalizeStringW( "@ui_battlelog_rank", rankStr.c_str(), name );

		wstring playerNameW;
		StrToWstr(playerName.c_str(), playerNameW);
		
		ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
		wstring promotionMessageW;
		pLocMgr->LocalizeString("@ui_battlelog_promotion_message", promotionMessageW);
		wstring messageW;
		pLocMgr->FormatStringMessage( messageW, promotionMessageW, playerNameW, rankStrW);
		CryStringUtils::WStrToUTF8(messageW, m_newMsgBuffer);
		NewGenericLogMessage( m_newMsgBuffer.c_str(), eid, friendlyState );
	}
}

void CHUD_BattleLog::NewGameStateMessage( const EntityId eid, const CHUDUtils::EFriendState isFriendly, const char *pMessage, EBL_IconFrames icon )
{
	if (IEntity * pWho = GetEntityForMessage(eid))
	{
		CryFixedStringT<DISPLAY_NAME_LENGTH> playerName;
		g_pGame->GetGameLobby()->GetPlayerDisplayNameFromEntity( eid, playerName );

		m_newMsgBuffer = CHUDUtils::LocalizeString( pMessage, playerName.c_str() );
		NewGenericLogMessage( m_newMsgBuffer.c_str(), eid, isFriendly, icon );
	}
}

// All generic messages.
void CHUD_BattleLog::NewGenericLogMessage(const char* msg, const EntityId entityId, const CHUDUtils::EFriendState isFriendly, EBL_IconFrames icon)
{
	if (g_pGame->GetHostMigrationState() == CGame::eHMS_NotMigrating)
	{
		CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
		if( !pLocalActor )
		{
			return;
		}
	}

	//is dedicated....
	if( gEnv->IsDedicated() )
	{
		return;
	}

	const int maxLength = 64;
	if (strlen(msg) >= maxLength)
	{
		// Split the message up into smaller parts
		const char* pos = msg;
		const char* lastWhiteSpace = NULL;
		while (*pos != '\0' && pos - msg < maxLength)
		{
			if (*pos == ' ')
			{
				lastWhiteSpace = pos;
			}
			++pos;
		}
		if (lastWhiteSpace)
		{
			// Display the first part
			CryFixedStringT<maxLength> firstPart;
			firstPart.assign(msg, lastWhiteSpace - msg);
			NewGenericLogMessage(firstPart.c_str(), entityId, isFriendly);
			// Display the second part (which may get split again, recursively)
			NewGenericLogMessage(lastWhiteSpace + 1, entityId, isFriendly);
			return;
		}
		else
		{
			CRY_ASSERT_MESSAGE(false, "Message is too long and doesn't contain any spaces by which it can be split");
		}
	}

	int messagesInQueue = m_messagesInQueue;

	CRY_ASSERT_MESSAGE( (/*free*/messagesInQueue < HUD_BL_MAX_QUEUE_SIZE && m_queueFirstFreeIdx != -1) || (/*full*/messagesInQueue >= HUD_BL_MAX_QUEUE_SIZE && m_queueFirstFreeIdx == -1), "HUD: should never happen!" );
	if( messagesInQueue >= HUD_BL_MAX_QUEUE_SIZE || m_queueFirstFreeIdx == -1 )
	{
		HUDWarning( "HUD: BattleLog : message queue full!" );
		return;
	}

	SBattleLogInfo* newMessage = m_battleLogQueue[m_queueFirstFreeIdx];
	newMessage->SetSinglePlayerMsg( entityId, msg, isFriendly, icon, NULL );
	newMessage->m_type = eMisc;

	messagesInQueue += 1;
	m_messagesInQueue = messagesInQueue;
	if( messagesInQueue < HUD_BL_MAX_QUEUE_SIZE )
	{
		CRY_ASSERT_MESSAGE( m_queueFirstFreeIdx>=0, "Should not be -1 when we have messages in the queue! (i.e. there is always a free slot at this point)" );
		const unsigned int curIdx = m_queueFirstFreeIdx;
		unsigned int nextIdx = 0;
		if( curIdx+1 < HUD_BL_MAX_QUEUE_SIZE )
		{
			nextIdx = curIdx+1;
		}

		m_queueFirstFreeIdx = nextIdx; // nextIdx should always be free.

		// is valid, when enough messages to fill the buffer are sent the first entry will reset the 'next' to -1. CRY_ASSERT_MESSAGE( (messagesInQueue==1 && m_nextMessageToDisplay<0) || ( messagesInQueue>1 && m_nextMessageToDisplay>=0 ), "Queue is empty but we have a message to display!! or we have messages in queue but next message is invalid (-1)!" );
		if( messagesInQueue == 1 ) // 1st new one in queue
		{
			CRY_ASSERT( m_nextMessageToDisplay<0 );
			m_nextMessageToDisplay = curIdx;

			SetData( );

			SetState(eBLS_AnimIn);
		}
		else if ( m_nextMessageToDisplay<0 )
		{
			m_nextMessageToDisplay = curIdx;
		}
	}
	else // messagesInQueue > HUD_BL_MAX_QUEUE_SIZE
	{
		CRY_ASSERT( m_nextMessageToDisplay>=0 );
		m_queueFirstFreeIdx = -1;
	}
}

bool CHUD_BattleLog::HandleAttachmentKill(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage)
{
	bool handled=false;
	EBL_IconFrames iconToUse=eBLIF_NoIcon;

	if (info.projectileClassId == m_projectileId_ShotGunShell)
	{
		IItemSystem *pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
		CItem *pItem = static_cast<CItem*>(pItemSystem->GetItem(info.hitInfo->weaponId));
		if (pItem)
		{
			const CItem::TAccessoryArray &accessories = pItem->GetAccessories();
			const int numAccessories = accessories.size();
			for(int i = 0; i < numAccessories; i++)
			{
				if (accessories[i].pClass == m_weaponAttachmentClass_LightShotGun)
				{
					handled=true;
					iconToUse=eBLIF_ShotgunAttachment;
					break;
				}
			}
		}
		else
		{
			// couldn't test against attachments, is our weapon an actual shotgun weapon?
			if (info.hitInfo->weaponClassId != m_weaponId_Jackal && info.hitInfo->weaponClassId != m_weaponId_Marshall)
			{
				handled=true;
				iconToUse=eBLIF_ShotgunAttachment;
			}
		}
	}
	else if (info.projectileClassId == m_projectileId_GaussBullet)
	{
		IItemSystem *pItemSystem = g_pGame->GetIGameFramework()->GetIItemSystem();
		CItem *pItem = static_cast<CItem*>(pItemSystem->GetItem(info.hitInfo->weaponId));
		if (pItem)
		{
			const CItem::TAccessoryArray &accessories = pItem->GetAccessories();
			const int numAccessories = accessories.size();
			for(int i = 0; i < numAccessories; i++)
			{
				if (accessories[i].pClass == m_weaponAttachmentClass_Gauss)
				{
					handled=true;
					iconToUse=eBLIF_GaussAttachment;
					break;
				}
			}
		}
		else
		{
			// couldn't test against attachments, is our weapon an actual gauss weapon?
			if (info.hitInfo->weaponClassId != m_weaponId_Gauss)
			{
				handled=true;
				iconToUse=eBLIF_GaussAttachment;
			}
		}
	}

	if (handled)
	{

		CGameLobby* pLobby = g_pGame->GetGameLobby();
		CryFixedStringT<DISPLAY_NAME_LENGTH> shooterName, targetName("");
		pLobby->GetPlayerDisplayNameFromEntity(info.shooterId, shooterName);
		if(pTarget)
		{
			pLobby->GetPlayerDisplayNameFromEntity(info.targetId, targetName);
		}

		newMessage->SetTwoPlayerMsg( info.shooterId, shooterName, CHUDUtils::GetFriendlyState(pShooter->GetId(),pLocalActor), info.targetId, targetName.c_str(), pTarget ? (CHUDUtils::GetFriendlyState(pTarget->GetId(),pLocalActor)) : CHUDUtils::eFS_Unknown, iconToUse, NULL );
	}

	return handled;
}

bool CHUD_BattleLog::HandleTwoPlayerMessageProjectiles(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage)
{
	bool handled=true;
	EBL_IconFrames iconToUse=eBLIF_NoIcon;

	if (info.projectileClassId == m_projectileId_alienGunshipPulseCannon || info.projectileClassId == m_projectileId_alienGunshipClusterMissiles)
	{
		iconToUse=eBLIF_AlienGunship;
	}
	else if (info.projectileClassId == m_projectileId_MicrowaveBeamPerk)
	{
		iconToUse=eBLIF_MicrowaveBeam;
	}
	else if (info.projectileClassId == m_projectileId_GrenadeLauncherGrenade)
	{
		iconToUse=eBLIF_GrenadeAttachment;
	}
	else if(info.projectileClassId == m_projectileId_swarmermissile)
	{
		iconToUse=eBLIF_Swarmer;
	}
	else if(info.projectileClassId == m_projectileId_JawMissile)
	{
		iconToUse=eBLIF_JAW;
	}
	else
	{
		handled=false;
	}

	if (handled)
	{
		newMessage->SetTwoPlayerMsg( info.shooterId, pShooter->GetName(), CHUDUtils::GetFriendlyState(pShooter->GetId(),pLocalActor), info.targetId, pTarget ? pTarget->GetName() : "Unknown", pTarget ? (CHUDUtils::GetFriendlyState(pTarget->GetId(),pLocalActor)) : CHUDUtils::eFS_Unknown, iconToUse, NULL );
	}

	return handled;
}

bool CHUD_BattleLog::HandleTwoPlayerMessageHitTypes(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage)
{
	bool handled=true;
	EBL_IconFrames iconToUse=eBLIF_NoIcon;

	if (info.hitType == CGameRules::EHitType::Melee || info.hitType == CGameRules::EHitType::SilentMelee)
	{
		iconToUse=eBLIF_MeleeInWeaponsFlash;
	}
	else if (info.hitType == CGameRules::EHitType::Stamp)
	{
		iconToUse=eBLIF_Stamp;
	}
	else if (info.hitType == CGameRules::EHitType::Frag)
	{
		// with grenades etc shooterWeaponId's item display name can't be used
		if (info.projectileClassId == m_projectileId_FlashGrenade)
		{
			iconToUse=eBLIF_FlashGrenade;
		}
		else if (info.projectileClassId == m_projectileId_FragGrenade)
		{
			iconToUse=eBLIF_FragGrenade;
		}
		else if (info.projectileClassId == m_projectileId_SmokeGrenade)
		{
			iconToUse=eBLIF_SmokeGrenade;
		}
		else if (info.projectileClassId == m_projectileId_C4)
		{
			iconToUse=eBLIF_C4;
		}
		else
		{
			iconToUse=eBLIF_ExplodingBarrel;
		}
	}
	else if (info.hitType == CGameRules::EHitType::StealthKill)
	{
		iconToUse=eBLIF_StealthKill;
	}
	else if (info.hitType == CGameRules::EHitType::Collision)
	{
		IVehicle* pVehicle = g_pGame->GetIGameFramework()->GetIVehicleSystem()->GetVehicle(info.shooterWeaponId);
		IVehicleMovement* pVehicleMovement(NULL);

		if( pVehicle && (pVehicleMovement = pVehicle->GetMovement()) )
		{
			const IVehicleMovement::EVehicleMovementType movementType = pVehicleMovement->GetMovementType();
			if(movementType == IVehicleMovement::eVMT_Walker)
			{
				iconToUse = eBLIF_PingerPing;
			}
			else
			{
				iconToUse=eBLIF_PhysicsImpact;
			}
		}
		else
		{
			iconToUse=eBLIF_PhysicsImpact;
		}		
	}
	else if (info.hitType == CGameRules::EHitType::PingerPing)
	{
		iconToUse=eBLIF_PingerPing;
	}
	else
	{
		handled=false;
	}

	if (handled)
	{
		CGameLobby* pLobby = g_pGame->GetGameLobby();
		CryFixedStringT<DISPLAY_NAME_LENGTH> shooterName, targetName("");
		pLobby->GetPlayerDisplayNameFromEntity(info.shooterId, shooterName);
		if(pTarget)
		{
			pLobby->GetPlayerDisplayNameFromEntity(info.targetId, targetName);
		}

		newMessage->SetTwoPlayerMsg( info.shooterId, shooterName.c_str(), CHUDUtils::GetFriendlyState(pShooter->GetId(),pLocalActor), info.targetId, targetName.c_str(), pTarget ? (CHUDUtils::GetFriendlyState(pTarget->GetId(),pLocalActor)) : CHUDUtils::eFS_Unknown, iconToUse, NULL );
	}

	return handled;
}

void CHUD_BattleLog::HandleTwoPlayerMessage(const SBattleLogMessageInfo & info, IEntity *pShooter, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage)
{



	// Hack for MPREVEAL to get battle log displaying more icons
	// should be able to be fixed for frag/grenade at least by getting weaponclassid added to explosion info and passed through to hitinfo ready to be used here as weaponname
	if (HandleAttachmentKill(info, pShooter, pTarget, pLocalActor, newMessage))
	{

	}
	else if (HandleTwoPlayerMessageProjectiles(info, pShooter, pTarget, pLocalActor, newMessage))
	{

	}
	else if (HandleTwoPlayerMessageHitTypes(info, pShooter, pTarget, pLocalActor, newMessage))
	{

	}
	else
	{
		EBL_IconFrames iconToUse=eBLIF_NoIcon;
		CActor *pTargetActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(info.targetId));
		CRY_ASSERT(pTargetActor);
		IEntityClass* weaponClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(info.weaponClassName);

		bool bCheckHeadshots = true;
		const HitTypeInfo * pHitTypeInfo = g_pGame->GetGameRules()->GetHitTypeInfo(info.hitInfo->type);
		if (pHitTypeInfo)
		{
			bCheckHeadshots = ((pHitTypeInfo->m_flags & CGameRules::EHitTypeFlag::IgnoreHeadshots) == 0);
		}

		if (bCheckHeadshots && pTargetActor && pTargetActor->IsHeadShot(*info.hitInfo))
		{
			iconToUse=eBLIF_HeadShot;
		}
		else
		{
			CRY_ASSERT(!info.weaponClassName.empty());
			CRY_ASSERT(weaponClass);

			if (weaponClass && weaponClass != s_playerClass)
			{
				iconToUse=eBLIF_Weapon;
			}
			else
			{
				iconToUse=eBLIF_SuicideInWeaponsFlash;
			}
		}

		CGameLobby* pLobby = g_pGame->GetGameLobby();
		CryFixedStringT<DISPLAY_NAME_LENGTH> shooterName, targetName("");
		pLobby->GetPlayerDisplayNameFromEntity(info.shooterId, shooterName);
		if(pTarget)
		{
			pLobby->GetPlayerDisplayNameFromEntity(info.targetId, targetName);
		}

		newMessage->SetTwoPlayerMsg( info.shooterId, shooterName.c_str(), CHUDUtils::GetFriendlyState(pShooter->GetId(),pLocalActor), info.targetId, targetName.c_str(), pTarget ? (CHUDUtils::GetFriendlyState(pTarget->GetId(),pLocalActor)) : CHUDUtils::eFS_Unknown, iconToUse, weaponClass );
	}
}

bool CHUD_BattleLog::HandleSinglePlayerMessageHitTypes(const SBattleLogMessageInfo &info, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage)
{
	bool handled=true;
	EBL_IconFrames iconToUse=eBLIF_NoIcon;

	if (info.hitType == CGameRules::EHitType::Fire)
	{
		iconToUse=eBLIF_FireDamage;
	}
	else if (info.hitType == CGameRules::EHitType::AlienDropPodBounce)
	{
		iconToUse=eBLIF_CrashSiteLanding;
	}
	else if (info.hitType == CGameRules::EHitType::Fall)
	{
		iconToUse=eBLIF_FallDeath;
	}
	else if (info.hitType == CGameRules::EHitType::Collision)
	{
		iconToUse=eBLIF_PhysicsImpact;
	}
	else
	{
		handled=false;
	}

	if (handled)
	{
		CGameLobby* pLobby = g_pGame->GetGameLobby();
		CryFixedStringT<DISPLAY_NAME_LENGTH> targetName("");
		if(pTarget && pLobby)
		{
			pLobby->GetPlayerDisplayNameFromEntity(info.targetId, targetName);
		}

		newMessage->SetSinglePlayerMsg(info.targetId, targetName.c_str(), pTarget ? (CHUDUtils::GetFriendlyState(pTarget->GetId(),pLocalActor)) : CHUDUtils::eFS_Unknown, iconToUse, NULL );
	}

	return handled;
}

void CHUD_BattleLog::HandleSinglePlayerMessage(const SBattleLogMessageInfo &info, IEntity *pTarget, CActor *pLocalActor, SBattleLogInfo* newMessage)
{
	if (HandleSinglePlayerMessageHitTypes(info, pTarget, pLocalActor, newMessage))
	{

	}
	else
	{
#if BATTLE_LOG_DEBUGGING
		CGameRules *pGameRules = g_pGame->GetGameRules();
		const char *hitTypeName=pGameRules->GetHitType(info.hitType, "unknown");
		CRY_DEBUG_LOG(jim, "unhandled hitType %d is %s", info.hitType, hitTypeName);
#endif

		CGameLobby* pLobby = g_pGame->GetGameLobby();
		CryFixedStringT<DISPLAY_NAME_LENGTH> targetName("");
		if(pTarget && pLobby)
		{
			pLobby->GetPlayerDisplayNameFromEntity(info.targetId, targetName);
		}

		//CRY_ASSERT(!info.weaponClassName.empty());
		//IEntityClass* weaponClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(info.weaponClassName);
		// using the suicide frame causes problems with the next message just as it does with pvp messages. Keep the flash on the weapon frame always
		newMessage->SetSinglePlayerMsg(info.targetId, targetName.c_str(), pTarget ? (CHUDUtils::GetFriendlyState(pTarget->GetId(),pLocalActor)) : CHUDUtils::eFS_Unknown, eBLIF_SuicideInWeaponsFlash, NULL );
	}
}

// All messages for weapon associated notifications (if passed pDbgInfo it will use that info instead of looking it up - IN DBG ONLY BUILDS);
void CHUD_BattleLog::NewBattleLogMessage(const SBattleLogMessageInfo & info, SBattleLogInfo *pDbgInfo/*=NULL*/)
{
	CActor* pLocalActor = static_cast<CActor*>(g_pGame->GetIGameFramework()->GetClientActor());
	if( !pLocalActor )
	{
		return;
	}

	//is dedicated....
	if( gEnv->IsDedicated() )
	{
		return;
	}

	int messagesInQueue = m_messagesInQueue;

	CRY_ASSERT_MESSAGE( (/*free*/messagesInQueue < HUD_BL_MAX_QUEUE_SIZE && m_queueFirstFreeIdx != -1) || (/*full*/messagesInQueue >= HUD_BL_MAX_QUEUE_SIZE && m_queueFirstFreeIdx == -1), "HUD: should never happen!" );
	if( messagesInQueue >= HUD_BL_MAX_QUEUE_SIZE || m_queueFirstFreeIdx == -1 )
	{
		HUDWarning( "HUD: BattleLog : message queue full!" );
		return;
	}

	SBattleLogInfo* newMessage = m_battleLogQueue[m_queueFirstFreeIdx];
#if ENABLE_HUD_EXTRA_DEBUG
	if (pDbgInfo)
	{
		SBattleLogInfo& newMessageRef = *newMessage;
		newMessageRef = *pDbgInfo; // Copy info
	}
	else
#endif // ENABLE_HUD_EXTRA_DEBUG
	{
		SetBattleLogInfo(info, pLocalActor, newMessage);
	}

	messagesInQueue += 1;
	m_messagesInQueue = messagesInQueue;
	if( messagesInQueue < HUD_BL_MAX_QUEUE_SIZE )
	{
		CRY_ASSERT_MESSAGE( m_queueFirstFreeIdx>=0, "Should not be -1 when we have messages in the queue! (i.e. there is always a free slot at this point)" );
		const unsigned int curIdx = m_queueFirstFreeIdx;
		unsigned int nextIdx = 0;
		if( curIdx+1 < HUD_BL_MAX_QUEUE_SIZE )
		{
			nextIdx = curIdx+1;
		}

		m_queueFirstFreeIdx = nextIdx; // nextIdx should always be free.

		// is valid, when enough messages to fill the buffer are sent the first entry will reset the 'next' to -1. CRY_ASSERT_MESSAGE( (messagesInQueue==1 && m_nextMessageToDisplay<0) || ( messagesInQueue>1 && m_nextMessageToDisplay>=0 ), "Queue is empty but we have a message to display!! or we have messages in queue but next message is invalid (-1)!" );
		if( messagesInQueue == 1 ) // 1st new one in queue
		{
			CRY_ASSERT( m_nextMessageToDisplay<0 );
			m_nextMessageToDisplay = curIdx;

			SetData( );

			SetState(eBLS_AnimIn);
		}
		else if( m_nextMessageToDisplay < 0 )
		{
			m_nextMessageToDisplay = curIdx;
		}
	}
	else // messagesInQueue > HUD_BL_MAX_QUEUE_SIZE
	{
		CRY_ASSERT( m_nextMessageToDisplay>=0 );
		m_queueFirstFreeIdx = -1;
	}
}

// Fills in the SBattleLogInfo from SBattleLogMessageInfo.
void CHUD_BattleLog::SetBattleLogInfo(const SBattleLogMessageInfo &info, CActor* pLocalActor, SBattleLogInfo *pOutNewMessage)
{
	IEntity *pTarget = GetEntityForMessage(info.targetId);

	TMessageType messageType = eMisc;

	// Kinds of battle log messages :
	// player suicide
	// player killed player <-- needs team info for each
	// player generic message
	// other generic message

	CRY_ASSERT(pTarget);
		
	IEntity *pShooter = GetEntityForMessage(info.shooterId);

	if( pShooter && (info.shooterId != info.targetId) )
	{
		messageType = eTwoPlayerMessage; // player X'd player, insert innuendo here.
	}
	else
	{
		messageType = eSinglePlayerMessage; // possibly suicide 
	}

	/* Deprecated, no longer using hitTypes, instead using murderWeapon class names.
	CGameRules *pGameRules=g_pGame->GetGameRules();
	CRY_ASSERT(pGameRules);
	EMessageListID listID = (info.shooterId == info.targetId) ? kMessageList_suicide : kMessageList_kill;
	const char * hitTypeString = pGameRules->GetHitType(info.hitType);

	if (pShooter == NULL)
	{
#if !defined(_RELEASE)
		CryWarning (VALIDATOR_MODULE_GAME, VALIDATOR_WARNING, "<Battlelog> Reporting the death of %s (list='%s' type='%s') but shooter is NULL or isn't a player! Treating this death as a suicide!", s_listNames[listID], hitTypeString, pTarget->GetName());
#endif
		pShooter = pTarget;
		listID = kMessageList_suicide;
	}
	*/

#if BATTLE_LOG_DEBUGGING
	if( g_pGame->GetHUD()->GetCVars()->hud_battlelog_debug > 0 )
	{
		CryLogAlways ("BATTLELOG: %s killed %s with %s", pShooter->GetName(), pTarget->GetName(), info.weaponClassName.c_str() );
	}
#endif

	pOutNewMessage->m_type = messageType;
	switch( messageType )
	{
	case eTwoPlayerMessage :
		{
			CRY_ASSERT(pShooter);
			CRY_ASSERT(pTarget);
			
			HandleTwoPlayerMessage(info, pShooter, pTarget, pLocalActor, pOutNewMessage);
		}
		break;
	default : //case eSinglePlayerMessage :
		{
			CRY_ASSERT( eSinglePlayerMessage == messageType );
			CRY_ASSERT(pTarget);
			
			HandleSinglePlayerMessage(info, pTarget, pLocalActor, pOutNewMessage);
		}
		break;
	/*default : //case eMisc :
		CRY_ASSERT( eMisc == messageType );
		newMessage->SetSinglePlayerMsg(pTarget->GetName(), CHUDUtils::GetFriendlyState(pTarget->GetId(),pLocalActor), info.weaponClassName, eBLIF_NoIcon );
		break;
		*/
	}
}


void CHUD_BattleLog::SetState(EBattlelogState state)
{
	switch(state)
	{
	case eBLS_AnimIn:
		{
			if ((m_state == eBLS_AnimOut) || (m_state == eBLS_Closed))
			{
				m_state = eBLS_AnimIn;

				m_mainAnimCurFrame = HUD_BL_OPEN_START_FRAME;
				m_flashRoot->GotoAndStop(HUD_BL_OPEN_START_FRAME);
				
				if (m_active)
				{
					SetVisible(true);
				}
			}
			break;
		}
	case eBLS_AnimOut:
		{
			if ((m_state == eBLS_AnimIn) || (m_state == eBLS_Open))
			{
				m_state = eBLS_AnimOut;

				m_mainAnimCurFrame = HUD_BL_CLOSE_START_FRAME;
				m_flashRoot->GotoAndStop(HUD_BL_CLOSE_START_FRAME);
			}
		}
		break;
	case eBLS_Open:
		{
			if (m_state == eBLS_AnimIn)
			{
				m_state = eBLS_Open;
			}
		}
		break;
	case eBLS_Closed:
		{
			if (m_state == eBLS_AnimOut)
			{
				m_state = eBLS_Closed;
				SetVisible(false);
			}
		}
		break;
	default:
		{
			assert(0);
			break;
		}
	};
}

void CHUD_BattleLog::AlwaysUpdate(float frameTime)
{
	if (m_state == eBLS_Closed) // Not Visible & No Messages
	{
		return;
	}

	if ((m_state == eBLS_AnimIn) || (m_state == eBLS_AnimOut))
	{
		const float mult = 20.0f;
		const float mainAnimTotalFrameAdvance = m_mainAnimFrameIncrement + frameTime*mult;
		const float mainAnimWholeFrames = floorf(mainAnimTotalFrameAdvance);
		int mainAnimCurFrame = m_mainAnimCurFrame + static_cast<int>(mainAnimWholeFrames);
		m_mainAnimFrameIncrement = mainAnimTotalFrameAdvance - mainAnimWholeFrames;
		if( mainAnimCurFrame != m_mainAnimCurFrame )
		{
			if (m_state == eBLS_AnimIn)
			{
				if (mainAnimCurFrame >= HUD_BL_OPEN_END_FRAME)
				{
					mainAnimCurFrame = HUD_BL_OPEN_END_FRAME;
					SetState(eBLS_Open);	
				}
			}
			else if (m_state == eBLS_AnimOut)
			{
				if (mainAnimCurFrame >= HUD_BL_CLOSE_END_FRAME)
				{
					mainAnimCurFrame = HUD_BL_CLOSE_END_FRAME;
					SetState(eBLS_Closed);	
				}
			}

			if (m_mainAnimCurFrame != mainAnimCurFrame)
			{
				m_mainAnimCurFrame = mainAnimCurFrame;
				m_flashRoot->GotoAndStop(mainAnimCurFrame);
			}
		}
	}


	// do animation stuff
	const int messagesInQueue = m_messagesInQueue;
	float animFrameIncrement = 0.0f;

	if( m_numberBeingDisplayed > 0 || m_messagesInQueue > 0 )
	{
		CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
		if( messagesInQueue < pCvars->hud_battlelog_queueSizeBeforeFast )
		{
			animFrameIncrement = (float)HUD_BL_NUMBER_OF_ANIM_FRAMES/pCvars->hud_battlelog_timeMuliplier_slow * frameTime;
		}
		else
		{
			animFrameIncrement = (float)HUD_BL_NUMBER_OF_ANIM_FRAMES/pCvars->hud_battlelog_timeMuliplier_fast * frameTime;
		}
	}

#if ENABLE_HUD_EXTRA_DEBUG
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	if(	pCvars->hud_battlelog_pause==0 )
#endif
	{
		const float totalFrameAdvance = m_frameIncrement + animFrameIncrement;
		const float wholeFrames = floor(totalFrameAdvance);
		const int curFrame = m_curFrame + static_cast<int>(wholeFrames); // LHS, ho hum
		m_frameIncrement = totalFrameAdvance - wholeFrames;
	
		if( curFrame != m_curFrame )
		{
			m_curFrame = curFrame;
			m_battleLogRoot->GotoAndStop(curFrame);
			UpdateQueue( );
		}
	}
#if ENABLE_HUD_EXTRA_DEBUG
	else
	{
		for(int i=0; i<HUD_BL_NUMBER_OF_FLASH_ELEMENTS; i++)
		{
			CHUD_BattleLogMessage& blm = m_flashElements[i];

			const int8 queueIdx = blm.GetQueueIdx();
			if( queueIdx < 0 )
			{
				blm.SetVisible(false);
				blm.SetQueueIdx(queueIdx);
			}
			else
			{
				blm.SetVisible(true);

				const SBattleLogInfo* pbi= m_battleLogQueue[queueIdx];

				const char* p1name = pbi->m_p1Name ? pbi->m_p1Name : "UNKNOWN P1";
				const char* p2name = pbi->m_p2Name ? pbi->m_p2Name : "UNKNOWN P2";

				const char* p1Friendly = ( (pbi->m_p1Friendly==CHUDUtils::eFS_Friendly) ? "F" : ( (pbi->m_p1Friendly==CHUDUtils::eFS_Enemy) ? "E" : "?" ) );
				const char* p2Friendly = ( (pbi->m_p2Friendly==CHUDUtils::eFS_Friendly) ? "F" : ( (pbi->m_p2Friendly==CHUDUtils::eFS_Enemy) ? "E" : "?" ) );

				char* icon = "NO-ICON";
				switch( pbi->m_iconToUse )
				{
				case eBLIF_Melee:
					icon = "MELEE";
					break;
				case eBLIF_Suicide:
					icon = "SUICIDE";
					break;
				case eBLIF_Weapon:
					icon = "WEAPON";
					break;
				}

				const char* weapon = pbi->m_murderWeapon ? pbi->m_murderWeapon->GetName() : "UNKNOWB WEAPON";

				switch( pbi->m_type )
				{
				case eTwoPlayerMessage :
					blm.SetTwoPlayerMessage(queueIdx, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p2Friendly), pbi->m_p2Name, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
					HUDBATTLELOGWATCH( "Q%d: [2PM] %s(%d:%s), %s(%d:%s), %s == %s", queueIdx, p1name, pbi->m_p1EntityId, p1Friendly, p2name, pbi->m_p2EntityId, p2Friendly, icon, weapon );
					break;
				case eSinglePlayerMessage :
					blm.SetOnePlayerMessage(queueIdx, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, NULL, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
					HUDBATTLELOGWATCH( "Q%d: [1PM] %s(%d:%s), %s(%d:%s), %s == %s", queueIdx, p1name, pbi->m_p1EntityId, p1Friendly, p2name, pbi->m_p2EntityId, p2Friendly, icon, weapon );
					break;
				default : //case eMisc :
					CRY_ASSERT( eMisc == pbi->m_type );
					blm.SetOnePlayerMessage(queueIdx, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, NULL, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
					if( pCvars->hud_battlelog_debug )
					{
						CRY_ASSERT_MESSAGE(!"MISC BATTLE LOG MSG", "MISC BATTLE LOG MSG");
					}
					HUDBATTLELOGWATCH( "Q%d: [???] %s(%d:%s), %s(%d:%s), %s == %s", queueIdx, p1name, pbi->m_p1EntityId, p1Friendly, p2name, pbi->m_p2EntityId, p2Friendly, icon, weapon );
					break;
				}
			}
		}
	}
#endif //ENABLE_HUD_EXTRA_DEBUG

	m_pAsset->Update( frameTime );
}

void CHUD_BattleLog::UpdateQueue( void )
{
	if( m_curFrame > HUD_BL_NUMBER_OF_ANIM_FRAMES )
	{
		SetData();
	}
}

// Set should only be called when the animation sequence has finished
// or when the first new queue message is added. (i.e. when the queue was previously empty).
void CHUD_BattleLog::SetData( void )
{
	m_curFrame = 1;
	m_battleLogRoot->GotoAndStop(1);
	CRY_ASSERT( ((m_messagesInQueue==0) && (m_nextMessageToDisplay<0)) || (m_messagesInQueue>0) );
// 	if( m_activeQueueMessageIdx < 0  )
// 	{
// 		//m_battleLogRoot->SetVisible(false);
// 	}
// 	else
	{
		//m_battleLogRoot->SetVisible(true);

		// shuffle data upwards
		// 4 will become active/new,
		// 3 will become 4's old data
		// 2 will become 3's old data
		// 1 will become 2'd old data.
		// 1's old data will be released
		// done automatically by the 'first free idx' and '#messages in queue' tracking -->> int8 dataIdToRelease = m_flashElements[0].m_queueIdx;
		int numberBeingDisplayed = 0;// m_numberBeingDisplayed
		const int idxBeingFreed = m_flashElements[0].GetQueueIdx();
		if( idxBeingFreed >= 0 )
		{
			const int messagesInQueue = m_messagesInQueue-1;
			m_messagesInQueue = messagesInQueue;
			CRY_ASSERT_MESSAGE( messagesInQueue>=0, "Should never be les than 0!" );
			
			if( messagesInQueue<=0 )
			{
				m_nextMessageToDisplay = -1;
			}

			if( m_queueFirstFreeIdx==-1 ) // Queue is full, this opens a space.
			{
				m_queueFirstFreeIdx = idxBeingFreed;
			}
		}
			
		for(int i=0; i<HUD_BL_NUMBER_OF_FLASH_ELEMENTS-1; i++)
		{
			// copying from 1 to 0 on first entry in loop

			CHUD_BattleLogMessage& blm = m_flashElements[i];

			const int8 prevIdx = m_flashElements[i+1].GetQueueIdx();
			if( prevIdx < 0 )
			{
				blm.SetVisible(false);
				blm.SetQueueIdx(prevIdx);
			}
			else
			{
				numberBeingDisplayed++;
				blm.SetVisible(true);

				const SBattleLogInfo* pbi= m_battleLogQueue[prevIdx];

				switch( pbi->m_type )
				{
				case eTwoPlayerMessage :
					blm.SetTwoPlayerMessage(prevIdx, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p2Friendly), pbi->m_p2Name, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
					break;
				case eSinglePlayerMessage :
					blm.SetOnePlayerMessage(prevIdx, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, NULL, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
					break;
				default : //case eMisc :
					CRY_ASSERT( eMisc == pbi->m_type );
					blm.SetOnePlayerMessage(prevIdx, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, NULL, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
					break;
				}
			}
		}

		CRY_ASSERT(numberBeingDisplayed<=m_messagesInQueue);
		CRY_ASSERT( (m_messagesInQueue>0) || (m_nextMessageToDisplay<0 &&  m_messagesInQueue==0) );
		const int8 numberWaitingInQueue = m_messagesInQueue-numberBeingDisplayed;

		int newMessageIdxToDisplay = -1;
		if( numberWaitingInQueue>0 )
		{// have something to show.
			CRY_ASSERT( m_nextMessageToDisplay>=0 );

			// Draw the queued one now.
			newMessageIdxToDisplay = m_nextMessageToDisplay;

			// Get the Idx anf queue for draw of the next one in the list.
			m_nextMessageToDisplay = (newMessageIdxToDisplay+1)<HUD_BL_MAX_QUEUE_SIZE ? newMessageIdxToDisplay+1 : 0;
			
			if( m_nextMessageToDisplay == m_queueFirstFreeIdx )
			{// we are about to draw the last queued, non-drawn log. There is no log after this one!
				m_nextMessageToDisplay = -1;
			}
		}
		else
		{// no messages left in queue to display
			m_nextMessageToDisplay = -1;
		}

		CHUD_BattleLogMessage& blm = m_flashElements[4-1];
		if( newMessageIdxToDisplay>=0 )
		{
			numberBeingDisplayed++;
			blm.SetVisible(true);
			const SBattleLogInfo* pbi= m_battleLogQueue[newMessageIdxToDisplay];
			switch( pbi->m_type )
			{
			case eTwoPlayerMessage :
				blm.SetTwoPlayerMessage(newMessageIdxToDisplay, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, pbi->m_p2EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p2Friendly), pbi->m_p2Name, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
				break;
			case eSinglePlayerMessage :
				blm.SetOnePlayerMessage(newMessageIdxToDisplay, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, NULL, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
				break;
			default : //case eMisc :
				CRY_ASSERT( eMisc == pbi->m_type );
				blm.SetOnePlayerMessage(newMessageIdxToDisplay, pbi->m_p1EntityId, static_cast<CHUDUtils::EFriendState>(pbi->m_p1Friendly), pbi->m_p1Name, NULL, static_cast<EBL_IconFrames>(pbi->m_iconToUse), pbi->m_murderWeapon );
				break;
			}
		}
		else
		{
			blm.SetVisible(false);
			blm.SetQueueIdx(-1);
		}

		if (numberBeingDisplayed == 0)
		{
			SetState(eBLS_AnimOut);	
		}

		m_numberBeingDisplayed = numberBeingDisplayed;
		CRY_ASSERT(numberBeingDisplayed<=m_messagesInQueue);
	}
}

void CHUD_BattleLog::Draw(void)
{
	m_pAsset->Draw();

	HUDBATTLELOGWATCH( "HUDBL: NextToDraw=%d, Queued=%d, BeingDraw=%d, Frame=%d", m_nextMessageToDisplay, m_messagesInQueue, m_numberBeingDisplayed, m_curFrame );
}

void CHUD_BattleLog::OnHUDEvent(const SHUDEvent& event)
{
	switch( event.eventType )
	{
	case eHUDEvent_OnUpdate :
		{
			// Always update the Battle-log.
			const float frameTime = event.eventFloatData;
			AlwaysUpdate(frameTime);
		}
		break;
	case eHUDEvent_OnEnterGame_RemotePlayer :
		{
			const EntityId playerId = static_cast<EntityId>(event.GetData(0).GetInt());
			if (g_pGame->GetHostMigrationState() == CGame::eHMS_NotMigrating)
			{
				NewJoinMessage( playerId );
			}
		}
		break;
	case eHUDEvent_OnLobbyRemove_RemotePlayer :	// Use lobby leave event instead of entity one so name can be looked up.
		{
			const EntityId playerId = static_cast<EntityId>(event.GetData(0).GetInt());
			if (g_pGame->GetGameRules()->IsRealActor(playerId))
			{
				NewLeaveMessage( playerId );
			}
		}
		break;
	case eHUDEvent_OnGenericBattleLogMessage:
		{
			const EntityId playerId = static_cast<EntityId>(event.GetData(0).GetInt());
			const char *inMessage = static_cast<const char *>(event.GetData(1).GetPtr());

			CHUDUtils::EFriendState friendlyState = CHUDUtils::GetFriendlyState(playerId);
			NewGenericLogMessage( inMessage, playerId, friendlyState );
		}
		break;
	case eHUDEvent_OnNewBattleLogMessage :
		{
			SBattleLogMessageInfo info;

			const HitInfo *pHitInfo = static_cast<const HitInfo*>(event.GetData(0).GetPtr());
			CRY_ASSERT(pHitInfo);
			info.hitInfo = pHitInfo;
			info.targetId = static_cast<EntityId>(event.GetData(1).GetInt());
			info.weaponClassName = static_cast<const char*>(event.GetData(2).GetPtr());

			info.hitType = pHitInfo->type;
			info.shooterId = pHitInfo->shooterId;
			info.projectileClassId = pHitInfo->projectileClassId; 
			info.shooterWeaponId = pHitInfo->weaponId; 
			NewBattleLogMessage(info);
		}
		break;
	case eHUDEvent_OnNewGameStateMessage :
		{
			const EntityId playerId = static_cast<EntityId>(event.GetData(0).GetInt());
			const CHUDUtils::EFriendState isFriendly = event.GetData(1).GetBool() ? CHUDUtils::eFS_Friendly : CHUDUtils::eFS_Enemy;
			const char *pMessage = static_cast<const char*>(event.GetData(2).GetPtr());
			EBL_IconFrames icon = static_cast<EBL_IconFrames>(event.GetData(3).GetInt());
			NewGameStateMessage(playerId, isFriendly, pMessage, icon);
		}
		break;
	case eHUDEvent_OnPlayerPromotion :
		{
			const EntityId playerId = static_cast<EntityId>(event.GetData(0).GetInt());
			const int newRank = event.GetData(1).GetInt();
			const char* rankName = CPlayerProgression::GetInstance()->GetRankName(newRank, false);
			NewPromotedMessage( playerId, newRank, rankName );
		}
		break;
	case eHUDEvent_OnChatMessage :
		{
			CRY_ASSERT_MESSAGE(0, "[tlh] DEPRECATED - this should be handled by the ChatLog HUD object now");
		}
		break;
	default :
		{
			CRY_ASSERT_MESSAGE(0, string().Format("Unhandled event type %d", event.eventType).c_str());
		}
		break;
	}
}

#if ENABLE_HUD_EXTRA_DEBUG
/*static*/ void CHUD_BattleLog::CmdTestBattleLog(IConsoleCmdArgs* pCmdArgs)
{
	CHUD_BattleLog* pInst = (CHUD_BattleLog*)g_pGame->GetHUD()->GetObjectManager()->FindObjectByName("BattleLog");
	assert(pInst);
	if(!pInst)
	{
		CryLog("CmdTestBattleLog failed to find 'BattleLog' HUD Object");
		return;
	}

	const char* PLAYERNAME_A = "PlayerA";
	const char* PLAYERNAME_B = "PlayerB";

	const char* pArg1 = pCmdArgs->GetArg(1);
	const char* pArg2 = pCmdArgs->GetArg(2);
	const char* pArg3 = pCmdArgs->GetArg(3);
	const char* pArg4 = pCmdArgs->GetArg(4);

	const int arg1 = pArg1 ? atoi(pArg1) : 0;
	const int arg2 = pArg2 ? atoi(pArg2) : 0;
	const int arg3 = pArg3 ? atoi(pArg3) : 0;

	string tempStr;

	// The first arg decides what to show, [NULL] or 0 to show them all. If a specific num is passed then it will show that type, optional params can be used for a specific message.
	// 0 - All
	// 1 - Specific [is2Player] [iconType] [weaponClass]
	// 2 - Join/Leave [isJoinOrLeave] [friendState]
	// 3 - Promotion [isJoinOrLeave] [friendState]

	// 9 - Old version using inworld actors

	if ((arg1 == 0) || (arg1 == 1))
	{
		SBattleLogMessageInfo dudInfo; // Not used but needs passing through
		SBattleLogInfo newBattleLogMessage;

		if (pArg2) // Custom single - Params are: [is2Player] [iconType] [weaponClass]
		{
			CryLog("hud_battlelog_test %d : Custom single - Params are: [is2Player] [iconType] [weaponClass]", arg1);

			const bool bTwoPlayer = (arg2!=0);
			IEntityClass* pEntityClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass(pArg4 ? pArg4 : "SCAR");

			if (bTwoPlayer)
			{
				newBattleLogMessage.SetTwoPlayerMsg(0, PLAYERNAME_A, CHUDUtils::eFS_Friendly, 0, PLAYERNAME_B, CHUDUtils::eFS_Enemy, (pArg3 ? (EBL_IconFrames)arg3 : eBLIF_Weapon), pEntityClass);
			}
			else
			{
				newBattleLogMessage.SetSinglePlayerMsg(0, PLAYERNAME_A, CHUDUtils::eFS_LocalPlayer, (pArg3 ? (EBL_IconFrames)arg3 : eBLIF_FallDeath), NULL);
			}
			pInst->NewBattleLogMessage(dudInfo, &newBattleLogMessage);
		}
		else // Show ALL
		{
			IEntityClass* pScarClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("SCAR");

			// Local killed enemy
			newBattleLogMessage.SetTwoPlayerMsg(0, PLAYERNAME_A, CHUDUtils::eFS_LocalPlayer, 0, PLAYERNAME_B, CHUDUtils::eFS_Enemy, eBLIF_Weapon, pScarClass);
			pInst->NewBattleLogMessage(dudInfo, &newBattleLogMessage);

			// Enemy killed teammate
			newBattleLogMessage.SetTwoPlayerMsg(0, PLAYERNAME_A, CHUDUtils::eFS_Enemy, 0, PLAYERNAME_B, CHUDUtils::eFS_Friendly, eBLIF_Weapon, pScarClass);
			pInst->NewBattleLogMessage(dudInfo, &newBattleLogMessage);

			// Squaddie killed enemy
			newBattleLogMessage.SetTwoPlayerMsg(0, PLAYERNAME_A, CHUDUtils::eFS_Squaddie, 0, PLAYERNAME_B, CHUDUtils::eFS_Enemy, eBLIF_Weapon, pScarClass);
			pInst->NewBattleLogMessage(dudInfo, &newBattleLogMessage);

			// Local Fall Suicide
			newBattleLogMessage.SetSinglePlayerMsg(0, PLAYERNAME_A, CHUDUtils::eFS_LocalPlayer, eBLIF_FallDeath, NULL);
			pInst->NewBattleLogMessage(dudInfo, &newBattleLogMessage);
		}
	}

	if ((arg1 == 0) || (arg1 == 2))
	{
		if (pArg2) // Custom join/leave - Params are: [isJoinOrLeave] [friendState]
		{
			CryLog("hud_battlelog_test %d : Custom join/leave - Params are: [isJoinOrLeave] [friendState]", arg1);

			const bool bJoinLeave = (arg2!=0);
			CHUDUtils::EFriendState friendState = pArg3 ? (CHUDUtils::EFriendState)arg3 : CHUDUtils::eFS_Friendly;
			tempStr = CHUDUtils::LocalizeString( bJoinLeave ? "@ui_battlelog_player_join" : "@ui_battlelog_player_leave", PLAYERNAME_A );
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, friendState );
		}
		else // Show ALL
		{
			// Join
			tempStr = CHUDUtils::LocalizeString( "@ui_battlelog_player_join", PLAYERNAME_A );
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, CHUDUtils::eFS_Enemy );
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, CHUDUtils::eFS_Squaddie );

			// Leave
			tempStr = CHUDUtils::LocalizeString( "@ui_battlelog_player_leave", PLAYERNAME_A );
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, CHUDUtils::eFS_Friendly );
		}
	}

	if ((arg1 == 0) || (arg1 == 3))
	{
		const int newRank = (pArg2 ? arg2 : 13);
		const char* rankName = CPlayerProgression::GetInstance()->GetRankName(newRank, false);
		string rankStr = CryStringUtils::toString(newRank);
		wstring rankStrW;
		rankStrW = CHUDUtils::LocalizeStringW( "@ui_battlelog_rank", rankStr.c_str(), rankName );

		wstring playerNameW;
		StrToWstr(PLAYERNAME_A, playerNameW);

		ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
		wstring promotionMessageW;
		pLocMgr->LocalizeString("@ui_battlelog_promotion_message", promotionMessageW);
		wstring messageW;
		pLocMgr->FormatStringMessage( messageW, promotionMessageW, playerNameW, rankStrW);
		CryStringUtils::WStrToUTF8(messageW, tempStr);

		if (pArg2) // Custom rank up - Params are: [rank] [friendState]
		{
			CryLog("hud_battlelog_test %d : Custom rank up - Params are: [rank] [friendState]", arg1);

			CHUDUtils::EFriendState friendState = pArg3 ? (CHUDUtils::EFriendState)arg3 : CHUDUtils::eFS_Friendly;
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, friendState );
		}
		else // Show ALL
		{
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, CHUDUtils::eFS_Enemy );
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, CHUDUtils::eFS_LocalPlayer );
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, CHUDUtils::eFS_Friendly );
			pInst->NewGenericLogMessage( tempStr.c_str(), 0, CHUDUtils::eFS_Squaddie );
		}
	}

	if (arg1 == 9)	// Old version which sends the HUD Events
	{
		SBattleLogMessageInfo info;
		info.shooterId = g_pGame->GetIGameFramework()->GetClientActorId();
		info.targetId = info.shooterId;

		const EntityId localPlayerId = g_pGame->GetIGameFramework()->GetClientActorId();
		IActor* pLocalPlayerActor = g_pGame->GetIGameFramework()->GetClientActor();

		const char* weaponClass = "|UKNOWNWEAPONCLASS|";
		if(pLocalPlayerActor)
		{
			if(IItem* pItem = pLocalPlayerActor->GetCurrentItem())
			{
				if(IEntity* pEnt = pItem->GetEntity())
				{
					if(IEntityClass* pEntClass = pEnt->GetClass())
					{
						weaponClass = pEntClass->GetName();
					}
				}
			}
		}

		EntityId playerAid = localPlayerId;
		EntityId playerBId = localPlayerId;

		IActorIteratorPtr pIter = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->CreateActorIterator();
		IActor *pActor = NULL;
		while( (pActor = pIter->Next()) )
		{
			if( pActor->GetEntityId() != localPlayerId )
			{
				if( playerAid == localPlayerId )
				{
					playerAid = pActor->GetEntityId();
					if(IItem* pItem = pActor->GetCurrentItem())
					{
						if(IEntity* pEnt = pItem->GetEntity())
						{
							if(IEntityClass* pEntClass = pEnt->GetClass())
							{
								weaponClass = pEntClass->GetName();
							}
						}
					}
				}
				else if(playerBId == localPlayerId )
				{
					playerBId = pActor->GetEntityId();
				}
				else
				{
					break;
				}
			}
		}

		if (pCmdArgs->GetArgCount() > 1)
		{
			const int numArgs = pCmdArgs->GetArgCount();
			for (int i = 1; i < numArgs; ++ i)
			{
				HitInfo tempHitInfo;
				tempHitInfo.shooterId = playerAid;
				tempHitInfo.targetId = playerBId;
				tempHitInfo.type = atoi(pCmdArgs->GetArg(i));
				SHUDEvent battleLogEvent(eHUDEvent_OnNewBattleLogMessage);
				battleLogEvent.AddData(&tempHitInfo);
				battleLogEvent.AddData( static_cast<int>(playerBId) );
				battleLogEvent.AddData( weaponClass );
				CHUDEventDispatcher::CallEvent(battleLogEvent);
			}
		}
		else
		{
			const int hitType = cry_rand32() % 32;

			HitInfo tempHitInfo;
			tempHitInfo.shooterId = playerAid;
			tempHitInfo.targetId = playerBId;
			tempHitInfo.type = hitType;
			SHUDEvent battleLogEvent(eHUDEvent_OnNewBattleLogMessage);
			battleLogEvent.AddData(&tempHitInfo);
			battleLogEvent.AddData( static_cast<int>(playerBId) );
			battleLogEvent.AddData( weaponClass );

			CHUDEventDispatcher::CallEvent(battleLogEvent);
		}
	}
}
#endif // ENABLE_HUD_EXTRA_DEBUG
