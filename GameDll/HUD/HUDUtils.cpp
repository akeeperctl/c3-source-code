#include "StdAfx.h"
#include "HUD/HUDUtils.h"
#include "HUD/HUDCVars.h"
#include "HUD/HUDDefines.h"
#include "HUD/HUD.h"
#include "HUD/IHUDAsset.h"
#include "HUD/ScreenLayoutManager.h"

#include "Utility/StringUtils.h"
#include "StringUtils.h"
#include "IFlashPlayer.h"

#include "GameRules.h"
#include "GameRulesModules/IGameRulesRoundsModule.h"

#include "Network/Lobby/GameLobby.h"
#include "Network/Squad/SquadManager.h"

#include "Player.h"
#include "PerkManager.h"

static const float MIN_ASPECT_RATIO = (16.0f / 9.0f);

namespace CHUDUtils
{
////////////////////////////////////////////////////////////////////////
static const ColorF s_hUDColor(0.6015625f, 0.83203125f, 0.71484375f, 1.0f);

static const char* g_subtitleCharacters[] =
{
	"PSYCHO",
	"RASCH",
	"PROPHET",
	"CLAIRE",
	"NAX",
	"ALIEN_WHISPERS",
	"HIVEMIND",
	"SUIT_VOICE",
};

static const size_t g_subtitleCharactersCount = (sizeof(g_subtitleCharacters) / sizeof(g_subtitleCharacters[0]) );

static const char* g_subtitleColors[] =
{
	"92D050", //PSYCHO
	"00B0F0", //RASCH
	"8F68AC", //PROPHET
	"FFCCFF", //CLAIRE
	"F79646", //NAX
	"FF0000", //ALIEN_WHISPERS
	"FF0000", //HIVEMIND
	"FFFF00", //SUIT_VOICE
};


const size_t GetNumSubtitleCharacters()
{
	return g_subtitleCharactersCount;
}

const char* GetSubtitleCharacter(const size_t index)
{
	assert(index>=0 && index<g_subtitleCharactersCount);
	return g_subtitleCharacters[index];
}

const char* GetSubtitleColor(const size_t index)
{
	assert(index>=0 && index<g_subtitleCharactersCount);
	return g_subtitleColors[index];
}



//////////////////////////////////////////////////////////////////////////
void LocalizeStringWWStr( wstring &out, const char *text, const wchar_t *arg1, const wchar_t *arg2, const wchar_t *arg3, const wchar_t *arg4)
{
#if ENABLE_HUD_EXTRA_DEBUG
	const int numberOfWs = g_pGame->GetHUD()->GetCVars()->hud_localize_ws_instead;
	if( numberOfWs>0 )
	{
		static int lastNumberOfWs=0;
		if( lastNumberOfWs!=numberOfWs )
		{
			for(int i=0; i<numberOfWs; i++)
			{
				out.append(L"W");
			}

			lastNumberOfWs = numberOfWs;
		}
		return;
	}
#endif

	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	wstring localizedString;
	if(text[0]=='@')
		pLocMgr->LocalizeString(text, localizedString);
	else
		StrToWstr(text,localizedString);


	wstring param1(arg1 ? arg1 : L"");
	wstring param2(arg2 ? arg2 : L"");
	wstring param3(arg3 ? arg3 : L"");
	wstring param4(arg4 ? arg4 : L"");


	out.resize(0);
	pLocMgr->FormatStringMessage(out, localizedString, param1.empty()?0:param1.c_str(), param2.empty()?0:param2.c_str(), param3.empty()?0:param3.c_str(), param4.empty()?0:param4.c_str());
}
//////////////////////////////////////////////////////////////////////////
void LocalizeStringW( wstring &out, const char *text, const char *arg1, const char *arg2, const char *arg3, const char *arg4)
{
	if(!text)
	{
		out = L"";
		return;
	}

	wstring param1, param2, param3, param4;
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	if(arg1)
	{
		if(arg1[0]=='@')
			pLocMgr->LocalizeString(arg1, param1);
		else
			StrToWstr(arg1,param1);
	}

	if(arg2)
	{
		if(arg2[0]=='@')
			pLocMgr->LocalizeString(arg2, param2);
		else
			StrToWstr(arg2,param2);
	}

	if(arg3)
	{
		if(arg3[0]=='@')
			pLocMgr->LocalizeString(arg3, param3);
		else
			StrToWstr(arg3,param3);
	}

	if(arg4)
	{
		if(arg4[0]=='@')
			pLocMgr->LocalizeString(arg4, param4);
		else
			StrToWstr(arg4,param4);
	}

	out.resize(0);
	LocalizeStringWWStr(out, text, param1.empty()?0:param1.c_str(), param2.empty()?0:param2.c_str(), param3.empty()?0:param3.c_str(), param4.empty()?0:param4.c_str());
}
//////////////////////////////////////////////////////////////////////////
void LocalizeStringWUTF8Params( wstring &out, const char *text, const char *arg1, const char *arg2, const char *arg3, const char *arg4)
{
	if(!text)
	{
		out = L"";
		return;
	}

	wstring param1, param2, param3, param4;
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	if(arg1)
	{
		if(arg1[0]=='@')
			pLocMgr->LocalizeString(arg1, param1);
		else
			param1 = CryStringUtils::UTF8ToWStr(arg1);
	}

	if(arg2)
	{
		if(arg2[0]=='@')
			pLocMgr->LocalizeString(arg2, param2);
		else
			param2 = CryStringUtils::UTF8ToWStr(arg2);
	}

	if(arg3)
	{
		if(arg3[0]=='@')
			pLocMgr->LocalizeString(arg3, param3);
		else
			param3 = CryStringUtils::UTF8ToWStr(arg3);
	}

	if(arg4)
	{
		if(arg4[0]=='@')
			pLocMgr->LocalizeString(arg4, param4);
		else
			param4 = CryStringUtils::UTF8ToWStr(arg4);
	}

	out.resize(0);
	LocalizeStringWWStr(out, text, param1.empty()?0:param1.c_str(), param2.empty()?0:param2.c_str(), param3.empty()?0:param3.c_str(), param4.empty()?0:param4.c_str());
}

//////////////////////////////////////////////////////////////////////////
const wchar_t * LocalizeStringW( const char *text, const char *arg1, const char *arg2, const char *arg3, const char *arg4 )
{
	ScopedSwitchToGlobalHeap globalHeap;
	static wstring formatted;
	LocalizeStringW( formatted, text, arg1, arg2, arg3, arg4 );

	return formatted.c_str();
}
//////////////////////////////////////////////////////////////////////////
const wchar_t * LocalizeStringWWStr( const char *text, const wchar_t *arg1, const wchar_t *arg2, const wchar_t *arg3, const wchar_t *arg4 )
{
	ScopedSwitchToGlobalHeap globalHeap;
	static wstring formatted;
	LocalizeStringWWStr( formatted, text, arg1, arg2, arg3, arg4 );

	return formatted.c_str();
}
//////////////////////////////////////////////////////////////////////////
const char * LocalizeString( const char *text, const char *arg1, const char *arg2, const char *arg3, const char *arg4 )
{
	wstring wcharstr;
	LocalizeStringW( wcharstr, text, arg1, arg2, arg3, arg4 );

	ScopedSwitchToGlobalHeap globalHeap;
	static string charstr;
	CryStringUtils::WStrToUTF8(wcharstr, charstr);

	return charstr.c_str();
}
const char * LocalizeStringUTF8Params(const char *text, const char *arg1, const char *arg2, const char *arg3, const char *arg4)
{
	wstring wcharstr;
	LocalizeStringWUTF8Params(wcharstr, text, arg1, arg2, arg3, arg4);

	ScopedSwitchToGlobalHeap globalHeap;
	static string charstr;
	CryStringUtils::WStrToUTF8(wcharstr, charstr);

	return charstr.c_str();
}
//////////////////////////////////////////////////////////////////////////
void LocalizeString( string &out, const char *text, const char *arg1, const char *arg2, const char *arg3, const char *arg4 )
{
	wstring wcharstr;
	LocalizeStringW( wcharstr, text, arg1, arg2, arg3, arg4 );

	out.resize(0);
	CryStringUtils::WStrToUTF8(wcharstr, out);
}
//////////////////////////////////////////////////////////////////////////
void LocalizeStringWn( wchar_t* dest, size_t bufferLength, const char *text, const char *arg1 /*= NULL*/, const char *arg2 /*= NULL*/, const char *arg3 /*= NULL*/, const char *arg4 /*= NULL*/ )
{
	cry_wstrncpy( dest, LocalizeStringW(text, arg1, arg2, arg3, arg4), bufferLength );
}
//////////////////////////////////////////////////////////////////////////
void LocalizeStringn( char* dest, size_t bufferLength, const char *text, const char *arg1 /*= NULL*/, const char *arg2 /*= NULL*/, const char *arg3 /*= NULL*/, const char *arg4 /*= NULL*/ )
{
	cry_strncpy( dest, LocalizeString(text, arg1, arg2, arg3, arg4), bufferLength );
}
//////////////////////////////////////////////////////////////////////////
const wchar_t* LocalizeNumberW(const int number)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	ScopedSwitchToGlobalHeap globalHeap;
	static wstring formatted;
	pLocMgr->LocalizeNumber(number, formatted);

