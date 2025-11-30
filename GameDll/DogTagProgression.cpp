/*************************************************************************
Crytek Source File.
Copyright (C), Crytek Studios
-------------------------------------------------------------------------
History:
- 31/03/2010	Created by Tom Houghton
*************************************************************************/

#include "StdAfx.h"
#include "DogTagProgression.h"

#include "SkillKill.h"

#include "Player.h"
#include "PlayerProgression.h"
#include "ProgressionUnlocks.h"
#include "NanoSuit_v2.h"
#include "Dogtag.h"

#include "GameRules.h"
#include "GameRulesModules/IGameRulesStateModule.h"

#include <IPlayerProfiles.h>
#include "IFlashPlayer.h"

#include "FrontEnd/ProfileOptions.h"
#include "FrontEnd/FlashFrontEnd.h"
#include "FrontEnd/FrontEndDefines.h"

#include "HUD/HUD.h"
#include "HUD/HUDCVars.h"
#include "HUD/Objects/DogTagFlashObject.h"
#include "HUD/HUDUtils.h"

#include "Utility/StringUtils.h"
#include "Utility/CryWatch.h"
#include "Utility/DesignerWarning.h"
#include "StringUtils.h"

#include "Audio/AudioSignalPlayer.h"
#include "PersistantStats.h"

#include "ICrysis3Lobby.h"

CDogTagProgression* CDogTagProgression::s_instance = NULL;

#define DEMO_LOCKED_DOGTAGS_XML "Scripts/Progression/DemoLockedDogtags.xml"

#define DOGTAG_STYLES_XML "Scripts/Progression/Dogtags.xml"

#define DOGTAG_BIT(n) (1 << (n))

static int dtp_debug = 0;
#ifndef _RELEASE
static int dtp_testLongName = 0;
#endif

#define ARR_SZ(a)  (sizeof(a) / sizeof(a[0]))

CDogTagProgression::CDogTagProgression()
{
	CRY_ASSERT(s_instance == NULL);
	s_instance = this;

	m_collectedDogtagsSize = 0;

	memset(m_dogtagUnlocks, 0, sizeof(m_dogtagUnlocks));

	for (int i = 0; i<CDogtag::SStyle::NUM; i++)
	{
		m_unlockHasUINewDisplay[i] = false;
	}

	m_pDogtagReport = NULL;

	m_curDogTagSkinStyle = 0;
	m_curDogTagSkinId = 0;
	m_curDogTagSpecial = 0;

	m_hasPendingChanges = false;
	m_hasPendingUpdate = false;
	m_hasNewUnlocks = false;

	memset(m_framesUnlocked, 0, sizeof(m_framesUnlocked));
	m_framesUnlocked[0] = true;
}

CDogTagProgression::~CDogTagProgression()
{
	CRY_ASSERT(s_instance == this);
	s_instance = NULL;

	ClearDogtagReport();
}

// static
CDogTagProgression* CDogTagProgression::GetInstance()
{
	CRY_ASSERT(s_instance);
	return s_instance;	
}

void CDogTagProgression::Init()
{
	COMPILE_TIME_ASSERT(CRYSIS3_NUM_DOGTAGS == DTP_MAX_TOTAL_DOGTAGS );


	//init the dog tag style groups witht the right sizes
	const XmlNodeRef xml = GetISystem()->LoadXmlFromFile( DOGTAG_STYLES_XML );

	if( xml )
	{
		if( const XmlNodeRef stylesXml = xml->findChild( "DogtagStyles" ) )
		{
			int runningStartIndex = 0;
			const int childCount = stylesXml->getChildCount();
			for( int iStyle = 0; iStyle < childCount; iStyle++ )
			{
				const XmlNodeRef styleNode = stylesXml->getChild( iStyle );

				const char* pName = styleNode->getAttr( "name" );
				int id = 0;
				styleNode->getAttr( "id", id );
				int max = 0;
				styleNode->getAttr( "max", max );

				//support PC having different/extra gotag counts from other platforms (for alpha reward)
#if ( defined(WIN32) || defined(WIN64) )
				styleNode->getAttr( "maxPC", max );
#endif

				DesignerWarning( id == iStyle, "Dogtags.xml Style Ids should be in order (style %s wrong)", pName );
				DesignerWarning( max <= DTP_MAX_DOGTAGS_PER_STYLE, "Dogtags.xml max dog tags per style has a limit of %d (style %s wrong)", DTP_MAX_DOGTAGS_PER_STYLE, pName );

				if( runningStartIndex + max <= DTP_MAX_TOTAL_DOGTAGS )
				{
					m_unlockSets[ iStyle ].Init( & m_dogtagUnlocks[ runningStartIndex ], max, runningStartIndex, pName );
				}
				else
				{
					DesignerWarning( 0, "Dogtags.xml can't have more than %d dogtags total, overflow on style %s", DTP_MAX_TOTAL_DOGTAGS, pName );
					CryLog( "CDogTagProgression::Init Too many dogtags by Dogtags.xml, can't init them all" );
					break;
				}

				runningStartIndex += max;
			}
		}

		//General dogtags are all unlocked and visible
		SDogTagUnlockSet*  general = &m_unlockSets[CDogtag::SStyle::general];
		int maxGeneral = general->GetMax();
		for(int i = 0; i < maxGeneral ; i++)
		{
			SDogTagUnlock* dtu = general->Add(i);
			CRY_ASSERT(dtu);

			dtu->m_isUnlocked = 1;
		}

		//all other dogtags start locked

		for( int iStyle = CDogtag::SStyle::general+1; iStyle < CDogtag::SStyle::NUM; iStyle++ )
		{
			SDogTagUnlockSet* pSet = &m_unlockSets[ iStyle ];
			int max = pSet->GetMax();

			for( int iTag = 0; iTag < max; ++iTag )
			{
				SDogTagUnlock* dtu = pSet->Add( iTag );
				CRY_ASSERT(dtu);
			}
		}

		//except first special dogtag, is welcome to C3 and auto unlocked and equipped
		m_unlockSets[ CDogtag::SStyle::special ].GetPtr( 0 )->m_isUnlocked = 1;

		SetCurrentDogTag( CDogtag::SStyle::special, 0 );
	}



	InitConsoleCommands();
}

