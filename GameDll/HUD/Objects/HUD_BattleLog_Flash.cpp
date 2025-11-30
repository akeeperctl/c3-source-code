#include "StdAfx.h"

#include "HUD_BattleLog_Flash.h"

#include "HUD/HUD.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUDUtils.h"
#include "HUD/IHUDAsset.h"
#include "HUD/HUDCVars.h"
#include "Utility/CryDebugLog.h"

#define HUD_BL_FRIENDLY_COLOUR "0x00FF00"
#define HUD_BL_ENEMY_COLOUR "0xFF0000"
#define HUD_BL_PLAYER_COLOUR "0xFF00FF"
#define HUD_BL_SQUADDIE_COLOUR "0xFF0000"


inline void SetTextOnArray( IFlashVariableObject* pvos[HUD_BL_NUMBER_NAME_STRINGS], const char* string, const char* colour )
{
	CryFixedStringT<8> textColorStr;
	textColorStr.Format("0x%s", colour);
	for( int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++ )
	{
		pvos[i]->SetText( string );
		pvos[i]->SetMember("textColor", textColorStr.c_str());
	}
}


CFlash_TwoPlayerMessage::CFlash_TwoPlayerMessage()
: m_pAsset(NULL)
, m_voPlayerA_TextCont(NULL)
, m_voPlayerB_TextCont(NULL)
, m_voIcons(NULL)
, m_voWeapons(NULL)
, m_voRoot(NULL)
{
	for( int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++ )
	{
		m_voPlayerA_Text[i]    = NULL;
		m_voPlayerB_Text[i]    = NULL;
	}
}

void CFlash_TwoPlayerMessage::Init( IHUDAsset* pAsset, const int idx, IFlashVariableObject* voParent ) // <<-- should be pointer to "BattleLog.MessageX.PlayerVsPlayer"
{
	m_pAsset=pAsset;
	m_voRoot = voParent;

	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerVsPlayer.PlayerAName", idx ).c_str(), m_voPlayerA_TextCont );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerVsPlayer.PlayerBName", idx ).c_str(), m_voPlayerB_TextCont );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerVsPlayer.Icons", idx ).c_str(), m_voIcons );
	m_voIcons->SetMember( "UseBattleBoardVariant", 1 );
	m_voIcons->GotoAndStop(eBLIF_Weapon);

	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerVsPlayer.Icons.WeaponIcon", idx ).c_str(), m_voWeapons );

	for( int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++ )
	{
		HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerVsPlayer.PlayerAName.Text%d", idx, (i+1) ).c_str(), m_voPlayerA_Text[i] );
		HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerVsPlayer.PlayerBName.Text%d", idx, (i+1) ).c_str(), m_voPlayerB_Text[i] );
	}
}

void CFlash_TwoPlayerMessage::PreDelete( void )
{
 	HUD_FLASHOBJ_SAFERELEASE(m_voPlayerA_TextCont );
 	HUD_FLASHOBJ_SAFERELEASE(m_voPlayerB_TextCont);
 	HUD_FLASHOBJ_SAFERELEASE(m_voIcons);
	HUD_FLASHOBJ_SAFERELEASE(m_voWeapons);

	for( int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++ )
	{
	 	HUD_FLASHOBJ_SAFERELEASE( m_voPlayerA_Text[i] );
	 	HUD_FLASHOBJ_SAFERELEASE( m_voPlayerB_Text[i] );
	}
}

IFlashVariableObject** CFlash_TwoPlayerMessage::SetPlayer( IFlashVariableObject** text, const CHUDUtils::EFriendState isFriendly, const char* playerName )
{
	SetTextOnArray( text, playerName, CHUDUtils::GetFriendlyStateColour(isFriendly) );
	return text;
}

IFlashVariableObject** CFlash_TwoPlayerMessage::SetPlayerA( const CHUDUtils::EFriendState isFriendly, const char* playerName )
{
	return SetPlayer( m_voPlayerA_Text, isFriendly, playerName );
}