	return formatted.c_str();

}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumberW(wstring& out, const int number)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
	pLocMgr->LocalizeNumber(number, out);
}
//////////////////////////////////////////////////////////////////////////
const char* LocalizeNumber(const int number)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	static wstring wcharstr;
	pLocMgr->LocalizeNumber(number, wcharstr);

	ScopedSwitchToGlobalHeap globalHeap;
	static string charstr;
	CryStringUtils::WStrToUTF8(wcharstr, charstr);

	return charstr.c_str();
}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumber(string& out, const int number)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	static wstring wcharstr;
	pLocMgr->LocalizeNumber(number, wcharstr);
	CryStringUtils::WStrToUTF8(wcharstr, out);
}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumberWn( wchar_t* dest, size_t bufferLength, const int number)
{
	cry_wstrncpy( dest, LocalizeNumberW(number), bufferLength);
}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumbern(char* dest, size_t bufferLength, const int number)
{
	cry_strncpy( dest, LocalizeNumber(number), bufferLength);
}
//////////////////////////////////////////////////////////////////////////
const wchar_t* LocalizeNumberW(const float number, int decimals)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	ScopedSwitchToGlobalHeap globalHeap;
	static wstring formatted;
	pLocMgr->LocalizeNumber(number, decimals, formatted);

	return formatted.c_str();

}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumberW(wstring& out, const float number, int decimals)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();
	pLocMgr->LocalizeNumber(number, decimals, out);
}
//////////////////////////////////////////////////////////////////////////
const char* LocalizeNumber(const float number, int decimals)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	static wstring wcharstr;
	pLocMgr->LocalizeNumber(number, decimals, wcharstr);

	ScopedSwitchToGlobalHeap globalHeap;
	static string charstr;
	CryStringUtils::WStrToUTF8(wcharstr, charstr);

	return charstr.c_str();
}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumber(string& out, const float number, int decimals)
{
	ILocalizationManager* pLocMgr = gEnv->pSystem->GetLocalizationManager();

	static wstring wcharstr;
	pLocMgr->LocalizeNumber(number, decimals, wcharstr);
	CryStringUtils::WStrToUTF8(wcharstr, out);
}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumberWn( wchar_t* dest, size_t bufferLength, const float number, int decimals)
{
	cry_wstrncpy( dest, LocalizeNumberW(number, decimals), bufferLength);
}
//////////////////////////////////////////////////////////////////////////
void LocalizeNumbern(char* dest, size_t bufferLength, const float number, int decimals)
{
	cry_strncpy( dest, LocalizeNumber(number, decimals), bufferLength);
}
//////////////////////////////////////////////////////////////////////////