void CDogTagProgression::CheckPresale()
{
	bool altered = false;
	if( m_curDogTagSpecial >= NUM_DOGTAG_FRAMES || ! m_framesUnlocked[ m_curDogTagSpecial ] )
	{
		CryLog("Current dogtag special (%d) isn't unlocked, therefore setting to type none", m_curDogTagSpecial);
		m_curDogTagSpecial = 0;
		altered = true;
	}

	bool dogtagBad = true;

	if( m_curDogTagSkinStyle < CDogtag::SStyle::NUM )
	{
		SDogTagUnlockSet* us = &m_unlockSets[ m_curDogTagSkinStyle ];
		if( SDogTagUnlock* dtu = us->GetPtr( m_curDogTagSkinId ) )
		{
			if( dtu->m_isUnlocked )
			{
				dogtagBad = false;
			}
		}
	}
	
	if( dogtagBad )
	{
		CryLog("Current dogtag skin (%d %d) isn't unlocked, therefore setting to default", m_curDogTagSkinStyle, m_curDogTagSkinId );
		m_curDogTagSkinStyle = CDogtag::SStyle::special;
		m_curDogTagSkinId = 0;
		altered = true;
	}

#if USE_BLAZE
	if( altered )
	{
		CPersistantStats::GetInstance()->QueueMiscStatsSave();
	}
#endif

}

void CDogTagProgression::Reset()
{
	for( int i = 0; i<CDogtag::SStyle::NUM; i++ )
  {
    SDogTagUnlockSet*  us = &m_unlockSets[i];

    const int  n = us->GetMax();
    for( int j=0; j<n; j++ )
    {
      SDogTagUnlock*  dtu = us->GetPtr(j);
      if (!dtu)
        continue;

      dtu->m_isUnlocked = false;
      dtu->m_numTimesAwarded = 0;
      dtu->m_numTimesCollected = 0;
    }
  }
}

void CDogTagProgression::LoadFromStats( SCrysis3DogtagStats* pDogtagStats )
{
	for( int dogtagIndex = 0 ; dogtagIndex < DTP_MAX_TOTAL_DOGTAGS; dogtagIndex++ )
	{
		SDogTagUnlock& unlock = m_dogtagUnlocks[ dogtagIndex ];
		SCrysis3DogtagStats::SStats& stat = pDogtagStats->m_dogtags[ dogtagIndex ];

		//we should only update local values if we get stats
		if( stat.m_timesAwarded > 0 )
		{
			unlock.m_dateUnlocked = stat.m_dateUnlocked;
			unlock.m_timeEquipped = stat.m_timeEquipped;
			unlock.m_numTimesAwarded = stat.m_timesAwarded;
		}
	
		if( stat.m_timesCollected > 0 )
		{
			unlock.m_numTimesCollected = stat.m_timesCollected;
		}

		if( unlock.m_numTimesAwarded > 0 )
		{
			//bit of a hack
			//dogtags which come from pre-order items (special 1 to 9) should only be unlocked by that content, not the stats

			int specStartID = m_unlockSets[ CDogtag::SStyle::special ].GetStartIndex();

			if( dogtagIndex < specStartID + 1 || dogtagIndex > specStartID + 9 )
			{
				unlock.m_isUnlocked = true;
			}
		}
	}
}


void CDogTagProgression::UnlockDogtag( const CDogtag::SStyle::EEnum& styleSet, const int id, bool isNew, bool awardEvenIfUnlocked )
{
	SDogTagUnlockSet* us = &m_unlockSets[ styleSet ];
	SDogTagUnlock* dtu = us->GetPtr( id );
	CRY_ASSERT(dtu);
	if( dtu )
	{
		bool newDogtagDisplay = false;
		
		
		if( awardEvenIfUnlocked || !dtu->m_isUnlocked )
		{
			dtu->Awarded();
		}

		if( !dtu->m_isUnlocked )
		{
			dtu->m_isUnlocked = 1;
			dtu->m_uiUnlock = 1;

			if( isNew )
			{
				UnlockedDogtag( styleSet, id );

				dtu->m_uiStarItem = 1;
				dtu->m_unlockAfterMatch = 1;	// Used to display on endgame unlocks
				newDogtagDisplay = true;
			}
		}

		if( newDogtagDisplay )
		{
			m_unlockHasUINewDisplay[ styleSet ] = true;

			if( CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance() )
			{
				pPlayerProgression->AddUINewDisplayFlags(eFMBNF_Dogtag);
			}
		}
	}
}

bool CDogTagProgression::HaveEarnedDogtag( CDogtag::SStyle::EEnum style, const int id )
{
	bool haveCollected = false;

	SDogTagUnlockSet* us = &m_unlockSets[ style ];
	SDogTagUnlock* dtu = us->GetPtr( id );
	CRY_ASSERT(dtu);

	if( dtu )
	{
		haveCollected = ( dtu->m_numTimesAwarded > 0 );
	}

	return haveCollected;
}

void CDogTagProgression::UnlockedDogtag(const CDogtag::SStyle::EEnum& styleSet, const int id)
{
	g_pGame->GetPersistantStats()->IncrementClientStats(EIPS_DogtagsUnlocked);
}

void CDogTagProgression::Event(const EDTPEvent e, const UDTPEventData* data)
{
	switch (e)
	{
	case eDTPE_PickedUp:
		{
			CRY_ASSERT(data);
			const UDTPEventData::SPickedUp*  d = &data->pickedUp;

			// could easily be refactored into a function if needed
			if (d->tagInfo)
			{
				CDogtag::SStyle::EEnum style = (CDogtag::SStyle::EEnum) d->tagInfo->m_currentSkinStyle;
				int id = d->tagInfo->m_currentSkin;

				CRY_ASSERT((style >= 0) && (style < CDogtag::SStyle::NUM));
				if ((style >= 0) && (style < CDogtag::SStyle::NUM))
				{
					SDogTagUnlockSet*  us = &m_unlockSets[style];
					SDogTagUnlock*  dtu = us->GetPtr(id);

					CRY_ASSERT(dtu);
					if (dtu)
					{
						dtu->Collected();

						CRY_ASSERT(m_collectedDogtagsSize<MAX_COLLECTED_DOGTAGS);

						if (m_collectedDogtagsSize<MAX_COLLECTED_DOGTAGS)
						{
							int collectedIndex = -1;
							for (int i=0; i<m_collectedDogtagsSize; i++)
							{
								CDogtag::STagInfo*  tagInfo = &m_collectedDogtags[i];
								if (tagInfo->m_ownerId == d->tagInfo->m_ownerId)
								{
									collectedIndex = i;
									break;
								}
							}

							if (collectedIndex>=0)
							{
								int timesCollected = m_collectedDogtags[collectedIndex].m_timesCollected;
								memcpy(&m_collectedDogtags[collectedIndex], d->tagInfo, sizeof(m_collectedDogtags[collectedIndex]));
								m_collectedDogtags[collectedIndex].m_timesCollected = timesCollected + 1;
							}
							else
							{
								memcpy(&m_collectedDogtags[m_collectedDogtagsSize], d->tagInfo, sizeof(m_collectedDogtags[m_collectedDogtagsSize]));
								m_collectedDogtags[m_collectedDogtagsSize].m_timesCollected = 1;
								++m_collectedDogtagsSize;
							}
						}
					}
				}
			}

			break;
		}
	default:
		CRY_ASSERT_MESSAGE(0, string().Format("Invalid event %d", e));
	}
}