IFlashVariableObject** CFlash_TwoPlayerMessage::SetPlayerB( const CHUDUtils::EFriendState isFriendly, const char* playerName )
{
	return SetPlayer( m_voPlayerB_Text, isFriendly, playerName );
}

void CFlash_TwoPlayerMessage::SetIcon( const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon )
{
	CRY_DEBUG_LOG(jim, "CFlash_TwoPlayerMessage::SetIcon() iconToUse=%d", iconToUse);

	// nb. the original structure of this file had us moving between frames.. this seemed to break as the invokable 
	// movieclip only existed in one frame and no matter what you tried to do it wouldn't show you the weapons
	// following a melee which had changed its frame
	// all icons added to weapons so no frame changing is required.
	if (iconToUse > eBLIF_Weapon)
	{
		m_voIcons->SetVisible(true);
		m_voIcons->GotoAndStop(eBLIF_Weapon);
		m_pAsset->Update(0.f);	// ensure we're on the right frame before we try using the weapons update method - didn't help :(
	
		switch (iconToUse)
		{
			case eBLIF_AlienGunship:
				m_voIcons->SetMember("WeaponIconClass", "Gunship");
				break;
			case eBLIF_MeleeInWeaponsFlash:
				m_voIcons->SetMember("WeaponIconClass", "Melee");
				break;
			case eBLIF_Stamp:
				m_voIcons->SetMember("WeaponIconClass", "Stamp");
				break;
			case eBLIF_FragGrenade:
				m_voIcons->SetMember("WeaponIconClass", "FragGrenades");
				break;
			case eBLIF_SmokeGrenade:
				m_voIcons->SetMember("WeaponIconClass", "SmokeGrenades");
				break;
			case eBLIF_FlashGrenade:
				m_voIcons->SetMember("WeaponIconClass", "FlashBangGrenades");
				break;
			case eBLIF_HeadShot:
				m_voIcons->SetMember("WeaponIconClass", "Headshot");
				break;
			case eBLIF_ExplodingBarrel:
				m_voIcons->SetMember("WeaponIconClass", "ExplodingBarrel");
				break;
			case eBLIF_MicrowaveBeam:
				m_voIcons->SetMember("WeaponIconClass", "MicrowaveBeam");
				break;
			case eBLIF_StealthKill:
				m_voIcons->SetMember("WeaponIconClass", "StealthKill");
				break;
			case eBLIF_SuicideInWeaponsFlash:
				m_voIcons->SetMember("WeaponIconClass", "Suicide");
				break;
			case eBLIF_C4:
				m_voIcons->SetMember("WeaponIconClass", "C4");
				break;
			case eBLIF_ShotgunAttachment:
				m_voIcons->SetMember("WeaponIconClass", "LightShotgun");
				break;
			case eBLIF_GaussAttachment:
				m_voIcons->SetMember("WeaponIconClass", "GaussAttachment");
				break;
			case eBLIF_GrenadeAttachment:
				m_voIcons->SetMember("WeaponIconClass", "GrenadeLauncher");
				break;
			case eBLIF_PhysicsImpact:
				m_voIcons->SetMember("WeaponIconClass", "CarDeath");	
				break;
			case eBLIF_PingerPing:
				m_voIcons->SetMember("WeaponIconClass", "PingerMP_Ping");
				break;
			case eBLIF_Swarmer:
				m_voIcons->SetMember("WeaponIconClass", "swarmer");
				break;
			case eBLIF_JAW:
				m_voIcons->SetMember("WeaponIconClass", "JAW");
				break;
			default:
				CRY_ASSERT_MESSAGE(0, string().Format("DogTagFlash SetIcon() Unhandled iconToUse=%d", iconToUse).c_str());
				CryLogAlways("DogTagFlash SetIcon() Unhandled iconToUse=%d", iconToUse);
				break;
		}

		m_voWeapons->Invoke0("Update");
	}
	else
	{
		if( iconToUse == eBLIF_NoIcon || !pMurderWeapon )
		{
			m_voIcons->SetVisible(false);
		}
		else if( pMurderWeapon && iconToUse == eBLIF_Weapon )
		{
			m_voIcons->SetVisible(true);
			m_voIcons->GotoAndStop(iconToUse);
			m_pAsset->Update(0.f);	// ensure we're on the right frame before we try using the weapons update method - didn't help :(
			m_voIcons->SetMember("WeaponIconClass", pMurderWeapon->GetName());
			m_voWeapons->Invoke0("Update");
		}
		else
		{
			m_voIcons->SetVisible(true);
			m_voIcons->GotoAndStop(iconToUse);
		}
	}
}