void ConvertSecondsToTimerString( const int s, string* in_out_string, const TTimeStringFlags flags /*= eTSF_Default*/, const char* const hex_colour/*=NULL*/ )
{
	int hours=0, mins=0, secs=0;
	secs = s;
	hours = (int)floor(((float)secs)*(1/60.0f)*(1/60.0f));
	secs -= hours*60*60;
	mins = (int)floor(((float)secs)*(1/60.0f));
	secs -= mins*60;
	string& l_time = (*in_out_string);
	if (flags&eTSF_StripZeroElements)
	{
		if (hours > 0)
		{
			if(flags&eTSF_SingleDigitHours)
				l_time.Format( "%.1d:%.2d:%.2d", hours, mins, secs );
			else
				l_time.Format( "%.2d:%.2d:%.2d", hours, mins, secs );
		}
		else if (mins > 0 || (flags&eTSF_KeepMinutes) )
		{
			l_time.Format( "%.2d:%.2d", mins, secs );
		}
		else
		{
			l_time.Format( "%.2d", secs );
		}
	}
	else
	{
		if(flags&eTSF_SingleDigitHours)
			l_time.Format( "%.1d:%.2d:%.2d", hours, mins, secs );
		else
			l_time.Format( "%.2d:%.2d:%.2d", hours, mins, secs );
	}

	if (hex_colour)
	{
		string formatted_time;
		formatted_time.Format("<FONT color=\"%s\">%s</FONT>", hex_colour, l_time.c_str());
		l_time = formatted_time;
	}
	
	return;
}