#ifndef _RELEASE
void CDogTagProgression::UnlockAll()
{
	for (int i = 0; i<CDogtag::SStyle::NUM; i++)
	{
		SDogTagUnlockSet*  us = &m_unlockSets[i];

		const int  n = us->GetMax();
		for (int j=0; j<n; j++)
		{
			if (SDogTagUnlock* dtu=us->GetPtr(j))
			{
				dtu->m_numTimesAwarded = 1;
				dtu->m_isUnlocked = true;
			}
		}
	}
}
#endif //_RELEASE


void CDogTagProgression::Update(CPlayer *pPlayer, float deltaTime)
{
#ifndef _RELEASE
	if (dtp_debug > 0)
	{
		CryWatch("[CDogTagProgression::Update() (dtp_debug = %d)]", dtp_debug);

		if (dtp_debug >= 1)
		{
			CryWatch("Cur DogTag Skin (type %d) %d (spec %d)", m_curDogTagSkinStyle, m_curDogTagSkinId, m_curDogTagSpecial);
		}

		if (dtp_debug >= 2)
		{
			for (int i=0; i<CDogtag::SStyle::NUM; i++)
			{
				SDogTagUnlockSet*  us = &m_unlockSets[i];

				const int  n = us->GetMax();
				for (int j=0; j<n; j++)
				{
					if (const SDogTagUnlock* dtu=us->GetPtr(j))
					{
						const char*  msg = NULL;
						
						if (dtu->m_isUnlocked)
							msg = "is UNLOCKED";
						else if (dtu->m_unlockAfterMatch)
							msg = "will be UNLOCKED AFTER MATCH";
						else
						{
							if (dtp_debug >= 3)
							{
								msg = "is VALID but neither unlocked or even visible";
							}
						}

						if (msg)
						{
							char  name[64];
							CryWatch(" dogtag skin '%s' (style %d, id %d) (collected x%d) %s", GetName((CDogtag::SStyle::EEnum)i, j, name, sizeof(name)), i, j, dtu->m_numTimesCollected, msg);
						}
					}
				}
			}
		}
	}

	if (g_pGame->GetHUD()->GetCVars()->hud_dogtagsDbgDrawSpawnImpulseHelpers != 0)
	{
		if (CGameRules* pGameRules=g_pGame->GetGameRules())
		{
			const EntityId  localId = pPlayer->GetEntityId();
			CGameRules::TPlayers  players;
			pGameRules->GetPlayersClient(players);
			for (CGameRules::TPlayers::const_iterator itPlayerId=players.begin(); itPlayerId!=players.end(); ++itPlayerId)
			{
				if ((*itPlayerId) != localId)
				{
					if (CPlayer* pItPlayer=(CPlayer*)g_pGame->GetIGameFramework()->GetIActorSystem()->GetActor(*itPlayerId))
					{
						CDogtag::DbgDrawDogtagImpulse(pItPlayer->GetEntity());
					}
				}
			}
		}
	}

	CGameRules *pGameRules=g_pGame->GetGameRules();
	if(!pGameRules)
		return;

	IGameRulesStateModule *pStateModule = pGameRules->GetStateModule();
	if (pStateModule != NULL && pStateModule->GetGameState() != IGameRulesStateModule::EGRS_InGame)
		return;

	CRY_ASSERT_MESSAGE(pPlayer->GetEntityId() == gEnv->pGame->GetIGameFramework()->GetClientActorId() || g_pGame->IsGameSessionHostMigrating(), "CDogTagProgression::Update is happening on the wrong player entity!");
#endif  // _RELEASE
}

void CDogTagProgression::RemoveViewedUINewDisplaysForStyle(CDogtag::SStyle::EEnum style)
{
	if (m_unlockHasUINewDisplay[style])
	{
		m_unlockHasUINewDisplay[style] = false;

		SDogTagUnlockSet*  us = &m_unlockSets[style];
		const int  n = us->GetMax();
		for (int j=0; j<n; j++)
		{
			if (SDogTagUnlock* dtu=us->GetPtr(j))
			{
				if (dtu->m_uiStarItem)
				{
					dtu->m_uiStarItem = 0;
				}
			}
		}
	}
}

void CDogTagProgression::RemoveViewedUINewDisplays()
{
	bool hasUnviewedNewDisplays = false;

	for (int i = 0; i<CDogtag::SStyle::NUM; i++)
	{
		if (!hasUnviewedNewDisplays && m_unlockHasUINewDisplay[i])
		{
			hasUnviewedNewDisplays = true;
		}
	}

	if (!hasUnviewedNewDisplays)
	{
		if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
		{
			pPlayerProgression->RemoveUINewDisplayFlags(eFMBNF_Dogtag);
		}
	}
}

// SGameRulesListener
void CDogTagProgression::EnteredGame()
{
	if( gEnv->bMultiplayer )
	{
		m_collectedDogtagsSize = 0;
		m_hasNewUnlocks = false;

		// Remove any of last match unlocks
		for (int i=0; i<CDogtag::SStyle::NUM; i++)
		{
			SDogTagUnlockSet*  us = &m_unlockSets[i];

			const int  n = us->GetMax();
			for (int j=0; j<n; j++)
			{
				if (SDogTagUnlock* dtu=us->GetPtr(j))
				{
					// Clear previous game ui settings
					if (dtu->m_unlockAfterMatch)
					{
						dtu->m_unlockAfterMatch = 0;
					}
				}
			}
		}
	}
}