void CFlash_TwoPlayerMessage::SetData( const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const EntityId entityIdB, const CHUDUtils::EFriendState isBFriendly, const char* playerBName, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon )
{
	CHUDUtils::EFriendState friendlyStateA = isAFriendly;
	CHUDUtils::EFriendState friendlyStateB = isBFriendly;
	if( isAFriendly == CHUDUtils::eFS_Unknown || isBFriendly == CHUDUtils::eFS_Unknown )
	{
		friendlyStateA = CHUDUtils::GetFriendlyState(entityIdA);
		friendlyStateB = CHUDUtils::GetFriendlyState(entityIdB);
	}

	IFlashVariableObject** voPlayerA = SetPlayerA( isAFriendly, playerAName );
	IFlashVariableObject** voPlayerB = SetPlayerB( isBFriendly, playerBName );
	SetIcon( iconToUse, pMurderWeapon );

#if ENABLE_HUD_EXTRA_DEBUG
	if( g_pGame->GetHUD()->GetCVars()->hud_battlelog_debug )
	{
		CryLog( "HUDBL : rendering 2PM : P1: %s : %d : %s. P2: %s : %d : %s", ( isAFriendly==CHUDUtils::eFS_Friendly ? "F" : ( isAFriendly==CHUDUtils::eFS_Enemy ? "U" : "E" ) ), entityIdB, playerBName, ( isBFriendly==CHUDUtils::eFS_Friendly ? "F" : ( isBFriendly==CHUDUtils::eFS_Enemy ? "U" : "E" ) ), entityIdB, playerBName );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	CHUDUtils::SetLeftAligned( voPlayerA, m_voPlayerA_TextCont, m_voIcons, voPlayerB, m_voPlayerB_TextCont );
}

//-----------------------------------
//-----------------------------------

CFlash_OnePlayerMessage::CFlash_OnePlayerMessage()
: m_pAsset(NULL)
, m_voPlayerA_TextCont(NULL)
, m_voIcons(NULL)
, m_voWeapons(NULL)
, m_voRoot(NULL)
, m_voEventTextCont(NULL)
{
	for( int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++ )
	{
		m_voEventText_Text[i] = NULL;
		m_voPlayerA_Text[i] = NULL;
	}
}

void CFlash_OnePlayerMessage::Init( IHUDAsset* pAsset, const int idx, IFlashVariableObject* voParent ) // <<-- should be BattleLog.MessageX.PlayerOnly
{
	m_pAsset = pAsset;
	m_voRoot = voParent;
	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerOnly.PlayerName", idx ).c_str(), m_voPlayerA_TextCont );
	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerOnly.Icons", idx ).c_str(), m_voIcons );
	m_voIcons->SetMember( "UseBattleBoardVariant", 1 );
	m_voIcons->GotoAndStop(eBLIF_Weapon);

	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerOnly.Icons.WeaponIcon", idx ).c_str(), m_voWeapons );

	HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerOnly.Event", idx ).c_str(), m_voEventTextCont );

	for( int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++ )
	{
		HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerOnly.Event.Text%d", idx, (i+1) ).c_str(), m_voEventText_Text[i] );
		HUD_FLASHVAROBJ_REG( pAsset, string().Format( "BattleLog.BattleLog.Message%d.PlayerOnly.PlayerName.Text%d", idx, (i+1) ).c_str(), m_voPlayerA_Text[i] );
	}

	m_voEventTextCont->SetVisible(false);
}

void CFlash_OnePlayerMessage::PreDelete( void )
{
 	HUD_FLASHOBJ_SAFERELEASE( m_voPlayerA_TextCont );
 	HUD_FLASHOBJ_SAFERELEASE( m_voIcons );
	HUD_FLASHOBJ_SAFERELEASE( m_voWeapons );
	HUD_FLASHOBJ_SAFERELEASE( m_voEventTextCont );

	for( int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++ )
	{
		HUD_FLASHOBJ_SAFERELEASE( m_voEventText_Text[i] );
		HUD_FLASHOBJ_SAFERELEASE( m_voPlayerA_Text[i] );
	}
}

IFlashVariableObject** CFlash_OnePlayerMessage::SetPlayer( IFlashVariableObject** text, const CHUDUtils::EFriendState isFriendly, const char* playerName )
{
	SetTextOnArray( text, playerName, CHUDUtils::GetFriendlyStateColour(isFriendly) );
	return text;
}

IFlashVariableObject** CFlash_OnePlayerMessage::SetPlayerA( const CHUDUtils::EFriendState isFriendly, const char* playerName, const char* message )
{
	string smessage;
	smessage.Format("%s%s", playerName, (message ? string().Format(" : %s", message).c_str() : "") );
	return SetPlayer( m_voPlayerA_Text, isFriendly, smessage.c_str() );
}

void CFlash_OnePlayerMessage::SetIcon( const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon )
{
	if (iconToUse > eBLIF_Weapon)
	{
		m_voIcons->SetVisible(true);
		m_voIcons->GotoAndStop(eBLIF_Weapon);

		switch(iconToUse)
		{
			case eBLIF_FireDamage:
				m_voIcons->SetMember("WeaponIconClass", "FireDeath");
				break;
			case eBLIF_CrashSiteLanding:
				m_voIcons->SetMember("WeaponIconClass", "CrashSiteDeath");
				break;
			case eBLIF_FallDeath:
				m_voIcons->SetMember("WeaponIconClass", "FallingDeath");
				break;
			case eBLIF_PhysicsImpact:
				m_voIcons->SetMember("WeaponIconClass", "CarDeath");	
				break;
			case eBLIF_SuicideInWeaponsFlash:
				m_voIcons->SetMember("WeaponIconClass", "Suicide");
				break;
			case eBLIF_Relay:
				m_voIcons->SetMember("WeaponIconClass", "Relay");
				break;
			case eBLIF_Tick:
				m_voIcons->SetMember("WeaponIconClass", "TickExtracted");
				break;
			case eBLIF_PingerPing:
				m_voIcons->SetMember("WeaponIconClass", "PingerMP_Ping");
				break;
		}

		m_voWeapons->Invoke0("Update");
	}
	else
	{
		if( (iconToUse != eBLIF_Suicide) && (iconToUse == eBLIF_NoIcon || !pMurderWeapon) )
		{
			m_voIcons->SetVisible(false);
		}
		else if( pMurderWeapon && iconToUse == eBLIF_Weapon )
		{
			m_voIcons->SetVisible(true);
			m_voIcons->GotoAndStop(iconToUse);
			m_voIcons->SetMember("WeaponIconClass", pMurderWeapon->GetName());
			m_voWeapons->Invoke0("Update");
		}
		else
		{
			m_voIcons->SetVisible(true);
			m_voIcons->GotoAndStop(iconToUse);
		}
	}
}

void CFlash_OnePlayerMessage::SetData( const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const char* message, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon )
{
	CHUDUtils::EFriendState friendlyState = isAFriendly;
	if( isAFriendly == CHUDUtils::eFS_Unknown )
	{
		friendlyState = CHUDUtils::GetFriendlyState(entityIdA);
	}

	IFlashVariableObject** textInUse = SetPlayerA( friendlyState, playerAName, message );
	SetIcon( iconToUse, pMurderWeapon );

#if ENABLE_HUD_EXTRA_DEBUG
	if( g_pGame->GetHUD()->GetCVars()->hud_battlelog_debug )
	{
		CryLog( "HUDBL : rendering 1PM : %s : %d : %s : %s", ( isAFriendly==CHUDUtils::eFS_Friendly ? "F" : ( isAFriendly==CHUDUtils::eFS_Enemy ? "U" : "E" ) ), entityIdA, playerAName, message );
	}
#endif // ENABLE_HUD_EXTRA_DEBUG

	CHUDUtils::SetLeftAligned( textInUse, m_voPlayerA_TextCont, m_voIcons, NULL, NULL );
}

//-----------------------------------
//-----------------------------------

CHUD_BattleLogMessage::CHUD_BattleLogMessage()
:m_voRoot(NULL)
, m_beingUsed(false)
, m_queueIdx(-1)
, m_voOnePlayer(NULL)
, m_voTwoPlayer(NULL)
{
	// ...
}

void CHUD_BattleLogMessage::Init( IHUDAsset* pAsset, const int idx, const char* rootPath ) // <<-- should be "BattleLog.MessageX"
{
	HUD_FLASHVAROBJ_REG( pAsset, rootPath, m_voRoot );
	const string playerOnly = string().Format( "BattleLog.BattleLog.Message%d.PlayerOnly", idx );
	const string playerVsPlayer = string().Format( "BattleLog.BattleLog.Message%d.PlayerVsPlayer", idx );
	HUD_FLASHVAROBJ_REG( pAsset, playerOnly.c_str(), m_voOnePlayer ); 
	HUD_FLASHVAROBJ_REG( pAsset, playerVsPlayer.c_str(), m_voTwoPlayer );
	m_onePlayerMsg.Init( pAsset, idx, m_voOnePlayer );
	m_twoPlayerMsg.Init( pAsset, idx, m_voTwoPlayer );
}

void CHUD_BattleLogMessage::PreDelete( void )
{
	m_onePlayerMsg.PreDelete();
	m_twoPlayerMsg.PreDelete();
	HUD_FLASHOBJ_SAFERELEASE( m_voOnePlayer );
	HUD_FLASHOBJ_SAFERELEASE( m_voTwoPlayer );
	HUD_FLASHOBJ_SAFERELEASE( m_voRoot );
}

void CHUD_BattleLogMessage::SetOnePlayerSuicide( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName )
{
	m_queueIdx = queueIdx;

	m_twoPlayerMsg.SetVisible(false);

	m_onePlayerMsg.SetVisible(true);
	m_onePlayerMsg.SetData( entityIdA, isAFriendly, playerAName, NULL, eBLIF_Suicide, NULL );
}

void CHUD_BattleLogMessage::SetOnePlayerMessage( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const char* message, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon )
{
	m_queueIdx = queueIdx;

	m_twoPlayerMsg.SetVisible(false);

	m_onePlayerMsg.SetVisible(true);
	m_onePlayerMsg.SetData( entityIdA, isAFriendly, playerAName, message, iconToUse, pMurderWeapon );
}

void CHUD_BattleLogMessage::SetTwoPlayerMessage( const int8 queueIdx, const EntityId entityIdA, const CHUDUtils::EFriendState isAFriendly, const char* playerAName, const EntityId entityIdB, const CHUDUtils::EFriendState isBFriendly, const char* playerBName, const EBL_IconFrames iconToUse, const IEntityClass* pMurderWeapon )
{
	m_queueIdx = queueIdx;

	m_onePlayerMsg.SetVisible(false);

	m_twoPlayerMsg.SetVisible(true);
	m_twoPlayerMsg.SetData( entityIdA, isAFriendly, playerAName, entityIdB, isBFriendly, playerBName, iconToUse, pMurderWeapon );
}

void CHUD_BattleLogMessage::SetVisible( const bool show )
{
	m_voRoot->SetVisible( show );
}