SFlashShadowedString::SFlashShadowedString()
: m_strs(NULL)
, m_numStrs(0)
{
	//...
}

SFlashShadowedString::~SFlashShadowedString()
{
	assert( m_strs );

	const int numStrs = m_numStrs;
	for(int i=0; i<numStrs; i++)
	{
		assert(m_strs[i] == NULL);
	}
	SAFE_DELETE_ARRAY( m_strs );
	m_numStrs = 0;
}

void SFlashShadowedString::PreDelete( void )
{
	assert( m_strs );

	const int numStrs = m_numStrs;
	for(int i=0; i<numStrs; i++)
	{
		HUD_FLASHOBJ_SAFERELEASE( m_strs[i] );
	}
}

void SFlashShadowedString::Init( IHUDAsset* pAsset, const char* basePath, const int numberofStrings )
{
	m_numStrs = numberofStrings;

	assert(!m_strs);

	m_strs = new IFlashVariableObject*[numberofStrings];
	for(int i=0; i<numberofStrings; i++)
	{
		m_strs[i] = NULL;
		const int oneBasedIndex = i+1;
		HUD_FLASHVAROBJ_REG( pAsset, string().Format("%s%d", basePath, oneBasedIndex).c_str(), m_strs[i] );
	}
}

void SFlashShadowedString::SetText( const char* text )
{
	const int numStrs = m_numStrs;
	for(int i=0; i<numStrs; i++)
	{
		m_strs[i]->SetText( text );
	}
}

void SFlashShadowedString::SwapWith( SFlashShadowedString& in_fss )
{
	assert( in_fss.m_numStrs == m_numStrs );

	const int numStrs = m_numStrs;
	for(int i=0; i<numStrs; i++)
	{
		std::swap( m_strs[i], in_fss.m_strs[i] );
	}
}

// returns the width of the first string in the stack, 
// all strings should be a similar size.
const float SFlashShadowedString::GetWidth( void ) const
{
	assert( m_numStrs );
	return GetTextWidth( m_strs[0] );
}

////////////////////////////////////////////////////////////////////////

const char* GetFriendlyStateColour( EFriendState friendState )
{
	if (CHUDCVars* pHUDCvars = g_pGame->GetHUD()->GetCVars())
	{
		switch(friendState)
		{
		case eFS_Friendly:
			return pHUDCvars->hud_colour_friend->GetString();
		case eFS_Enemy:
			return pHUDCvars->hud_colour_enemy->GetString();
		case eFS_LocalPlayer:
			return pHUDCvars->hud_colour_localclient->GetString();
		case eFS_Squaddie:
			return pHUDCvars->hud_colour_squaddie->GetString();
		case eFS_Server:
			return pHUDCvars->hud_colour_localclient->GetString();
		};
	}

	return "FFFFFF";
}

const EFriendState GetFriendlyState( const EntityId entityId, CActor* pLocalActor )
{
	if( pLocalActor )
	{
		const EntityId localActorId = pLocalActor->GetEntityId();
		if (localActorId==entityId)
		{
			return eFS_LocalPlayer;
		}
		else
		{
			// Handle the dead-hunter-player-team-swap case.
			CGameRules* pGameRules = g_pGame->GetGameRules();
			if(IActor* pOtherActor = g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entityId))
			{
				if(pOtherActor->IsPlayer() && pOtherActor->IsDead() && pGameRules)
				{
					CPlayer* pOtherPlayer = static_cast<CPlayer*>(pOtherActor);
					const int teamWhenKilled = pOtherPlayer->GetTeamWhenKilled();
					if(pOtherPlayer->GetSpectatorState()==CActor::eASS_Ingame && teamWhenKilled!=0)
					{
						return (pGameRules->GetThreatRatingByTeam(pGameRules->GetTeam(localActorId), teamWhenKilled)==CGameRules::eFriendly) ? eFS_Friendly : eFS_Enemy;
					}
				}
			}

			if( (pGameRules && (pGameRules->GetThreatRating(pLocalActor->GetEntityId(), entityId)==CGameRules::eFriendly)) || pLocalActor->IsFriendlyEntity(entityId) )
			{
				if(CGameLobby* pLobby = g_pGame->GetGameLobby())
				{
					if(CSquadManager* pSM = g_pGame->GetSquadManager())
					{
						IActor* pActor = gEnv->pGame->GetIGameFramework()->GetIActorSystem()->GetActor(entityId);
						if(pActor)
						{
							uint16 channelId = pActor->GetChannelId();
							CryUserID userId = pLobby->GetUserIDFromChannelID(channelId);
							const bool isSquadMember = pSM->IsSquadMateByUserId( userId );
							if (isSquadMember)
							{
								return eFS_Squaddie;
							}
						}
					}
				}
				return eFS_Friendly;
			}
			else
			{
				return eFS_Enemy;
			}
		}
	}

	return eFS_Unknown;
}