// SGameRulesListener
void CDogTagProgression::GameOver(EGameOverType localWinner, bool isClientSpectator)
{
	if(isClientSpectator)
	{
		return;
	}

	for (int i=0; i<CDogtag::SStyle::NUM; i++)
	{
		SDogTagUnlockSet*  us = &m_unlockSets[i];

		const int  n = us->GetMax();
		for (int j=0; j<n; j++)
		{
			bool newDogtagDisplay = false;

			if (SDogTagUnlock* dtu=us->GetPtr(j))
			{
				if (dtu->m_unlockAfterMatch)  // NOTE this gets cleared at start of the next match
				{
					// Might already be set unlocked if a medal or award - just in case the user quits and it doesn't get set here.
					dtu->Awarded();

					if (!dtu->m_isUnlocked)
					{
						dtu->m_isUnlocked = 1;
						dtu->m_uiUnlock = 1;
						dtu->m_uiStarItem = 1;
						newDogtagDisplay = true;
					}

					m_hasNewUnlocks = true;
				}

				if (newDogtagDisplay)
				{
					m_unlockHasUINewDisplay[i] = true;

					if (CPlayerProgression *pPlayerProgression = CPlayerProgression::GetInstance())
					{
						pPlayerProgression->AddUINewDisplayFlags(eFMBNF_Dogtag);
					}
				}
			}
		}
	}
}

void CDogTagProgression::InitConsoleCommands()
{
	  REGISTER_CVAR(dtp_debug, 0, 0, "Enable/Disables DogTag progression debug messages");
#ifndef _RELEASE
		REGISTER_CVAR(dtp_testLongName, 0, 0, "Enable/Disables testing of 16x wide character DogTag owner names");
		REGISTER_COMMAND("dtp_testDogtagInfoInt64", CmdDogtagInfoInt64Test, VF_NULL, "Test function for dogtag compress and uncompress into int64");
		REGISTER_COMMAND("dtp_pickupDogtag", CmdFakePickupDogtag, VF_NULL, "(Fake picking up and setting visible a dogtag skin.");

		REGISTER_COMMAND("dtp_giveDogtag", CmdGiveDogtag, VF_NULL, "Give dogtag. Usage \"dtp_giveDogtag <stylesetid> <dogtagid>\"");
	
		REGISTER_COMMAND("dtp_testDogtagInfoUInt32", CmdTestDogtagInfoUint32, VF_NULL, "Test function for dogtag compress and uncompress into uint32");
#endif
}

void CDogTagProgression::SetCurrentDogTag(int style, int id)
{
	CRY_ASSERT(style >= 0 && style< CDogtag::SStyle::NUM);
	m_curDogTagSkinStyle = style;
	CRY_ASSERT(id >= 0 && id< DTP_MAX_DOGTAGS_PER_STYLE);
	m_curDogTagSkinId = id;

	m_hasPendingChanges = true;
}

const bool CDogTagProgression::HasSpecialDogtags() const
{
	for (int i=1; i < NUM_DOGTAG_FRAMES; ++i)
	{
		if (m_framesUnlocked[i])
		{
			return true;
		}
	}
	return false;
}

void CDogTagProgression::SetNextSpecialDogTag()
{
	CRY_ASSERT(HasSpecialDogtags());

	const int special = m_curDogTagSpecial;
	for(int i = 1; i < NUM_DOGTAG_FRAMES; i++)
	{
		int next = (special + i) % NUM_DOGTAG_FRAMES;
		if(m_framesUnlocked[next])
		{
			m_curDogTagSpecial = next;
			break;
		}
	}

	m_hasPendingChanges = true;
}

void CDogTagProgression::SetCurrentSpecialDogTag(int special)
{
	m_curDogTagSpecial = special;
}

const int CDogTagProgression::GetData(const CDogtag::SStyle::EEnum& styleSet, const int id, const EDTPData dataType)
{
	CRY_ASSERT((styleSet >= 0) && (styleSet < CDogtag::SStyle::NUM));

	if ((styleSet < 0) && (styleSet >= CDogtag::SStyle::NUM))
		return -1;

	SDogTagUnlockSet*  us = &m_unlockSets[styleSet];
	const SDogTagUnlock*  dtu = us->GetPtr(id);

	if (!dtu)
		return -1;

	switch (dataType)
	{
	case eDTPD_NumTimesCollected:
		{
			CRY_ASSERT(dtu->m_isValid);
			return dtu->m_numTimesCollected;
		}
	case eDTPD_NumTimesAwarded:
		{
			CRY_ASSERT(dtu->m_isValid);
			return dtu->m_numTimesAwarded;
		}
	case eDTPD_Valid:
		{
			return (dtu->m_isValid ? 1 : 0);
		}
	case eDTPD_Unlocked:
		{
			CRY_ASSERT(dtu->m_isValid);
			return (dtu->m_isUnlocked ? 1 : 0);
		}
	case eDTPD_Visible:
		{
			CRY_ASSERT(dtu->m_isValid);
			return (dtu->m_isUnlocked ? 1 : 0);
		}
	case eDTPD_Unlocked_AfterMatch:
		{
			CRY_ASSERT(dtu->m_isValid);
			return (dtu->m_unlockAfterMatch ? 1 : 0);
		}
	case eDTPD_Visible_AfterMatch:
		{
			CRY_ASSERT(dtu->m_isValid);
			return (dtu->m_unlockAfterMatch ? 1 : 0);
		}

	default:
		CRY_ASSERT_MESSAGE(0, string().Format("Unable to find data type '%d' in CDogTagProgression::GetData",dataType));
		return -1;
	}
}

const char* CDogTagProgression::GetName(const CDogtag::SStyle::EEnum& styleSet, const int id, char* outStr, const int strSz)
{
	CRY_ASSERT((styleSet >= 0) && (styleSet < CDogtag::SStyle::NUM));

	SDogTagUnlockSet*  us = &m_unlockSets[styleSet];

	if( id < us->GetMax() )
	{
		cry_sprintf(outStr, strSz, "@pp_dtu_%02d_%03d", styleSet, id);
	}
	else
	{
		//empty string;
		*outStr = NULL;
	}

	return outStr;
}

bool CDogTagProgression::GetStyleIdFromUnlockName( const char* unlockName, int& outStyle, int& outDogtagId, char* outTagName, int strSz )
{
	bool success = false;

	//setup workspace
	char tempStr[ SUnlock::k_maxNameLength ];
	cry_strncpy( tempStr, unlockName, SUnlock::k_maxNameLength );

	//cut string at "_" separator
	if( char* split = strstr( tempStr, "_" ) )
	{
		*split = '\0';
		char* idStr = split + 1;

		outDogtagId = atoi( idStr );

		bool found = false;
		for( int iStyle = CDogtag::SStyle::INVALID+1; iStyle < CDogtag::SStyle::NUM; ++iStyle )
		{
			if( stricmp( tempStr, CDogtag::GetStyleName( iStyle ) ) == 0 )
			{
				outStyle = iStyle;
				found = true;
				break;
			}
		}

		if( found && outDogtagId < m_unlockSets[ outStyle ].GetNum() )
		{
			success = true;

			if( outTagName )
			{
				GetName( (CDogtag::SStyle::EEnum)outStyle, outDogtagId, outTagName, strSz );
			}
		}

	}

	return success;
}

bool CDogTagProgression::HasNewUnlocks (CDogtag::SStyle::EEnum style)
{
	if ((style >= 0) && (style < CDogtag::SStyle::NUM))
	{
		SDogTagUnlockSet*  us = &m_unlockSets[style];

		int maxUnlocks = us->GetMax();
		for( int i = 0; i < maxUnlocks; ++i )
		{
			SDogTagUnlock* pUnlock = us->GetPtr(i);
			if (pUnlock && pUnlock->m_uiStarItem)
			{
				return true;
			}
		}
	}

	return false;
}

void CDogTagProgression::UpdateFlashDogtagGrid(CDogtag::SStyle::EEnum style, IFlashVariableObject* pFlashObj)
{
	if (!pFlashObj)
		return;

	CryFixedStringT<16> caption;
	caption.Format("@mp_dt_%s", CDogtag::GetStyleName(style));
	g_pGame->GetFlashMenu()->GetFlash()->Invoke1("_root.setTopRightCaption", caption.c_str());

	CMTRand_int32 m_pseudoRandomGenerator;

	IFlashPlayer * pFlashPlayer = g_pGame->GetFlashFrontEnd()->GetFlash();

	m_hasPendingUpdate = false;

	SFlashVarValue args[2] = {m_curDogTagSkinStyle, m_curDogTagSkinId};
	pFlashObj->Invoke("SetCurrentDogtag", args, 2);

	CRY_ASSERT((style >= 0) && (style < CDogtag::SStyle::NUM));

	if ((style >= 0) && (style < CDogtag::SStyle::NUM))
	{
		SDogTagUnlockSet*  us = &m_unlockSets[style];

		IFlashVariableObject* pPushArray = NULL;
		if (pFlashObj->GetMember("m_allValues", pPushArray))
		{
			int maxUnlocks = us->GetMax();

			for( int i = 0; i < maxUnlocks; ++i )
			{
				IFlashVariableObject *pNewObject = NULL;
				if (pFlashPlayer->CreateObject("Object", NULL, 0, pNewObject))
				{
					SDogTagUnlock* pUnlock = us->GetPtr(i);
					if (pUnlock)
					{
						char  name[64];
						GetName(style, i, name, sizeof(name));

						pNewObject->SetMember("m_name", name);
						pNewObject->SetMember("m_isValid", true);

#if FRONTEND_ENABLE_EXTRA_DEBUG
						if (g_pGame->GetHUD()->GetCVars()->menu_dogtagsUnlockAll==1)
						{
							pNewObject->SetMember("m_uiMakeVisible", SFlashVarValue(false));
							pNewObject->SetMember("m_isVisible", SFlashVarValue(true));
							pNewObject->SetMember("m_uiUnlock", SFlashVarValue(false));
							pNewObject->SetMember("m_isUnlocked", SFlashVarValue(true));
						}
						else
#endif // FRONTEND_ENABLE_EXTRA_DEBUG
						{
							pNewObject->SetMember("m_uiMakeVisible", pUnlock->m_uiUnlock);
							pNewObject->SetMember("m_isVisible", pUnlock->m_isUnlocked);
							pNewObject->SetMember("m_uiUnlock", pUnlock->m_uiUnlock);
							pNewObject->SetMember("m_isUnlocked", pUnlock->m_isUnlocked);


							if (pUnlock->m_uiUnlock)
								pUnlock->m_uiUnlock = 0;
						}

						pNewObject->SetMember("m_numTimesCollected", pUnlock->m_numTimesCollected);

						string unlockString;
						if (pUnlock->m_isUnlocked)
						{
							unlockString = CHUDUtils::LocalizeString((pUnlock->m_numTimesAwarded==1)?"@pp_dtu_awards_unlock_times_earned":"@pp_dtu_awards_unlock_times_earned_pl", CryStringUtils::toString((uint32)pUnlock->m_numTimesAwarded).c_str());
						}
						else 
						{
							unlockString = "@pp_dtu_awards_unlock_not_earned";
						}
						
						pNewObject->SetMember("m_unlockString", unlockString.c_str());
						pNewObject->SetMember("m_timesAwarded", pUnlock->m_numTimesAwarded ); //used to be a float, but just divided by 1
						pNewObject->SetMember("m_uiStarItem", pUnlock->m_uiStarItem);

						if (pUnlock->m_timeEquipped > 0)
						{
							pNewObject->SetMember( "m_timeEquippedString", GetTimeString((int)pUnlock->m_timeEquipped, false, false, false));
						}
						else
						{
							pNewObject->SetMember( "m_timeEquippedString", "-");
						}

						if (pUnlock->m_dateUnlocked > 0)
						{
							char pDateString[16];
							strftime(pDateString, 16, "%d/%m/%Y", localtime((time_t *)&pUnlock->m_dateUnlocked));
							pNewObject->SetMember("m_dateAwarded", pDateString);
						}
						else
						{
							pNewObject->SetMember("m_dateAwarded", "-");
						}
						
					}
					else // Invalid
					{
						pNewObject->SetMember("m_name", "");
						pNewObject->SetMember("m_isValid", SFlashVarValue(false));
						pNewObject->SetMember("m_uiMakeVisible", SFlashVarValue(false));
						pNewObject->SetMember("m_isVisible", SFlashVarValue(false));
						pNewObject->SetMember("m_uiUnlock", SFlashVarValue(false));
						pNewObject->SetMember("m_isUnlocked", SFlashVarValue(false));
						pNewObject->SetMember("m_numTimesCollected", 0);
						pNewObject->SetMember("m_unlockString", "");
						pNewObject->SetMember("m_timesAwarded", 0);
						pNewObject->SetMember("m_uiStarItem", 0);
						pNewObject->SetMember("m_isDLCDogtag", SFlashVarValue(false));
					}

					pPushArray->PushBack(pNewObject);

					FE_FLASHOBJ_SAFERELEASE(pNewObject);
				}
			}

			pFlashObj->Invoke0("UpdateDogtagGrid");

			FE_FLASHOBJ_SAFERELEASE(pPushArray);
		}
	}
}