////////////////////////////////////////////////////////////////////////

const Vec2 GetMCDimensions( const IFlashVariableObject* text )
{
	Vec2 returnVec;
	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	const bool widthOk = text->GetMember("_width", val);
	returnVec.x = widthOk ? (float)val.GetDouble() : 0.0f;
	const bool heightOk = text->GetMember("_height", val);
	returnVec.y = heightOk ? (float)val.GetDouble() : 0.0f;
	return returnVec;
}

const float GetTextWidth( const IFlashVariableObject* text )
{
	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	const bool ok = text->GetMember("textWidth", val); // I wonder if this could be stored as a FlashVariableObject..?

	const float retVal = ok ? (float)val.GetDouble() : 0.0f;

	return retVal;
}

const float GetMCWidth( const IFlashVariableObject* text )
{
	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	const bool ok = text->GetMember("_width", val);
	const float retVal = ok ? (float)val.GetDouble() : 0.0f;
	return retVal;
}

const float GetMCHeight( const IFlashVariableObject* text )
{
	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	const bool ok = text->GetMember("_height", val);
	const float retVal = ok ? (float)val.GetDouble() : 0.0f;
	return retVal;
}

const Vec2 GetSubMCPos( IFlashVariableObject* mc, const char* submcname )
{
	Vec2 pos( 0.0f, 0.0f );

	SFlashVarValue val = SFlashVarValue::CreateUndefined();
	mc->GetMember( string().Format("%s._x", submcname).c_str(), val );

	pos.x = (float)val.GetDouble();
	//mc->GetMember( string().Format("%s._y", submcname).c_str(), val );
	//pos.y = (float)val.GetDouble();

	mc->GetMember( string().Format("%s._height", submcname).c_str(), val);
	const float iconHeight = (float)val.GetDouble();

	mc->SetMember( string().Format("%s._y", submcname).c_str(), iconHeight*0.5f );

	return pos;
}

void SetLeftAligned( IFlashVariableObject** text1, IFlashVariableObject* text1Cont, IFlashVariableObject* icon, IFlashVariableObject** text2, IFlashVariableObject* text2Cont )
{
	CHUDCVars* pCvars = g_pGame->GetHUD()->GetCVars();
	if(!pCvars->hud_battlelog_enableFlashReadback)
	{
		return;
	}

	CRY_ASSERT(text1[0]);
	/*for(int i=0; i<HUD_BL_NUMBER_NAME_STRINGS; i++)
	{
		CRY_ASSERT(text1[i]);
	}*/
	CRY_ASSERT(text1Cont);

	const float t1Width = (text1 && text1[0] ? GetTextWidth( text1[0] ) : 0.f);
	const float t2Width = (text2 && text2[0] ? GetTextWidth( text2[0] ) : 0.f);
	const float iconWidth = (icon ? GetMCWidth( icon ) : 0.f); // should work temp
	const float deltaIconX = (icon ? pCvars->hud_battlelog_iconOffset : 0.f);
	const float iconPadding = (icon ? pCvars->hud_battlelog_iconPadding : 0.f);

	SFlashDisplayInfo di;
	text1Cont->GetDisplayInfo(di);

	const float t1Pos = di.GetX();
	const float iconPos = t1Pos + t1Width + iconPadding + iconWidth*0.5f + deltaIconX;// - iconSubPos.x + iconWidth;
	const float t2Pos = t1Pos + t1Width + iconWidth + 2*iconPadding;

#if ENABLE_HUD_EXTRA_DEBUG
	if( pCvars->hud_battlelog_debug )
	{
		static float lastT1Pos = 0.0f;
		static float lastIconPos = 0.0f;
		static float lastT2Pos = 0.0f;
		if( lastT1Pos != t1Pos ||
			lastIconPos != iconPos ||
			lastT2Pos != t2Pos)
		{
			CryLog("HUDBL : t1 pos = %f", t1Pos );
			CryLog("HUDBL : icon pos = %f", iconPos );
			CryLog("HUDBL : t2 pos = %f", t2Pos );
			lastT1Pos = t1Pos;
			lastIconPos = iconPos;
			lastT2Pos = t2Pos;
		}
	}
#endif

	if (icon)
	{
		icon->GetDisplayInfo(di); 
		di.SetX(iconPos);
		icon->SetDisplayInfo(di);
	}

	if( text2 )
	{
		CRY_ASSERT(text2Cont);
		text2Cont->GetDisplayInfo(di); 
		di.SetX(t2Pos);
		text2Cont->SetDisplayInfo(di);
	}
}