void CDogTagProgression::GetClientDogtagInfo(CDogtag::STagInfo &tagInfo)
{
	CPlayerProgression* pProg = CPlayerProgression::GetInstance();

	tagInfo.Clear();

	const int userIndex = g_pGame->GetExclusiveControllerDeviceIndex();
	IPlatformOS::TUserName tUserName;
	if (gEnv->pSystem->GetPlatformOS()->UserGetOnlineName(userIndex, tUserName) == false)
	{
		gEnv->pSystem->GetPlatformOS()->UserGetName(userIndex, tUserName);
	}
	const char* userName = tUserName.c_str();
#ifndef _RELEASE
	if (dtp_testLongName)
	{
		userName = "WWMWWMWWMWWMWWMW";
	}
#endif

	cry_strncpy(tagInfo.m_ownerName, userName, sizeof(tagInfo.m_ownerName));

	// ClanTag
	CryFixedStringT<CLAN_TAG_LENGTH> clanTag;
	CProfileOptions *pProfileOptions = g_pGame->GetProfileOptions();
	if (pProfileOptions)
	{
		if (pProfileOptions->IsOption("MP/OperativeStatus/ClanTag"))
		{
			clanTag = pProfileOptions->GetOptionValue("MP/OperativeStatus/ClanTag").c_str();
		}
	}
	cry_strncpy(tagInfo.m_clanName, clanTag.c_str(), sizeof(tagInfo.m_clanName));

	tagInfo.m_xp = pProg->GetData(EPP_XP);

	tagInfo.m_currentSkinStyle = m_curDogTagSkinStyle;
	tagInfo.m_currentSkin = m_curDogTagSkinId;
	tagInfo.m_special = m_curDogTagSpecial;

	tagInfo.m_rank = pProg->GetData(EPP_DisplayRank);
	tagInfo.m_reincarnations = pProg->GetData(EPP_Reincarnate);

	tagInfo.m_localPlayer = true;
}

//function for compressing rank, 4 suit ranks, style and id, num reincarnations into an int64
int64 CDogTagProgression::GetClientDogtagInfoAsInt64()
{
	CPlayerProgression* pProg = CPlayerProgression::GetInstance();
	const int rank = pProg->GetData(EPP_DisplayRank);
	const uint8 reincarnations = (uint8)pProg->GetData(EPP_Reincarnate);

	int suitRank[eNanoSuitMode_Last];
	for(int i = 0; i < eNanoSuitMode_Last; i++)
	{
		suitRank[i] = pProg->GetSuitModeData((ENanoSuitMode)i, ePPS_Level);
	}

	const int8 style = m_curDogTagSkinStyle;
	const int8 id = m_curDogTagSkinId;
	const int8 special = m_curDogTagSpecial;

	int64 dogtagInfo = 0;

	SetDogtagIntoToInt64(dogtagInfo, rank, suitRank[eNanoSuitMode_Default] ,suitRank[eNanoSuitMode_Armor], suitRank[eNanoSuitMode_Stealth], style, id, special, reincarnations);

	return dogtagInfo;
}

void ShiftAndShuffle(int64 &info, uint8 value, int &shift)
{
	int64 value64 = value;	//needs to be int64 so large shifts work
	info |= value64 << shift;
	CRY_ASSERT(value == (uint8) (info >> shift));

	const int k_shuffleAmount = 8;
	shift += k_shuffleAmount;
}

void UnshiftAndShuffle(const int64 &info, uint8 &outValue, int& shift)
{
	outValue = (uint8) (info >> shift);	//use cast as a lazy mask

	const int k_shuffleAmount = 8;
	shift += k_shuffleAmount;
}

void CDogTagProgression::SetDogtagIntoToInt64(int64 &info, const uint8 &rank, const uint8 &defaultMode, const uint8 &armour, const uint8 &stealth, const uint8 &style, const uint8 &id, const uint8 &special, const uint8 &reincarnations)
{
	info = 0;
	int shift = 0;

	ShiftAndShuffle(info, rank, shift);
	ShiftAndShuffle(info, defaultMode, shift);
	ShiftAndShuffle(info, armour, shift);
	ShiftAndShuffle(info, stealth, shift);
	ShiftAndShuffle(info, style, shift);
	ShiftAndShuffle(info, id, shift);
	ShiftAndShuffle(info, special, shift);
	ShiftAndShuffle(info, reincarnations, shift);
}

CDogtag::STagInfo CDogTagProgression::GetDogtagInfoFromInt64(const int64 &info) 
{
	CDogtag::STagInfo dogtagInfo;

	uint8 rank = 0;
	uint8 defaultMode = 0;
	uint8 armour = 0;
	uint8 stealth = 0;
	uint8 style = 0;
	uint8 id = 0;
	uint8 special = 0;
	uint8 reincarnations = 0;

	GetDogtagInfoFromInt64( info
		, rank
		, defaultMode
		, armour
		, stealth
		, style
		, id
		, special
		, reincarnations );

	dogtagInfo.m_rank = rank;
	dogtagInfo.m_reincarnations = reincarnations;

	dogtagInfo.m_currentSkinStyle = style;
	dogtagInfo.m_currentSkin = id;
	dogtagInfo.m_special = special;

	return dogtagInfo;
}

void CDogTagProgression::GetDogtagInfoFromInt64(const int64 &info, uint8 &rank, uint8 &defaultMode, uint8 &armour, uint8 &stealth, uint8 &style, uint8 &id, uint8 &special, uint8 &reincarnations)
{
	int shift = 0;

	UnshiftAndShuffle(info, rank, shift);
	UnshiftAndShuffle(info, defaultMode, shift);
	UnshiftAndShuffle(info, armour, shift);
	UnshiftAndShuffle(info, stealth, shift);
	UnshiftAndShuffle(info, style, shift);
	UnshiftAndShuffle(info, id, shift);
	UnshiftAndShuffle(info, special, shift);
	UnshiftAndShuffle(info, reincarnations, shift);
}