const ColorF& GetHUDColor()
{
	return s_hUDColor;
}

//void SetLeftAligned( SFlashShadowedString& text1, IFlashVariableObject* text1Cont, IFlashVariableObject* icon, IFlashVariableObject* weaponIcons, SFlashShadowedString& text2, IFlashVariableObject* text2Cont )

////////////////////////////////////////////////////////////////////////

// load a cgf into an entity and spawn it
// load the cgf into slot 0
// load the material from that loaded entity
IEntity* SpawnCgf( const char* cgfSpawnName, const char* cgfFilePath, const bool preloading, const bool renderNearest, const bool bUnremovable )
{
  IEntityClass* hudObjectClass = gEnv->pEntitySystem->GetClassRegistry()->FindClass("HUD_Object");

  SEntitySpawnParams spawnParams;
  spawnParams.sName = cgfSpawnName;
  spawnParams.nFlags = ENTITY_FLAG_CLIENT_ONLY | ENTITY_FLAG_NO_PROXIMITY | ENTITY_FLAG_MODIFIED_BY_PHYSICS | ENTITY_FLAG_NO_SAVE;

	if(bUnremovable)
	{
		spawnParams.nFlags |= ENTITY_FLAG_UNREMOVABLE;
	}

  spawnParams.pClass = hudObjectClass;
  if (spawnParams.pClass)
  {
    IEntity* pHUDEntity = gEnv->pEntitySystem->SpawnEntity(spawnParams, true);
    if(pHUDEntity != NULL && cgfFilePath)	//if no cgf path is passed keep the original spawning cgf, only used for preloading this specific cgf
    {

      IScriptTable *pScriptTable = pHUDEntity->GetScriptTable();
      assert(pScriptTable);

      Script::CallMethod(pScriptTable, "SetObjectModel", cgfFilePath);

			if(!preloading)	//don't set the special render flags when preloading an cgf object, otherwise it would be rendered above everything else
			{
				uint32 flags = pHUDEntity->GetSlotFlags(0);
				if(renderNearest)
				{
					flags |= ENTITY_SLOT_RENDER_NEAREST;
				}
				if( g_pGame->GetHUD()->GetCVars()->hud_posteffects_enable )
				{
					flags |= ENTITY_SLOT_RENDER_AFTER_POSTPROCESSING;
				}
				pHUDEntity->SetSlotFlags(0, flags);

				IEntityRenderProxy *pRenderProxy = (IEntityRenderProxy*)pHUDEntity->GetProxy(ENTITY_PROXY_RENDER); 
				IRenderNode * pRenderNode = pRenderProxy?pRenderProxy->GetRenderNode():NULL;
				if(pRenderNode)
				{
					pRenderNode->SetRndFlags(ERF_HUD|ERF_RENDER_ALWAYS|ERF_NO_DECALNODE_DECALS, true);
				}
			}
    }
		return pHUDEntity;
  }

  return NULL;
}

IFlashPlayer* GetFlashPlayerFromMaterial( IMaterial* pMaterial, bool bGetTemporary )
{
  IFlashPlayer* pRetFlashPlayer(NULL);
  const SShaderItem& shaderItem(pMaterial->GetShaderItem());
  if (shaderItem.m_pShaderResources)
  {
    SEfResTexture* pTex = shaderItem.m_pShaderResources->GetTexture(0);
    if (pTex)
    {
      IDynTextureSource* pDynTexSrc = pTex->m_Sampler.m_pDynTexSource;
      if (pDynTexSrc)
			{
				if (bGetTemporary)
				{
					pRetFlashPlayer = (IFlashPlayer*) pDynTexSrc->GetSourceTemp(IDynTextureSource::DTS_I_FLASHPLAYER);
				}
				else
				{
					pRetFlashPlayer = (IFlashPlayer*) pDynTexSrc->GetSourcePerm(IDynTextureSource::DTS_I_FLASHPLAYER);
				}
			}
    }
  }

  return pRetFlashPlayer;
}