//functions for compressing rank, reincarnations, style and id, into an uint32
//------------------------------------------------------------
uint32 CDogTagProgression::GetClientDogtagInfoAsUInt32()
{
	CPlayerProgression* pProg = CPlayerProgression::GetInstance();
	const int rank = pProg->GetData(EPP_DisplayRank);
	const uint8 reincarnations = (uint8)pProg->GetData(EPP_Reincarnate);

	const int8 id = m_curDogTagSkinId;				//pic
	const int8 style = m_curDogTagSkinStyle;	//unlock source style, general, mystery etc. 2- 4 bits
	const int8 special = m_curDogTagSpecial;	//unlockable surround, 2-4 bits

	uint32 info;
	SetDogtagInfoToUInt32( info, rank, reincarnations, id, style, special );

	return info;
}

//------------------------------------------------------------
/*static*/ void CDogTagProgression::SetDogtagInfoToUInt32(uint32 &info, const uint8 rank, const uint8 reincarnations, const uint8 id, const uint8 style, const uint8 special  )
{
	const int k_byteSize = 8;
	const int k_nibbleSize = 4;
	info = rank;
	//shift value up to make space for next val
	info = (info << k_byteSize ) | reincarnations;
	info = (info << k_byteSize ) | id;

	//style and special should take up no more than 4 bits, so only need half the shift
	CRY_ASSERT( style < 0x0F );
	info = (info << k_nibbleSize ) | style;
	CRY_ASSERT( special < 0x0F );
	info = (info << k_nibbleSize ) | special;
}

//------------------------------------------------------------
/*static*/ CDogtag::STagInfo CDogTagProgression::GetDogtagInfoFromUInt32(const uint32 info) 
{
	CDogtag::STagInfo dogtagInfo;

	uint8 rank = 0;
	uint8 style = 0;
	uint8 id = 0;
	uint8 special = 0;
	uint8 reincarnations = 0;

	GetDogtagInfoFromUInt32( info
		, rank
		, reincarnations
		, id
		, style
		, special );

	dogtagInfo.m_rank = rank;
	dogtagInfo.m_reincarnations = reincarnations;

	dogtagInfo.m_currentSkinStyle = style;
	dogtagInfo.m_currentSkin = id;
	dogtagInfo.m_special = special;

	return dogtagInfo;
}

//------------------------------------------------------------
/*static*/ void CDogTagProgression::GetDogtagInfoFromUInt32( const uint32 info, uint8 &rank, uint8 &reincarnations, uint8 &id, uint8 &style, uint8 &special )
{
	uint32 localInfo = info;

	const int k_byteSize = 8;
	const int k_nibbleSize = 4;

	//reverse order from set into
	special = localInfo & 0x0F;
	localInfo = localInfo >> k_nibbleSize;

	style = localInfo & 0x0F;
	localInfo = localInfo >> k_nibbleSize;

	id = localInfo & 0xFF;
	localInfo = localInfo >> k_byteSize;

	reincarnations = localInfo & 0xFF;
	localInfo = localInfo >> k_byteSize;

	rank = localInfo & 0xFF;
}


#ifndef _RELEASE

//static
void CDogTagProgression::CmdGiveDogtag(IConsoleCmdArgs* pCmdArgs)
{
	if( pCmdArgs->GetArgCount() > 2 )
	{
		CDogTagProgression* pDTProg = CDogTagProgression::GetInstance();
		pDTProg->UnlockDogtag( (CDogtag::SStyle::EEnum)( atoi( pCmdArgs->GetArg(1) ) ), atoi( pCmdArgs->GetArg(2) ), true, true );
	}
}

//static
void CDogTagProgression::CmdFakePickupDogtag(IConsoleCmdArgs* pCmdArgs)
{
	CDogTagProgression* pDTProg = CDogTagProgression::GetInstance();

	CDogtag::STagInfo tagInfo;

	pDTProg->GetClientDogtagInfo(tagInfo);

	tagInfo.m_currentSkinStyle = atoi(pCmdArgs->GetArg(1));
	tagInfo.m_currentSkin = atoi(pCmdArgs->GetArg(2));

	CDogTagProgression::UDTPEventData  dtpdata;
	dtpdata.pickedUp.tagInfo = &tagInfo;
	pDTProg->Event(eDTPE_PickedUp, &dtpdata);
}

//static
void CDogTagProgression::CmdDogtagInfoInt64Test(IConsoleCmdArgs* pCmdArgs)
{
	CDogTagProgression* pDTProg = CDogTagProgression::GetInstance();

	int64 info = pDTProg->GetClientDogtagInfoAsInt64();

	uint8 rank = 0;
	uint8 defaultMode = 0;
	uint8 armour = 0;
	uint8 stealth = 0;
	uint8 style = 0;
	uint8 id = 0;
	uint8 special = 0;
	uint8 reincarnations = 0;
	pDTProg->GetDogtagInfoFromInt64(info, rank, defaultMode, armour, stealth, style, id, special, reincarnations);

	rank = 80;
	defaultMode = 12;
	armour = 0;
	stealth = 32;
	style = 1;
	id = 63;
	special = 2;
	reincarnations = 3;
	pDTProg->SetDogtagIntoToInt64(info, rank, defaultMode, armour, stealth, style, id, special, reincarnations);
	pDTProg->GetDogtagInfoFromInt64(info, rank, defaultMode, armour, stealth, style, id, special, reincarnations);

	CRY_ASSERT(rank == 80);
	CRY_ASSERT(defaultMode == 12);
	CRY_ASSERT(armour == 0);
	CRY_ASSERT(stealth == 32);
	CRY_ASSERT(style == 1);
	CRY_ASSERT(id == 63);
	CRY_ASSERT(special == 2);
	CRY_ASSERT(reincarnations == 3);
}

//------------------------------------------------------------
void CDogTagProgression::CmdTestDogtagInfoUint32(IConsoleCmdArgs* pCmdArgs)
{
	const int rank = 0x11;
	const uint8 reincarnations = 0x22;

	const int8 id = 0x33;
	const int8 style = 0x4;
	const int8 special = 0x5;

	uint32 info;
	SetDogtagInfoToUInt32( info, rank, reincarnations, id, style, special );

	CDogtag::STagInfo newInfo = GetDogtagInfoFromUInt32( info ); 

	CRY_ASSERT( newInfo.m_rank == rank );
	CRY_ASSERT( newInfo.m_reincarnations == reincarnations );
	CRY_ASSERT( newInfo.m_currentSkin == id );
	CRY_ASSERT( newInfo.m_currentSkinStyle == style );
	CRY_ASSERT( newInfo.m_special == special );

	CryLog( "DogTagDebug: hex codes 0x%x, 0x%x, 0x%x, 0x%x, 0x%x (should be 0x11, 0x22, 0x33, 0x4, 0x5)", newInfo.m_rank, newInfo.m_reincarnations, newInfo.m_currentSkin, newInfo.m_currentSkinStyle, newInfo.m_special );

}
#endif