// assume the cgf is loaded at slot 0
// assume that each cgf has only one dynamic flash material
// assume that the dynamic texture is texture 0 on teh shader
IFlashPlayer* GetFlashPlayerFromCgfMaterial( IEntity* pCgfEntity, bool bGetTemporary/*, const char* materialName*/ )
{
  IFlashPlayer* pRetFlashPlayer(NULL);

  // First get the Material from slot 0 on the entity
  assert(pCgfEntity); // should never be NULL

  //IMaterial* pSrcMat = gEnv->p3DEngine->GetMaterialManager()->LoadMaterial( materialName, false );

  IStatObj* pStatObj = pCgfEntity->GetStatObj(0);	

  //const int subObjCount = pStatObj->GetSubObjectCount();

  //for( int subObjId=0; subObjId<subObjCount; subObjId++ )
  {
    //IStatObj::SSubObject* pSubObject = pStatObj->GetSubObject( subObjId );
    //IStatObj* pSubStatObj = pSubObject->pStatObj;

    IMaterial* pMaterial = pStatObj->GetMaterial();
    if (!pMaterial)
    {
      HUDWarning( "HUD: Static object '%s' does not have a material!", pStatObj->GetGeoName() );
      return NULL;
    }

		pRetFlashPlayer = CHUDUtils::GetFlashPlayerFromMaterialIncludingSubMaterials(pMaterial, bGetTemporary);
  }
  return pRetFlashPlayer;
}


IFlashPlayer* GetFlashPlayerFromMaterialIncludingSubMaterials( IMaterial* pMaterial, bool bGetTemporary )
{
	IFlashPlayer* pRetFlashPlayer = CHUDUtils::GetFlashPlayerFromMaterial( pMaterial, bGetTemporary );

	const int subMtlCount = pMaterial->GetSubMtlCount();
	for (int i = 0; i != subMtlCount; ++i)
	{
		IMaterial* pSubMat = pMaterial->GetSubMtl(i);
		if (!pSubMat)
		{
			HUDWarning( "HUD: Failed to get unified asset 3D submaterial #%d.", i );
			continue;
		}

		IFlashPlayer* pFlashPlayer = CHUDUtils::GetFlashPlayerFromMaterial( pSubMat, bGetTemporary );
		if(pFlashPlayer)
		{
			if(pRetFlashPlayer)
			{
				HUDWarning( "HUD: Multiple flash assets in texture!");
			}

			pRetFlashPlayer = pFlashPlayer;
		}
	}

	return pRetFlashPlayer;
}

const float GetIconDepth(const float distance)
{
	// Made into a separate function in case the calculation becomes more complicated at any point
	CHUDCVars* pCVars = g_pGame->GetHUD()->GetCVars();
	return max(distance * pCVars->hud_stereo_icon_depth_multiplier, pCVars->hud_stereo_minDist);
}

int GetBetweenRoundsTimer( int previousTimer )
{
	int roundTime = previousTimer;

	CGameRules *pGameRules = g_pGame->GetGameRules();
	if (pGameRules)
	{
		IGameRulesRoundsModule *pRoundsModule = pGameRules->GetRoundsModule();
		if (pRoundsModule)
		{
			if (pRoundsModule->IsRestarting() && (pRoundsModule->GetRoundEndHUDState() == IGameRulesRoundsModule::eREHS_HUDMessage))
			{
				if (pRoundsModule->GetPreviousRoundWinReason() == EGOR_TimeLimitReached)
				{
					// Round finished by the time limit being hit, force the timer to 0 (may not have reached 0 on clients yet due to network lag)
					roundTime = 0;
				}
			}
			else
			{
				roundTime = static_cast<int>(60.0f*pGameRules->GetTimeLimit());
			}
		}
	}

	return roundTime;
}

bool IsSensorPackageActive()
{
	const IActor* pClientActor = g_pGame->GetIGameFramework()->GetClientActor();
	const CPlayer* pClientPlayer = (pClientActor != NULL) && (pClientActor->GetActorClass() == CPlayer::GetActorClassType()) ? static_cast<const CPlayer*>(pClientActor) : NULL;
	return (pClientPlayer != NULL) ? pClientPlayer->IsPerkActive(ePerk_SensorPackage) : false;
}