//------------------------------------------------------------
int CDogTagProgression::GetNumUnlockedDogtags()
{
	int unlockedCount = 0;

	for( int iTag = 0; iTag < DTP_MAX_TOTAL_DOGTAGS; ++iTag )
	{
		SDogTagUnlock& dtu = m_dogtagUnlocks[ iTag ];
		if( dtu.m_isUnlocked )
		{
			unlockedCount++;
		}
	}

	return unlockedCount;
}

//------------------------------------------------------------
void CDogTagProgression::GetTotalDogTagCounts(uint32 *outUnlocked, uint32 *outTotal, int skipFlags )
{
	uint32 unlocked = 0;
	uint32 total = 0;

	int end = CDogtag::SStyle::NUM;

	for( int i = 0; i < end; ++i )
	{
		if( (BIT( i ) & skipFlags )== 0 )
		{
			SDogTagUnlockSet*  us = &m_unlockSets[i];
			const int  n = us->GetMax();
			for( int j = 0; j < n; ++j )
			{
				SDogTagUnlock*  dtu = us->GetPtr( j );
				if( dtu != NULL && dtu->m_isValid )
				{
					++total;

					if( dtu->m_isUnlocked )
					{
						++unlocked;
					}
				}
			}
		}
		
	}

	*outUnlocked = unlocked;
	*outTotal = total;
}

//------------------------------------------------------------
float CDogTagProgression::GetDogTagRowFracs(const CDogtag::SStyle::EEnum& style, const uint32 rowNum)
{
	uint32 unlocked = 0;
	uint32 total = 0;

	const int NUM_COLS = 8;

	if ((style >= 0) && (style < CDogtag::SStyle::NUM))
	{
		SDogTagUnlockSet*  us = &m_unlockSets[style];

		const int  n = us->GetMax();

		int j = (int)rowNum * NUM_COLS;
		const int rowEnd = j + NUM_COLS;

		for (; j<rowEnd && j<n; ++j)
		{
			++total;

			SDogTagUnlock*  dtu = us->GetPtr(j);
			if (dtu && dtu->m_isValid && dtu->m_isUnlocked)
			{
				++unlocked;
			}
		}
	}

	return ((float)unlocked / total);
}

//------------------------------------------------------------
SDogtagReport* CDogTagProgression::GetUpdateDogtagsReport()
{

	if( m_pDogtagReport )
	{
		ClearDogtagReport();
	}

#if USE_BLAZE
	if( CPersistantStats* pPersistantStats = CPersistantStats::GetInstance() )
	{
		if( SCrysis3DogtagStats* pDogtagStats = pPersistantStats->GetClientRemoteStats()->GetDogtagStats() )
		{
			for( int iTag = 0; iTag < DTP_MAX_TOTAL_DOGTAGS; iTag++ )
			{
				SDogTagUnlock& dogtagUnlock = m_dogtagUnlocks[ iTag ];
				if( dogtagUnlock.m_updated )
				{
					SDogtagReport* pPrevReport = m_pDogtagReport;
					m_pDogtagReport = new SDogtagReport();
					m_pDogtagReport->pNext = pPrevReport;

					m_pDogtagReport->dogtagID = iTag+1;
					m_pDogtagReport->dateUnlocked = dogtagUnlock.m_dateUnlocked;

					GetDogtagStatDiffInc( pDogtagStats->GetStatsById( m_pDogtagReport->dogtagID ), dogtagUnlock, m_pDogtagReport );

					dogtagUnlock.m_updated = false;
				}
			}
		}
	}
#endif //USE_BLAZE

	return m_pDogtagReport;
}

//------------------------------------------------------------
void CDogTagProgression::ClearDogtagReport()
{
	while( m_pDogtagReport )
	{
		SDogtagReport* pTemp = m_pDogtagReport->pNext;
		delete m_pDogtagReport;
		m_pDogtagReport = pTemp;
	}
}

//------------------------------------------------------------
void CDogTagProgression::GetDogtagStatDiffInc( const SCrysis3DogtagStats::SStats& original, const CDogTagProgression::SDogTagUnlock& current, SDogtagReport* dest )
{
	if( current.m_timeEquipped > original.m_timeEquipped )
	{
		dest->timeEquipped = current.m_timeEquipped - original.m_timeEquipped;
	}

	if( current.m_numTimesAwarded > original.m_timesAwarded )
	{
		dest->timesAwarded = current.m_numTimesAwarded - original.m_timesAwarded;
	}

	if( current.m_numTimesCollected > original.m_timesCollected )
	{
		dest->timesCollected = current.m_numTimesCollected - original.m_timesCollected;
	}
}

void CDogTagProgression::UpdateLocalStats( SCrysis3DogtagStats* pStats )
{
	for( int iDogtag = 0; iDogtag < DTP_MAX_TOTAL_DOGTAGS; iDogtag++ )
	{
		SCrysis3DogtagStats::SStats& statDogtag = pStats->m_dogtags[ iDogtag ];
		const SDogTagUnlock& unlockDogtag = m_dogtagUnlocks[ iDogtag ];

		statDogtag.m_dateUnlocked = unlockDogtag.m_dateUnlocked;
		statDogtag.m_timeEquipped = unlockDogtag.m_timeEquipped;
		statDogtag.m_timesAwarded = unlockDogtag.m_numTimesAwarded;
		statDogtag.m_timesCollected = unlockDogtag.m_numTimesCollected;
	}
}

const int CDogTagProgression::GetNDogtagsInSet( CDogtag::SStyle::EEnum styleSet )
{
	if( styleSet >= 0  && styleSet < CDogtag::SStyle::NUM )
	{
		return m_unlockSets[ styleSet ].GetNum();
	}

	return 0;
}

void CDogTagProgression::UnlockFrame( uint iFrame, bool isNew )
{
	if( iFrame < NUM_DOGTAG_FRAMES )
	{
		m_framesUnlocked[ iFrame ] = true;
	}
}

void CDogTagProgression::UpdateCurrentDogtagEquippedTime( uint32 timeEquipped )
{
	if( SDogTagUnlockSet* us = &m_unlockSets[ m_curDogTagSkinStyle ] )
	{
		if( SDogTagUnlock* dtu = us->GetPtr( m_curDogTagSkinId ) )
		{
			dtu->Equipped( timeEquipped );
		}
	}
}