static CHUDUtils::TCenterSortArray m_helperArray;
TCenterSortArray& GetCenterSortHelper()
{
	return m_helperArray;
}

void* GetNearestToCenter()
{
	return GetNearestToCenter(20.0f);
}

void* GetNearestToCenter(const float maxValidDistance)
{
	return GetNearestTo(Vec2(50.0f, 50.0f), maxValidDistance);
}

void* GetNearestTo(const Vec2& center, const float maxValidDistance)
{
	return GetNearestTo(GetCenterSortHelper(), center, maxValidDistance);
}

void* GetNearestTo(const TCenterSortArray& array, const Vec2& center, const float maxValidDistance)
{
	int nearest = -1;
	float nearestDistSq = sqr(maxValidDistance*1.1f);

	Vec2 renderSize = Vec2(800.0f, 600.0f);

	ScreenLayoutManager* pLayoutMgr = g_pGame->GetHUD()->GetLayoutManager();
	if(pLayoutMgr)
	{
		renderSize.x = pLayoutMgr->GetRenderWidth();
		renderSize.y = pLayoutMgr->GetRenderHeight();
	}
	else if(gEnv->pRenderer)
	{
		renderSize.x = (float)gEnv->pRenderer->GetWidth();
		renderSize.y = (float)gEnv->pRenderer->GetHeight();
	}

	float xCompression = 1.0f;
	if(renderSize.y>0.0f)
	{
		xCompression = renderSize.x / renderSize.y;
	}

	const int numPoints = array.size();
	for(int i=0; i<numPoints; ++i)
	{
		const SCenterSortPoint& point = array[i];

		Vec2 dir = (point.m_screenPos - center);
		dir.x *= xCompression;

		const float distanceSq = dir.GetLength2();

		if(distanceSq>nearestDistSq)
		{
			continue;
		}

		nearest = i;
		nearestDistSq = distanceSq;
	}

	if(numPoints>0 && nearest<0)
	{
		int a=1;
	}

	if(nearest>=0)
	{
		return array[nearest].m_pData;
	}
	return NULL;
}

void ListAllVariables(IHUDAsset* pAsset, const char* rootName)
{
#ifndef _RELEASE
	struct ObjectVisitorDebug : public IFlashVariableObject::ObjectVisitor
	{
	public:
		ObjectVisitorDebug(IHUDAsset* pAsset, const char *name) : m_szName(name), m_pAsset(pAsset){}
		virtual void Visit(const char* pName)
		{
			CryFixedStringT<512> fullName;
			fullName.Format("%s.%s", m_szName, pName);
			IFlashVariableObject* pChildVar = NULL;
			m_pAsset->GetVariable(fullName.c_str(), pChildVar);
			if(pChildVar)
			{
				SFlashVarValue text("");
				bool bIsText = pChildVar->GetText(text);
				if(bIsText)
				{
					bIsText = text.GetConstStrPtr()[0]!=0;
				}
				if(pChildVar->IsObject())
					CryLogAlways("OBJ: %s.%s%s%s%s", m_pAsset->GetName(), fullName.c_str(), bIsText?" \"":"", bIsText?text.GetConstStrPtr():"", bIsText?"\"":"" );
				else if(pChildVar->IsArray())
					CryLogAlways("ARR: %s.%s%s%s%s", m_pAsset->GetName(), fullName.c_str(), bIsText?" \"":"", bIsText?text.GetConstStrPtr():"", bIsText?"\"":"" );
				else if(pChildVar->IsDisplayObject())
					CryLogAlways("DSP: %s.%s%s%s%s", m_pAsset->GetName(), fullName.c_str(), bIsText?" \"":"", bIsText?text.GetConstStrPtr():"", bIsText?"\"":"" );

				ObjectVisitorDebug vis(m_pAsset, fullName.c_str());
				pChildVar->VisitMembers(&vis);
			}
		}

	protected:
		const char* m_szName;
		IHUDAsset* m_pAsset;
	};

	IFlashVariableObject* pRootVar = NULL;
	pAsset->GetVariable(rootName, pRootVar);
	if(pRootVar)
	{
		CryLogAlways("ROOT:%s.%s", pAsset->GetName(), rootName);
		ObjectVisitorDebug vis(pAsset, rootName);
		pRootVar->VisitMembers(&vis);
	}
#endif //_RELEASE
}

}
